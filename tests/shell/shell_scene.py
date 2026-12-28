"""Runs the shell of Orla inside a nested KWin session, with preferences chosen by the test."""

import configparser
import json
import os
from pathlib import Path
import signal
import subprocess
import sys
import tempfile
import time
import unittest

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tests/support"))
from nested_session import NestedSession, change_preference, wait_for  # noqa: E402
from pointer import RIGHT_BUTTON, Keyboard, Pointer  # noqa: E402, F401
import screen  # noqa: E402

BUILD = Path(os.environ.get("ORLA_BUILD_DIR", ROOT / "build/dev"))
# KWin cannot load the modules of this build, and works without its switcher.
SANITIZED = "ORLA_SANITIZE:BOOL=ON" in (BUILD / "CMakeCache.txt").read_text()
SHELL = BUILD / "bin/orla-shell"
SUPERVISOR = BUILD / "lib/orla/orla-session"
OUTPUT = BUILD / "tests/shell/output"
STYLES = {style["id"]: style["p"] for style in json.loads((ROOT / "dados/estilos.json").read_text())}
# Where the prototype has everything, by "style WIDTHxHEIGHT" (tests/visual/make_shell_reference.py).
REFERENCE = json.loads((ROOT / "tests/visual/reference/shell.json").read_text())
# How the data of the prototype is called in the preferences.
NAMES = {"barPos": "BarPosition", "barStyle": "BarStyle", "dockPos": "DockPosition", "dockStyle": "DockStyle",
         "dockAlign": "DockAlignment", "dockLabels": "DockLabels", "dockHide": "DockHides", "dockSize": "DockSize",
         "dockMag": "DockMagnifies", "ctl": "ButtonSide", "ctlStyle": "ButtonStyle", "titleAlign": "TitleAlignment",
         "gap": "Gap", "showIcons": "DesktopIcons"}
SURFACE = "orla-shell"
# There is no portal in the private session.
EXPECTED_MESSAGES = (
    "Failed to register with host portal",
    # Of Qt itself, and it puts that right at once: a window that was about to be shown or drawn when the scale changed.
    "The cached device pixel ratio value was stale on window",
)


def text(value):
    return str(value).lower() if isinstance(value, bool) else str(value)


def defaults_without(parts):
    """Those of the session, without what an Orla that is installed on this computer gives to every KWin."""
    OUTPUT.mkdir(parents=True, exist_ok=True)
    folder = tempfile.TemporaryDirectory(prefix="defaults-", dir=OUTPUT)
    for path in (ROOT / "resources/session").iterdir():
        contents = path.read_text()
        for part in parts if path.name == "kwinrc" else ():
            line, other = ((f"library={part}", "library=org.orla.absent") if "." in part else (f"{part}Enabled=true", f"{part}Enabled=false"))
            assert line in contents, line
            contents = contents.replace(line, other)
        (Path(folder.name) / path.name).write_text(contents)
    return folder


def style_values(style):
    return {NAMES[name]: value for name, value in STYLES[style].items() if name in NAMES}


def preferences(style="ilhas", appearance=None, desktop=None):
    """The contents of orlarc."""
    groups = {"Appearance": {"WindowRadius": STYLES[style]["radius"]} | (appearance or {}),
              # The two applications of the reference, and nothing that changes on its own.
              "Desktop": style_values(style) | {"Pins": "browser,terminal", "Performance": False, "Welcomed": True} | (desktop or {})}
    return "".join(f"[{group}]\n" + "".join(f"{key}={text(value)}\n" for key, value in entries.items()) + "\n"
                   for group, entries in groups.items())


class ShellScene:
    """The compositor starts first, so that the shell finds the preferences of the test."""

    def __init__(self, options=("--virtual",), supervised=False, log=None, arguments=(), written=None, environment=None,
                 plugins=BUILD / "plugins", data=BUILD / "share", modules=BUILD / "qml", services=None, loaded=None, prepare=None, without=(), **chosen):
        self.log = log
        self.supervised = supervised
        self.arguments = arguments
        # Variables of the shell alone, and not of the other programs of the session.
        self.loaded = [f"{name}={value}" for name, value in (loaded or {}).items()]
        self.defaults = defaults_without(without) if without else None
        # The glass of the design, and the two virtual desktops of the reference. Without services there is no sound and no
        # device.
        self.session = NestedSession(environment=services.environment if services else None,
                                     options=(*options, "--global-shortcuts", "--defaults",
                                              self.defaults.name if self.defaults else ROOT / "resources/session",
                                              *(("--services", "inherited") if services else ()),
                                              *(("--data-path", data) if data else ()),
                                              *(("--plugin-path", plugins) if plugins else ()),
                                              *(("--qml-path", modules) if modules and not SANITIZED else ())))
        try:
            self.session.environment.update(environment or {})
            self.preferences = self.session.config / "orlarc"
            self.write(**chosen) if written is None else self.preferences.write_bytes(written)
            self.session.environment["QT_FORCE_STDERR_LOGGING"] = "1"
            if prepare:
                prepare(self.session)
            self.open()
        except BaseException:
            self.session.stop()
            raise

    def write(self, **chosen):
        self.preferences.write_text(preferences(**chosen))

    def open(self, wait=True):
        command = [*(["env", *self.loaded] if self.loaded else []), *([SUPERVISOR] if self.supervised else []), SHELL, *self.arguments]
        self.process = self.session.start(*command, private_home=True, **({"stderr": self.log} if self.log else {}))
        if wait:
            self.wait_for_surfaces()

    def wait_for_surfaces(self):
        """All of them on every monitor. One that still opens changes the work area, and with that KWin ends a drag."""
        def settled():
            surfaces = [window["output"] for window in self.surfaces()]
            time.sleep(0.2)
            # The background, the clock, the four reservations and the bar or the dock at least.
            return (all(surfaces.count(name) >= 7 for name in self.session.evaluate("workspace.screens.map(s => s.name)"))
                    and len(self.surfaces()) == len(surfaces))

        wait_for(settled, "the surfaces of the shell")
        # Each of the others shows once, for a moment and without anything to see.
        wait_for(self.is_prepared, "the shell to prepare its windows", 20)

    def is_prepared(self):
        """Another process than the shell of this scene, as an old one or the one after a failure, answers in the same way."""
        answer = subprocess.run(["busctl", f"--address={self.session.bus}", "--json=short", "call", "org.orla.Shell",
                                 "/org/orla/Shell", "org.orla.Shell", "State"], capture_output=True, text=True, timeout=10)
        return answer.returncode == 0 and json.loads(json.loads(answer.stdout)["data"][0]).get("prepared", False)

    def windows(self):
        """Every window that KWin has, with its own numbers."""
        return self.session.evaluate(
            "workspace.windowList().map(w => ({id: String(w.internalId), name: w.resourceName, title: w.caption, "
            "layer: w.layer, output: w.output ? w.output.name : '', minimized: w.minimized, active: w.active, pid: w.pid, "
            "area: [w.frameGeometry.x, w.frameGeometry.y, w.frameGeometry.width, w.frameGeometry.height]}))")

    def surfaces(self):
        """Those of the shell."""
        return [window for window in self.windows() if window["name"] == SURFACE]

    def applications(self):
        return [window for window in self.windows() if window["name"] != SURFACE]

    def wait_for_applications(self, count, timeout=10):
        wait_for(lambda: len(self.applications()) == count, f"{count} applications", timeout)
        return self.applications()

    def active(self):
        """The id of the active window, or nothing while a surface of the shell has the keyboard."""
        return next((window["id"] for window in self.applications() if window["active"]), None)

    def in_window(self, window, action):
        """Run JavaScript in KWin with "w" as this window."""
        self.session.evaluate(
            f"workspace.windowList().filter(w => String(w.internalId) === '{window}').map(w => {{ {action}; return 1; }})")

    def place(self, window, *area):
        """Until it stays there. While its program has not answered to an earlier change, even to becoming active, KWin puts
        the window back when the answer comes, and a busy computer makes that late."""
        there = 0

        def placed():
            nonlocal there
            if not near(next(w["area"] for w in self.applications() if w["id"] == window), area):
                there = 0
                self.in_window(window, "w.frameGeometry = {x: %d, y: %d, width: %d, height: %d}" % area)
            elif not there:
                there = time.monotonic()
            return there and time.monotonic() - there > (1 if SANITIZED else 0.5)
        wait_for(placed, f"the window at {area}")

    def work_area(self, output=None):
        """Where KWin puts a maximized window."""
        which = f"workspace.screens.find(s => s.name === '{output}')" if output else "workspace.activeScreen"
        area = self.session.evaluate(f"workspace.clientArea(KWin.MaximizeArea, {which}, workspace.currentDesktop)")
        return [area[key] for key in ("x", "y", "width", "height")]

    def change(self, group, **values):
        """As another program would, such as the settings: the shell is told."""
        for key, value in values.items():
            change_preference(self.session, group, key, text(value))

    def set_style(self, style):
        self.change("Appearance", WindowRadius=STYLES[style]["radius"])
        self.change("Desktop", **style_values(style))

    def command(self, name):
        """What the global shortcuts will call."""
        subprocess.run(["busctl", f"--address={self.session.bus}", "call", "org.orla.Shell", "/org/orla/Shell",
                        "org.orla.Shell", name], check=True, capture_output=True, timeout=10)

    def shell_pid(self):
        """The shell itself, also when the supervisor opened it."""
        if not self.supervised:
            return self.process.pid
        found = subprocess.run(["pgrep", "--parent", str(self.process.pid), "--full", str(SHELL)],
                               capture_output=True, text=True).stdout.split()
        return int(found[0]) if found else None

    def kill_shell(self):
        pid = self.shell_pid()
        os.kill(pid, signal.SIGKILL)
        return pid

    def stop(self):
        self.session.stop()


def near(values, expected, distance=1):
    return len(values) == len(expected) and all(abs(a - b) <= distance for a, b in zip(values, expected))


class ShellTest(unittest.TestCase):
    """Each test has its own session, and the shell may not complain about anything."""

    size = (1440, 900)

    def open(self, size=None, outputs=1, profile=None, xwayland=False, **options):
        self.size = size or self.size
        self.profile = profile
        OUTPUT.mkdir(parents=True, exist_ok=True)
        # With the class, because tests of different files may have the same name and run at the same time.
        self.log_path = OUTPUT / f"{type(self).__name__}.{self._testMethodName}.log"
        log = open(self.log_path, "wb")
        self.addCleanup(log.close)
        self.scene = ShellScene(log=log, options=("--virtual", "--width", self.size[0], "--height", self.size[1],
                                                  "--outputs", outputs, *(("--profile", profile) if profile else ()),
                                                  *(("--xwayland",) if xwayland else ())),
                                **options)
        self.addCleanup(self.scene.stop)
        self.session = self.scene.session
        self.pointer = Pointer(self.session)
        self.keyboard = Keyboard(self.session)
        self.addCleanup(self.pointer.close)
        self.addCleanup(self.keyboard.close)
        # The session has no mouse until now, and a program needs a moment to know that there is one.
        self.pointer.move(self.size[0] // 2, self.size[1] // 2)
        self.pause()
        return self.scene

    def open_again(self, **options):
        """The next session of the same person. The first one has to have a profile."""
        preferences = self.scene.preferences.read_bytes()
        self.session.stop(keep_files=True)
        return self.open(self.size, profile=self.profile, written=preferences, **options)

    def reference(self, style="ilhas"):
        return REFERENCE[f"{style} {self.size[0]}x{self.size[1]}"]

    def dock_item(self, number, style="ilhas", count=2):
        """The center of an item: 0 is the menu of applications. Only for a dock with this many applications."""
        x, y, width, height = self.reference(style)["items"][number if count == 2 else 0]
        shift = (count - 2) * -27 + (number and 15 + 54 * number if count != 2 else 0)
        return x + width / 2 + (shift if count != 2 else 0), y + height / 2

    def click_dock(self, number, **options):
        button = {"button": options.pop("button")} if "button" in options else {}
        self.pointer.click(*self.dock_item(number, **options), **button)

    def check_active(self, window):
        wait_for(lambda: self.scene.active() == window, f"{window} as the active window", 5)

    def start_application(self, *command):
        before = {window["id"] for window in self.scene.applications()}
        self.session.start(*(command or ("alacritty",)), private_home=True, cwd=self.session.home)
        found = wait_for(lambda: [w for w in self.scene.applications() if w["id"] not in before], "a new window", 20)
        wait_for(lambda: self.scene.active() == found[0]["id"], "the new window as the active one")
        return found[0]["id"]

    def registry(self):
        """The keys of each action, by "component: action"."""
        file = configparser.RawConfigParser(delimiters=("=",), strict=False)
        file.optionxform = str
        file.read(self.session.config / "kglobalshortcutsrc")
        return {f"{component}: {action}": [key for key in value.split(",")[0].split("\\t") if key not in ("", "none")]
                for component in file.sections() if "$InverseAction" not in component
                for action, value in file[component].items() if action != "_k_friendly_name"}

    def capture(self, name, output=None):
        picture = screen.settled_capture(self.session, output)
        picture.save(OUTPUT / f"{name}.png")
        return picture

    def complaints(self):
        lines = self.log_path.read_text(errors="replace").splitlines()
        return [line for line in lines if line.strip() and not any(known in line for known in EXPECTED_MESSAGES)]

    def pause(self, seconds=0.3):
        """For what must not happen, which cannot be waited for. With the sanitizers, everything takes longer."""
        time.sleep(seconds * (2 if SANITIZED else 1))

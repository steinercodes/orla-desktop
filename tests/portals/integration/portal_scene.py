"""One nested session with its own portals, an application to answer and somebody at the keyboard."""

from pathlib import Path
import subprocess
import sys
import tempfile
import time
from urllib.parse import unquote, urlparse

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "support"))

import kscreen  # noqa: E402
import screen  # noqa: E402
from nested_session import NestedSession, ROOT, change_preference, wait_for  # noqa: E402, F401
from pointer import Keyboard, Pointer  # noqa: E402
from portal_client import PortalClient  # noqa: E402
from portal_services import BUILD, PortalServices  # noqa: E402
from private_runtime import PrivateRuntime  # noqa: E402

NESTED_CLIENT = BUILD / "tests/nested-client/orla-nested-client"
WINDOWLESS = ("--virtual",)
# What a session of Orla has besides the compositor.
ORLA = ("--global-shortcuts", "--defaults", ROOT / "resources/session", "--data-path", BUILD / "share",
        "--plugin-path", BUILD / "plugins")
# Of the notice about what is shared, in the bottom left corner: Theme.notice* and Theme.roundSize.
NOTICE_MARGIN, NOTICE_WIDTH, MARK_SIZE = 12, 350, 58
ACCENT = (11, 116, 128)
ACCEPT_DELAY = 0.7  # A little more than main.cpp waits before it accepts an answer.


class PortalScene:
    def __init__(self, interfaces, options=WINDOWLESS, backends=None, size=(1440, 900), shell=False):
        self.cleanup = []
        try:
            self.runtime = PrivateRuntime()
            self.cleanup.append(self.runtime.close)
            self.session = NestedSession(
                options=(*options, "--width", size[0], "--height", size[1], "--services", "inherited",
                         *(ORLA if shell else ())),
                environment=self.runtime.session_services())
            self.cleanup.append(self.session.stop)
            self.services = PortalServices.__new__(PortalServices)
            self.cleanup.append(lambda: hasattr(self.services, "processes") and self.services.close())
            self.services.__init__(self.session, self.runtime, interfaces, backends)
            if shell:
                self.start_shell()
            self.client = self.application()
            self.keyboard, self.pointer = Keyboard(self.session), Pointer(self.session)
            self.cleanup += [self.keyboard.close, self.pointer.close]
            self.files = self.session.home / "files"
            self.files.mkdir()
        except BaseException:
            self.close()
            raise

    def close(self):
        while self.cleanup:
            self.cleanup.pop()()

    def start_shell(self):
        """The one of Orla, which shows the notices and turns the monitors off."""
        self.shell_log = open(self.session.home / "shell.log", "ab")
        self.cleanup.append(self.shell_log.close)
        # Not the first session of the person, or the welcome would be over everything.
        change_preference(self.session, "Desktop", "Welcomed", "true")
        self.session.start(BUILD / "bin/orla-shell", private_home=True, stderr=self.shell_log)
        wait_for(lambda: self.services.has_owner("org.freedesktop.Notifications")
                 and len(self.windows("orla-shell")) >= 7, "the shell", 30)

    def application(self, app_id=None):
        client = PortalClient(self.session.bus, app_id)
        self.cleanup.append(lambda: client.bus.is_closed() or client.close())
        return client

    def windows(self, resource_class):
        return self.session.evaluate(
            f"workspace.stackingOrder.filter(w => !w.deleted && w.resourceClass === '{resource_class}')"
            ".map(w => { const g = w.frameGeometry; return {caption: w.caption, id: w.internalId.toString(),"
            " x: g.x, y: g.y, width: g.width, height: g.height, active: w.active, fullScreen: w.fullScreen}; })")

    def open_window(self, *command):
        """An ordinary application window, identified by the program's name."""
        name = Path(command[0] if command else NESTED_CLIENT).name
        known = {window["id"] for window in self.windows(name)}
        self.session.start(*(command or (NESTED_CLIENT,)), private_home=bool(command))
        return wait_for(lambda: [w for w in self.windows(name) if w["id"] not in known], f"{name} window", 30)[0]

    def activate(self, window):
        self.session.evaluate("workspace.activeWindow = workspace.stackingOrder.find("
                              f"w => w.internalId.toString() === '{window['id']}')")

    def dialog(self, after=None):
        """The question of our own backend, once it accepts answers. The one after another, when there was one."""
        found = wait_for(lambda: [window for window in self._questions() if window["id"] != after], "consent dialog")
        time.sleep(ACCEPT_DELAY)
        return found[0]

    def dialog_visible(self):
        return bool(self._questions())

    def _questions(self):
        """Questions cover the whole screen, unlike notices."""
        return [window for window in self.windows("orla-portal") if window["width"] > 2 * NOTICE_WIDTH]

    def allow(self):
        """From the refusing button, which has the keyboard at first, to the accepting one."""
        self.dialog()
        self.keyboard.press("tab")
        self.keyboard.press("enter")

    def choose(self, position):
        """The source at that position of the list, counted from one over monitors and windows."""
        self.dialog()
        for _ in range(position):
            self.keyboard.press("tab")
        self.keyboard.press("enter")
        # Only the rows after it and the refusing button are left before the accepting one.
        for _ in range(self.sources_shown() - position + 2):
            self.keyboard.press("tab")
        self.keyboard.press("enter")

    def sources_shown(self):
        monitors = self.session.evaluate("workspace.screens.length")
        return monitors + self.session.evaluate("workspace.windowList().filter(w => !w.skipTaskbar).length")

    def set_scale(self, scale):
        kscreen.configure(self.session, f"output.Virtual-0.scale.{scale}")
        wait_for(lambda: self.session.evaluate("workspace.screens[0].devicePixelRatio") == scale, f"scale {scale}")

    def install_entry(self, app_id, name, command="/usr/bin/true", **fields):
        """A desktop entry inside the session, which is what turns an identifier into a name."""
        folder = self.session.config.parent / "data/applications"
        folder.mkdir(parents=True, exist_ok=True)
        (folder / f"{app_id}.desktop").write_text(
            f"[Desktop Entry]\nType=Application\nName={name}\nExec={command}\n"
            + "".join(f"{key}={value}\n" for key, value in fields.items()))
        # As the package managers do after each change: the central service reads what each program opens from there.
        subprocess.run(["update-desktop-database", str(folder)], check=True, timeout=10)

    @staticmethod
    def until(condition, description, timeout=10):
        return wait_for(condition, description, timeout)

    def notices(self):
        """The window over the bottom left corner, which is there for as long as something is shared."""
        return [window for window in self.windows("orla-portal") if window["width"] < 2 * NOTICE_WIDTH]

    def marks(self, scale=1, accent=ACCENT):
        """How many notices there are in that window, by their round marks."""
        found = self.notices()
        if not found:
            return 0
        picture = self.capture()
        # Beside the symbol, from the lowest one to the top.
        column = [picture.pixel(round((NOTICE_MARGIN + 16) * scale), y) == accent for y in range(picture.height)]
        return sum(now and not before for before, now in zip([False, *column], column))

    def stop_sharing(self):
        """With the button of the lowest notice, which may only show its mark."""
        window = self.until(self.notices, "the notice")[0]
        left, middle = window["x"] + NOTICE_MARGIN, window["y"] + window["height"] - NOTICE_MARGIN - MARK_SIZE / 2
        self.pointer.move(left + MARK_SIZE / 2, middle)
        time.sleep(0.6)
        self.pointer.click(left + NOTICE_WIDTH - 40, middle)

    @staticmethod
    def output(name):
        """Where a picture stays for who wants to look at it."""
        folder = BUILD / "tests/portals/output"
        folder.mkdir(parents=True, exist_ok=True)
        return folder / f"{name}.png"

    def complaints(self):
        """What our portal wrote, but for what it always does."""
        return [line for line in self.services.log("orla").splitlines() if "Failed to register with host portal" not in line]

    def capture(self):
        return screen.settled_capture(self.session, "Virtual-0")


class StreamReader:
    """What an application receives: saves every picture that arrives over its own PipeWire connection."""

    def __init__(self, client, session, stream):
        node, properties = stream
        self.folder = tempfile.TemporaryDirectory(prefix="orla-frames-")
        descriptor = client.open_stream(session)
        self.process = subprocess.Popen(
            ["gst-launch-1.0", "-q", "pipewiresrc", f"fd={descriptor}",
             f"target-object={properties['pipewire-serial']}", "always-copy=true", "!", "videoconvert", "!",
             "video/x-raw,format=RGB", "!", "pngenc", "compression-level=1", "!",
             "multifilesink", f"location={self.folder.name}/%05d.png"],
            pass_fds=[descriptor], stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True)

    def frames(self):
        # The newest file may still be growing.
        return sorted(Path(self.folder.name).glob("*.png"))

    def newest(self, minimum=1):
        wait_for(lambda: len(self.frames()) >= minimum or self.process.poll() is not None, "pictures")
        if self.process.poll() is not None:
            raise AssertionError(f"The reader ended: {self.process.stdout.read()}")
        time.sleep(0.3)
        return screen.Image.load(self.frames()[-1])

    def close(self):
        self.process.terminate()
        self.process.wait(5)
        self.process.stdout.close()
        self.folder.cleanup()


def delivered_file(result):
    return Path(unquote(urlparse(result["uri"]).path))

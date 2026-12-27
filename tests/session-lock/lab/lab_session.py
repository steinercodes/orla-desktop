"""One KWin session with its real locker, inside the laboratory. Offers what tests/support expects from a session."""

import json
import os
from pathlib import Path
import re
import signal
import subprocess
import tempfile
import time

from fake_logind import FakeLogind
import lab
from nested_session import wait_for

STATE = Path("/run/orla-lab")
PASSWORD_SCRIPT, FINGERPRINT_SCRIPT, ATTEMPTS = STATE / "password", STATE / "fingerprint", STATE / "attempts"
# Written in the terminal by the demonstration. It opens nothing outside the laboratory.
TEST_PASSWORD = "maresia42"
PROOF = lab.INSIDE_ROOT / "tests/session-lock"
SHELL_PACKAGE = "org.orla.shell"
PACKAGE = Path("/usr/share/plasma/shells") / SHELL_PACKAGE  # With the modules that it imports, as installed.
# Only for the process of KWin, which passes it on to the locker: otherwise Qt sends what is typed in the password field
# to the on-screen keyboard program, which the account can choose. Accents still work.
SESSION_ENVIRONMENT = {"QT_IM_MODULES": "compose"}
GREETER, WORKER = "kscreenlocker_greet", "kscreenlocker_worker"


def script(*steps):
    return "".join("\t".join(map(str, step)) + "\n" for step in steps)


ASK_PASSWORD = ("ask-secret", "Senha: ", TEST_PASSWORD)


def processes(name=None):
    """Every process of the laboratory, by the full name of its program."""
    found = {}
    for entry in Path("/proc").iterdir():
        if entry.name.isdigit():
            try:
                command = (entry / "cmdline").read_bytes().split(b"\0")[0].decode()
                state = (entry / "stat").read_text().rpartition(")")[2].split()[0]
            except (FileNotFoundError, ProcessLookupError):
                continue
            if command and state != "Z":
                found[int(entry.name)] = Path(command).name
    return found if name is None else [pid for pid, program in found.items() if program == name]


class LabSession:
    """
    settings: lines of the account's own [Daemon] settings, on top of the session's.
    protected: use the configuration that the Orla session would bring.
    prepare: called with the session when its files exist, before KWin starts.
    """

    def __init__(self, options=(), logind=None, package=PACKAGE, environment=None, settings="",
                 appearance=None, protected=True, prepare=None, size=(1440, 900), display=None):
        if problems := lab.problems():
            raise AssertionError(f"Refusing to start a locker: {problems}")
        self.owns_logind = logind is None
        self.logind = logind or FakeLogind()
        self.directory = Path(tempfile.mkdtemp(prefix="session-"))
        self.home = self.directory / "home"
        self.config = self.directory / "config"
        self.shells, self.own_shells = (self.directory / name / "plasma/shells" for name in ("system", "data"))
        for path in (self.home, self.config, self.shells, self.own_shells, *(
                self.directory / name for name in ("cache", "state"))):
            path.mkdir(parents=True)
        if package:
            (self.shells / SHELL_PACKAGE).symlink_to(package)
        (self.config / "kscreenlockerrc").write_text(
            f"[Daemon]\n{settings or 'Autolock=false'}\n[Greeter]\nWallpaperPlugin=none\n")
        choices = {"Wallpaper": f"file://{lab.INSIDE_ROOT}/design/img/orla-l.jpg"} | (appearance or {})
        with (self.config / "kscreenlockerrc").open("a") as file:
            file.write("[Greeter][LnF][Appearance]\n" + "".join(f"{key}={value}\n" for key, value in choices.items()))
        self.set_password_script(script(ASK_PASSWORD))
        FINGERPRINT_SCRIPT.write_text(script(("return", "unavailable")))
        ATTEMPTS.write_text("")
        self.children = []
        self.log_path = self.directory / "log"
        self.log = self.log_path.open("wb")
        self.socket = Path(os.environ["XDG_RUNTIME_DIR"]) / f"orla-dev-lab-{time.monotonic_ns()}"
        address = f"unix:path={self.directory}/bus"
        self.session_bus = self._spawn("dbus-daemon", f"--config-file={lab.INSIDE_ROOT}/tools/nested-session-bus.conf",
                                       "--nofork", f"--address={address}")
        self.bus = address
        self.environment = {
            **os.environ, "HOME": str(self.home), "DBUS_SESSION_BUS_ADDRESS": address,
            "DBUS_SYSTEM_BUS_ADDRESS": "unix:path=/run/dbus/system_bus_socket",
            "XDG_CONFIG_HOME": str(self.config), "XDG_DATA_HOME": str(self.directory / "data"),
            "XDG_CACHE_HOME": str(self.directory / "cache"), "XDG_STATE_HOME": str(self.directory / "state"),
            # Without a package, not the installed one either.
            "XDG_DATA_DIRS": f"{self.directory}/system" + (":/usr/share" if package else ""),
            "XDG_CONFIG_DIRS": f"{PROOF}/session-config:/etc/xdg" if protected else "/etc/xdg",
            "XDG_CURRENT_DESKTOP": "OrlaDev", "PLASMA_DEFAULT_SHELL": SHELL_PACKAGE,
            # There is no journal here: everything goes to the log of the session.
            "QT_FORCE_STDERR_LOGGING": "1", **(SESSION_ENVIRONMENT if protected else {}), **(environment or {})}
        width, height = size
        output = ["--wayland-display", str(display)] if display else ["--virtual"]
        self.kwin_command = ["kwin_wayland", *output, "--width", str(width), "--height", str(height),
                             "--socket", self.socket.name, "--no-kactivities", *options]
        try:
            if prepare:
                prepare(self)
            wait_for(lambda: Path(f"{self.directory}/bus").exists(), "session bus")
            self.start_kwin()
        except BaseException as error:
            error.add_note(self.output())
            self.stop()
            raise
        self.environment["WAYLAND_DISPLAY"] = self.socket.name

    def start_kwin(self, *options):
        self.kwin = self._spawn(*self.kwin_command, *options)
        wait_for(self._answers, "KWin on the session bus")
        wait_for(self._listens_to_logind, "the locker to listen to logind")

    def _spawn(self, *command):
        environment = getattr(self, "environment", None)
        process = subprocess.Popen(command, env=environment, stdout=self.log, stderr=self.log, start_new_session=True)
        self.children.append(process)
        return process

    def _answers(self):
        if self.kwin.poll() is not None:
            raise AssertionError(f"KWin ended with {self.kwin.returncode}")
        return self.socket.exists() and subprocess.run(
            ["busctl", f"--address={self.bus}", "call", "org.kde.KWin", "/KWin", "org.freedesktop.DBus.Peer", "Ping"],
            capture_output=True).returncode == 0

    def _listens_to_logind(self):
        """The locker subscribes some time after KWin answers, and a request to lock before that would be lost."""
        rules = subprocess.run(
            ["busctl", "--address=unix:path=/run/dbus/system_bus_socket", "--json=short", "call",
             "org.freedesktop.DBus", "/org/freedesktop/DBus", "org.freedesktop.DBus.Debug.Stats", "GetAllMatchRules"],
            capture_output=True, text=True).stdout
        return "member='Lock'" in rules and "member='PrepareForSleep'" in rules

    def output(self):
        self.log.flush()
        return self.log_path.read_text(errors="replace")

    def start(self, *command, **options):
        process = subprocess.Popen([str(part) for part in command], env=self.environment, start_new_session=True,
                                   **{"stdout": self.log, "stderr": self.log, **options})
        self.children.append(process)
        return process

    def call(self, path, interface, method, *arguments, service="org.kde.KWin"):
        result = subprocess.run(
            ["busctl", f"--address={self.bus}", "--json=short", "call", service, path, interface, method, *arguments],
            capture_output=True, text=True, timeout=10)
        if result.returncode:
            raise AssertionError(f"{method}: {result.stderr}")
        return json.loads(result.stdout)["data"] if result.stdout.strip() else None

    def evaluate(self, expression):
        """Evaluate JavaScript in KWin, which prints the result to the log."""
        marker = f"ORLA-{time.monotonic_ns()}"
        path = self.home / f"{marker}.js"
        path.write_text(f"print('{marker} ' + JSON.stringify({expression}));")
        self.call("/Scripting", "org.kde.kwin.Scripting", "loadScript", "ss", str(path), marker)
        self.call("/Scripting", "org.kde.kwin.Scripting", "start")
        found = wait_for(lambda: re.search(rf"{marker} (.*)$", self.output(), re.MULTILINE), "KWin script output")
        self.call("/Scripting", "org.kde.kwin.Scripting", "unloadScript", "s", marker)
        return json.loads(found.group(1))

    # The locker.

    def set_password_script(self, text):
        PASSWORD_SCRIPT.write_text(text)

    def attempts(self):
        return ATTEMPTS.read_text().split()

    def is_locked(self):
        """KWin's own answer, independent from what is drawn."""
        return self.call("/ScreenSaver", "org.freedesktop.ScreenSaver", "GetActive",
                         service="org.freedesktop.ScreenSaver")[0]

    def lock(self):
        self.logind.signal("Lock")
        self.wait_until_locked()

    def wait_until_locked(self):
        try:
            wait_for(self.is_locked, "lock")
        except AssertionError as error:
            error.add_note(self.output())
            raise
        return wait_for(lambda: processes(GREETER) and processes(WORKER), "locker programs")

    def wait_until_unlocked(self, timeout=10):
        wait_for(lambda: not self.is_locked(), "unlock", timeout)

    def stop(self):
        for process in reversed(self.children):
            if process.poll() is None:
                process.send_signal(signal.SIGTERM)
        for process in reversed(self.children):
            try:
                process.wait(5)
            except subprocess.TimeoutExpired:
                process.kill()
                process.wait(5)
        self.log.close()
        if self.owns_logind:
            self.logind.close()

    def __enter__(self):
        return self

    def __exit__(self, *_):
        self.stop()

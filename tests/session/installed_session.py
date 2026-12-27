"""Orla as if it were installed: a session that begins with orla-start and finds every file in /usr.

Nothing is written there. The files of the installation are a layer over /usr that only the programs of the test see
(bwrap). They have their own home, runtime directory, network and bus, with an invented systemd, and no bus of the
system. So neither the session of this computer nor its login can be reached.
"""

import configparser
import json
import os
from pathlib import Path
import re
import shutil
import signal
import subprocess
import sys
import tempfile
import threading
import time

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / "tests/support"), str(ROOT / "tests/shell")]
from nested_session import Guard, NestedSession, wait_for  # noqa: E402

BUILD = Path(os.environ.get("ORLA_BUILD_DIR", ROOT / "build/dev"))
# The files of an installation, in "usr": those of the build, or those of a package.
STAGE = Path(os.environ.get("ORLA_STAGE", BUILD / "tests/session/stage"))
PREFIX = "orla-runtime-"
SYSTEMD = ROOT / "tests/session/fake_systemd.py"
# The services that the bus may open when somebody asks: those of the portals, but for the one that mounts a folder.
ON_REQUEST = ("org.freedesktop.portal.Desktop", "org.freedesktop.impl.portal.PermissionStore",
              "org.freedesktop.impl.portal.desktop.orla")
GRAPHICS = ("/dev/dri", "/dev/nvidia0", "/dev/nvidiactl", "/dev/nvidia-modeset", "/dev/nvidia-uvm")


def sandbox(work, environment, hidden=(), users=None):
    """The bwrap command, up to the program. "hidden" are files of the system that the test should miss, and "users" is a
    file descriptor of the user namespace where the program goes, in place of one of its own."""
    result = ["bwrap", *(("--userns", users) if users else ()), "--unshare-net", "--unshare-ipc", "--die-with-parent", "--clearenv",
              "--overlay-src", "/usr", "--overlay-src", STAGE / "usr", "--ro-overlay", "/usr",
              "--symlink", "usr/lib", "/lib", "--symlink", "usr/lib", "/lib64", "--symlink", "usr/bin", "/bin",
              "--proc", "/proc", "--dev", "/dev", "--ro-bind", "/sys", "/sys", "--ro-bind", "/etc", "/etc",
              "--ro-bind-try", "/var/cache/fontconfig", "/var/cache/fontconfig",
              "--tmpfs", "/tmp", "--perms", "1777", "--dir", "/tmp/.X11-unix", "--tmpfs", "/run", "--bind", work, work]
    for device in GRAPHICS:
        result += ["--dev-bind-try", device, device]
    for path in hidden:
        result += ["--ro-bind", "/dev/null", path]
    for name, value in environment.items():
        result += ["--setenv", name, value]
    return [str(part) for part in (*result, "--chdir", work, "--")]


def session_environment(work):
    """What a login gives, and the language."""
    return {"HOME": work / "home", "USER": "visitante", "PATH": "/usr/bin", "LANG": "pt_BR.UTF-8", "SHELL": "/bin/sh",
            "XDG_RUNTIME_DIR": work / "run", "DBUS_SESSION_BUS_ADDRESS": f"unix:path={work}/bus",
            "DBUS_SYSTEM_BUS_ADDRESS": f"unix:path={work}/no-system-bus", "XDG_SESSION_TYPE": "wayland",
            "QT_FORCE_STDERR_LOGGING": "1", "KWIN_SCREENSHOT_NO_PERMISSION_CHECKS": "1",
            "KWIN_WAYLAND_NO_PERMISSION_CHECKS": "1"}


class InstalledSession(NestedSession):
    """With the same functions as the nested sessions of the other tests."""

    def __init__(self, options=("--width", "1440", "--height", "900"), environment=None, hidden=(), wait=True,
                 other_session=False, preferences="", login=False, home=None):
        self.processes = []
        self.asked = []
        self.units = {}  # Those that the bus asked for, with their last process.
        self.published = {}
        self.kwin = None
        self.directory_ = Path(tempfile.mkdtemp(prefix=PREFIX, dir="/tmp"))
        self.home = self.directory_ / "home"
        self.config = self.home / ".config"
        (self.directory_ / "run").mkdir(mode=0o700)
        if home:
            shutil.copytree(home, self.home, symlinks=True)
        else:
            self.config.mkdir(parents=True)
            # Not the first session of the person, or the welcome would be over everything.
            (self.config / "orlarc").write_text("[Desktop]\nWelcomed=true\n" + preferences)
        self.log = tempfile.TemporaryFile()
        self.guard = Guard()
        self.bus = f"unix:path={self.directory_}/bus"
        try:
            # As on a computer with systemd: the bus tells it which unit it wants, and starts nothing on its own.
            self.daemon = self.guard.watch(subprocess.Popen(
                ["dbus-daemon", f"--config-file={self._bus_configuration()}", f"--address={self.bus}", "--nofork",
                 "--systemd-activation"], stdout=self.log, stderr=self.log, start_new_session=True))
            wait_for((self.directory_ / "bus").exists, "the bus of the session")
            self.systemd = subprocess.Popen(
                [sys.executable, str(SYSTEMD), *(["--open"] if other_session else [])], text=True, stdout=subprocess.PIPE,
                stderr=self.log, start_new_session=True, env=os.environ | {"DBUS_SESSION_BUS_ADDRESS": self.bus})
            self.guard.watch(self.systemd)
            if self.systemd.stdout.readline() != '["ready"]\n':
                raise AssertionError("The invented systemd did not start")
            threading.Thread(target=self._follow, daemon=True).start()
            self.environment = {key: str(value) for key, value in session_environment(self.directory_).items()}
            self.environment.update(environment or {})
            if login:
                self.environment["GREETD_SOCK"] = str(self.directory_ / "greetd.sock")
            # A session without a monitor. The lock belongs to the laboratory of spec 0010, and to no other test.
            self.launcher = subprocess.Popen(
                [*sandbox(self.directory_, self.environment, hidden), "/usr/bin/orla-start", *(["--login"] if login else []), "--",
                 "--virtual", *options, "--no-lockscreen"], stdout=self.log, stderr=self.log, start_new_session=True)
            self.guard.watch(self.launcher)
            if wait:
                self.connect()
        except BaseException as error:
            error.add_note(f"Session output:\n{self.output()}")
            self.stop()
            raise

    def _bus_configuration(self):
        folder = self.directory_ / "services"
        folder.mkdir()
        for name in ON_REQUEST:
            shutil.copy(self._installed(f"share/dbus-1/services/{name}.service"), folder)
        file = self.directory_ / "bus.conf"
        file.write_text((ROOT / "tools/nested-session-bus.conf").read_text().replace(
            "<auth>", f"<servicedir>{folder}</servicedir><auth>"))
        return file

    @staticmethod
    def _installed(path):
        """The one of Orla, or the one of this computer."""
        return next(file for file in (STAGE / "usr" / path, Path("/usr") / path) if file.exists())

    def _follow(self):
        for line in self.systemd.stdout:
            what, *arguments = one = json.loads(line)
            if what == "SetEnvironment":
                self.published.update(entry.split("=", 1) for entry in arguments[0])
            elif what == "UnsetEnvironment":
                for name in arguments[0]:
                    self.published.pop(name, None)
            elif what == "Activate":
                self._start_unit(arguments[0])
            self.asked.append(one)

    def _start_unit(self, name):
        """What systemd would do with it: the command of its file, with the environment that the session published."""
        unit = configparser.ConfigParser(interpolation=None, strict=False)
        unit.optionxform = str
        unit.read(self._installed(f"lib/systemd/user/{name}"))
        command = unit["Service"]["ExecStart"].split()
        environment = self.environment | self.published | {"GSETTINGS_BACKEND": "memory", "GIO_USE_VFS": "local"}
        with self._users() as users:
            self.units[name] = subprocess.Popen([*sandbox(self.directory_, environment, users=users.fileno()), *command],
                                                stdout=self.log, stderr=self.log, start_new_session=True, pass_fds=[users.fileno()])
            self.guard.watch(self.units[name])

    def _users(self):
        """Of the whole session. The portals can only see who asks them when it is the same."""
        return open(f"/proc/{self.pid_of('/usr/bin/orla-start')}/ns/user")

    def connect(self):
        wait_for(self._answers, "KWin on the bus of the session", 30)
        self.find_kwin()
        socket = wait_for(lambda: next((path for path in (self.directory_ / "run").glob("wayland-*") if path.suffix != ".lock"),
                                       None), "the socket of KWin")
        self.socket = socket
        self.environment["WAYLAND_DISPLAY"] = socket.name

    def find_kwin(self):
        self.kwin = wait_for(lambda: self.pid_of("/usr/bin/kwin_wayland"), "KWin")
        return self.kwin

    def pid_of(self, program):
        """The one of this session, which only has programs of its own."""
        for directory in Path("/proc").iterdir():
            if not directory.name.isdigit():
                continue
            try:
                command = (directory / "cmdline").read_bytes().split(b"\0")[0].decode()
                if command in (program, Path(program).name) and self._is_inside(int(directory.name)):
                    return int(directory.name)
            except OSError:
                pass
        return None

    def _is_inside(self, pid):
        while pid > 1:
            if pid == self.launcher.pid:
                return True
            pid = int(re.search(r"^PPid:\s+(\d+)$", Path(f"/proc/{pid}/status").read_text(), re.MULTILINE)[1])
        return False

    def output(self):
        size = os.fstat(self.log.fileno()).st_size
        return os.pread(self.log.fileno(), size, 0).decode(errors="replace")

    def evaluate(self, expression):
        """There is no journal in there, so KWin writes to its output, where another program may write in the middle of it."""
        for _ in range(4):
            try:
                return self._evaluate_once(expression)
            except json.JSONDecodeError:
                pass
        return self._evaluate_once(expression)

    def _evaluate_once(self, expression):
        marker = f"ORLA-{time.monotonic_ns()}"
        script = self.home / f"{marker}.js"
        script.write_text(f"print('{marker} ' + JSON.stringify({expression}));")
        self.call("/Scripting", "org.kde.kwin.Scripting", "loadScript", "ss", str(script), marker)
        self.call("/Scripting", "org.kde.kwin.Scripting", "start")
        found = wait_for(lambda: re.search(rf"{marker} (.*)$", self.output(), re.MULTILINE), "the output of KWin")
        self.call("/Scripting", "org.kde.kwin.Scripting", "unloadScript", "s", marker)
        return json.loads(found[1])

    def start(self, *command, **options):
        """In the same sandbox, as an application of the session."""
        with self._users() as users:
            return super().start(*sandbox(self.directory_, self.environment, users=users.fileno()), *command,
                                 pass_fds=[users.fileno()], **options)

    def keep_home(self, folder):
        """For another session, which gets it as "home". What the folder had is that same home, from before."""
        shutil.rmtree(folder, ignore_errors=True)
        shutil.copytree(self.home, folder, symlinks=True, ignore=shutil.ignore_patterns("ORLA-*.js", ".cache"))

    def wait_until_it_ended(self, timeout=30):
        return self.launcher.wait(timeout)

    def stop(self, keep_files=False):
        if self.log.closed:
            return
        for process in (*self.processes[::-1], *self.units.values(), *(getattr(self, name, None) for name in ("launcher", "systemd", "daemon"))):
            if process and process.poll() is None:
                # Only orla-start itself: it ends the others.
                os.kill(self.pid_of("/usr/bin/orla-start") or process.pid, signal.SIGTERM) if process is self.launcher \
                    else os.killpg(process.pid, signal.SIGTERM)
                try:
                    process.wait(25)
                except subprocess.TimeoutExpired:
                    os.killpg(process.pid, signal.SIGKILL)
                    process.wait(5)
        self.guard.dismiss()
        for process in self.processes:
            for stream in (process.stdin, process.stdout):
                if stream:
                    stream.close()
        self.log.close()
        if self.directory_.name.startswith(PREFIX):
            shutil.rmtree(self.directory_, ignore_errors=True)

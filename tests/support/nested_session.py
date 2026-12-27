"""Starts and controls one nested KWin session for integration proofs. Never touches the host session."""

import json
import os
from pathlib import Path
import re
import shutil
import signal
import subprocess
import tempfile
import time

ROOT = Path(__file__).resolve().parents[2]
LAUNCHER = ROOT / "tools/run-nested.sh"
IDLE_CLIENT = ROOT / "tests/support/idle-client.sh"
GUARD = ROOT / "tests/support/guard.sh"


def wait_for(probe, description, timeout=10.0, interval=0.1):
    deadline = time.monotonic() + timeout
    while True:
        result = probe()
        if result:
            return result
        if time.monotonic() > deadline:
            raise AssertionError(f"Timed out waiting for {description}")
        time.sleep(interval)


def change_preference(session, group, key, value):
    """Stores it as another program does, and tells the others."""
    subprocess.run(["kwriteconfig6", "--file", "orlarc", "--group", group, "--key", key, value],
                   env=session.environment, check=True, capture_output=True, timeout=10)
    # Its own notice sometimes gets lost on a busy computer, because it ends without waiting for the bus.
    subprocess.run(["busctl", f"--address={session.bus}", "emit", "/orlarc", "org.kde.kconfig.notify", "ConfigChanged",
                    "a{saay}", "1", group, "1", str(len(key)), *map(str, key.encode())],
                   check=True, capture_output=True, timeout=10)


def _child(parent, prefix):
    result = subprocess.run(["ps", "--ppid", str(parent), "-o", "pid=,comm="], capture_output=True, text=True)
    for line in result.stdout.splitlines():
        pid, _, name = line.strip().partition(" ")
        if name.startswith(prefix):
            return int(pid)
    return None


class Guard:
    """Ends the programs of a session if this one is killed, such as by the time limit of a test."""

    def __init__(self):
        self.process = subprocess.Popen(["bash", str(GUARD)], stdin=subprocess.PIPE, stdout=subprocess.DEVNULL,
                                        stderr=subprocess.DEVNULL, start_new_session=True, text=True)

    def watch(self, process):
        """One that began a session of its own."""
        self.process.stdin.write(f"{process.pid}\n")
        self.process.stdin.flush()
        return process

    def dismiss(self):
        self.process.communicate("done\n", 5)


class NestedSession:
    """Runs until stop() or until the session client ends. The default client only waits."""

    def __init__(self, client=None, options=(), environment=None, client_name=None):
        self.processes = []
        self.kwin = self.client = None
        self.log = tempfile.TemporaryFile()
        self.guard = Guard()
        self.launcher = self.guard.watch(subprocess.Popen(
            ["bash", str(LAUNCHER), "--client", str(client or IDLE_CLIENT), *map(str, options)],
            stdout=self.log, stderr=self.log, start_new_session=True, env={**os.environ, **(environment or {})}))
        # Process names are cut at 15 characters. The idle client ends up as sleep, and others as the program they run.
        self.client_name = (client_name or (Path(client).name if client else "sleep"))[:15]
        try:
            self._connect()
        except BaseException as error:
            error.add_note(f"Session output:\n{self._output()}")
            self.stop()
            raise

    def _connect(self):
        # The launcher first runs KWin briefly to inspect it, and only then announces the session.
        wait_for(self.directory, "session directory")
        self.kwin = wait_for(lambda: _child(self.launcher.pid, "kwin_wayland"), "nested KWin")
        self.client = wait_for(lambda: _child(self.kwin, self.client_name), "session client")
        # The client's environment is used because KWin's own is not readable.
        entries = Path(f"/proc/{self.client}/environ").read_text().split("\0")
        self.environment = dict(entry.split("=", 1) for entry in entries if "=" in entry)
        if not self.environment["WAYLAND_DISPLAY"].startswith("orla-dev-"):
            raise AssertionError("Not a nested session socket")
        self.bus = self.environment["DBUS_SESSION_BUS_ADDRESS"]
        self.socket = Path(self.environment["XDG_RUNTIME_DIR"]) / self.environment["WAYLAND_DISPLAY"]
        self.config = Path(self.environment["XDG_CONFIG_HOME"])
        if self.config.parent != self.directory():
            raise AssertionError(f"Unexpected session directory: {self.config.parent}")
        self.home = self.config.parent / "home"
        wait_for(self._answers, "KWin on the private bus")

    def _output(self):
        # pread leaves the position alone, which is shared with the programs still writing.
        return os.pread(self.log.fileno(), 1 << 16, 0).decode(errors="replace")

    def directory(self):
        """Taken from the launcher's output, so that it is known even if the session never answers."""
        match = re.search(r"^Session files: (.+)$", self._output(), re.MULTILINE)
        directory = Path(match.group(1)) if match else None
        # stop() removes it, so it can never be the profile of a person.
        if directory and (directory.parent != ROOT / ".orla-dev"
                          or not directory.name.startswith(("session.", "profile.test-"))):
            raise AssertionError(f"Unexpected session directory: {directory}")
        return directory

    def _answers(self):
        return subprocess.run(
            ["busctl", f"--address={self.bus}", "call", "org.kde.KWin", "/KWin", "org.freedesktop.DBus.Peer", "Ping"],
            capture_output=True).returncode == 0

    def start(self, *command, private_home=False, **options):
        environment = dict(self.environment)
        if private_home:
            environment["HOME"] = str(self.home)
        process = subprocess.Popen(
            [str(part) for part in command], env=environment, start_new_session=True,
            **{"stdout": subprocess.DEVNULL, "stderr": subprocess.DEVNULL, **options})
        self.processes.append(self.guard.watch(process))
        return process

    def call(self, path, interface, method, *arguments, service="org.kde.KWin"):
        result = subprocess.run(
            ["busctl", f"--address={self.bus}", "--json=short", "call", service,
             path, interface, method, *arguments],
            capture_output=True, text=True, timeout=10, check=True)
        return json.loads(result.stdout)["data"] if result.stdout.strip() else None

    def window(self, window_id):
        """KWin's own view of a window, independent from the Wayland protocols."""
        info = self.call("/KWin", "org.kde.KWin", "getWindowInfo", "s", window_id)[0]
        return {key: value["data"] for key, value in info.items()}

    def evaluate(self, expression):
        """Evaluate JavaScript in KWin and return the result, which KWin prints to the journal."""
        marker = f"ORLA-{time.monotonic_ns()}"
        script = self.home / f"{marker}.js"
        script.write_text(f"print('{marker} ' + JSON.stringify({expression}));")
        self.call("/Scripting", "org.kde.kwin.Scripting", "loadScript", "ss", str(script), marker)
        self.call("/Scripting", "org.kde.kwin.Scripting", "start")

        def printed():
            output = subprocess.run(
                ["journalctl", f"_PID={self.kwin}", "--since=-1min", "-o", "cat", "--no-pager"],
                capture_output=True, text=True).stdout
            return re.search(rf"^{marker} (.*)$", output, re.MULTILINE)

        value = json.loads(wait_for(printed, "KWin script output").group(1))
        self.call("/Scripting", "org.kde.kwin.Scripting", "unloadScript", "s", marker)
        return value

    def stop(self, keep_files=False):
        if self.log.closed:
            return
        for process in self.processes:
            if process.poll() is None:
                os.killpg(process.pid, signal.SIGTERM)
        for process in self.processes:
            try:
                process.wait(5)
            except subprocess.TimeoutExpired:
                os.killpg(process.pid, signal.SIGKILL)
                process.wait(5)
            for stream in (process.stdin, process.stdout):
                if stream:
                    stream.close()
        self._stop_kwin()
        self.guard.dismiss()
        directory = self.directory()
        if directory:
            self._stop_strays(directory)
        self.log.close()
        # Programs that were just stopped may still be writing their last files.
        if directory and not keep_files:
            shutil.rmtree(directory, ignore_errors=True)

    @staticmethod
    def _stop_strays(directory):
        """Those that the programs of the session opened apart, such as a browser, do not always end with it."""
        for process in Path("/proc").glob("[0-9]*"):
            try:
                if f"XDG_CONFIG_HOME={directory}/config".encode() in (process / "environ").read_bytes().split(b"\0"):
                    os.kill(int(process.name), signal.SIGKILL)
            except OSError:
                pass  # Of somebody else, or already gone.

    def _stop_kwin(self):
        """KWin ignores requests to quit until it has started, so they are repeated."""
        deadline = time.monotonic() + 15
        while self.launcher.poll() is None:
            if time.monotonic() > deadline:
                os.killpg(self.launcher.pid, signal.SIGKILL)
            kwin = _child(self.launcher.pid, "kwin_wayland")
            if kwin:
                client = _child(kwin, self.client_name)
                try:
                    os.kill(*((client, signal.SIGTERM) if client else (kwin, signal.SIGINT)))
                except ProcessLookupError:
                    pass
            try:
                self.launcher.wait(0.5)
            except subprocess.TimeoutExpired:
                pass

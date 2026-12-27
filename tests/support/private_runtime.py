"""A runtime directory of its own for services that must not meet the ones of the host session.

The document portal mounts a file system in its runtime directory and PipeWire puts its socket there. Sharing the
directory of the real session would make test services compete for both.
"""

import os
from pathlib import Path
import re
import shutil
import subprocess
import tempfile
import time

PREFIX = "orla-runtime-"
# Socket addresses are limited to 107 characters, too few for a directory inside the project.
PARENT = Path("/tmp")
UNMOUNT_TIMEOUT = 5
HOST_VARIABLES = ("DISPLAY", "XAUTHORITY", "PIPEWIRE_REMOTE", "PIPEWIRE_CONFIG_DIR", "PIPEWIRE_CONFIG_NAME",
                  "PULSE_SERVER", "PULSE_RUNTIME_PATH", "WAYLAND_SOCKET")


def mounts_below(directory):
    """Read from the kernel's own table, because touching a broken mount can block."""
    points = (re.sub(r"\\(\d{3})", lambda match: chr(int(match[1], 8)), line.split()[4])
              for line in Path("/proc/self/mountinfo").read_text().splitlines())
    return [Path(point) for point in points if Path(point).is_relative_to(directory)]


def unmount(path):
    if path.parent.parent != PARENT or not path.parent.name.startswith(PREFIX):
        raise AssertionError(f"Not a mount of a private runtime directory: {path}")
    subprocess.run(["fusermount3", "-u", str(path)], capture_output=True)


class PrivateRuntime:
    def __init__(self):
        self.path = Path(tempfile.mkdtemp(prefix=PREFIX, dir=PARENT))

    def environment(self, session_environment):
        """The environment of a nested session, changed so that nothing in it leads to the host's services."""
        environment = {key: value for key, value in session_environment.items() if key not in HOST_VARIABLES}
        socket = Path(session_environment["XDG_RUNTIME_DIR"]) / session_environment["WAYLAND_DISPLAY"]
        if not socket.name.startswith("orla-dev-"):
            raise AssertionError(f"Not a nested session socket: {socket}")
        return environment | self.pipewire_environment() | {
            "XDG_RUNTIME_DIR": str(self.path), "WAYLAND_DISPLAY": str(socket)}

    def pipewire_environment(self):
        return {"PIPEWIRE_RUNTIME_DIR": str(self.path)}

    def session_services(self):
        """Enough for KWin, which needs the real runtime directory for its own window: only PipeWire is there."""
        nowhere = self.path / "no-service"
        return self.pipewire_environment() | {
            "PIPEWIRE_REMOTE": "pipewire-0", "PULSE_SERVER": f"unix:{nowhere}", "PULSE_RUNTIME_PATH": str(nowhere),
            "DBUS_SYSTEM_BUS_ADDRESS": f"unix:path={nowhere}"}

    def close(self):
        """Deleting through a mounted document portal would delete the files behind it, so it must be gone first."""
        deadline = time.monotonic() + UNMOUNT_TIMEOUT
        while mounted := mounts_below(self.path):
            for path in mounted:
                unmount(path)
            if time.monotonic() > deadline:
                raise RuntimeError(f"Not removed, still mounted: {mounted}")
            time.sleep(0.05)
        shutil.rmtree(self.path, ignore_errors=True)

    def __enter__(self):
        return self

    def __exit__(self, *_):
        self.close()

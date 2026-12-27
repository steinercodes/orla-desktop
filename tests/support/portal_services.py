"""Starts the desktop portals inside one nested session, one by one and never through activation."""

import json
import os
from pathlib import Path
import re
import shutil
import signal
import subprocess

from nested_session import ROOT, change_preference, wait_for

LIBRARY = "/usr/lib"
FRONTEND = "org.freedesktop.portal.Desktop"
BUILD = Path(os.environ.get("ORLA_BUILD_DIR", ROOT / "build/dev"))
BACKENDS = {
    "gtk": f"{LIBRARY}/xdg-desktop-portal-gtk",
    "kde": f"{LIBRARY}/xdg-desktop-portal-kde",
    "orla": BUILD / "lib/orla/orla-portal",
}
CONSENT = {"Access": "orla", "Screenshot": "orla", "ScreenCast": "orla"}
# The ones of the product, in the file that an installation has.
CONFIGURED = dict(re.findall(r"^org\.freedesktop\.impl\.portal\.(\w+)=(\w+)$",
                             (ROOT / "resources/portal/orla-portals.conf").read_text(), re.MULTILINE))


class PortalServices:
    """`interfaces` maps the short name of each portal to a backend. Everything else is switched off."""

    def __init__(self, session, runtime, interfaces, backends=None):
        self.session, self.runtime = session, runtime
        self.processes = {}
        self.environment = runtime.environment(session.environment) | {
            "HOME": str(session.home),
            "QT_FORCE_STDERR_LOGGING": "1",
            # The host's settings and mounted folders are reached through these two.
            "GSETTINGS_BACKEND": "memory",
            "GIO_USE_VFS": "local",
            "GIO_USE_VOLUME_MONITOR": "unix",
        }
        self.pictures = session.home / "pictures"
        self.pictures.mkdir()
        (session.config / "user-dirs.dirs").write_text('XDG_PICTURES_DIR="$HOME/pictures"\n')
        folder = session.config / "xdg-desktop-portal"
        folder.mkdir()
        # The nested session is OrlaDev, and the file name is always in lower case.
        (folder / "orladev-portals.conf").write_text("[preferred]\ndefault=none\n" + "".join(
            f"org.freedesktop.impl.portal.{name}={backend}\n" for name, backend in interfaces.items()))
        # The description of our own backend, where an installed one would be.
        installed = session.config.parent / "data/xdg-desktop-portal/portals"
        installed.mkdir(parents=True)
        shutil.copy(ROOT / "resources/portal/orla.portal", installed)
        self.start("pipewire", "/usr/bin/pipewire")
        wait_for((runtime.path / "pipewire-0").exists, "private PipeWire")
        # This profile links streams but opens no sound card, camera or Bluetooth device.
        self.start("wireplumber", "/usr/bin/wireplumber", "--profile", "policy")
        wait_for(lambda: any("WirePlumber" in json.dumps(client) for client in self.objects("Client")),
                 "private WirePlumber")
        self.start("permissions", f"{LIBRARY}/xdg-permission-store",
                   bus_name="org.freedesktop.impl.portal.PermissionStore")
        self.start("documents", f"{LIBRARY}/xdg-document-portal", bus_name="org.freedesktop.portal.Documents")
        for name in sorted(set(interfaces.values())) if backends is None else backends:
            self.start_backend(name)
        self.start_frontend()

    def start(self, name, *command, bus_name=None, **variables):
        if self.environment["XDG_RUNTIME_DIR"] == os.environ["XDG_RUNTIME_DIR"]:
            raise AssertionError("Refusing to start a portal in the runtime directory of the host")
        log = open(self.session.home / f"{name}.log", "ab")
        with log:
            # File dialogs start in the current directory, which would be the project.
            process = subprocess.Popen(
                [str(part) for part in command], env=self.environment | variables, cwd=self.session.home,
                stdin=subprocess.DEVNULL, stdout=log, stderr=log, start_new_session=True)
        self.processes[name] = process
        if bus_name:
            wait_for(lambda: self._owned(name, bus_name), bus_name)
        return process

    def start_backend(self, name, desktop=None):
        """KDE's backend offers screen capture only when `desktop` is exactly KDE. Orla never claims that."""
        return self.start(name, BACKENDS[name], bus_name=f"org.freedesktop.impl.portal.desktop.{name}",
                          **({"XDG_CURRENT_DESKTOP": desktop} if desktop else {}))

    def set_appearance(self, **preferences):
        """As the settings of Orla do it, for example Theme="dark"."""
        for name, value in preferences.items():
            change_preference(self.session, "Appearance", name, str(value).lower())

    def start_frontend(self):
        return self.start("frontend", f"{LIBRARY}/xdg-desktop-portal", "--verbose", bus_name=FRONTEND)

    def _owned(self, name, bus_name):
        if self.processes[name].poll() is not None:
            raise AssertionError(f"{name} ended: {self.log(name)[-2000:]}")
        return self.has_owner(bus_name)

    def has_owner(self, bus_name):
        return self.busctl("org.freedesktop.DBus", "/org/freedesktop/DBus", "org.freedesktop.DBus",
                           "NameHasOwner", "s", bus_name)[0]

    def busctl(self, *arguments):
        result = subprocess.run(["busctl", f"--address={self.session.bus}", "--json=short", "call", *arguments],
                                capture_output=True, text=True, timeout=10, check=True)
        return json.loads(result.stdout)["data"] if result.stdout.strip() else None

    def objects(self, kind):
        """Objects of the private PipeWire, for example its Nodes."""
        result = subprocess.run(["pw-dump"], env=self.environment, capture_output=True, text=True, timeout=10)
        try:
            found = json.loads(result.stdout or "[]")
        except json.JSONDecodeError:
            return []
        return [entry for entry in found if entry["type"] == f"PipeWire:Interface:{kind}"]

    def video_nodes(self):
        """The streams that KWin offers and, while somebody watches, the ones that receive them."""
        return [node for node in self.objects("Node")
                if "Video" in (node["info"].get("props") or {}).get("media.class", "")]

    def log(self, name):
        return (self.session.home / f"{name}.log").read_text(errors="replace")

    def interfaces(self):
        """Portals offered to applications, with their version. Zero means that no backend serves them."""
        description = subprocess.run(
            ["busctl", f"--address={self.session.bus}", "introspect", "--list", FRONTEND,
             "/org/freedesktop/portal/desktop"], capture_output=True, text=True, timeout=10, check=True).stdout
        return re.findall(r"^(org\.freedesktop\.portal\.\w+)\s", description, re.MULTILINE)

    def stop(self, name, how=signal.SIGTERM):
        process = self.processes.pop(name)
        if process.poll() is None:
            os.killpg(process.pid, how)
            try:
                process.wait(5)
            except subprocess.TimeoutExpired:
                os.killpg(process.pid, signal.SIGKILL)
                process.wait(5)

    def close(self):
        for name in reversed(list(self.processes)):
            self.stop(name)

"""Spec 0012, R1 and R10: the whole session as tools/run-orla.sh opens it, but without a window."""

import os
from pathlib import Path
import subprocess
import tempfile
import unittest

from shell_scene import ROOT, SURFACE, ShellTest, change_preference, near, wait_for
from nested_session import NestedSession

CLIENT = ROOT / "tools/orla-client.sh"


def programs(directory):
    """Every program of a session, found by the directory that only that session has."""
    found = {}
    for process in Path("/proc").glob("[0-9]*"):
        try:
            if f"XDG_CONFIG_HOME={directory}/config".encode() in (process / "environ").read_bytes().split(b"\0"):
                found[int(process.name)] = (process / "comm").read_text().strip()
        except OSError:
            continue
    return found


def own_preferences():
    """Of the person who runs the test: the files of KDE, GNOME and Orla that no session may touch."""
    config = Path.home() / ".config"
    names = ("orlarc", "kwinrc", "kdeglobals", "kglobalshortcutsrc", "plasmarc", "mimeapps.list", "dconf/user")
    return {name: ((config / name).stat().st_mtime_ns if (config / name).exists() else None) for name in names}


class SessionTest(ShellTest):
    def setUp(self):
        if ROOT / "build/dev" != Path(os.environ.get("ORLA_BUILD_DIR", ROOT / "build/dev")):
            self.skipTest("The session of tools/ has the programs of build/dev")

    def start(self):
        session = NestedSession(CLIENT, client_name="orla-session", options=(
            "--virtual", "--width", 1440, "--height", 900, "--xwayland", "--private-home",
            "--defaults", ROOT / "resources/session", "--profile", f"test-{os.getpid()}", "--services", "simulated"))
        self.session = session
        self.addCleanup(session.stop)
        wait_for(lambda: self.count(session) >= 8, "the surfaces of the shell")
        return session

    def count(self, session):
        return session.evaluate(f"workspace.windowList().filter(w => w.resourceName == '{SURFACE}').length")

    def area(self, session):
        area = session.evaluate("workspace.clientArea(KWin.MaximizeArea, workspace.activeScreen, workspace.currentDesktop)")
        return [area[key] for key in ("x", "y", "width", "height")]

    def leave(self, session):
        """As "Leave" in the menu: applications close, and then everything ends on its own."""
        directory = session.directory()
        subprocess.run(["busctl", f"--address={session.bus}", "call", "org.orla.Shell", "/org/orla/Shell",
                        "org.orla.Shell", "Leave"], check=True, capture_output=True, timeout=10)
        session.launcher.wait(15)
        self.assertEqual(session.launcher.returncode, 0)
        wait_for(lambda: not programs(directory), "the end of every program of the session")

    def test_interfaces_of_orla_are_apart(self):
        """An isolated application that may show notices or an icon in the bar reaches the connection of the shell that has
        those names. What only the programs of Orla ask is in another one (review of 2026-12-23)."""
        session = self.start()
        folder = tempfile.TemporaryDirectory(prefix="orla-isolated-")  # The path of a socket has 107 letters at most.
        self.addCleanup(folder.cleanup)
        socket = Path(folder.name) / "bus"
        proxy = session.start("xdg-dbus-proxy", session.bus, socket, "--filter", "--talk=org.freedesktop.Notifications",
                              "--talk=org.kde.StatusNotifierWatcher")
        self.addCleanup(lambda: (proxy.terminate(), proxy.wait(5)))
        wait_for(socket.exists, "the bus of an isolated application")

        def ask(address, name, path, interface, method):
            return subprocess.run(["busctl", f"--address={address}", "call", name, path, interface, method],
                                  capture_output=True, text=True, timeout=10)

        isolated = f"unix:path={socket}"
        self.assertIn("body", ask(isolated, "org.freedesktop.Notifications", "/org/freedesktop/Notifications",
                                  "org.freedesktop.Notifications", "GetCapabilities").stdout)
        for path, interface, method in (("/org/orla/Shell", "org.orla.Shell", "State"),
                                        ("/org/orla/Shell/Notices", "org.orla.Shell.Notices", "List"),
                                        ("/org/orla/Lock", "org.orla.Lock", "Content")):
            self.assertEqual(ask(session.bus, "org.orla.Shell", path, interface, method).returncode, 0, path)
            self.assertNotEqual(ask(isolated, "org.orla.Shell", path, interface, method).returncode, 0, path)
            for name in ("org.freedesktop.Notifications", "org.kde.StatusNotifierWatcher"):
                said = ask(isolated, name, path, interface, method)
                self.assertNotEqual(said.returncode, 0, path)
                self.assertIn("No such object", said.stderr, path)
        owned = subprocess.run(["busctl", f"--address={session.bus}", "introspect", "org.freedesktop.Notifications", "/org"],
                               capture_output=True, text=True, timeout=10).stdout
        self.assertNotIn("orla", owned)

    def test_opens_stays_and_leaves(self):
        before = own_preferences()
        session = self.start()
        self.addCleanup(lambda: self.session.stop())
        names = set(programs(session.directory()).values())
        self.assertTrue({"orla-session", "orla-shell"} <= names, names)
        self.assertFalse([name for name in names if "plasma" in name or name in ("kded6", "krunner", "ksmserver")], names)
        self.assertEqual(session.evaluate("workspace.desktops.map(d => d.name)"), ["Área 1", "Área 2"])
        self.assertTrue(near(self.area(session), self.reference()["area"]))
        session.start("alacritty")
        wait_for(lambda: session.evaluate("workspace.windowList().some(w => w.resourceClass == 'Alacritty')"), "a terminal")
        self.assertEqual(session.environment["HOME"], str(session.directory() / "home"))
        # The invented devices of tools/run-orla.sh, and none of the computer.
        self.assertEqual(session.environment["ORLA_SERVICE_MODE"], "mock")
        sinks = subprocess.run(["pactl", "list", "sinks", "short"], env=session.environment,
                               capture_output=True, text=True, check=True, timeout=10).stdout
        self.assertEqual({line.split("\t")[1] for line in sinks.splitlines()}, {"orla.speakers", "orla.monitor"})
        services = Path(session.environment["PIPEWIRE_RUNTIME_DIR"])
        self.assertTrue(services.is_dir())
        # Another choice, which the next session has too.
        change_preference(session, "Desktop", "BarPosition", "bottom")
        change_preference(session, "Desktop", "Gap", "20")
        wait_for(lambda: self.area(session)[1] == 20, "the bar at the bottom")
        chosen = self.area(session)
        self.leave(session)
        session.stop(keep_files=True)
        again = self.start()
        wait_for(lambda: not services.exists(), "the end of the invented services of the first session")
        wait_for(lambda: self.area(again) == chosen, "the same choices in the next session")
        self.leave(again)
        self.assertEqual(own_preferences(), before)


if __name__ == "__main__":
    unittest.main(verbosity=2)

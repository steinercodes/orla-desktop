"""Integration proof for spec 0004: real windows inside a nested KWin session.

Opens a visible nested KWin window for under a minute. Do not use that window while it runs.
Run from a terminal in the Wayland desktop, with your own Firefox closed, after building the
three proof programs:
    python3 tests/window-list/integration/test_nested_windows.py
Add --open to skip the tests and use the same windows by hand until the KWin window is closed.
"""

import json
from pathlib import Path
import shutil
import subprocess
import sys
import time
import unittest

ROOT = Path(__file__).resolve().parents[3]
sys.path.insert(0, str(ROOT / "tests/support"))
from nested_session import NestedSession, wait_for  # noqa: E402
import wayland_wire  # noqa: E402

SHELL_CLIENT = ROOT / "tests/layer-surfaces/build/dev/orla-layer-surfaces"
QT_CLIENT = ROOT / "tests/nested-client/build/dev/orla-nested-client"
WINDOW_LIST = ROOT / "tests/window-list/build/dev/orla-window-list"
RESTRICTED = {
    "org_kde_plasma_window_management",
    "org_kde_kwin_fake_input",
    "zkde_screencast_unstable_v1",
}
# Keeps the throwaway Firefox profile quiet and offline.
FIREFOX_PREFERENCES = {
    "browser.aboutwelcome.enabled": False,
    "browser.shell.checkDefaultBrowser": False,
    "datareporting.policy.dataSubmissionEnabled": False,
    "network.proxy.allow_bypass": False,
    "network.proxy.failover_direct": False,
    "network.proxy.type": 1,
    "network.proxy.http": "127.0.0.1",
    "network.proxy.http_port": 9,
    "network.proxy.ssl": "127.0.0.1",
    "network.proxy.ssl_port": 9,
}


def real_firefox_state():
    """Names, sizes and times of the user's own Firefox files; contents are never read."""
    state = {}
    for directory in (Path.home() / ".mozilla", Path.home() / ".config/mozilla", Path.home() / ".cache/mozilla"):
        for path in directory.rglob("*"):
            info = path.lstat()
            state[str(path)] = (info.st_size, info.st_mtime_ns)
    return state


class NestedWindowsTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        for program in (SHELL_CLIENT, QT_CLIENT, WINDOW_LIST):
            if not program.exists():
                raise unittest.SkipTest(f"Build first: {program}")
        for program in ("firefox", "alacritty", "busctl", "journalctl"):
            if not shutil.which(program):
                raise unittest.SkipTest(f"Not installed: {program}")
        cls.firefox_before = real_firefox_state()
        cls.session = NestedSession(SHELL_CLIENT)
        cls.addClassCleanup(cls.session.stop)

        session = cls.session
        cls.control = session.start(WINDOW_LIST, "--commands", stdin=subprocess.PIPE,
                                    stdout=subprocess.PIPE, text=True, bufsize=1)
        profile = session.home / "firefox-profile"
        profile.mkdir()
        (profile / "user.js").write_text("".join(
            f"user_pref({json.dumps(name)}, {json.dumps(value)});\n"
            for name, value in FIREFOX_PREFERENCES.items()))
        session.start(QT_CLIENT)
        session.start("alacritty", private_home=True)
        session.start("alacritty", private_home=True)
        session.start("firefox", "--profile", profile, "--no-remote", "about:blank", private_home=True)
        cls.firefox = wait_for(lambda: cls.find("firefox.desktop"), "Firefox", 30)[0]["windowId"]
        wait_for(lambda: len(cls.find("Alacritty.desktop")) == 2, "two Alacritty windows")
        cls.alacritty = [window["windowId"] for window in cls.find("Alacritty.desktop")]
        cls.qt = wait_for(lambda: cls.find_app("orla-nested-client"), "Qt client")[0]["windowId"]
        # KWin announces a window to clients 0.1 to 0.2 s before adding it to its own workspace.
        wait_for(lambda: all(session.window(window["windowId"]) for window in cls.windows()),
                 "windows in the KWin workspace")
        # In the first seconds KWin may hand focus back to a window that was just restored (spec 0004).
        time.sleep(3)

        session.call("/VirtualDesktopManager", "org.kde.KWin.VirtualDesktopManager",
                     "createDesktop", "us", "1", "Proof")
        cls.desktops = session.evaluate("workspace.desktops.map(d => d.id)")
        if len(cls.desktops) != 2:
            raise AssertionError(f"Expected two virtual desktops, got {cls.desktops}")

    @classmethod
    def command(cls, *words):
        cls.control.stdin.write(" ".join(words) + "\n")
        return json.loads(cls.control.stdout.readline())

    @classmethod
    def windows(cls):
        return cls.command("list")["windows"]

    @classmethod
    def find(cls, desktop_entry):
        return [window for window in cls.windows() if window["desktopEntry"] == desktop_entry]

    @classmethod
    def find_app(cls, app_id):
        return [window for window in cls.windows() if window["appId"] == app_id]

    def request(self, *words):
        self.assertEqual(self.command(*words), {"ok": True}, words)

    def listed(self, window_id):
        return next((window for window in self.windows() if window["windowId"] == window_id), None)

    def active(self):
        return self.session.evaluate("String(workspace.activeWindow?.internalId)")

    def test_1_lists_every_taskbar_window_and_no_shell_surface(self):
        expected = self.session.evaluate(
            "workspace.stackingOrder.filter(w => !w.skipTaskbar).map(w => String(w.internalId)).sort()")
        self.assertEqual(sorted(window["windowId"] for window in self.windows()), expected)
        surfaces = self.session.evaluate(
            "workspace.stackingOrder.filter(w => String(w.resourceClass) === 'orla-layer-surfaces').length")
        self.assertEqual(surfaces, 5)
        self.assertEqual(self.find_app("orla-layer-surfaces"), [])

    def test_2_identifies_applications_without_titles(self):
        for window_id, entry in ((self.firefox, "firefox.desktop"), (self.alacritty[0], "Alacritty.desktop")):
            self.assertEqual(self.listed(window_id)["desktopEntry"], entry)
            self.assertEqual(self.session.window(window_id)["desktopFile"] + ".desktop", entry)
        # Not installed, so it must stay unknown instead of being guessed.
        self.assertEqual(self.listed(self.qt)["desktopEntry"], "")

    def test_3_focuses_minimizes_and_restores(self):
        for window_id in (self.firefox, self.qt, *self.alacritty):
            with self.subTest(app=self.listed(window_id)["appId"]):
                self.request("activate", window_id)
                wait_for(lambda: self.active() == window_id, "focus")
                self.request("minimize", window_id)
                wait_for(lambda: self.session.window(window_id)["minimized"], "minimize")
                wait_for(lambda: self.listed(window_id)["minimized"], "minimized state in the list")
                self.request("restore", window_id)
                wait_for(lambda: not self.session.window(window_id)["minimized"], "restore")

    def test_4_moves_between_desktops(self):
        first, second = self.desktops
        for window_id in (self.firefox, self.qt, self.alacritty[0]):
            with self.subTest(app=self.listed(window_id)["appId"]):
                for target in (second, first):
                    self.request("move", window_id, target)
                    wait_for(lambda: self.session.window(window_id)["desktops"] == [target], "desktop change")
                    wait_for(lambda: self.listed(window_id)["desktops"] == [target], "desktop in the list")
        self.assertEqual(self.command("move", self.qt, "missing-desktop"), {"ok": False})

    def test_5_controls_two_windows_of_one_application_separately(self):
        first, second = self.alacritty
        self.request("minimize", first)
        wait_for(lambda: self.session.window(first)["minimized"], "minimize")
        self.assertFalse(self.session.window(second)["minimized"])
        self.request("close", first)
        wait_for(lambda: self.listed(first) is None, "removal from the list")
        self.assertEqual(self.session.window(first), {})
        self.assertIsNotNone(self.listed(second))
        self.assertEqual(self.command("activate", first), {"ok": False})

    def test_6_closed_windows_leave_the_list(self):
        for window_id in (self.firefox, self.qt, self.alacritty[1]):
            self.request("close", window_id)
        for window_id in (self.firefox, self.qt, self.alacritty[1]):
            wait_for(lambda: self.listed(window_id) is None, "removal from the list")
            self.assertEqual(self.session.window(window_id), {})

    def test_7_sandboxed_client_cannot_see_restricted_interfaces(self):
        ordinary = wayland_wire.visible_globals(self.session.socket)
        sandboxed = wayland_wire.sandboxed_globals(self.session.socket)
        self.assertLessEqual(RESTRICTED, ordinary, "Known KWin behavior changed; review ADR 0001")
        self.assertEqual(RESTRICTED & sandboxed, set())
        self.assertIn("xdg_wm_base", sandboxed)
        print("Hidden from sandboxed clients:", ", ".join(sorted(ordinary - sandboxed)))

    def test_8_leaves_the_real_firefox_files_alone(self):
        self.assertEqual(real_firefox_state(), self.firefox_before, "Was your own Firefox open during the run?")


def open_for_manual_use():
    try:
        NestedWindowsTest.setUpClass()
        NestedWindowsTest.session.launcher.wait()
    finally:
        NestedWindowsTest.doClassCleanups()


if __name__ == "__main__":
    if sys.argv[1:] == ["--open"]:
        open_for_manual_use()
    else:
        unittest.main(verbosity=2)

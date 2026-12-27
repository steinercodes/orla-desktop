#!/usr/bin/env python3
"""Integration proof for spec 0008, R2 to R5: monitors that come, go and change in an unmodified KWin.

Most tests draw in memory only. The last one opens two visible KWin windows, one per monitor, for some
seconds. None changes the real monitors.
Run from a terminal in the Wayland desktop, after building tests/monitors-scale, tests/window-effect,
tests/window-decoration and tests/nested-client:
    python3 tests/monitors-scale/integration/test_monitors.py
Add --open to try two monitors by hand. Closing one KWin window disconnects that monitor, which no
program can do for a visible KWin.
"""

from pathlib import Path
import sys
import unittest

from monitors_scene import MonitorsScene, PROGRAM, WINDOWED, WINDOWLESS, near
from decoration_scene import GEOMETRY, QT_CLIENT, wait_for
from effect_scene import PLUGINS
from test_decoration import X11_TERMINAL, open_x11_terminal

CYCLES = 20
# The part of the title bar that must stay inside the work area for a window to be moved again.
REACHABLE = 100
STATES = {
    "normal": "",
    "in the far corner": "w.frameGeometry = {{x: {right} - 380, y: {bottom} - 300, width: 600, height: 400}}",
    "maximized": "w.setMaximize(true, true)",
    "fullscreen": "w.fullScreen = true",
    "minimized": "w.minimized = true",
}
RESTORE = "w.minimized = false; w.fullScreen = false; w.setMaximize(false, false)"


def memory(pid):
    status = Path(f"/proc/{pid}/status").read_text()
    return int(next(line for line in status.splitlines() if line.startswith("VmRSS")).split()[1]) // 1024


class MonitorsCase(unittest.TestCase):
    MODE = WINDOWLESS

    @classmethod
    def setUpClass(cls):
        for path in (PROGRAM, PLUGINS, QT_CLIENT):
            if not path.exists():
                raise unittest.SkipTest(f"Build first: {path}")

    def setUp(self):
        self.scene = MonitorsScene(self.MODE, width=1000, height=640)
        self.addCleanup(self.scene.stop)
        self.first, self.second = self.scene.names

    def open_on(self, name, *command, **options):
        process = self.scene.open(*command, **options)
        geometry = self.scene.monitors()[name]["geometry"]
        # KWin maximizes windows that open larger than the monitor.
        self.scene.change(process.pid, RESTORE)
        self.scene.place(process.pid, {"x": geometry["x"] + 160, "y": geometry["y"] + 120,
                                       "width": 600, "height": 400})
        return process

    def wait_for_frame(self, process, expected, description):
        def frame():
            return [self.scene.window(process.pid)["frame"][key] for key in GEOMETRY]
        try:
            wait_for(lambda: near(frame(), expected), description)
        except AssertionError as error:
            error.add_note(f"Found {frame()} instead of {list(expected)}")
            raise

    def assert_fills_work_area(self, process, name):
        self.wait_for_frame(process, self.scene.expected_work_area(name).values(), f"maximized window on {name}")

    def assert_reachable(self, process, name, state):
        """The title bar must be inside the work area of a monitor that still exists."""
        frame, work = self.scene.window(process.pid)["frame"], self.scene.monitors()[name]["work"]
        visible = min(frame["right"], work["right"]) - max(frame["left"], work["left"])
        self.assertGreaterEqual(visible, REACHABLE, (state, frame, work))
        self.assertGreaterEqual(frame["top"], work["top"], (state, frame, work))
        self.assertLessEqual(frame["top"] + self.scene.title_height(process.pid), work["bottom"], (state, frame, work))

    def check_dock_follows_the_primary_monitor(self):
        windows = {name: self.open_on(name) for name in self.scene.names}
        for process in windows.values():
            self.scene.change(process.pid, "w.setMaximize(true, true)")
        for primary in (self.second, self.first) * 3:
            self.scene.set_primary(primary)
            self.scene.wait_for_shell()
            for name, process in windows.items():
                self.assert_fills_work_area(process, name)


class WindowlessMonitorsTest(MonitorsCase):
    def test_dock_follows_the_primary_monitor(self):
        self.check_dock_follows_the_primary_monitor()

    def test_windows_survive_losing_their_monitor(self):
        for lost, kept in ((self.second, self.first), (self.first, self.second)):
            self.scene.set_primary(self.first)
            geometry = self.scene.monitors()[lost]["geometry"]
            windows = {}
            for program, command, options in (("Qt", (), {}), ("X11", X11_TERMINAL, {"private_home": True})):
                for state, statement in STATES.items():
                    process = self.open_on(lost, *command, **options)
                    self.scene.change(process.pid, statement.format(**geometry) or ";")
                    windows[f"{program} {state}, from {lost}"] = process
                    if state == "maximized":
                        self.assert_fills_work_area(process, lost)
                    elif state == "fullscreen":
                        self.wait_for_frame(process, [geometry[key] for key in GEOMETRY], "fullscreen window")
            before = {state: self.scene.window(process.pid)["frame"] for state, process in windows.items()}

            self.scene.disconnect(lost)
            self.scene.wait_for_shell()
            for state, process in windows.items():
                if "maximized" in state:
                    self.assert_fills_work_area(process, kept)
                elif "fullscreen" not in state:
                    self.assert_reachable(process, kept, state)
            self.scene.reconnect(lost)
            self.scene.wait_for_shell()
            for state, process in windows.items():
                if "maximized" in state:
                    # Enabling a monitor by command leaves the other as primary, so the work area may differ.
                    self.assert_fills_work_area(process, lost)
                else:
                    self.wait_for_frame(process, [before[state][key] for key in GEOMETRY], f"{state} back in place")

            self.scene.disconnect(lost)
            for state, process in windows.items():
                self.scene.change(process.pid, RESTORE)
                wait_for(lambda: self.scene.window(process.pid)["maximized"] == 0, f"{state} restored")
                self.assert_reachable(process, kept, f"{state}, restored")
                self.scene.close_window(process)
            self.scene.reconnect(lost)

    def test_monitors_can_come_and_go(self):
        measured = []
        for cycle in range(CYCLES):
            lost = self.scene.names[cycle % 2]
            self.scene.disconnect(lost)
            self.scene.wait_for_shell()
            self.scene.reconnect(lost)
            self.scene.wait_for_shell()
            measured.append((memory(self.scene.wallpaper.pid), memory(self.scene.session.kwin)))
        self.assertIsNone(self.scene.wallpaper.poll())
        # Caches fill during the first cycles.
        settled = measured[CYCLES // 4]
        print(f"{type(self).__name__}: memory in MB (shell, KWin) {measured[0]}, {settled}, {measured[-1]}")
        for name, start, end in zip(("shell", "KWin"), settled, measured[-1]):
            self.assertLess(end - start, 20, f"{name} memory")

    def test_windows_fit_a_smaller_monitor(self):
        self.scene.set_resolution(self.second, 2560, 1440)
        self.scene.wait_for_shell()
        process = self.open_on(self.second)
        geometry = self.scene.monitors()[self.second]["geometry"]
        self.scene.place(process.pid, {"x": geometry["right"] - 900, "y": geometry["bottom"] - 600,
                                       "width": 880, "height": 580})
        self.scene.disconnect(self.second)
        self.scene.wait_for_shell()
        self.assert_reachable(process, self.first, "from a larger monitor")


class WindowedMonitorsTest(MonitorsCase):
    MODE = WINDOWED

    def test_dock_follows_the_primary_monitor(self):
        self.check_dock_follows_the_primary_monitor()


def open_by_hand():
    scene = MonitorsScene(WINDOWED, width=1200, height=750)
    try:
        for name in scene.names:
            left = scene.monitors()[name]["geometry"]["x"]
            scene.place(scene.open().pid, {"x": left + 60, "y": 90, "width": 640, "height": 420})
        terminal = open_x11_terminal(scene)
        left = scene.monitors()[scene.names[1]]["geometry"]["x"]
        scene.place(terminal.pid, {"x": left + 480, "y": 220, "width": 640, "height": 420})
        print("Ready. Close one KWin window to disconnect that monitor, and the last one to finish.", flush=True)
        scene.session.launcher.wait()
    finally:
        scene.stop()


if __name__ == "__main__":
    if sys.argv[1:] == ["--open"]:
        open_by_hand()
    else:
        unittest.main(verbosity=2)

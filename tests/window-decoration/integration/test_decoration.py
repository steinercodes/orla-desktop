"""Integration proof for spec 0006: windows decorated by the Orla plugin in an unmodified KWin.

Opens visible nested KWin windows for about two minutes. Do not use them while it runs.
Run from a terminal in the Wayland desktop, after building tests/window-decoration, tests/glass
and tests/nested-client:
    python3 tests/window-decoration/integration/test_decoration.py
Add --open to try the windows by hand until the KWin window is closed, or --compare FILE to save
the frame below the approved capture.
"""

import shutil
import sys
import time
import unittest

from decoration_scene import (BREEZE, DecorationScene, ORLA, PLUGINS, QT_CLIENT, REFERENCE_FRAME, REFUSING, ROOT,
                              WALLPAPER_PROGRAM, wait_for)
from pointer import Pointer
import screen

REFERENCE = ROOT / "referencias/32-app-terminal.jpg"
CLIENT_COLOR = (32, 36, 43)
DANGER = (0xB5, 0x37, 0x2A)
SOLID = (0xE6, 0xEE, 0xEE)
# Button centers measured from the top right corner of the window.
MINIMIZE, MAXIMIZE, CLOSE = (-88, 21), (-56, 21), (-24, 21)
# Without a Wayland display or its directory, the program can only reach the nested X server.
X11_TERMINAL = ("env", "-u", "WAYLAND_DISPLAY", "XDG_RUNTIME_DIR=/nonexistent", "alacritty")
# Keeps the editor away from the settings, portals and file mounts of the main desktop.
GTK_EDITOR = ("env", "GSETTINGS_BACKEND=memory", "GIO_USE_VFS=local", "GDK_DEBUG=no-portals",
              "gnome-text-editor", "--standalone")


def button(window, offset):
    frame = window["frame"]
    return frame["x"] + frame["width"] + offset[0], frame["y"] + offset[1]


def difference(image, reference, areas):
    """Mean and worst color difference between areas, out of 255."""
    values = [sum(abs(a - b) for a, b in zip(image.mean(*area), reference.mean(*area))) / 3 for area in areas]
    return sum(values) / len(values), max(values)


def open_x11_terminal(scene):
    return scene.open(*X11_TERMINAL, private_home=True)


class DecorationTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        for path in (PLUGINS, QT_CLIENT, WALLPAPER_PROGRAM):
            if not path.exists():
                raise unittest.SkipTest(f"Build first: {path}")
        cls.scene = DecorationScene()
        cls.addClassCleanup(cls.scene.stop)
        cls.pointer = Pointer(cls.scene.session)
        cls.addClassCleanup(cls.pointer.close)

    def setUp(self):
        self.pointer.move(5, 895)
        self.process = self.scene.open()
        self.addCleanup(self.close_all)
        self.pid = self.process.pid
        self.scene.place(self.pid, REFERENCE_FRAME)

    def close_all(self):
        for process in self.scene.session.processes[1:]:
            if process.poll() is None:
                self.scene.close_window(process)

    def capture(self):
        return screen.settled_capture(self.scene.session)

    def wait_state(self, condition, description):
        return wait_for(lambda: condition(self.scene.window(self.pid)), description)

    def test_frame_matches_the_approved_window(self):
        client = self.scene.window(self.pid)["client"]
        self.assertEqual([client[key] for key in ("x", "y", "width", "height")], [296, 205, 728, 412])

        image, reference = self.capture(), screen.Image.load(REFERENCE)
        limits = {
            "title": ([(x, y, 12, 12) for x in range(560, 910, 12) for y in (168, 184)], 1.5, 3),
            "buttons": ([(925, 170, 98, 28)], 2, 2),
            # The lower ones leave out the client, whose corners stay square inside the frame.
            "corners": ([(290, 163, 10, 10), (1020, 163, 10, 10), (290, 618, 16, 5), (1014, 618, 16, 5)], 5, 8),
            "shadow": ([(x, y, 12, 8) for x in range(320, 1000, 20) for y in (626, 640, 660, 700)]
                       + [(x, y, 8, 12) for x in (180, 240, 278, 1034, 1070, 1130) for y in range(500, 600, 12)], 1.5, 3),
            # Not blurred because of KWin 6.8; see spec 0006, R4.
            "borders": ([(291, y, 4, 12) for y in range(215, 590, 12)] + [(x, 618, 12, 4) for x in range(310, 1005, 12)],
                        6, 20),
        }
        for name, (areas, mean_limit, worst_limit) in limits.items():
            with self.subTest(name):
                mean, worst = difference(image, reference, areas)
                print(f"{name}: mean {mean:.2f}, worst {worst:.2f}")
                self.assertLess(mean, mean_limit)
                self.assertLess(worst, worst_limit)

    def test_glass_follows_state_and_configuration(self):
        title = (850, 184)
        active = self.capture()
        self.assertEqual(active.pixel(600, 600), CLIENT_COLOR)
        other = self.scene.open()
        self.scene.place(other.pid, {"x": 40, "y": 640, "width": 300, "height": 200})
        inactive = self.capture()
        # 3 % of any background color moves an opaque-looking frame by at most 8 out of 255.
        self.assertTrue(all(abs(a - b) <= 8 for a, b in zip(inactive.pixel(*title), (0xE8, 0xF0, 0xF0))))
        self.assertGreater(sum(abs(a - b) for a, b in zip(active.pixel(*title), inactive.pixel(*title))), 20)

        self.scene.change(self.pid, "workspace.activeWindow = w")
        self.addCleanup(self.scene.configure)
        self.scene.configure(glass=0)
        wait_for(lambda: self.capture().pixel(*title) == SOLID, "solid frame without glass")
        self.scene.configure()
        wait_for(lambda: self.capture().pixel(*title) == active.pixel(*title), "glass again")

        effects = ("/Effects", "org.kde.kwin.Effects")
        self.addCleanup(self.scene.session.call, *effects, "loadEffect", "s", "blur")
        self.scene.session.call(*effects, "unloadEffect", "s", "blur")
        self.scene.configure()
        wait_for(lambda: self.capture().pixel(*title) == SOLID, "solid frame without blur")

    def test_buttons(self):
        frame = self.scene.window(self.pid)["frame"]
        rest = self.capture()
        x, y = button({"frame": frame}, CLOSE)
        self.pointer.move(x, y)
        self.pointer.check_position(x, y)
        wait_for(lambda: self.capture().pixel(x + 11, y) == DANGER, "close button under the pointer")
        self.pointer.move(5, 895)
        wait_for(lambda: self.capture().pixel(x + 11, y) == rest.pixel(x + 11, y), "close button at rest")

        self.pointer.click(*button({"frame": frame}, MINIMIZE))
        self.wait_state(lambda window: window["minimized"], "minimized window")
        self.scene.change(self.pid, "w.minimized = false; workspace.activeWindow = w")
        self.wait_state(lambda window: window["active"], "window back from minimized")

        self.pointer.click(*button({"frame": frame}, MAXIMIZE))
        window = self.wait_state(lambda window: window["maximized"] == 3 and window, "maximized window")
        wait_for(lambda: self.scene.window(self.pid)["frame"]["width"] == 1440, "full width")
        window = self.scene.window(self.pid)
        self.pointer.click(*button(window, MAXIMIZE))
        self.wait_state(lambda window: window["maximized"] == 0, "restored window")
        wait_for(lambda: self.scene.has_frame(self.pid, REFERENCE_FRAME), "original geometry")

        self.pointer.click(*button({"frame": frame}, CLOSE))
        self.assertEqual(self.process.wait(10), 0)

    def test_title(self):
        self.pointer.drag((500, 184), (620, 254))
        moved = {**REFERENCE_FRAME, "x": 410, "y": 233}
        wait_for(lambda: self.scene.has_frame(self.pid, moved), "dragged window")

        time.sleep(0.6)  # So that the drag does not count as the first click.
        self.pointer.click(700, 254, times=2)
        self.wait_state(lambda window: window["maximized"] == 3, "maximized by double click")
        time.sleep(0.6)
        window = self.scene.window(self.pid)
        self.pointer.click(700, window["frame"]["y"] + 21, times=2)
        self.wait_state(lambda window: window["maximized"] == 0, "restored by double click")

    def test_application_types(self):
        for program in ("alacritty", "gnome-text-editor"):
            if not shutil.which(program):
                self.skipTest(f"Not installed: {program}")
        terminal = open_x11_terminal(self.scene)
        self.assertEqual(self.scene.title_height(terminal.pid), 42)
        self.pointer.click(*button(self.scene.window(terminal.pid), CLOSE))
        terminal.wait(10)

        editor = self.scene.open(*GTK_EDITOR, private_home=True)
        self.assertEqual(self.scene.title_height(editor.pid), 0, "The GTK window got a second frame")

    def test_many_windows(self):
        kwin_memory = self.kwin_memory()
        for _ in range(10):
            processes = [self.scene.session.start(QT_CLIENT) for _ in range(10)]
            for process in processes:
                wait_for(lambda: self.scene.window(process.pid), "window")
            self.assertEqual({self.scene.title_height(process.pid) for process in processes}, {42})
            for process in processes:
                self.scene.change(process.pid, "w.closeWindow()")
            for process in processes:
                self.assertEqual(process.wait(10), 0)
        print(f"KWin memory: {kwin_memory} MB before and {self.kwin_memory()} MB after 100 windows")

        for change in range(10):
            library = BREEZE if change % 2 == 0 else ORLA
            self.scene.configure(library)
            self.scene.wait_for_plugin(library)
            self.scene.configure(library, glass=change * 10)
            time.sleep(0.3)
        self.scene.configure()
        self.assertTrue(self.capture())

    def kwin_memory(self):
        with open(f"/proc/{self.scene.session.kwin}/status") as status:
            return next(int(line.split()[1]) // 1024 for line in status if line.startswith("VmRSS"))


class FailureTest(unittest.TestCase):
    def setUp(self):
        self.scene = DecorationScene(wallpaper=False)
        self.addCleanup(self.scene.stop)

    def test_missing_plugin_at_runtime_keeps_the_frame(self):
        self.scene.configure("org.orla.proof.missing")
        time.sleep(0.5)
        self.assertEqual(self.scene.title_height(self.scene.open().pid), 42)

    def test_missing_plugin_at_start_falls_back_to_breeze(self):
        # Turning decorations off and on makes KWin run its startup selection again.
        self.scene.configure(disabled=True)
        self.scene.wait_for_plugin("")
        self.scene.configure("org.orla.proof.missing")
        self.scene.wait_for_plugin(BREEZE)
        self.assertGreater(self.scene.title_height(self.scene.open().pid), 0)

    def test_refusing_plugin_keeps_kwin_in_control(self):
        # Wayland programs draw their own frame then. X11 programs show no button at all, so only KWin can
        # close them: by shortcut, which nested sessions turn off, or through the dock.
        self.scene.configure(REFUSING)
        self.scene.wait_for_plugin(REFUSING)
        for name, process in (("Wayland", self.scene.open()), ("X11", open_x11_terminal(self.scene))):
            with self.subTest(name):
                self.assertEqual(self.scene.title_height(process.pid), 0)
                self.scene.close_window(process)
        self.scene.configure(ORLA)
        self.scene.wait_for_plugin(ORLA)
        self.assertEqual(self.scene.title_height(self.scene.open().pid), 42)


def open_for_manual_use():
    scene = DecorationScene()
    try:
        for index, command in enumerate(((QT_CLIENT,), X11_TERMINAL, GTK_EDITOR)):
            process = scene.open(*command, private_home=command[0] == "env")
            scene.place(process.pid, {"x": 90 + 300 * index, "y": 90 + 110 * index, "width": 640, "height": 420})
        print("Session ready. Close the KWin window when done.")
        scene.session.launcher.wait()
    finally:
        scene.stop()


def save_comparison(path):
    scene = DecorationScene()
    try:
        scene.place(scene.open().pid, REFERENCE_FRAME)
        images = (screen.Image.load(REFERENCE), screen.settled_capture(scene.session))
        screen.stacked([image.crop(230, 130, 860, 560) for image in images]).save(path)
    finally:
        scene.stop()


if __name__ == "__main__":
    if sys.argv[1:] == ["--open"]:
        open_for_manual_use()
    elif sys.argv[1:2] == ["--compare"] and len(sys.argv) == 3:
        save_comparison(sys.argv[2])
    else:
        unittest.main(verbosity=2)

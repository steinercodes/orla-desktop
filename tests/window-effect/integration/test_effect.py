#!/usr/bin/env python3
"""Integration proof for spec 0007, R1 to R6: rounded client corners in an unmodified KWin.

Opens visible nested KWin windows for about two minutes. Do not use them while it runs.
Run from a terminal in the Wayland desktop, after building tests/window-effect, tests/window-decoration,
tests/glass and tests/nested-client:
    python3 tests/window-effect/integration/test_effect.py
Add --open to try the windows by hand until the KWin window is closed.
"""

import sys
import time
import unittest

from effect_scene import BROKEN, EFFECT, EffectScene, FOREIGN, PLUGINS
from decoration_scene import BREEZE, ORLA, QT_CLIENT, REFERENCE_FRAME, wait_for
from pointer import Pointer
import screen
from test_decoration import CLOSE, DANGER, GTK_EDITOR, REFERENCE, X11_TERMINAL, button, difference

CLIENT = {"x": 296, "y": 205, "width": 728, "height": 412}
DARK = 100
SIDES = [(x, y, 4, 12) for x in (291, 1025) for y in range(215, 590, 12)]
BOTTOM = [(x, 618, 12, 4) for x in range(310, 1005, 12)]
# The frame and the client corners, without the blinking cursor of the text field.
FRAME_AREAS = [(290, 163, 740, 54), (290, 217, 20, 406), (1010, 217, 20, 406), (310, 600, 700, 23)]
# No text and no blinking cursor, so that images can be compared.
BLANK = ("-e", "sh", "-c", "printf '\\033[?25l'; exec sleep 600")


def corner_insets(image, client):
    """Pixels between each side of the client and its dark content, in the 12 rows next to each corner."""
    left, top = round(client["x"]), round(client["y"])
    right, bottom = left + round(client["width"]) - 1, top + round(client["height"]) - 1
    corners = []
    for x, step in ((left, 1), (right, -1)):
        for rows in (range(top, top + 12), range(bottom, bottom - 12, -1)):
            corners.append([next((n for n in range(20) if sum(image.pixel(x + n * step, y)) / 3 < DARK), 20)
                            for y in rows])
    return corners


def checkerboard_contrast(image, area):
    """How much of a one-pixel checkerboard is still sharp in an area."""
    x, y, width, height = area
    levels = ([], [])
    for row in range(y, y + height):
        for column in range(x, x + width):
            levels[(row + column) % 2].append(image.pixel(column, row)[1])
    return abs(sum(levels[0]) / len(levels[0]) - sum(levels[1]) / len(levels[1]))


class EffectCase(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        for path in (PLUGINS / f"kwin/effects/plugins/{EFFECT}.so", PLUGINS / "org.kde.kdecoration3", QT_CLIENT):
            if not path.exists():
                raise unittest.SkipTest(f"Build first: {path}")
        cls.approved_insets = corner_insets(screen.Image.load(REFERENCE), CLIENT)

    def setUp(self):
        self.scene = EffectScene()
        self.addCleanup(self.scene.stop)

    def capture(self):
        return screen.settled_capture(self.scene.session)

    def open_at_reference(self, *command, **options):
        process = self.scene.open(*command, **options)
        self.scene.place(process.pid, REFERENCE_FRAME)
        return process

    def assert_rounded(self, process, image=None):
        # One pixel of tolerance: the reference is a JPEG with another client color.
        insets = corner_insets(image or self.capture(), self.scene.window(process.pid)["client"])
        for found, approved in zip(insets, self.approved_insets):
            self.assertTrue(all(abs(a - b) <= 1 for a, b in zip(found, approved)), (insets, self.approved_insets))


class AppearanceTest(EffectCase):
    def setUp(self):
        super().setUp()
        self.assertTrue(self.scene.effect("loadEffect"))

    def test_frame_matches_the_approved_window(self):
        process = self.open_at_reference()
        image, reference = self.capture(), screen.Image.load(REFERENCE)
        self.assert_rounded(process, image)
        for name, areas in (("sides", SIDES), ("bottom", BOTTOM)):
            mean, worst = difference(image, reference, areas)
            print(f"{name}: mean {mean:.2f}, worst {worst:.2f}")
            self.assertLess(mean, 1.5)
            self.assertLess(worst, 3)

        tile = self.scene.session.home / "checkerboard.png"
        screen.Image(2, 2, bytes((0,) * 3 + (255,) * 6 + (0,) * 3)).save(tile)
        self.scene.set_wallpaper(tiledBackground=True, background=tile.as_uri())
        wait_for(lambda: checkerboard_contrast(self.capture(), (20, 500, 100, 50)) > 200, "checkerboard")
        image = self.capture()
        for area in ((560, 168, 300, 14), (291, 300, 4, 100), (1025, 300, 4, 100), (400, 618, 300, 4)):
            self.assertLess(checkerboard_contrast(image, area), 1, area)

    def test_window_states(self):
        for name, command in (("Wayland", (QT_CLIENT,)), ("X11", (*X11_TERMINAL, *BLANK))):
            process = self.open_at_reference(*command, private_home=name == "X11")
            pid = process.pid
            steps = (
                ("active", "workspace.activeWindow = w"),
                ("inactive", "workspace.activeWindow = null"),
                ("inactive and maximized", "w.setMaximize(true, true)"),
                ("active and maximized", "workspace.activeWindow = w"),
                ("restored", "w.setMaximize(false, false)"),
                ("moved and resized", "w.frameGeometry = {x: 100, y: 80, width: 900, height: 600}"),
                ("minimized and back", "w.minimized = true; w.minimized = false"),
            )
            for state, statement in steps:
                with self.subTest(f"{name}, {state}"):
                    self.scene.change(pid, statement)
                    time.sleep(0.5)
                    self.assert_rounded(process)
            self.scene.close_window(process)

    def test_window_stays_live(self):
        process = self.open_at_reference()
        pointer = Pointer(self.scene.session)
        self.addCleanup(pointer.close)
        pointer.move(5, 895)
        before = self.capture()
        pointer.click(408, 433)
        wait_for(lambda: self.capture().crop(320, 460, 200, 40).data != before.crop(320, 460, 200, 40).data,
                 "counter after a click")
        x, y = button(self.scene.window(process.pid), CLOSE)
        pointer.move(x, y)
        wait_for(lambda: self.capture().pixel(x + 11, y) == DANGER, "close button under the pointer")

    def test_other_windows_do_not_change(self):
        editor = self.scene.open(*GTK_EDITOR, private_home=True)
        self.scene.change(editor.pid, "workspace.activeWindow = null")
        self.assert_same_without_effect("GTK window and shell surfaces")
        self.scene.close_window(editor)

        fullscreen = self.scene.open("alacritty", *BLANK, private_home=True)
        self.scene.change(fullscreen.pid, "w.fullScreen = true")
        wait_for(lambda: self.scene.window(fullscreen.pid)["client"]["width"] == 1440, "full screen window")
        self.assert_same_without_effect("full screen window")

    def assert_same_without_effect(self, description):
        time.sleep(1)
        with_effect = self.capture()
        self.scene.effect("unloadEffect")
        self.assertEqual(self.capture().data, with_effect.data, description)
        self.assertTrue(self.scene.effect("loadEffect"))


class FailureTest(EffectCase):
    def setUp(self):
        super().setUp()
        self.process = self.open_at_reference()
        self.scene.change(self.process.pid, "workspace.activeWindow = w")
        time.sleep(0.5)
        self.plain = self.capture()
        self.assertEqual(corner_insets(self.plain, CLIENT), [[0] * 12] * 4)

    def assert_plain_frame(self):
        image = self.capture()
        for area in FRAME_AREAS:
            pairs = zip(image.crop(*area).data, self.plain.crop(*area).data)
            self.assertLessEqual(max(abs(a - b) for a, b in pairs), 1, area)

    def test_effect_can_be_turned_on_and_off_in_use(self):
        for _ in range(5):
            self.assertTrue(self.scene.effect("loadEffect"))
            self.assert_rounded(self.process)
            self.scene.effect("unloadEffect")
            self.assert_plain_frame()

    def test_frame_can_be_replaced_while_the_effect_runs(self):
        for _ in range(3):
            self.scene.effect("unloadEffect")
            self.scene.configure(BREEZE)
            self.scene.wait_for_plugin(BREEZE)
            time.sleep(0.5)
            breeze = self.capture()
            self.assertTrue(self.scene.effect("loadEffect"))
            time.sleep(0.5)
            client = self.scene.window(self.process.pid)["client"]
            self.assertEqual(corner_insets(self.capture(), client), corner_insets(breeze, client))
            self.scene.configure()
            self.scene.wait_for_plugin(ORLA)
            time.sleep(0.5)
            self.assert_rounded(self.process)

    def test_broken_shader_keeps_the_plain_frame(self):
        self.scene.effect("loadEffect", BROKEN)
        self.assert_plain_frame()
        self.scene.close_window(self.process)
        self.open_at_reference()
        self.assert_plain_frame()

    def test_plugin_for_another_kwin_version_is_refused(self):
        self.assertFalse(self.scene.effect("loadEffect", FOREIGN))
        self.assertFalse(self.scene.effect("isEffectLoaded", FOREIGN))
        self.assert_plain_frame()


class EnduranceTest(EffectCase):
    def test_many_windows(self):
        self.assertTrue(self.scene.effect("loadEffect"))
        memory = []
        for _ in range(10):
            processes = [self.scene.session.start(QT_CLIENT) for _ in range(10)]
            for process in processes:
                wait_for(lambda: self.scene.window(process.pid), "window")
            for process in processes:
                self.scene.change(process.pid, "w.closeWindow()")
            for process in processes:
                self.assertEqual(process.wait(10), 0)
            memory.append(self.kwin_memory())
        print(f"KWin memory after each 10 windows: {memory} MB")
        self.assertLess(memory[-1] - memory[4], 10)
        self.assert_rounded(self.open_at_reference())

    def kwin_memory(self):
        with open(f"/proc/{self.scene.session.kwin}/status") as status:
            return next(int(line.split()[1]) // 1024 for line in status if line.startswith("VmRSS"))


def open_for_manual_use():
    scene = EffectScene()
    try:
        scene.effect("loadEffect")
        for index, command in enumerate(((QT_CLIENT,), X11_TERMINAL, GTK_EDITOR)):
            process = scene.open(*command, private_home=command[0] == "env")
            scene.place(process.pid, {"x": 90 + 300 * index, "y": 90 + 110 * index, "width": 640, "height": 420})
        print("Session ready. Close the KWin window when done.")
        scene.session.launcher.wait()
    finally:
        scene.stop()


if __name__ == "__main__":
    if sys.argv[1:] == ["--open"]:
        open_for_manual_use()
    else:
        unittest.main(verbosity=2)

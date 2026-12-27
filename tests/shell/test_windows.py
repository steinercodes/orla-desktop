"""Spec 0013, R5 to R7 and R13: windows that go to a part of the screen, through KWin's own script."""

import os
import signal
import unittest

from placed_windows import BOTTOM_LEFT, LEFT, RIGHT, TOP_RIGHT, PlacedWindows
from shell_scene import STYLES, near, wait_for
import kscreen


class WindowsTest(PlacedWindows):
    def edges(self):
        width, height = self.size
        return {(3, height / 2): LEFT, (width - 3, 60): TOP_RIGHT, (3, height - 60): BOTTOM_LEFT, (width - 3, height / 2): RIGHT}

    def check_places(self, *size):
        """Every style in one session. Out of its place, the window is as large as before."""
        scene = self.open(size)
        window = self.start_application()
        for style in STYLES:
            with self.subTest(style=style):
                scene.set_style(style)
                wait_for(lambda: near(scene.work_area(), self.reference(style)["area"]), "the work area of the style")
                scene.place(window, 300, 200, 500, 300)
                for point, place in self.edges().items():
                    self.drop(window, *point)
                    self.check_area(window, self.zone(style, place), f"{style} at {point}")
                self.drop(window, size[0] / 2, 2)
                self.check_area(window, self.reference(style)["area"], f"{style}, maximized")
                self.drop(window, size[0] / 2, size[1] / 2)
                wait_for(lambda: near(self.area(window)[2:], [500, 300]), "the size of before", 5)
        self.assertEqual(self.complaints(), [])

    def test_places_1280x800(self):
        self.check_places(1280, 800)

    def test_places_1440x900(self):
        self.check_places(1440, 900)

    def test_places_1920x1080(self):
        self.check_places(1920, 1080)

    def test_places_2560x1080(self):
        self.check_places(2560, 1080)

    def test_preview_is_behind_the_dragged_window_only(self):
        other, window = self.open_windows(2)
        self.scene.place(other, 100, 100, 700, 600)
        self.scene.in_window(window, "workspace.activeWindow = w; workspace.raiseWindow(w)")
        before = self.capture("windows-before")
        self.grab(window, 3, 450)
        self.pause(0.5)
        held = self.capture("windows-preview")
        # Over the other window, and not beyond the place.
        self.assertNotEqual(before.pixel(500, 200), held.pixel(500, 200))
        self.assertEqual(before.pixel(760, 650), held.pixel(760, 650))
        order = self.session.evaluate("workspace.stackingOrder.filter(w => w.utility || w.resourceName === 'alacritty')"
                                      ".map(w => w.utility ? 'preview' : String(w.internalId))")
        self.assertEqual(order, [other, "preview", window])
        # To another place, and away from all of them.
        self.pointer.move(700, 2)
        self.pause(0.6)
        self.assertNotEqual(self.capture("windows-preview-maximized").pixel(1000, 600), before.pixel(1000, 600))
        self.pointer.move(700, 450)
        wait_for(lambda: not self.session.evaluate("workspace.windowList().filter(w => w.utility).length"), "no preview")
        self.pointer.release()
        self.pause()
        self.assertEqual([round(n) for n in self.area(window)[2:]], [500, 300])
        self.assertEqual(self.complaints(), [])

    def test_escape_cancels_the_drag(self):
        window, = self.open_windows(1)
        for name, area in (("without a place", [200, 150, 500, 300]), ("with a place", self.zone("ilhas", LEFT))):
            with self.subTest(name):
                self.check_area(window, area)
                self.grab(window, 1437, 450)
                self.keyboard.press("escape")
                self.pointer.release()
                self.check_area(window, area, "where it was")
                self.pause(0.4)
                self.check_area(window, area, "where it was")
                self.drop(window, 3, 450)
                self.check_area(window, self.zone("ilhas", LEFT))
        # It still knows the size from before the place.
        self.drop(window, 700, 500)
        wait_for(lambda: near(self.area(window)[2:], [500, 300]), "the size of before", 5)
        self.assertEqual(self.complaints(), [])

    def test_escape_cancels_the_drag_of_a_slow_application(self):
        """The window only has its size again when the application answers, long after the end of the drag."""
        window, = self.open_windows(1)
        process = next(w["pid"] for w in self.scene.applications() if w["id"] == window)
        self.drop(window, 3, 450)
        self.check_area(window, self.zone("ilhas", LEFT))
        self.grab(window, 1437, 450)
        wait_for(lambda: near(self.area(window)[2:], [500, 300]), "the size without a place", 5)
        os.kill(process, signal.SIGSTOP)
        try:
            self.keyboard.press("escape")
            self.pointer.release()
            self.pause(0.5)
        finally:
            os.kill(process, signal.SIGCONT)
        self.check_area(window, self.zone("ilhas", LEFT), "where it was")
        self.pause(0.4)
        self.check_area(window, self.zone("ilhas", LEFT), "where it was")
        # It still has that place, with the size from before.
        self.drop(window, 700, 500)
        wait_for(lambda: near(self.area(window)[2:], [500, 300]), "the size of before", 5)

    def test_escape_cancels_the_drag_of_a_maximized_window(self):
        window, = self.open_windows(1)
        self.scene.in_window(window, "w.setMaximize(true, true)")
        whole = self.reference()["area"]
        self.check_area(window, whole)
        self.grab(window, 3, 450)
        self.keyboard.press("escape")
        self.pointer.release()
        self.pause(0.4)
        self.check_area(window, whole, "maximized again")
        self.scene.in_window(window, "w.setMaximize(false, false)")
        self.check_area(window, [200, 150, 500, 300], "where it was")

    def test_maximized_window_goes_back_to_before_its_place(self):
        window, = self.open_windows(1)
        self.drop(window, 1437, 450)
        self.check_area(window, self.zone("ilhas", RIGHT))
        free = [None, None, 500, 300]
        self.scene.in_window(window, "w.setMaximize(true, true)")
        self.check_area(window, self.reference()["area"], "maximized")
        self.scene.in_window(window, "w.setMaximize(false, false)")
        wait_for(lambda: near(self.area(window)[2:], free[2:]), "the size without a place", 5)
        # Dragged out while maximized, it is under the pointer.
        self.scene.place(window, 200, 150, 500, 300)
        self.drop(window, 1437, 450)
        self.check_area(window, self.zone("ilhas", RIGHT))
        self.scene.in_window(window, "w.setMaximize(true, true)")
        self.check_area(window, self.reference()["area"], "maximized")
        self.drop(window, 700, 500)
        wait_for(lambda: near(self.area(window)[2:], free[2:]), "the size without a place", 5)
        x, _, width, _ = self.area(window)
        self.assertTrue(x < 700 < x + width)

    def test_window_that_opened_maximized(self):
        """Nobody ever saw its own size, and it still goes out of a place."""
        self.open_windows(0)
        source = self.session.home / "whole.qml"
        source.write_text("import QtQuick\nWindow { width: 640; height: 400; visible: true; visibility: Window.Maximized }")
        window = self.start_application("qml6", source)
        x, y, width, height = self.reference()["area"]
        self.check_area(window, [x, y, width, height], "maximized")
        self.drop(window, 1437, 450)
        self.check_area(window, self.zone("ilhas", RIGHT))
        self.drop(window, 700, 500)
        self.pause(0.4)
        *_, own_width, own_height = self.area(window)
        self.assertLess(own_width, width)
        self.assertLess(own_height, height)
        self.assertGreater(min(own_width, own_height), 200)
        self.assertEqual(self.complaints(), [])

    def test_windows_follow_the_style(self):
        placed, free = self.open_windows(2)
        self.drop(placed, 1437, 60)
        self.scene.place(free, 1000, 600, 430, 210)
        for style in ("leme", "farol", "estibordo", "ilhas"):
            with self.subTest(style=style):
                self.scene.set_style(style)
                self.check_area(placed, self.zone(style, TOP_RIGHT))
                x, y, width, height = self.reference(style)["area"]
                wait_for(lambda: self.area(free)[0] + 430 <= x + width + 1 and self.area(free)[1] + 210 <= y + height + 1,
                         "the free window inside", 5)
                self.assertEqual([round(n) for n in self.area(free)[2:]], [430, 210])
        self.assertEqual(self.complaints(), [])

    def drag_edge(self, start, end):
        self.pointer.move(*start)
        self.pause(0.1)
        self.pointer.press()
        self.pause(0.05)
        for step in range(1, 13):
            self.pointer.move(*(a + (b - a) * step / 12 for a, b in zip(start, end)))
            self.pause(0.02)
        self.pause(0.2)

    def check_side_by_side(self, *windows):
        """With exactly the gap between them."""
        areas = [self.area(window) for window in windows]
        for before, after in zip(areas, areas[1:]):
            self.assertAlmostEqual(after[0] - before[0] - before[2], 8, delta=1.01)

    def test_divider_moves_the_neighbor(self):
        left, right = self.open_windows(2)
        self.drop(left, 3, 450)
        self.check_area(left, self.zone("ilhas", LEFT))
        self.drop(right, 1437, 450)
        self.check_area(right, self.zone("ilhas", RIGHT))
        # The right edge of the left window.
        self.drag_edge((715, 400), (915, 400))
        self.check_side_by_side(left, right)
        self.pointer.release()
        self.check_area(left, [8, 51, 908, 763], distance=2)
        self.check_area(right, [924, 51, 508, 763], distance=2)
        # No further than a fifth of the screen.
        self.drag_edge((915, 400), (1400, 400))
        self.pointer.release()
        self.check_area(left, self.zone("ilhas", (0, 0, .8, 1)))
        self.check_area(right, self.zone("ilhas", (.8, 0, .2, 1)))
        # An edge at the side of the screen does not move, and Escape gives back what there was.
        self.drag_edge((8, 400), (200, 400))
        self.pointer.release()
        self.check_area(left, self.zone("ilhas", (0, 0, .8, 1)))
        self.drag_edge((left_edge := round(self.area(right)[0]), 400), (left_edge - 300, 400))
        self.keyboard.press("escape")
        self.pointer.release()
        self.check_area(left, self.zone("ilhas", (0, 0, .8, 1)))
        self.check_area(right, self.zone("ilhas", (.8, 0, .2, 1)))
        self.assertEqual(self.complaints(), [])

    def test_divider_with_three_and_four_windows(self):
        windows = self.open_windows(4)
        corners = {(3, 60): (0, 0, .5, .5), (1437, 60): TOP_RIGHT, (3, 840): BOTTOM_LEFT, (1437, 840): (.5, .5, .5, .5)}
        for window, (point, place) in zip(windows, corners.items()):
            self.drop(window, *point)
            self.check_area(window, self.zone("ilhas", place))
        top_left, top_right, bottom_left, bottom_right = windows
        # The line in the middle belongs to all four, from top to bottom.
        self.drag_edge((715, 200), (516, 200))
        self.pointer.release()
        for window, (x, width) in {top_left: (8, 508), bottom_left: (8, 508), top_right: (524, 908), bottom_right: (524, 908)}.items():
            wait_for(lambda: near(self.area(window)[::2], [x, width], 2), f"{x} and {width}, not {self.area(window)}", 5)
        # Without two of them, a half beside two quarters.
        self.scene.in_window(top_left, "w.closeWindow()")
        self.scene.wait_for_applications(3)
        self.drop(bottom_left, 3, 450)
        self.check_area(bottom_left, self.zone("ilhas", LEFT))
        upper, lower = self.area(top_right), self.area(bottom_right)
        self.drag_edge((900, round(lower[1]) - 2), (900, round(lower[1]) - 102))
        self.pointer.release()
        self.check_area(bottom_right, [lower[0], lower[1] - 100, lower[2], lower[3] + 100], "the lower one", 2)
        self.check_area(top_right, [*upper[:3], upper[3] - 100], "the upper one", 2)
        self.check_area(bottom_left, self.zone("ilhas", LEFT))
        self.assertEqual(self.complaints(), [])

    def monitors(self):
        """The places of the monitors, from left to right, by name."""
        return dict(self.session.evaluate(
            "workspace.screens.map(s => [s.name, [s.geometry.x, s.geometry.y, s.geometry.width, s.geometry.height]])"
            ".sort((a, b) => a[1][0] - b[1][0])"))

    def zone_of(self, output, place):
        x, y, width, height = self.scene.work_area(output)
        return [x + place[0] * (width + 8), y + place[1] * (height + 8), place[2] * (width + 8) - 8, place[3] * (height + 8) - 8]

    def test_window_with_a_large_smallest_size(self):
        """It is not made smaller than it can be, and does not leave the screen either."""
        self.open_windows(0)
        source = self.session.home / "large.qml"
        source.write_text("import QtQuick\nWindow { width: 900; height: 600; minimumWidth: 900; minimumHeight: 600; visible: true }")
        window = self.start_application("qml6", source)
        width, height = 900 + 12, 600 + 48  # With the frame.
        x, y, whole_width, whole_height = self.reference()["area"]
        right, bottom = x + whole_width - width, y + whole_height - height
        self.scene.place(window, 200, 100, width, height)
        for point, area in {(3, 450): [x, y, width, whole_height], (1437, 60): [right, y, width, height],
                            (3, 840): [x, bottom, width, height], (1437, 450): [right, y, width, whole_height]}.items():
            with self.subTest(point=point):
                self.drop(window, *point)
                self.check_area(window, area)
        self.assertEqual(self.complaints(), [])

    def test_places_with_three_monitors(self):
        """The monitor under the pointer decides, also at an edge that has another monitor behind."""
        window, other = self.open_windows(2, outputs=3)
        monitors = self.monitors()
        self.scene.in_window(other, "w.minimized = true")  # Nothing to offer.
        for name, (x, _, width, height) in monitors.items():
            for point, place in {(x + 3, height / 2): LEFT, (x + width - 4, height / 2): RIGHT, (x + width - 4, 60): TOP_RIGHT}.items():
                with self.subTest(monitor=name, point=point):
                    self.drop(window, *point)
                    self.check_area(window, self.zone_of(name, place))
            self.drop(window, x + width / 2, 2)
            self.check_area(window, self.scene.work_area(name), "maximized")
        # Held by its end, so that most of it is still on the monitor where it was.
        (first, (start, *_)), (second, (edge, *_)), *_ = monitors.items()
        self.scene.in_window(window, "w.setMaximize(false, false)")
        for point, area in {(edge + 100, 2): self.scene.work_area(second), (edge + 3, 450): self.zone_of(second, LEFT)}.items():
            with self.subTest(end=point):
                self.scene.place(window, start + 100, 200, 1200, 500)
                self.check_area(window, [start + 100, 200, 1200, 500], "on the first one")
                self.grab(window, *point, part=0.8)
                self.pointer.release()
                self.check_area(window, area, "on the second one")
                self.scene.in_window(window, "w.setMaximize(false, false)")
        # The monitor goes away with a window in a place, which it then has on another one.
        first, second, last = monitors
        self.drop(window, monitors[last][0] + 3, 450)
        self.check_area(window, self.zone_of(last, LEFT))
        kscreen.configure(self.session, f"output.{last}.disable")
        wait_for(lambda: len(self.monitors()) == 2, "one monitor less")
        wait_for(lambda: any(near(self.area(window), self.zone_of(name, LEFT)) for name in (first, second)),
                 "its place on another monitor", 5)
        self.assertEqual(self.complaints(), [])

    def test_places_with_scales(self):
        window, other = self.open_windows(2, size=(2880, 1800))
        [name] = self.monitors()
        for scale in (1.25, 1.5, 2):
            with self.subTest(scale=scale):
                kscreen.configure(self.session, f"output.{name}.scale.{scale}")
                width, height = 2880 / scale, 1800 / scale
                wait_for(lambda: near(self.monitors()[name], [0, 0, width, height]), f"the scale {scale}")
                self.pause(1)
                self.scene.in_window(other, "w.minimized = false")
                self.scene.place(other, 200, 200, 500, 300)
                self.scene.in_window(other, "w.minimized = true")
                self.drop(window, 3, height / 2)
                self.check_area(window, self.zone_of(name, LEFT))
                self.drop(window, width - 4, 60)
                self.check_area(window, self.zone_of(name, TOP_RIGHT))
                self.capture(f"windows-scale-{scale}", name)
        self.assertEqual(self.complaints(), [])

    def test_killed_shell_leaves_windows_in_their_places(self):
        left, right, free = self.open_windows(3, supervised=True)
        self.drop(left, 3, 450)
        self.drop(right, 1437, 60)
        expected = {left: self.zone("ilhas", LEFT), right: self.zone("ilhas", TOP_RIGHT), free: self.area(free)}
        for window, area in expected.items():
            self.check_area(window, area)
        old = self.scene.kill_shell()
        while not (new := self.scene.shell_pid()) or new == old:
            for window, area in expected.items():
                self.assertTrue(near(self.area(window), area), f"{area}, not {self.area(window)}")
        self.scene.wait_for_surfaces()
        self.pause(1)
        for window, area in expected.items():
            self.check_area(window, area)
        # And they can go to other ones, with a preview.
        self.grab(left, 1437, 840)
        wait_for(lambda: self.session.evaluate("workspace.windowList().filter(w => w.utility).length"), "the preview", 5)
        self.pointer.release()
        self.check_area(left, self.zone("ilhas", (.5, .5, .5, .5)))


if __name__ == "__main__":
    unittest.main()

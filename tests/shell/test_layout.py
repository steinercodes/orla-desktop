"""Spec 0012, R2, R4 and R6: where KWin has the shell and the windows, in the six styles and four sizes of screen."""

import subprocess
import unittest

from shell_scene import BUILD, STYLES, ShellTest, near, wait_for

EDGE_PROGRAM = BUILD / "tests/shell/orla-edge-program"


class LayoutTest(ShellTest):
    def check_styles(self, *size):
        """All styles in one session, with a maximized window: nothing closes, and the window follows each work area."""
        scene = self.open(size)
        window = self.start_application()
        scene.in_window(window, "w.setMaximize(true, true)")
        for style in STYLES:
            with self.subTest(style=style):
                scene.set_style(style)
                expected = self.reference(style)["area"]
                wait_for(lambda: near(scene.work_area(), expected), f"{expected} as the work area")
                wait_for(lambda: near(scene.applications()[0]["area"], expected), "the window in all of it")
                # Side by side windows of KWin itself stay inside too.
                scene.in_window(window, "workspace.slotWindowQuickTileRight()")
                left, top, width, height = expected
                wait_for(lambda: scene.applications()[0]["area"][0] > left + width / 3, "the window on the right side")
                x, y, wide, high = scene.applications()[0]["area"]
                self.assertTrue(x + wide <= left + width + 1 and y >= top - 1 and y + high <= top + height + 1)
                scene.in_window(window, "workspace.slotWindowQuickTileRight(); w.setMaximize(true, true)")
        self.assertEqual([w["id"] for w in scene.applications()], [window])
        self.assertEqual(self.complaints(), [])

    def test_1280x800(self):
        self.check_styles(1280, 800)

    def test_1440x900(self):
        self.check_styles(1440, 900)

    def test_1920x1080(self):
        self.check_styles(1920, 1080)

    def test_2560x1080(self):
        self.check_styles(2560, 1080)

    def test_edge_that_changes_twice(self):
        """In a moment, as with a key that stays down in the settings. KWin answers to the first edge when the second one is
        already chosen. With the size of that answer the dock was as large as the monitor, and out of it."""
        self.open()
        program = self.session.start(EDGE_PROGRAM, private_home=True, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True)
        said, _ = program.communicate(timeout=30)
        self.assertEqual(said.splitlines(), ["bottom 1440 120", "top 1440 120"] * 5)

    def check_clicks(self, style, through, kept):
        """A click on the empty room of a surface reaches the window behind. One on the bar or the dock does not."""
        scene = self.open(style=style)
        behind, front = self.start_application(), self.start_application()
        scene.in_window(behind, "w.noBorder = true")
        scene.place(front, 500, 350, 300, 200)
        for expected, points in ((behind, through), (front, kept)):
            for point in points:
                with self.subTest(point=point):
                    scene.in_window(front, "workspace.activeWindow = w; workspace.raiseWindow(w)")
                    self.check_active(front)
                    # KWin moves a window out from under the bar whenever it is no longer the active one, or becomes it.
                    scene.place(behind, 0, 0, 1440, 900)
                    self.pointer.click(*point)
                    if expected == front:
                        self.pause()
                    self.check_active(expected)
        self.assertEqual(self.complaints(), [])

    def test_clicks_around_the_islands(self):
        # Between two islands, above them, under the bar; beside, above and below the dock; beside the clock.
        self.check_clicks("ilhas", [(400, 25), (100, 3), (720, 60), (400, 860), (720, 800), (720, 896), (1150, 130)],
                          [(720, 8), (627, 830), (1282, 8)])  # In the islands, above their buttons.

    def test_clicks_around_a_dock_on_the_side(self):
        self.check_clicks("estibordo", [(720, 3), (720, 60), (1400, 200), (1340, 470), (1437, 470)],
                          [(500, 25), (1397, 414)])  # Where the line of the dock is.

    def test_the_names_beside_a_dock_on_the_side(self):
        """The surface has room for the widest name, up to its rim and shadow, and a name is drawn whole."""
        for side in ("left", "right"):
            with self.subTest(side=side):
                scene = self.open(desktop={"DockPosition": side})
                at_rest = self.capture(f"dock-{side}")
                width, height = self.size
                # The first icon, which is the menu of applications, is above the middle.
                x = 34 if side == "left" else width - 34
                self.pointer.move(x, height // 2 - 60)
                self.pause(0.6)
                named = self.capture(f"dock-{side}-name")
                changed = [column for column in range(width) if any(
                    max(abs(a - b) for a, b in zip(at_rest.pixel(column, y), named.pixel(column, y))) > 40
                    for y in range(height // 2 - 90, height // 2 - 30, 3))]
                reach = max(changed) if side == "left" else width - min(changed)
                # "Aplicativos" ends 182 pixels from the edge. The surface of before ended at 159.
                self.assertGreater(reach, 170)
                self.assertEqual(self.complaints(), [])
                scene.stop()

if __name__ == "__main__":
    unittest.main(verbosity=2)

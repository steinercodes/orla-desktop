"""Spec 0039: the widgets of the desktop can be taken away and come back, and one of them shows how busy the computer is."""

import unittest

from shell_scene import RIGHT_BUTTON, ShellTest, wait_for

RIGHT, TOP, WIDTH = 1422, 62, 236  # Of the first widget, in the style of the reference at 1440x900.


class WidgetsTest(ShellTest):
    def wait_for_preference(self, name, shown):
        """The file only has the ones that differ from the first value."""
        def is_shown():
            return f"{name}=false" not in self.scene.preferences.read_text()
        wait_for(lambda: is_shown() == shown, f"{name}, {shown}", 5)

    def test_taken_away_and_back(self):
        """The button of the corner, the menu of the widget, and the menu of the desktop (R1, R2)."""
        self.open(services=False, appearance={"Motion": False}, desktop={"Performance": True})
        self.pause(1)
        self.capture("widgets")
        # The button is there while the pointer is over the widget.
        resting = self.capture("widgets-resting").crop(RIGHT - 20, TOP - 9, 29, 28)
        self.pointer.move(RIGHT - 100, TOP + 90)
        self.pause()
        self.assertFalse(self.capture("widgets-pointer").crop(RIGHT - 20, TOP - 9, 29, 28).same_as(resting))
        self.pointer.click(RIGHT - 5, TOP + 5)
        self.wait_for_preference("Clock", False)
        self.pointer.move(700, 500)
        self.pause()
        self.capture("widgets-without-clock")
        # Now the agenda is the first one.
        self.pointer.click(RIGHT - 100, TOP + 40, button=RIGHT_BUTTON)
        self.pause()
        self.capture("widgets-menu")
        self.keyboard.press("down")
        self.keyboard.press("enter")
        self.wait_for_preference("Agenda", False)
        self.pause()
        self.pointer.click(RIGHT - 5, TOP + 5)
        self.wait_for_preference("Performance", False)
        # Where they were there is only the desktop, and its menu has the way back. From the last line: the performance.
        self.pointer.click(RIGHT - 100, TOP + 40, button=RIGHT_BUTTON)
        self.pause()
        for _ in range(4):
            self.keyboard.press("up")
        self.keyboard.press("enter")
        self.wait_for_preference("Performance", True)
        self.pause(1)
        self.capture("widgets-only-performance")
        self.assertEqual(self.complaints(), [])

    def test_small_monitor(self):
        """With the largest letters there is no room for all of them, and the performance gives its place (R5)."""
        self.open((1280, 720), services=False, appearance={"Motion": False, "TextScale": 135}, desktop={"Performance": True})
        self.pause(1)
        full = self.capture("widgets-small")
        self.scene.change("Desktop", Performance=False)
        self.pause()
        without = self.capture("widgets-small-without")
        area = (1280 - 18 - WIDTH, 450, WIDTH, 170)  # Below the agenda and its shadow.
        self.assertTrue(full.crop(*area).same_as(without.crop(*area)))
        self.assertEqual(self.complaints(), [])


if __name__ == "__main__":
    unittest.main()

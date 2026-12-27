#!/usr/bin/env python3
"""Spec 0013, R8 and R9: the menu of a window, the panel of layouts, the offer of windows and the arrangements."""

import math
import time
import unittest

from placed_windows import LEFT, RIGHT, TOP_RIGHT, PlacedWindows
from shell_scene import RIGHT_BUTTON, near, wait_for

# The middle of the button to maximize, from the right edge of a window in the style Ilhas.
MAXIMIZE = 55
# In the menu Window of the bar, of a window that can do everything.
GRID, COLUMNS, CASCADE = 5, 6, 7
# Of the bar of the style Ilhas: the wave, and the gear at the end.
WAVE, GEAR = (29, 25), (1410, 25)
# The middle of a line of the menu of the wave: the help, under four others and two separators.
HELP = (120, 49 + 6 + 4 * 32 + 2 * 11 + 16)


def grid(count):
    """wm.tile() of design/orla-janelas.js."""
    columns = math.ceil(math.sqrt(count))
    rows = math.ceil(count / columns)
    places = []
    for i in range(count):
        row = i // columns
        in_row = min(columns, count - row * columns)
        places.append(((i % columns) / in_row, row / rows, 1 / in_row, 1 / rows))
    return places


class MenusTest(PlacedWindows):
    def open_two(self, **options):
        """Of the same application. The second one is over the first, and active."""
        return self.open_windows(2, **options)

    def state(self, window):
        return self.session.evaluate(f"workspace.windowList().filter(w => String(w.internalId) === '{window}').map(w => "
                                     "({minimized: w.minimized, maximized: w.maximizeMode, above: w.keepAbove, "
                                     "desktops: w.desktops.map(d => d.x11DesktopNumber)}))[0]")

    def check_state(self, window, **expected):
        wait_for(lambda: self.state(window).items() >= expected.items(), f"{expected}, not {self.state(window)}", 5)

    def open_menu(self, window):
        x, y, width, _ = self.area(window)
        self.pointer.click(x + width / 3, y + 18, button=RIGHT_BUTTON)
        self.pause()

    def choose(self, number):
        for _ in range(number):
            self.keyboard.press("down")
        self.keyboard.press("enter")
        self.pause()

    def arrange(self, number):
        self.pointer.click(188, 25)
        self.pause()
        self.choose(number)

    def menus(self):
        """How much of the screen the shell covers while a menu is open: the window of the menus takes all of it."""
        return self.session.evaluate("workspace.windowList().filter(w => w.resourceClass === 'orla-shell' && w.layer === 9)"
                                     ".length")

    def applications(self):
        return [window["app"] for window in self.scene.applications()]

    def test_help_inside_of_the_menu(self):
        """Spec 0043, with the pointer and with the keyboard."""
        self.open()
        self.pointer.click(*WAVE)
        self.pause(0.5)
        # With the shadow of the first menu, which reaches there.
        before = self.capture("menus-wave")
        self.pointer.move(*HELP)
        beside = 8 + 3 + 228 + 6 + 40, HELP[1]

        def differs(point=beside):
            picture = self.capture("menus-help")
            return picture.pixel(*point) != before.pixel(*point)

        rested = time.monotonic()
        wait_for(differs, "the menu of the help", 3)
        # Not at once, for someone who is only passing. A slow computer only makes this longer.
        self.assertGreater(time.monotonic() - rested, 0.2)
        # Straight to the second line of it, which is under the edge of the first menu, and there it stays.
        self.pointer.move(230, HELP[1] + 14)
        self.pointer.move(beside[0], HELP[1] + 32)
        self.pause(0.6)
        self.assertTrue(differs())
        # Over another line of the first one, it leaves.
        self.pointer.move(120, HELP[1] - 60)
        wait_for(lambda: not differs(), "no menu of the help", 3)
        # With a click it opens at once. The keyboard shortcuts are a section of the settings.
        self.pointer.click(*HELP)
        self.pause(0.2)
        self.assertTrue(differs())
        self.pointer.click(beside[0], HELP[1] + 32)
        self.scene.wait_for_applications(1)
        self.assertEqual(self.menus(), 0)
        self.scene.in_window(self.scene.applications()[0]["id"], "w.closeWindow()")
        self.scene.wait_for_applications(0)

        # With the keyboard: Escape and the arrow leave only the one of the help.
        self.scene.command("FocusBar")
        self.pause(0.4)
        self.keyboard.press("enter")
        self.pause()
        self.keyboard.press("end")
        self.keyboard.press("right")
        self.pause()
        self.assertTrue(differs())
        for key in ("escape", "left"):
            self.keyboard.press(key)
            self.pause()
            self.assertFalse(differs(), key)
            self.assertEqual(self.menus(), 1)
            self.keyboard.press("enter")
            self.pause()
            self.assertTrue(differs())
        self.keyboard.press("down")
        self.keyboard.press("enter")
        self.scene.wait_for_applications(1)
        self.assertEqual(self.complaints(), [])

    def areas(self):
        return sorted(tuple(one["area"]) for one in self.scene.surfaces())

    def settle(self):
        """Until nothing of the shell moves any more, however busy the computer is."""
        def still():
            before = self.areas()
            self.pause(0.4)
            return self.areas() == before
        wait_for(still, "the shell to stay where it is", 10)

    def test_session_at_the_end(self):
        """In the bar, and in the dock of each style that has no bar. A second click closes it."""
        self.open()
        # The edge of the dock, when it is not the one of the style, and where the gear is.
        places = {"ilhas": (None, GEAR), "leme": (None, (1414, 18)), "farol": (None, (952, 858)), "cais": (None, (1415, 876)),
                  "horizonte": ("top", (1415, 27)), "horizonte-left": ("left", (29, 875)), "horizonte-right": ("right", (1411, 875))}
        for style, (edge, point) in places.items():
            with self.subTest(style=style):
                before = self.areas()
                self.scene.set_style(style.split("-")[0])
                if edge:
                    self.scene.change("Desktop", DockPosition=edge)
                if style != "ilhas":  # Where it already was.
                    wait_for(lambda: self.areas() != before, "the bar and the dock of the style")
                self.settle()
                self.pointer.click(*point)
                wait_for(self.menus, "the menu", 3)
                self.pause(0.4)
                self.capture(f"menus-session-{style}")
                self.pointer.click(*point)
                wait_for(lambda: not self.menus(), "no menu", 3)
        self.assertEqual(self.complaints(), [])

    def test_menu_acts_on_its_window(self):
        first, second = self.open_two()
        # The title of the first one shows above the second, which stays active.
        for number, expected in ((5, {"above": True}), (5, {"above": False}), (6, {"desktops": []}), (6, {"desktops": [1]}),
                                 (2, {"maximized": 3})):
            self.scene.in_window(second, "workspace.activeWindow = w")
            self.open_menu(first)
            self.choose(number)
            self.check_state(first, **expected)
            self.check_state(second, minimized=False, maximized=0, above=False, desktops=[1])
        self.open_menu(first)
        self.choose(2)
        self.check_state(first, maximized=0)
        # With the pointer: to the desktop beside, the sixth line, under one separator.
        x, y, width, _ = self.area(first)
        self.open_menu(first)
        self.pointer.click(x + width / 3 + 60, y + 18 + 6 + 6 * 32 + 11 + 16)
        self.check_state(first, desktops=[2])
        self.open_menu(second)
        self.choose(3)
        self.check_area(second, self.zone("ilhas", LEFT))
        self.open_menu(second)
        self.keyboard.press("escape")
        self.pause()
        self.check_active(second)
        self.open_menu(second)
        self.choose(8)
        self.scene.wait_for_applications(1)
        self.assertEqual(self.complaints(), [])

    def rest_on_maximize(self, window, button=None):
        """The middle of the lower edge of the button."""
        x, y, width, _ = self.area(window)
        point = x + width - MAXIMIZE, y + 20
        if button:
            self.pointer.click(*point, button=button)
        else:
            self.pointer.move(*point)
        return point

    def panel_is_open(self):
        return bool(self.session.evaluate("workspace.windowList().filter(w => w.resourceClass === 'orla-shell' && w.layer === 9)"
                                          ".length"))

    def test_panel_of_layouts_with_the_pointer(self):
        first, second = self.open_two()
        self.scene.in_window(first, "workspace.activeWindow = w")
        before = self.capture("menus-before")
        rested = time.monotonic()
        x, y = self.rest_on_maximize(first)
        wait_for(self.panel_is_open, "the panel", 3)
        # Not at once, for someone who is only passing. A slow computer only makes this longer.
        self.assertGreater(time.monotonic() - rested, 0.3)
        self.assertNotEqual(self.capture("menus-layouts").pixel(int(x) - 130, int(y) + 60), before.pixel(int(x) - 130, int(y) + 60))
        self.assertEqual(self.scene.active(), first)  # It does not take the keyboard.
        # Away from both, it closes. On the way from one to the other, it does not.
        self.pointer.move(1300, 800)
        wait_for(lambda: not self.panel_is_open(), "no panel", 3)
        self.rest_on_maximize(first)
        wait_for(self.panel_is_open, "the panel", 3)
        self.pointer.move(x, y + 24)
        self.pause(0.15)
        self.pointer.move(x, y + 60)
        self.pause(0.5)
        self.assertTrue(self.panel_is_open())
        # The second space of the fifth layout, which leaves the left half and the lower right corner.
        panel = self.panel_place(x, y)
        self.pointer.click(panel[0] + 12 + 95 + 60, panel[1] + 12 + 62 + 14)
        self.check_area(first, self.zone("ilhas", TOP_RIGHT))
        wait_for(lambda: not self.panel_is_open(), "no panel", 3)
        # The other window is offered for the first space that is left.
        self.pause(0.5)
        left = self.zone("ilhas", LEFT)
        self.pointer.click(left[0] + left[2] / 2, left[1] + left[3] / 2)
        self.check_area(second, left)
        self.assertEqual(self.complaints(), [])

    @staticmethod
    def panel_place(x, y):
        """From the middle of the button, which is 26 high, to the corner of the panel."""
        return x - 150, y + 13 + 8

    def test_panel_of_layouts_with_the_keyboard(self):
        first, second = self.open_two()
        self.rest_on_maximize(first, button=RIGHT_BUTTON)
        wait_for(self.panel_is_open, "the panel", 3)
        self.pause()
        self.keyboard.press("escape")
        wait_for(lambda: not self.panel_is_open(), "no panel", 3)
        self.check_active(second)  # The press did not activate the first one.
        self.rest_on_maximize(first, button=RIGHT_BUTTON)
        self.pause(0.5)
        self.keyboard.press("tab")
        self.keyboard.press("enter")  # The second space of the first layout.
        self.check_area(first, self.zone("ilhas", RIGHT))
        self.pause(0.5)
        self.keyboard.press("escape")  # The offer of the other window.
        # After the sixteen spaces, the two options and the two desktops: a new one, where it goes with the person.
        self.pause()
        self.rest_on_maximize(first, button=RIGHT_BUTTON)
        self.pause(0.5)
        for _ in range(20):
            self.keyboard.press("tab")
        self.keyboard.press("enter")
        self.check_state(first, desktops=[3])
        self.assertEqual(self.session.evaluate("workspace.currentDesktop.x11DesktopNumber"), 3)
        self.check_state(second, desktops=[1])
        self.assertEqual(self.complaints(), [])

    def test_offer_fills_the_space(self):
        """With three windows of the same application, and each way to answer."""
        windows = self.open_windows(3)
        self.scene.in_window(windows[0], "workspace.activeWindow = w")
        self.drop(windows[0], 3, 450)
        self.check_area(windows[0], self.zone("ilhas", LEFT))
        self.pause(0.5)
        self.capture("menus-offer")
        # With the keyboard, the second of the two.
        self.keyboard.press("right")
        self.keyboard.press("right")
        self.keyboard.press("enter")
        self.check_area(windows[2], self.zone("ilhas", RIGHT))
        self.check_active(windows[2])
        self.pause()
        self.assertEqual([round(n) for n in self.area(windows[1])[2:]], [500, 300])
        # Nothing is offered when the screen is full, and Escape leaves the space empty.
        for window in windows[1:]:
            self.scene.place(window, 300, 200, 500, 300)
        self.scene.in_window(windows[0], "workspace.activeWindow = w")
        self.drop(windows[0], 3, 450)
        self.pause(0.5)
        self.keyboard.press("escape")
        self.pause()
        self.check_active(windows[0])
        self.assertEqual([round(n) for n in self.area(windows[1])[2:]], [500, 300])
        self.assertEqual(self.complaints(), [])

    def test_arrangements(self):
        """From one to ten windows, in one session."""
        scene = self.open()
        windows = []
        area = self.reference()["area"]
        for count in range(1, 11):
            windows.append(self.start_application())
            if count not in (1, 2, 3, 5, 7, 10):
                continue
            with self.subTest(count=count):
                self.arrange(GRID)
                expected = [area] if count == 1 else [self.zone("ilhas", place) for place in grid(count)]
                for window, place in zip(windows, expected):
                    self.check_area(window, place, f"grid of {count}")
                if count == 1:
                    continue
                self.arrange(COLUMNS)
                shown = min(count, 4)
                # The last used one first. The others stay behind.
                for i, window in enumerate(reversed(windows[-shown:])):
                    self.check_area(window, self.zone("ilhas", (i / shown, 0, 1 / shown, 1)), f"{count} side by side")
        self.arrange(CASCADE)
        self.pause(0.5)
        self.capture("menus-cascade")
        # wm.cascade() of design/orla-janelas.js, from the first to the last used.
        for i, window in enumerate(windows):
            x, y, width, height = self.area(window)
            steps = [i * 34 % max(40, area[2] - width - 30), i * 34 % max(40, area[3] - height - 12)]
            self.assertTrue(near([x, y], [area[0] + 24 + steps[0], area[1] + 12 + steps[1]]), (i, x, y, steps))
        self.assertEqual(self.complaints(), [])
        self.assertEqual(len(scene.applications()), 10)


if __name__ == "__main__":
    unittest.main()

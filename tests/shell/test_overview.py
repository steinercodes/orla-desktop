"""Spec 0015, R3 to R11 and R13: the overview of the real shell over real windows, with a real pointer and keyboard."""

import subprocess
from pathlib import Path
import time
import unittest

from shell_scene import RIGHT_BUTTON, STYLES, ShellTest, near, screen, wait_for
import kscreen

COLORS = {"red": (200, 0, 0), "green": (0, 140, 0), "blue": (0, 0, 200), "pink": (220, 0, 160)}
# In the strip of 1440x900 with the style of the reference: the middle of each picture.
ONE, TWO, NEW = (540, 125), (756, 125), (936, 125)
# The tools under the windows, from "In a grid" to "Close all".
TOOLS_Y = 790
TOOLS = {"grid": 540, "columns": 648, "cascade": 766, "close": 893}
# A place without anything, between the strip and the windows.
NOWHERE = (150, 235)
BUTTON = (1331, 25)


class OverviewTest(ShellTest):
    def windows(self, *colors, command="sleep 600", **options):
        """One window of each color, from the left to the right, by its id."""
        self.open(**options)
        found = {}
        for i, color in enumerate(colors):
            found[color] = self.start(color, command)
            self.scene.place(found[color], 150 + 130 * i, 120 + 60 * i, 700, 460)
        return found

    def start(self, color, command="sleep 600", *options):
        return self.start_application("alacritty", "-T", color.title(), "-o", "window.dynamic_title=false", *options, "-o",
                                      f"colors.primary.background='#{bytes(COLORS[color]).hex()}'", "-e", "sh", "-c", command)

    def is_open(self):
        """Whether it covers each monitor. In its layer nothing else is as large as that."""
        screens = self.session.evaluate("workspace.screens.length")
        return sum(near(w["area"][2:], self.size) and w["layer"] == 3 for w in self.scene.surfaces()) == screens

    def show(self):
        self.keyboard.press("meta", "q")
        self.check_open()

    def check_open(self, wanted=True):
        wait_for(lambda: self.is_open() == wanted, "an open overview" if wanted else "a closed overview", 5)
        self.pause(0.1)

    def picture(self, output=None):
        return screen.settled_capture(self.session, output)

    @staticmethod
    def box(picture, color):
        """Where a window of this color is, or nothing."""
        points = [(x, y) for y in range(0, picture.height, 6) for x in range(0, picture.width, 6)
                  if picture.pixel(x, y) == COLORS[color]]
        if not points:
            return None
        columns, rows = [x for x, _ in points], [y for _, y in points]
        return [min(columns), min(rows), max(columns) - min(columns), max(rows) - min(rows)]

    def center(self, color, output=None):
        x, y, width, height = self.box(self.picture(output), color)
        return x + width / 2, y + height / 2

    def ids(self):
        return {w["id"] for w in self.scene.applications()}

    def desktops(self):
        return self.session.evaluate("workspace.desktops.map(d => d.name)")

    def current(self):
        return self.session.evaluate("workspace.currentDesktop.name")

    def desktop_of(self, window):
        return self.session.evaluate(f"workspace.windowList().filter(w => String(w.internalId) === '{window}').map(w => "
                                     "w.desktops.map(d => d.name))")[0]

    def drag(self, start, *points):
        self.pointer.move(*start)
        self.pause(0.1)
        self.pointer.press()
        for end in points:
            for step in range(1, 11):
                self.pointer.move(*(a + (b - a) * step / 10 for a, b in zip(start, end)))
                self.pause(0.01)
            start = end
        self.pause(0.2)

    def test_goes_to_a_window(self):
        """It opens by its button, shows every window whole, and a click goes to one of them. Nothing really moves."""
        windows = self.windows("red", "green", "blue")
        areas = {w["id"]: w["area"] for w in self.scene.applications()}
        self.pointer.click(*BUTTON)
        self.check_open()
        picture = self.capture("overview")
        boxes = [self.box(picture, color) for color in windows]
        # In a row, in the order in which they were opened, with the same size and without touching.
        self.assertTrue(near(boxes[0][1:], boxes[1][1:], 6) and near(boxes[1][1:], boxes[2][1:], 6), boxes)
        self.assertTrue(boxes[0][0] + boxes[0][2] < boxes[1][0] and boxes[1][0] + boxes[1][2] < boxes[2][0], boxes)
        self.assertEqual({w["id"]: w["area"] for w in self.scene.applications()}, areas)
        self.pointer.click(*self.center("red"))
        self.check_open(False)
        self.check_active(windows["red"])
        self.assertEqual({w["id"]: w["area"] for w in self.scene.applications()}, areas)
        self.assertEqual(self.picture().pixel(300, 400), COLORS["red"])
        # The same button also closes it, and so does a click beside the windows. The keyboard is where it was.
        for close in (BUTTON, NOWHERE):
            self.pointer.click(*BUTTON)
            self.check_open()
            self.pointer.click(*close)
            self.check_open(False)
            self.check_active(windows["red"])
        self.assertEqual(self.complaints(), [])

    def test_closes_windows(self):
        """By the button in the corner and by the keyboard. The others get the space, and one keeps the keyboard."""
        windows = self.windows("red", "green", "blue")
        self.show()
        before = self.box(self.picture(), "red")
        x, y, width, _ = self.box(self.picture(), "blue")
        self.pointer.move(x + width / 2, y + 40)
        self.pause(0.4)
        self.pointer.click(x + width + 8, y - 26)
        wait_for(lambda: windows["blue"] not in self.ids(), "the closed window to leave")
        self.pause()
        self.assertTrue(self.is_open())
        after = self.box(self.picture(), "red")
        self.assertGreater(after[2], before[2] + 20)
        self.keyboard.press("left")
        self.keyboard.press("delete")
        wait_for(lambda: len(self.ids()) == 1, "another window to leave")
        self.keyboard.press("enter")
        self.check_open(False)
        self.check_active(*self.ids())
        self.assertEqual(self.complaints(), [])

    def test_windows_get_no_input(self):
        """What the person does there reaches no window, and after it everything does."""
        self.windows("red", command=r"stty raw -echo; printf '\033[?1000h'; exec cat > input")
        got = self.session.home / "input"
        self.keyboard.type("a")
        wait_for(lambda: got.exists() and got.read_bytes() == b"a", "a key in the window", 10)
        self.show()
        self.keyboard.type("bcd")
        self.keyboard.press("tab")
        x, y = self.center("red")
        self.pointer.move(x, y)
        self.pointer.click(x, y, button=RIGHT_BUTTON)
        self.pause(0.4)
        self.keyboard.press("escape")
        self.pause()
        self.drag((x, y), (x + 200, y + 40))
        self.pointer.release()
        self.pause(0.5)
        self.assertEqual(got.read_bytes(), b"a")
        self.assertTrue(self.is_open())
        self.keyboard.press("escape")
        self.check_open(False)
        self.keyboard.type("e")
        wait_for(lambda: got.read_bytes() == b"ae", "the next key in the window", 5)
        self.assertEqual(self.complaints(), [])

    def test_bar_dock_and_menus(self):
        """They go on working, and the keyboard returns to the overview after each of them."""
        windows = self.windows("red", "green")
        self.show()
        # The menu of Orla, and then the overview goes on by keyboard: to the left there is the other window.
        self.pointer.click(30, 25)
        self.pause(0.5)
        self.assertTrue(self.is_open())
        self.capture("overview-menu")
        self.keyboard.press("escape")
        self.pause(0.4)
        self.keyboard.press("left")
        self.keyboard.press("enter")
        self.check_open(False)
        self.check_active(windows["red"])
        # The bar by keyboard, and back.
        self.show()
        self.scene.command("FocusBar")
        self.pause()
        self.keyboard.press("escape")
        self.pause(0.4)
        self.keyboard.press("right")
        self.keyboard.press("enter")
        self.check_open(False)
        self.check_active(windows["green"])
        # The dock goes to the window that was used before.
        self.show()
        self.click_dock(2)
        self.check_open(False)
        # The menu of applications opens another program, which closes the overview.
        self.show()
        self.keyboard.press("meta")
        self.pause(0.6)
        self.keyboard.type("alac")
        self.pause(0.5)
        self.keyboard.press("enter")
        self.scene.wait_for_applications(3, 20)
        self.check_open(False)
        self.assertEqual(self.complaints(), [])

    def test_desktops(self):
        """Go to one, make, name, move and remove them. The windows of a removed one stay open."""
        windows = self.windows("red", "green")
        self.scene.in_window(windows["green"], "w.desktops = [workspace.desktops[1]]")
        self.show()
        self.assertIsNone(self.box(self.picture(), "green"))
        self.pointer.click(*TWO)
        wait_for(lambda: self.current() == "Área 2", "the second desktop")
        self.pause(0.5)
        self.assertTrue(self.is_open())
        picture = self.capture("overview-second-desktop")
        self.assertIsNone(self.box(picture, "red"))
        self.assertIsNotNone(self.box(picture, "green"))
        self.pointer.click(*NEW)
        wait_for(lambda: len(self.desktops()) == 3, "a new desktop")
        self.assertEqual(self.current(), "Área 2")
        self.pause()
        # There are three now, 108 pixels to the left. Its name is under it.
        self.pointer.click(540 + 108, 209)
        self.pause()
        self.keyboard.type("estudo")
        self.keyboard.press("enter")
        wait_for(lambda: self.desktops() == ["Área 1", "estudo", "Área 3"], "the new name")
        # Its menu, by keyboard: "Move to the left" is the third one, and Esc only closes the menu.
        self.keyboard.press("menu")
        self.pause(0.5)
        self.capture("overview-desktop-menu")
        self.keyboard.press("escape")
        self.pause()
        self.assertTrue(self.is_open())
        self.keyboard.press("menu")
        self.pause(0.5)
        for _ in range(2):
            self.keyboard.press("down")
        self.keyboard.press("enter")
        wait_for(lambda: self.desktops() == ["estudo", "Área 1", "Área 3"], "the new order")
        # It is the current one. The keyboard is still on it, and Delete removes it.
        self.pause(0.5)
        self.keyboard.press("delete")
        wait_for(lambda: self.desktops() == ["Área 1", "Área 3"], "one desktop less")
        self.assertEqual(self.ids(), set(windows.values()))
        self.pause()
        self.assertTrue(self.is_open())
        self.assertEqual(self.complaints(), [])

    def test_name_from_the_bar(self):
        """"Rename" in the menu of a desktop in the bar opens the overview with its name ready to change."""
        self.windows("red")
        self.pointer.click(1292, 25, button=RIGHT_BUTTON)
        self.pause(0.5)
        self.keyboard.press("down")
        self.keyboard.press("down")
        self.keyboard.press("enter")
        self.check_open()
        self.pause(0.4)
        self.keyboard.type("musica")
        self.keyboard.press("enter")
        wait_for(lambda: self.desktops() == ["Área 1", "musica"], "the new name")
        self.assertEqual(self.complaints(), [])

    def test_drag_to_a_desktop(self):
        """To another desktop, to a new one, or to nowhere."""
        windows = self.windows("red", "green", "blue")
        self.show()
        start = self.center("red")
        self.drag(start, TWO)
        self.capture("overview-drag")
        self.pointer.release()
        wait_for(lambda: self.desktop_of(windows["red"]) == ["Área 2"], "the window on the second desktop")
        self.pause(0.8)
        self.assertEqual(self.current(), "Área 1")
        self.assertTrue(self.is_open())
        self.assertIsNone(self.box(self.picture(), "red"))
        self.drag(self.center("green"), NEW)
        self.pointer.release()
        wait_for(lambda: len(self.desktops()) == 3 and self.desktop_of(windows["green"]) == ["Área 3"], "the window on a new desktop")
        self.pause(0.8)
        # Nowhere, on the desktop where it is, and given up over another one.
        place = self.box(self.picture(), "blue")
        for end, key in ((NOWHERE, None), ((432, 125), None), ((648, 125), "escape")):
            self.drag((place[0] + 50, place[1] + 50), end)
            self.assertNotEqual(self.box(self.picture(), "blue"), place)
            if key:
                self.keyboard.press(key)
                self.pause()
            self.pointer.release()
            self.pause(0.6)
            self.assertTrue(near(self.box(self.picture(), "blue"), place, 6))
            self.assertEqual(self.desktop_of(windows["blue"]), ["Área 1"])
        self.assertTrue(self.is_open())
        self.assertEqual(self.complaints(), [])

    def areas(self):
        return {window["id"]: window["area"] for window in self.scene.applications()}

    def settled_areas(self):
        """The places of the windows, once nothing moved for a while."""
        areas, since = None, time.monotonic()
        while time.monotonic() - since < 0.6:
            now = self.areas()
            if now != areas:
                areas, since = now, time.monotonic()
            time.sleep(0.05)
        return areas

    def moved_away(self):
        """Both to the same place, once their programs answered with the size."""
        areas = self.session.evaluate("workspace.windowList().filter(w => w.normalWindow).map(w => { const r = w.frameGeometry; "
                                      "w.frameGeometry = {x: 300, y: 200, width: 500, height: 300}; "
                                      "return [r.x, r.y, r.width, r.height]; })")
        return all(area == [300, 200, 500, 300] for area in areas)

    def test_arrangements(self):
        """As those of the menu of a window, and the overview closes."""
        windows = self.windows("red", "green")
        for tool in ("columns", "cascade", "grid"):
            # From the same start both times. For a second after an arrangement the script puts a window back that leaves its
            # place, so this insists.
            wait_for(self.moved_away, "the windows away from their places", 5, 0.3)
            self.show()
            self.pointer.click(TOOLS[tool], TOOLS_Y)
            self.check_open(False)
            by_overview = self.settled_areas()
            self.assertNotEqual(set(map(tuple, by_overview.values())), {(300, 200, 500, 300)})
            wait_for(self.moved_away, "the windows away from their places", 5, 0.3)
            subprocess.run(["busctl", f"--address={self.session.bus}", "call", "org.orla.Shell", "/org/orla/Shell",
                            "org.orla.Shell", "ArrangeWindows", "s", tool], check=True, capture_output=True, timeout=10)
            wait_for(lambda: self.areas() == by_overview, f"the same {tool}", 5)
        self.assertEqual(self.ids(), set(windows.values()))
        self.assertEqual(self.complaints(), [])

    def test_closes_all(self):
        """Each program is asked. One that has something to save stays, and the overview shows what is left."""
        windows = self.windows("red", "green")
        source = self.session.home / "Unsaved.qml"
        source.write_text("import QtQuick\nimport QtQuick.Window\nWindow { visible: true; width: 500; height: 300; title: 'Unsaved'\n"
                          "color: '#0000c8'; onClosing: close => { close.accepted = false; color = '#dc00a0' } }")
        unsaved = self.start_application("/usr/lib/qt6/bin/qml", source)
        self.scene.in_window(windows["green"], "w.desktops = [workspace.desktops[1]]")
        self.show()
        self.assertIsNotNone(self.box(self.picture(), "blue"))
        self.pointer.click(TOOLS["close"], TOOLS_Y)
        wait_for(lambda: windows["red"] not in self.ids(), "the window that closes")
        self.pause()
        self.assertTrue(self.is_open())
        picture = self.capture("overview-unsaved")
        # It was asked, which it tells by its color, and it is still there. The other desktop was left alone.
        self.assertIsNotNone(self.box(picture, "pink"))
        self.assertEqual(self.ids(), {unsaved, windows["green"]})
        self.pointer.click(*self.center("pink"))
        self.check_open(False)
        self.check_active(unsaved)
        self.scene.in_window(unsaved, "w.minimized = true")
        self.show()
        self.capture("overview-empty")
        self.keyboard.press("escape")
        self.check_open(False)

    def test_only_the_keyboard(self):
        """From one window to another, to another desktop, and Esc, which leaves everything as it was."""
        windows = self.windows("red", "green", "blue")
        self.show()
        self.keyboard.press("right")
        self.keyboard.press("left")
        self.keyboard.press("left")
        self.capture("overview-focus")
        self.keyboard.press("enter")
        self.check_open(False)
        self.check_active(windows["red"])
        self.show()
        self.keyboard.press("escape")
        self.check_open(False)
        self.check_active(windows["red"])
        # The same key closes it, and the keyboard returns too.
        self.show()
        self.keyboard.press("meta", "q")
        self.check_open(False)
        self.check_active(windows["red"])
        # A desktop with its number, while it is open.
        self.show()
        self.keyboard.press("meta", "2")
        wait_for(lambda: self.current() == "Área 2", "the second desktop")
        # Until it shows the other desktop.
        self.picture()
        self.assertTrue(self.is_open())
        self.keyboard.press("left")
        self.keyboard.press("enter")
        wait_for(lambda: self.current() == "Área 1", "the first desktop")
        self.keyboard.press("escape")
        self.check_open(False)
        self.assertEqual(self.complaints(), [])

    def test_changes_meanwhile(self):
        """Windows that open, close, change their size or their title while it is open."""
        windows = self.windows("red", "green")
        self.show()
        before = self.box(self.picture(), "red")
        # By another program, and not by the person: the overview stays.
        self.session.start("alacritty", "-o", f"colors.primary.background='#{bytes(COLORS['blue']).hex()}'", "-e", "sleep",
                           "600", private_home=True)
        self.scene.wait_for_applications(3, 20)
        self.pause(0.6)
        self.assertTrue(self.is_open())
        picture = self.capture("overview-new-window")
        self.assertIsNotNone(self.box(picture, "blue"))
        self.assertLess(self.box(picture, "red")[2], before[2])
        self.scene.in_window(windows["green"], "w.frameGeometry = {x: 200, y: 100, width: 300, height: 600}")
        self.pause(0.6)
        x, y, width, height = self.box(self.picture(), "green")
        self.assertGreater(height, width * 1.5)
        self.scene.in_window(windows["green"], "w.minimized = true")
        self.pause(0.6)
        self.assertIsNone(self.box(self.picture(), "green"))
        self.scene.in_window(windows["red"], "w.closeWindow()")
        self.scene.wait_for_applications(2)
        self.pause(0.6)
        self.assertIsNone(self.box(self.picture(), "red"))
        self.keyboard.press("escape")
        self.check_open(False)
        self.assertEqual(self.complaints(), [])

    def test_killed_shell(self):
        """The windows go back at once and can be used, also before the next shell is there."""
        windows = self.windows("red", "green", supervised=True)
        self.show()
        self.picture()
        process = Path(f"/proc/{self.scene.kill_shell()}")
        # With the sanitizers, it takes a while until nothing is left of it.
        wait_for(lambda: not process.exists(), "the end of the shell", 5, 0.02)
        start = time.monotonic()
        # Here there is only the wallpaper in the overview, and no other window at its place.
        wait_for(lambda: self.picture_now().pixel(200, 170) == COLORS["red"], "the window at its place", 3, 0.02)
        self.assertLess(time.monotonic() - start, 1)
        self.pointer.click(200, 400)
        self.check_active(windows["red"])
        self.scene.wait_for_surfaces()
        self.pause(1)
        self.assertFalse(self.is_open())
        self.show()
        self.assertIsNotNone(self.box(self.picture(), "green"))

    def picture_now(self):
        return screen.capture(self.session)

    def test_without_the_effect(self):
        """The reason is shown, and nothing opens in part."""
        self.open(plugins=None, without=("orla-overview",))
        window = self.start("red")
        self.scene.place(window, 150, 120, 700, 460)
        self.keyboard.press("meta", "q")
        self.pause(0.6)
        picture = self.capture("overview-unavailable")
        self.assertFalse(self.is_open())
        self.assertEqual(picture.pixel(500, 400), COLORS["red"])
        self.check_active(window)
        self.assertEqual(len([line for line in self.complaints() if "No overview" in line]), 1, self.complaints())

    def test_two_monitors(self):
        """Each one has its windows. One goes from the first to another desktop on the second."""
        self.open(outputs=2)
        names = self.session.evaluate("workspace.screens.map(s => s.name)")
        red, green = self.start("red"), self.start("green")
        self.scene.place(red, 150, 120, 700, 460)
        self.scene.place(green, 1440 + 300, 200, 700, 460)
        self.scene.in_window(red, "workspace.activeWindow = w")
        self.check_active(red)
        self.show()
        pictures = [self.capture(f"overview-monitor-{i + 1}", name) for i, name in enumerate(names)]
        found = [[self.box(picture, color) is not None for color in ("red", "green")] for picture in pictures]
        self.assertEqual(found, [[True, False], [False, True]])
        # The keyboard begins where the active window is.
        self.keyboard.press("enter")
        self.check_open(False)
        self.check_active(red)
        # On the second one, the tools are for its own windows.
        self.show()
        area = next(w["area"] for w in self.scene.applications() if w["id"] == red)
        self.pointer.click(1440 + TOOLS["cascade"], TOOLS_Y + 76)
        self.check_open(False)
        self.pause(0.6)
        areas = {w["id"]: w["area"] for w in self.scene.applications()}
        self.assertEqual(areas[red], area)
        self.assertGreaterEqual(areas[green][0], 1440)
        self.assertFalse(near(areas[green], (1740, 200, 700, 460)))
        self.show()
        self.drag(self.center("red", names[0]), (1300, 500), (1440 + 756, 130))
        self.capture("overview-between-monitors", names[1])
        self.pointer.release()
        wait_for(lambda: self.desktop_of(red) == ["Área 2"], "the window on the second desktop")
        self.assertEqual(self.complaints(), [])

    def test_full_screen(self):
        """A window that covers the bar and the dock is one more, and covers them again at the end."""
        windows = self.windows("red", "green")
        self.scene.in_window(windows["green"], "w.fullScreen = true")
        wait_for(lambda: self.picture_now().pixel(720, 880) == COLORS["green"], "a window over everything", 5)
        self.show()
        picture = self.capture("overview-full-screen")
        green, red = self.box(picture, "green"), self.box(picture, "red")
        self.assertLess(green[2], 900)
        self.assertGreater(green[2], red[2])
        self.pointer.click(*BUTTON)
        self.check_open(False)
        wait_for(lambda: self.picture_now().pixel(720, 880) == COLORS["green"], "a window over everything", 5)
        self.check_active(windows["green"])
        self.assertEqual(self.complaints(), [])

    def check_sheet(self, name, width, height, scale=1, output=None):
        """The windows are between the strip and the tools, whole and in the middle."""
        picture = self.capture(name, output)  # Only that of one monitor has its real pixels.
        boxes = [[value / scale for value in self.box(picture, color)] for color in ("red", "green")]
        for x, y, w, h in boxes:
            self.assertTrue(x > 20 and x + w < width - 20 and y > 190 and y + h < height - 90, (name, boxes))
        left, right = boxes[0][0], width - boxes[1][0] - boxes[1][2]
        self.assertLess(abs(left - right), 80, (name, boxes))
        return picture

    def test_styles(self):
        """With the bar and the dock of each style, also the one that hides."""
        self.windows("red", "green")
        for style in STYLES:
            self.scene.set_style(style)
            self.pause(1)
            self.show()
            self.check_sheet(f"overview-{style}", *self.size)
            self.keyboard.press("escape")
            self.check_open(False)
        self.assertEqual(self.complaints(), [])

    def check_size(self, size):
        self.windows("red", "green", size=size)
        self.show()
        self.check_sheet(f"overview-{size[0]}x{size[1]}", *size)
        self.assertEqual(self.complaints(), [])

    def test_1280x800(self):
        self.check_size((1280, 800))

    def test_1920x1080(self):
        self.check_size((1920, 1080))

    def test_2560x1080(self):
        self.check_size((2560, 1080))

    def test_scales(self):
        """The pictures of the windows and the pointer agree in every scale."""
        self.size = 2880, 1800
        windows = self.windows("red", "green", size=self.size)
        [name] = self.session.evaluate("workspace.screens.map(s => s.name)")
        for scale in (1, 1.25, 1.5, 2):
            with self.subTest(scale=scale):
                kscreen.configure(self.session, f"output.{name}.scale.{scale}")
                self.size = 2880 / scale, 1800 / scale
                wait_for(lambda: near(self.session.evaluate("(s => [s.width, s.height])(workspace.screens[0].geometry)"), self.size),
                         f"the scale {scale}")
                self.pause(1)
                for i, window in enumerate(windows.values()):
                    self.scene.place(window, 150 + 130 * i, 120 + 60 * i, 700, 460)
                self.show()
                self.check_sheet(f"overview-scale-{scale}", *self.size, scale, name)
                self.pointer.click(*self.center("red"))
                self.check_open(False)
                self.check_active(windows["red"])
                self.scene.in_window(windows["green"], "workspace.activeWindow = w")
                # Qt complains about a picture that was asked for in the scale before.
                self.pause(0.5)
        self.assertEqual(self.complaints(), [])

    def test_appearances(self):
        """Dark, solid, in high contrast, with large text and with motion."""
        self.windows("red", "green")
        for name, values in (("dark", {"Theme": "dark"}), ("solid", {"Theme": "light", "Glass": 0}),
                             ("contrast", {"HighContrast": True}), ("large", {"HighContrast": False, "TextScale": 135}),
                             ("motion", {"TextScale": 100, "Glass": 62, "Motion": True})):
            self.scene.change("Appearance", **values)
            self.pause(0.8)
            self.show()
            self.pause(0.5)
            self.check_sheet(f"overview-{name}", *self.size)
            self.keyboard.press("escape")
            self.check_open(False)
            self.pause(0.5)
        self.assertEqual(self.complaints(), [])


if __name__ == "__main__":
    unittest.main()

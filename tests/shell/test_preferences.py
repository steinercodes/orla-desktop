"""Spec 0014, R2 and R5: what each preference changes in an open session. The settings only write them."""

import os
import time
import unittest
from unittest import mock

from placed_windows import LEFT, PlacedWindows
from shell_scene import BUILD, near, wait_for
import screen

BASE = (15, 48, 56)  # Behind the wallpaper: #0f3038.
SHADE = (4, 22, 27)  # Over it: #04161b.
# Of the preferences that the file of the tests does not have.
DEFAULTS = {"Accent": "mare", "TextScale": 100, "Glass": 62, "HighContrast": False, "Theme": "light", "Font": "onest",
            "BarMenus": True, "BarDate": True, "BarDesktops": True, "Clock": True, "Seconds": False, "Hours24": True,
            "Wallpaper": "orla"}


def close(color, expected, distance=3):
    return all(abs(a - b) <= distance for a, b in zip(color, expected))


def zone_where_it_is(hour, minute, second):
    """The name of a time zone where the clock shows this now, with seconds: time crosses the hour for real."""
    now = time.gmtime()
    behind = (now.tm_hour * 3600 + now.tm_min * 60 + now.tm_sec) - (hour * 3600 + minute * 60 + second)
    behind = (behind + 43200) % 86400 - 43200
    sign, behind = "-" if behind < 0 else "", abs(behind)
    return f"ORL{sign}{behind // 3600}:{behind // 60 % 60:02}:{behind % 60:02}"


# Each of these with another value. The behaviors have their own tests.
SEEN = {
    "Appearance": {"Accent": "coral", "TextScale": 125, "Glass": 0, "HighContrast": True, "Theme": "dark", "Font": "mono",
                   "WindowRadius": 0},
    "Desktop": {"BarPosition": "off", "DockPosition": "left", "DockAlignment": "end",
                "BarStyle": "full", "BarMenus": False, "BarDate": False, "BarDesktops": False, "Clock": False, "Seconds": True,
                "Hours24": False, "DockSize": 64, "DockStyle": "edge", "DockLabels": True, "ButtonSide": "left",
                "ButtonStyle": "discs", "TitleAlignment": "center", "Wallpaper": "serra"},
}


class PreferencesTest(PlacedWindows):
    def roughness(self, picture, x, y, width, height):
        """How much each pixel differs from the next one."""
        rows = [picture.row(x, line, width) for line in range(y, y + height)]
        return sum(abs(row[i] - row[i + 3]) for row in rows for i in range(len(row) - 3)) / (width * height * 3)

    def test_each_one_is_seen(self):
        """In less than a second, and the first value gives the same picture again (R2)."""
        with mock.patch.dict(os.environ, TZ=zone_where_it_is(14, 5, 1)):  # Almost a minute without another time in the bar.
            scene = self.open(appearance={"Motion": False})
            window = self.start_application("alacritty", "-e", "sleep", "600")
        scene.place(window, 300, 200, 700, 500)
        before = dict(line.split("=", 1) for line in scene.preferences.read_text().splitlines() if "=" in line)
        first = self.capture("each-first")
        for group, values in SEEN.items():
            for name, value in values.items():
                with self.subTest(preference=name):
                    self.assertTrue(first.same_as(screen.capture(self.session)), "The last one did not go back")
                    started = time.monotonic()
                    scene.change(group, **{name: value})
                    wait_for(lambda: not first.same_as(screen.capture(self.session)), f"another {name}", 3, 0.02)
                    self.assertLess(time.monotonic() - started, 1)
                    self.capture(f"each-{name}")
                    scene.change(group, **{name: before.get(name, DEFAULTS.get(name))})
                    wait_for(lambda: first.same_as(screen.capture(self.session)), f"the first {name}", 3, 0.02)
        self.assertEqual(self.complaints(), [])

    def test_names_need_a_horizontal_dock(self):
        """At the sides the dock keeps its icons, so that it does not cover the windows, and the preference stays."""
        scene = self.open(appearance={"Motion": False}, desktop={"DockPosition": "right", "Clock": False})
        window = self.start_application("alacritty", "-e", "sleep", "600")
        scene.place(window, 300, 200, 700, 500)
        icons = self.capture("names-icons")
        scene.change("Desktop", DockLabels=True)
        self.pause(0.6)
        self.assertTrue(icons.same_as(self.capture("names-right")))
        scene.change("Desktop", DockPosition="bottom")
        self.pause(0.6)
        names = self.capture("names-bottom")
        scene.change("Desktop", DockLabels=False)
        wait_for(lambda: not names.same_as(screen.capture(self.session)), "the icons at the bottom", 3)
        self.assertEqual(self.complaints(), [])

    def goes_left(self, window):
        self.keyboard.press("escape")
        self.scene.place(window, 300, 200, 500, 300)
        self.drop(window, 3, 450)
        self.pause(0.5)
        return near(self.area(window), self.zone("ilhas", LEFT))

    def test_windows_that_go_nowhere(self):
        """Without the snap a window stays where it is left, and without the suggestion nothing is offered (R2)."""
        first, second = self.open_windows(2, desktop={"WindowsSnap": False})
        self.drop(first, 3, 450)
        self.pause(0.5)
        self.assertTrue(near(self.area(first)[2:], [500, 300]), self.area(first))
        surfaces = len(self.scene.surfaces())
        for suggests in (False, True):
            self.scene.change("Desktop", WindowsSnap=True, WindowsSuggest=suggests)
            # Until the script of the windows knows it.
            wait_for(lambda: self.goes_left(first) and (len(self.scene.surfaces()) > surfaces) == suggests,
                     f"its place, {'with' if suggests else 'without'} the suggestion", 15)
        self.keyboard.press("escape")
        # A new window takes all the place, and one that was already open stays.
        area = self.area(second)
        self.scene.change("Desktop", WindowsMaximize=True)
        self.pause(0.5)
        third = self.start_application()
        self.check_area(third, self.zone("ilhas", (0, 0, 1, 1)))
        self.assertTrue(near(self.area(second), area))
        self.assertEqual(self.complaints(), [])

    def test_wallpaper(self):
        scene = self.open(size=(1600, 900), desktop={"Clock": False})
        free = (60, 200, 1480, 500)  # Neither the bar nor the dock.
        cover = self.capture("wallpaper-cover")
        scene.change("Desktop", WallpaperFit="contain")
        # The pictures are 16:10, so a 16:9 screen has a strip of 80 pixels at each side.
        contain = self.capture("wallpaper-contain")
        for x in (2, 76, 1523, 1597):
            self.assertTrue(close(contain.pixel(x, 450), BASE), contain.pixel(x, 450))
        self.assertFalse(close(contain.pixel(84, 450), BASE))
        scene.change("Desktop", WallpaperFit="center")
        center = self.capture("wallpaper-center")
        for x in (2, 197, 1402):
            self.assertTrue(close(center.pixel(x, 450), BASE), center.pixel(x, 450))
        self.assertFalse(close(center.pixel(203, 450), BASE))
        scene.change("Desktop", WallpaperFit="tile")
        tile = self.capture("wallpaper-tile")
        for x in (300, 377, 512, 640):
            self.assertTrue(close(tile.pixel(x, 450), tile.pixel(x + 420, 450), 6), x)
        # One of them is in the middle of the screen, as in a browser.
        self.assertGreater(max(abs(a - b) for a, b in zip(tile.pixel(588, 450), tile.pixel(592, 450))), 8)
        scene.change("Desktop", WallpaperFit="cover", WallpaperBlur=40)
        blurred = self.capture("wallpaper-blur")
        self.assertLess(self.roughness(blurred, *free), self.roughness(cover, *free) / 3)
        self.assertTrue(close(blurred.mean(*free), cover.mean(*free), 8))
        scene.change("Desktop", WallpaperBlur=0, WallpaperDim=70)
        dimmed = self.capture("wallpaper-dim")
        for x, y in ((100, 300), (800, 450), (1500, 600)):
            expected = [before * .3 + shade * .7 for before, shade in zip(cover.pixel(x, y), SHADE)]
            self.assertTrue(close(dimmed.pixel(x, y), expected), (dimmed.pixel(x, y), expected))
        scene.change("Desktop", WallpaperDim=0)
        wait_for(lambda: self.capture("wallpaper-again").crop(*free).same_as(cover.crop(*free)), "the first wallpaper again", 5)
        self.assertEqual(self.complaints(), [])

    def test_wallpaper_of_each_desktop(self):
        scene = self.open(desktop={"Clock": False})
        first, second = self.session.evaluate("workspace.desktops.map(d => d.id)")
        spot = (200, 300, 60, 60)
        shared = self.capture("desktop-shared").mean(*spot)
        scene.change("Desktop", DesktopWallpapers=f"{second}:serra", WallpaperPerDesktop=True)
        self.pause()
        self.assertTrue(close(self.capture("desktop-first").mean(*spot), shared))
        self.session.evaluate("workspace.currentDesktop = workspace.desktops[1], 1")
        wait_for(lambda: not close(screen.capture(self.session).mean(*spot), shared, 12), "the other wallpaper")
        other = self.capture("desktop-second").mean(*spot)
        scene.change("Desktop", Wallpaper="serra", WallpaperPerDesktop=False)
        self.assertTrue(close(self.capture("desktop-same").mean(*spot), other))
        self.assertEqual(self.complaints(), [])

    def test_theme_by_the_hour(self):
        """At 18:00 the shell, the frames of KWin and the settings become dark, without anybody touching them."""
        with mock.patch.dict(os.environ, TZ=zone_where_it_is(17, 59, 35)):
            scene = self.open(appearance={"Theme": "time", "Glass": 0})
            window = self.start_application()
            settings = self.start_application(BUILD / "bin/orla-settings", "look")
        scene.place(settings, 700, 100, 700, 700)
        scene.place(window, 300, 200, 700, 500)
        light = screen.capture(self.session)
        x, y, _, height = self.reference()["islands"][0]
        title, island, page = (640, 206), (int(x) + 5, int(y + height / 2)), (1380, 180)
        for spot in (title, island, page):
            self.assertGreater(sum(light.pixel(*spot)), 600)
        self.assertNotEqual(self.session.evaluate("new Date().getHours()"), 18, "The session took too long to open")
        wait_for(lambda: sum(screen.capture(self.session).pixel(*title)) < 200, "the dark frame", 40)
        wait_for(lambda: sum(screen.capture(self.session).pixel(*island)) < 200, "the dark bar", 5)
        wait_for(lambda: sum(screen.capture(self.session).pixel(*page)) < 200, "the dark settings", 5)
        self.capture("theme-by-the-hour")
        self.assertEqual(self.complaints(), [])

    def test_large_pointer(self):
        scene = self.open()
        self.pointer.move(700, 300)

        def size():
            without, with_it = (screen.capture(self.session, pointer=pointer) for pointer in (False, True))
            rows = [y for y in range(260, 380) if without.row(660, y, 100) != with_it.row(660, y, 100)]
            return max(rows) - min(rows) + 1 if rows else 0
        self.capture("pointer")
        before = size()
        self.assertGreater(before, 10)
        for big, expected in ((True, 2 * before), (False, before)):
            scene.change("Appearance", BigPointer=big)
            wait_for(lambda: (self.pointer.move(700, 300), near([size()], [expected], 4))[1], f"a pointer of {expected}", 5)
        self.assertEqual(self.complaints(), [])

    def test_fonts(self):
        """The titles of windows and the bar change to the chosen font."""
        scene = self.open(appearance={"Glass": 0})
        window = self.start_application()
        scene.place(window, 300, 200, 700, 500)
        seen = {}
        for font in ("onest", "system", "serif", "mono"):
            scene.change("Appearance", Font=font)
            self.pause()
            picture = self.capture(f"font-{font}")
            seen[font] = (picture.crop(340, 204, 300, 34).data, picture.crop(0, 0, 1440, 50).data)
        for part in (0, 1):
            self.assertEqual(len({parts[part] for parts in seen.values()}), 4)
        self.assertEqual(self.complaints(), [])


if __name__ == "__main__":
    unittest.main(verbosity=2)

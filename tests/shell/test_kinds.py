"""The acceptance of stage 4: programs of Qt, GTK and X11 in the same session, ten windows, places and the overview."""

import time
import unittest

from placed_windows import LEFT, RIGHT, PlacedWindows
from shell_scene import near, screen, wait_for

GTK = """import gi, sys
gi.require_version("Gtk", "4.0")
from gi.repository import Gdk, Gtk
style = Gtk.CssProvider()
style.load_from_string("window { background: %s; }" % sys.argv[1])
def activate(app):
    Gtk.StyleContext.add_provider_for_display(Gdk.Display.get_default(), style, 800)
    window = Gtk.ApplicationWindow(application=app, title="GTK", default_width=600, default_height=400)
    window.present()
app = Gtk.Application(application_id="org.example.Kind%s" % sys.argv[2])
app.connect("activate", activate)
app.run()
"""
QT = ("import QtQuick\nimport QtQuick.Window\nWindow {{ visible: true; width: 600; height: 400; title: 'Qt'; color: '{}' }}")


class KindsTest(PlacedWindows):
    # Of each kind, the colors of its windows.
    colors = {"wayland": ("#c80000", "#c84000", "#c80040"), "x11": ("#008c00", "#308c00", "#008c30"),
              "qt": ("#0000c8", "#3000c8"), "gtk": ("#c8a000", "#c8c800")}

    def start_kind(self, kind, color):
        number = color[1:]
        terminal = ("alacritty", "-o", f"colors.primary.background='{color}'", "-e", "sleep", "600")
        if kind == "wayland":
            return self.start_application(*terminal)
        if kind == "x11":
            return self.start_application("env", "-u", "WAYLAND_DISPLAY", "WINIT_UNIX_BACKEND=x11", *terminal)
        source = self.session.home / f"window-{number}"
        source.write_text(QT.format(color) if kind == "qt" else GTK)
        return self.start_application(*(("/usr/lib/qt6/bin/qml", source) if kind == "qt" else
                                        ("python3", source, color, number)))

    def start_drawn(self, kind, color):
        """Each window as it opens, over the others. In very rare cases a terminal in Xwayland never draws anything, also
        in KWin without Orla, and this is about what happens to those that do."""
        for _ in range(2):
            window = self.start_kind(kind, color)
            try:
                wait_for(lambda: len(self.shows(self.capture("kinds-opening"), color)) > 100, "a drawn window", 8)
                return window
            except AssertionError:
                print(f"{kind} {color} drew nothing")
                count = len(self.scene.applications())
                self.scene.in_window(window, "w.closeWindow()")
                self.scene.wait_for_applications(count - 1)
        self.fail(f"{kind} {color} never drew anything")

    def kind_of(self, window):
        """Whether KWin has it as a window of X11, which has no Wayland surface of its own."""
        return self.session.window("{" + window.strip("{}") + "}")

    @staticmethod
    def shows(picture, color):
        wanted = tuple(bytes.fromhex(color[1:]))
        return [(x, y) for y in range(180, 780, 5) for x in range(0, picture.width, 5) if picture.pixel(x, y) == wanted]

    def test_ten_windows(self):
        scene = self.open(xwayland=True)
        windows = {color: self.start_drawn(kind, color) for kind, colors in self.colors.items() for color in colors}
        self.assertEqual(len(scene.applications()), 10)
        # Each kind takes the places of Orla, by keyboard, and goes back.
        for kind, (color, *_) in self.colors.items():
            with self.subTest(kind=kind):
                window = windows[color]
                scene.in_window(window, "workspace.activeWindow = w")
                self.check_active(window)
                before = self.area(window)
                self.keyboard.press("meta", "left")
                self.check_area(window, self.zone("ilhas", LEFT))
                self.keyboard.press("meta", "right")
                self.check_area(window, self.zone("ilhas", RIGHT))
                self.keyboard.press("meta", "up")
                self.check_area(window, self.reference()["area"])
                self.keyboard.press("meta", "down")
                self.check_area(window, before, "its place before")
        # All of them in the overview, live, and each click goes to the right one.
        self.keyboard.press("meta", "q")
        time.sleep(1)
        # A window that is slow to draw may come a little later than the others.
        deadline = time.monotonic() + 15
        while True:
            picture = self.capture("kinds-overview")
            seen = {color: self.shows(picture, color) for color in windows}
            missing = [color for color, points in seen.items() if len(points) <= 100]
            if not missing or time.monotonic() > deadline:
                break
            time.sleep(0.5)
        self.assertEqual(missing, [])
        middles = {color: points[len(points) // 2] for color, points in seen.items()}
        for kind, (color, *_) in self.colors.items():
            with self.subTest(kind=kind):
                if not self.is_overview_open():
                    self.keyboard.press("meta", "q")
                    time.sleep(0.6)
                self.pointer.click(*middles[color])
                self.check_active(windows[color])
                # The order by age does not change, so the middles stay the same.
        self.capture("kinds-desktop")
        # The arrangement takes the ten, and closing asks each of them.
        self.keyboard.press("meta", "q")
        time.sleep(0.6)
        self.pointer.click(540, 790)
        time.sleep(1)
        areas = [self.area(window) for window in windows.values()]
        self.assertEqual(len({tuple(area) for area in areas}), 10, areas)
        self.capture("kinds-grid")
        self.keyboard.press("meta", "q")
        time.sleep(0.6)
        self.pointer.click(893, 790)
        scene.wait_for_applications(0)
        self.assertEqual(self.complaints(), [])

    def is_overview_open(self):
        return any(w["layer"] == 3 and near(w["area"][2:], self.size) for w in self.scene.surfaces())


if __name__ == "__main__":
    unittest.main()

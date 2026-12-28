"""Spec 0013, R1, R2 and R4: the frame of windows, in KWin and with the input of a person."""

from pathlib import Path
import tempfile
import unittest

from shell_scene import BUILD, OUTPUT, RIGHT_BUTTON, ROOT, STYLES, ShellTest, near, wait_for
import screen

# Where the approved pictures have the window, which is 920 x 580 in all of them.
PICTURES = {"ilhas": ("18-estilo-ilhas", 200, 103), "horizonte": ("19-estilo-horizonte", 200, 93),
            "leme": ("20-estilo-leme", 229, 138), "farol": ("21-estilo-farol", 200, 120),
            "cais": ("22-estilo-cais", 200, 96), "estibordo": ("23-estilo-estibordo", 163, 142)}
SIZE = 920, 580
TITLE = 42
# Middle of the buttons from the side of the window: close, minimize and maximize on the left, the opposite on the right.
MIDDLES = {"capsule": {"left": (24, 56, 88), "right": (88, 56, 24)}, "flat": {"right": (110, 66, 22)},
           "discs": {"left": (21, 46, 71)}}
# Where the buttons are all drawn.
AREAS = {"capsule": 105, "flat": 132, "discs": 85}


def difference(first, second):
    """Mean of all pixels and colors, of 255."""
    return sum(abs(a - b) for a, b in zip(first.data, second.data)) / len(first.data)


class FrameTest(ShellTest):
    def buttons(self, style, area):
        """The middle of each button on the screen, by name."""
        values = STYLES[style]
        places = MIDDLES[values["ctlStyle"]][values["ctl"]]
        names = ("close", "minimize", "maximize") if values["ctl"] == "left" else ("minimize", "maximize", "close")
        x, y, width, _ = area
        return {name: (x + place if values["ctl"] == "left" else x + width - place, y + TITLE / 2)
                for name, place in zip(names, places)}

    def state(self, window):
        return self.session.evaluate(f"workspace.windowList().filter(w => String(w.internalId) === '{window}')"
                                     ".map(w => [w.minimized, w.maximizeMode])")

    def test_matches_the_approved_pictures(self):
        scene = self.open()
        window = self.start_application("alacritty", "--title", "Arquivos")
        for style, (name, x, y) in PICTURES.items():
            with self.subTest(style=style):
                scene.set_style(style)
                scene.place(window, x, y, *SIZE)
                self.pointer.move(1300, 860)
                found = self.capture(f"frame-{style}")
                approved = screen.Image.load(ROOT / f"referencias/{name}.jpg")
                left = STYLES[style]["ctl"] == "left"
                wide = AREAS[STYLES[style]["ctlStyle"]]
                parts = {"buttons": (x if left else x + SIZE[0] - wide, y - 4, wide, TITLE),
                         "corner": (x - 4, y - 4, 16, 16)}  # Without the icon.
                # From the first letter on: the icon of the application is another one.
                if STYLES[style]["titleAlign"] == "left":
                    parts["title"] = (x + 43 + (wide + 1 if left else 0), y + 6, 64, 30)
                else:
                    parts["title"] = (x + SIZE[0] // 2 - 100 + (0 if not left else 100), y + 6, 100, 30)
                for part, area in parts.items():
                    off = difference(found.crop(*area), approved.crop(*area))
                    self.assertLess(off, 3.5, f"{part} of {style}")
        self.assertEqual(self.complaints(), [])

    def test_buttons_work_in_every_style(self):
        scene = self.open()
        window = self.start_application()
        area = 300, 200, 600, 400
        for style in STYLES:
            with self.subTest(style=style):
                scene.set_style(style)
                scene.place(window, *area)
                buttons = self.buttons(style, area)
                self.pointer.click(*buttons["maximize"])
                wait_for(lambda: self.state(window) == [[False, 3]], "the window maximized", 5)
                whole = scene.applications()[0]["area"]
                self.assertTrue(near(whole, self.reference(style)["area"]))
                self.pointer.click(*self.buttons(style, whole)["maximize"])
                wait_for(lambda: self.state(window) == [[False, 0]], "the window as before", 5)
                scene.place(window, *area)
                self.pointer.click(*buttons["minimize"])
                wait_for(lambda: self.state(window) == [[True, 0]], "the window minimized", 5)
                scene.in_window(window, "w.minimized = false; workspace.activeWindow = w")
                self.check_active(window)
        # Every style closes, and the last one is on the left.
        for style in STYLES:
            with self.subTest(closes=style):
                scene.set_style(style)
                scene.place(window, *area)
                self.pointer.click(*self.buttons(style, area)["close"])
                scene.wait_for_applications(0)
                window = self.start_application()
        self.assertEqual(self.complaints(), [])

    def test_follows_the_appearance_at_once(self):
        scene = self.open()
        window = self.start_application()
        scene.place(window, 200, 103, *SIZE)
        self.pointer.move(1300, 860)
        frame = 500, 110, 200, 20  # Between the title and the buttons.
        light = self.capture("frame-light").mean(*frame)
        scene.change("Appearance", Theme="dark")
        wait_for(lambda: self.capture("frame-dark").mean(*frame)[0] < light[0] - 60, "a dark frame", 5)
        scene.change("Appearance", Theme="light", HighContrast=True)
        wait_for(lambda: near(self.capture("frame-contrast").mean(*frame), (0xe8, 0xf0, 0xf0)), "a frame without glass", 5)
        scene.change("Appearance", HighContrast=False, Glass=0)
        wait_for(lambda: near(self.capture("frame-solid").mean(*frame), (0xe6, 0xee, 0xee)), "a solid frame", 5)
        # Wider and narrower corners show less and more of the frame at the very corner of the window.
        corner = 200, 103, 6, 6
        scene.change("Appearance", WindowRadius=0)
        wait_for(lambda: near(self.capture("frame-square").crop(*corner).pixel(3, 3), (0xe6, 0xee, 0xee)), "square corners", 5)
        scene.change("Appearance", WindowRadius=24)
        wait_for(lambda: self.capture("frame-round").crop(*corner).pixel(3, 3)[0] < 100, "round corners", 5)
        self.assertEqual([w["id"] for w in scene.applications()], [window])
        self.assertEqual(self.complaints(), [])

    def test_pointer_lights_the_buttons(self):
        scene = self.open()
        window = self.start_application()
        area = 300, 200, 600, 400
        for style, name, lit in (("ilhas", "close", (0xb5, 0x37, 0x2a)), ("cais", "close", (0xb5, 0x37, 0x2a)),
                                 ("leme", "close", (0x0b, 0x74, 0x80)), ("ilhas", "minimize", None)):
            with self.subTest(style=style, button=name):
                scene.set_style(style)
                scene.place(window, *area)
                x, y = (round(n) for n in self.buttons(style, area)[name])
                self.pointer.move(1300, 860)
                before = self.capture("frame-button").crop(x - 8, y - 8, 16, 16)
                self.pointer.move(x, y)
                self.pause(0.5)
                after = self.capture(f"frame-{style}-{name}").crop(x - 8, y - 8, 16, 16)
                self.assertGreater(difference(before, after), 5)
                if lit:
                    # Beside the symbol.
                    self.assertTrue(near(after.pixel(8, 1), lit, 2), after.pixel(8, 1))
        self.assertEqual(self.complaints(), [])

    def check_window_without(self, **missing):
        """It opens, can be moved by its title, has the menu of KWin and closes."""
        scene = self.open(**missing)
        window = self.start_application()
        scene.place(window, 300, 200, 600, 400)
        self.pointer.drag((450, 215), (550, 265))
        wait_for(lambda: near(scene.applications()[0]["area"][:2], [400, 250], 2), "the window in its new place", 5)
        # It lies over the dark content, and closes with Escape.
        inside = 640, 330, 100, 40
        without = self.capture("frame-no-menu").mean(*inside)
        self.pointer.click(600, 262, button=RIGHT_BUTTON)
        wait_for(lambda: self.capture("frame-menu").mean(*inside)[0] > 180, "the menu of KWin", 5)
        self.keyboard.press("escape")
        wait_for(lambda: near(self.capture("frame-no-menu").mean(*inside), without, 5), "no menu", 5)
        self.check_active(window)
        self.keyboard.press("alt", "f4")
        scene.wait_for_applications(0)
        return scene

    def test_without_the_plugins(self):
        """As after an update of KWin, when they were not built again."""
        self.check_window_without(plugins=None, without=("orla-corners", "orla-overview", "org.orla.decoration"))

    def test_without_the_corners(self):
        """The frame alone. The content has its square corners back, and the rest goes on."""
        OUTPUT.mkdir(parents=True, exist_ok=True)
        directory = tempfile.TemporaryDirectory(dir=OUTPUT)  # Plugins only come from the project.
        self.addCleanup(directory.cleanup)
        (Path(directory.name) / "org.kde.kdecoration3").symlink_to(BUILD / "plugins/org.kde.kdecoration3")
        scene = self.open(plugins=directory.name, without=("orla-corners",))
        window = self.start_application()
        scene.place(window, 300, 200, 600, 400)
        picture = self.capture("frame-no-corners")
        self.assertLess(sum(picture.pixel(307, 243)), 150)  # Dark, where the rounded corner would show the frame.
        self.pointer.click(872, 221)
        scene.wait_for_applications(0)

    def test_without_the_script(self):
        self.check_window_without(data=None, without=("orla-windows",))


if __name__ == "__main__":
    unittest.main()

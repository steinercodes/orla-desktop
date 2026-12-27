#!/usr/bin/env python3
"""Spec 0033: the gallery in a real session: opened from the files, with pictures that come from them, and with one of them
as the wallpaper. The home is only of the test."""

import json
import re
import unittest

from files_scene import FilesScene
from shell_scene import BUILD, RIGHT_BUTTON, ROOT, wait_for
import picture_samples

NAME = "orla-gallery"
WHERE = json.loads((ROOT / "tests/visual/reference/gallery.json").read_text())
PLACE, SIZE = (300, 100), (920, 610)
CELLS = [picture["place"] for picture in WHERE["grid"]["pictures"]]
# Far from the windows and from the surfaces of the shell: the sky and the sand of a picture that fills the screen.
SKY, SAND = (30, 380), (60, 840)


def near(color, wanted, distance=6):
    return all(abs(one - 255 * other) <= distance for one, other in zip(color, wanted))


class GalleryTest(FilesScene):
    def prepare(self, session):
        super().prepare(session)
        for name in ("Praia 9", "Praia 10"):
            picture_samples.png(self.home / f"Downloads/{name}.png", 1600, 1000, picture_samples.PALETTES[name])

    def gallery(self):
        return [window for window in self.scene.windows() if window["name"] == NAME]

    def start_gallery(self, *files):
        self.session.start("env", "LANGUAGE=pt_BR", BUILD / "bin/orla-gallery", *files, private_home=True, stderr=self.scene.log)

    def window(self, title="Galeria"):
        window = wait_for(lambda: next((w for w in self.gallery() if w["title"] == title), None), title, 20)
        self.scene.place(window["id"], *PLACE, *SIZE)
        self.check_active(window["id"])
        self.pause(0.6)
        return window

    def button(self, state, name):
        x, y, width, height = next(place for text, place in WHERE[state]["buttons"] if text == name)
        return PLACE[0] + x + width / 2, PLACE[1] + y + height / 2

    def cell(self, number):
        x, y, width, _ = CELLS[number]
        return PLACE[0] + x + width / 2, PLACE[1] + y + 40

    def stored(self, key):
        found = re.search(rf"^{key}=(.*)$", self.scene.preferences.read_text(), re.MULTILINE)
        return found and found[1]

    def test_from_the_files(self):
        """A picture opens in it, with those around it. It is one window, also when another picture is asked for (R8)."""
        self.open_files(size=(1920, 1080))
        files = self.show("Downloads", (20, 60))
        self.pointer.click(*self.tile(files, 2), times=2)
        window = wait_for(lambda: next(iter(self.gallery()), None), "the gallery", 20)
        wait_for(lambda: self.gallery()[0]["title"] == "Praia 10", "the picture that was opened")
        self.check_active(window["id"])
        self.pause(0.5)
        self.keyboard.press("left")
        wait_for(lambda: self.gallery()[0]["title"] == "Praia 9", "the one before it in the folder")
        self.scene.in_window(files, "workspace.activeWindow = w")
        self.check_active(files)
        self.scene.place(window["id"], 980, 60, 920, 610)
        self.pointer.click(*self.tile(files, 2), times=2)
        wait_for(lambda: self.gallery()[0]["title"] == "Praia 10", "the other picture in the same window")
        self.assertEqual(len(self.gallery()), 1)
        self.check_active(window["id"])
        # And back to where it is.
        self.pause(0.5)
        self.keyboard.press("menu")
        self.pause(0.5)
        self.capture("gallery-view-menu")
        # The first one is chosen by the key that opened it.
        for _ in range(4):
            self.keyboard.press("down")
            self.pause(0.1)
        self.keyboard.press("enter")
        self.check_active(files)
        wait_for(lambda: len(self.files()) == 1 and self.files()[0]["title"] == "Downloads", "the folder")
        self.pause(0.5)
        self.capture("gallery-shown")
        self.assertEqual(self.complaints(), [])

    def test_import(self):
        """With the window that chooses files, and dropped from the files (R3). The ones that were there stay there."""
        self.open_files(size=(1920, 1080))
        self.start_gallery()
        self.window()
        self.pointer.click(*self.button("grid", "Importar"))
        chooser = wait_for(lambda: next((w for w in self.gallery() if w["title"] == "Importar imagens"), None), "the chooser", 20)
        self.check_active(chooser["id"])
        self.pause(0.6)
        self.capture("gallery-import")
        self.keyboard.press("p")
        self.pause(0.3)
        self.keyboard.press("enter")
        wait_for(lambda: len(self.gallery()) == 1, "the chooser closed")
        self.wait_for_file("Imagens/Praia 9.png")
        self.assertTrue((self.home / "Downloads/Praia 9.png").exists())

        files = self.show("Downloads", (980, 420))
        self.carry(self.tile(files, 2), self.cell(4))
        self.wait_for_file("Imagens/Praia 10.png")
        self.assertTrue((self.home / "Downloads/Praia 10.png").exists())
        self.pause(0.5)
        self.capture("gallery-imported")
        self.assertEqual(self.complaints(), [])

    def test_wallpaper(self):
        """One of the person on the desktop, from the gallery and from the files. The original may go away (R6)."""
        self.open_files(supervised=True)
        self.start_gallery(str(self.home / "Downloads/Praia 9.png"))
        window = self.window("Praia 9")
        self.pointer.click(*self.button("view", "Usar como papel de parede"))
        wait_for(lambda: (self.stored("Wallpaper") or "").startswith("own-"), "the copy as the wallpaper")
        name = self.stored("Wallpaper")
        copy = self.data / f"orla/wallpapers/{name}.jpg"
        self.assertTrue(copy.exists())
        self.pause(1)
        picture = self.capture("gallery-wallpaper")
        sky, _, sand = picture_samples.PALETTES["Praia 9"]
        self.assertTrue(near(picture.pixel(*SKY), sky), picture.pixel(*SKY))
        self.assertTrue(near(picture.pixel(*SAND), sand), picture.pixel(*SAND))
        # It does not depend on the original, nor on the program that chose it.
        (self.home / "Downloads/Praia 9.png").unlink()
        self.scene.in_window(window["id"], "w.closeWindow()")
        wait_for(lambda: not self.gallery(), "no window")
        old = self.scene.kill_shell()
        wait_for(lambda: self.scene.shell_pid() not in (None, old), "another shell")
        self.scene.wait_for_surfaces()
        self.pause(1)
        self.assertTrue(near(self.capture("gallery-wallpaper-again").pixel(*SKY), sky))

        # From the menu of the files, and each desktop with its own.
        self.scene.change("Desktop", WallpaperPerDesktop=True)
        self.session.evaluate("workspace.currentDesktop = workspace.desktops[1], 1")
        self.pause(1)
        files = self.show("Downloads", (300, 100))
        self.pointer.click(*self.tile(files, 1), button=RIGHT_BUTTON)
        self.pause(0.6)
        self.capture("gallery-files-menu")
        for _ in range(3):
            self.keyboard.press("down")
            self.pause(0.1)
        self.keyboard.press("enter")
        second = self.session.evaluate("workspace.desktops[1].id")
        wait_for(lambda: f"{second}:own-" in (self.stored("DesktopWallpapers") or ""), "the wallpaper of the second desktop")
        self.assertEqual(self.stored("Wallpaper"), name)
        self.scene.in_window(files, "w.closeWindow()")
        self.pause(1)
        sky = picture_samples.PALETTES["Praia 10"][0]
        self.assertTrue(near(self.capture("gallery-second").pixel(*SKY), sky))
        self.session.evaluate("workspace.currentDesktop = workspace.desktops[0], 1")
        self.pause(1)
        sky = picture_samples.PALETTES["Praia 9"][0]
        self.assertTrue(near(self.capture("gallery-first").pixel(*SKY), sky))
        # Both in the overview.
        self.scene.command("ToggleOverview")
        self.pause(1)
        self.capture("gallery-overview")
        self.scene.command("ToggleOverview")
        self.pause(0.5)
        self.assertEqual([line for line in self.complaints() if "The shell failed." not in line], [])

    def test_glass(self):
        """The view is dark in both themes, and the frame around it is the one of the theme (R1)."""
        self.open_files()
        self.start_gallery()
        window = self.window()
        self.capture("gallery-grid")
        self.pointer.click(*self.cell(1))
        wait_for(lambda: self.gallery()[0]["title"] != "Galeria", "a picture")
        self.pause(0.8)
        light = self.capture("gallery-view")
        ground = (PLACE[0] + 30, PLACE[1] + 200)
        self.assertEqual(light.pixel(*ground), (11, 21, 25))
        self.scene.change("Appearance", Theme="dark")
        self.pause(0.8)
        self.assertEqual(self.capture("gallery-view-dark").pixel(*ground), (11, 21, 25))
        self.keyboard.press("escape")
        self.pause(0.6)
        self.capture("gallery-grid-dark")
        self.scene.in_window(window["id"], "w.closeWindow()")
        wait_for(lambda: not self.gallery(), "no window")
        self.assertEqual(self.complaints(), [])


if __name__ == "__main__":
    unittest.main()

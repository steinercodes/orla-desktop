#!/usr/bin/env python3
"""Spec 0026: the files on the desktop, on the dock and in the menus, with real drags, questions and other programs. The
home is only of the test."""

import configparser
from pathlib import Path
import subprocess
import unittest

from files_scene import FilesScene
from shell_scene import OUTPUT, REFERENCE, RIGHT_BUTTON, wait_for
import kscreen
import screen

# The first cell, and how far the next ones are.
_FIRST, _SECOND = (icon["place"] for icon in REFERENCE["icons ilhas 1440x900"]["icons"][:2])
ACROSS, DOWN = _FIRST[2] + 4, _SECOND[1] - _FIRST[1]
TRASH = 3  # Of the items of the dock.
# To copy them takes longer than the half second that Orla waits before it tells about it.
MANY = 100000
NOTE = "Comece aqui.txt"


class DesktopTest(FilesScene):
    def open_desktop(self, *names, folders=(), **options):
        """With these files besides of the two of before. Each one begins in the next cell of the first column."""
        self.wanted = names, folders
        self.open_files(**options)
        self.pause(0.6)

    def prepare(self, session):
        super().prepare(session)
        self.desk = self.home / "Área de trabalho"
        for name in self.wanted[0]:
            (self.desk / name).write_text(name)
        for name in self.wanted[1]:
            (self.desk / name).mkdir()
        listed = sorted(entry.name for entry in self.desk.iterdir() if entry.is_dir())
        listed += sorted((entry.name for entry in self.desk.iterdir() if not entry.is_dir()), key=str.casefold)
        self.first = {name: (0, row) for row, name in enumerate(listed)}

    def cell(self, column, row, left=0):
        return left + _FIRST[0] + ACROSS * column + _FIRST[2] / 2, _FIRST[1] + DOWN * row + 34

    def icon(self, name):
        return self.cell(*self.first[name])

    def places(self):
        """Those that were written down, by the name of the file."""
        file = configparser.RawConfigParser(delimiters=("=",))
        file.optionxform = str
        file.read(Path(self.session.environment["XDG_STATE_HOME"]) / "orla-iconsstaterc")
        return {name.removeprefix("/"): value for name, value in (file["Places"] if file.has_section("Places") else {}).items()}

    def wait_for_place(self, name, column, row):
        wait_for(lambda: self.places().get(name) == f"{column} {row}", f"{name} in {column} {row}, not in {self.places()}", 5)

    def on_desk(self, name, exists=True):
        self.wait_for_file(f"Área de trabalho/{name}", exists)

    def trashed(self):
        folder = self.data / "Trash/files"
        return sorted(entry.name for entry in folder.iterdir()) if folder.exists() else []

    def wait_for_trash(self, *names):
        wait_for(lambda: self.trashed() == sorted(names), f"{names} in the trash, not {self.trashed()}", 10)

    def window_of(self, title):
        found = wait_for(lambda: [w for w in self.files() if w["title"] == title], f"the window of {title}", 20)
        return found[0]["id"]

    def test_drag(self):
        """Inside of the desktop, into a folder, to the trash, and to and from a window of the files."""
        self.open_desktop("a.txt", "b.txt", "c.txt", "d.txt")
        self.carry(self.icon("a.txt"), self.cell(3, 2))
        self.wait_for_place("a.txt", 3, 2)
        self.assertEqual(self.places()["b.txt"], "0 2")
        # Two together keep their distance.
        self.pointer.click(*self.icon("b.txt"))
        self.keyboard.hold("ctrl")
        self.pointer.click(*self.icon("c.txt"))
        self.keyboard.release("ctrl")
        self.carry(self.icon("b.txt"), self.cell(2, 4))
        self.wait_for_place("b.txt", 2, 4)
        self.wait_for_place("c.txt", 2, 5)
        self.carry(self.cell(2, 4), self.icon("Projetos"))
        self.on_desk("Projetos/b.txt")
        self.on_desk("Projetos/c.txt")
        self.on_desk("b.txt", False)
        self.pause(0.5)
        # With Control it stays.
        self.carry(self.icon("d.txt"), self.icon("Projetos"), held=("ctrl",))
        self.on_desk("Projetos/d.txt")
        self.assertTrue((self.desk / "d.txt").exists())
        self.pause(0.5)
        self.carry(self.icon("d.txt"), self.dock_item(TRASH))
        self.wait_for_trash("d.txt")
        self.on_desk("d.txt", False)
        self.pause(0.5)

        window = self.show("Documentos", (500, 60))
        listed = sorted(self.names("Documentos"), key=lambda name: (name != "Viagem", name.casefold()))
        self.carry(self.tile(window, listed.index("Lista de compras.txt")), self.cell(3, 5))
        self.on_desk("Lista de compras.txt")
        self.wait_for_file("Documentos/Lista de compras.txt", False)
        self.wait_for_place("Lista de compras.txt", 3, 5)
        self.pause(0.5)
        self.carry(self.icon(NOTE), self.tile(window, 6))
        self.wait_for_file(f"Documentos/{NOTE}")
        self.on_desk(NOTE, False)

        # Copied there and pasted here.
        self.pointer.click(*self.tile(window, 1))
        copied = listed[1]
        self.keyboard.press("ctrl", "c")
        self.pause(0.4)
        self.pointer.click(*self.cell(2, 0))
        self.keyboard.press("ctrl", "v")
        self.on_desk(copied)
        self.assertTrue((self.home / "Documentos" / copied).exists())

        # The next shell has them where they were, and so does the keyboard.
        self.scene.in_window(window, "w.closeWindow()")
        wait_for(lambda: not self.files(), "no window")
        self.scene.process.terminate()
        self.scene.process.wait(10)
        self.scene.open()
        self.pause(0.8)
        self.assertEqual(self.places()["a.txt"], "3 2")
        self.pointer.click(*self.cell(3, 2))
        self.keyboard.press("delete")
        self.wait_for_trash("a.txt", "d.txt")
        self.assertEqual(self.complaints(), [])

    def test_names_and_questions(self):
        """New ones get their name at once. What cannot be taken back is asked before, and "Cancel" comes first."""
        self.open_desktop("a.txt")
        self.pointer.click(700, 400, button=RIGHT_BUTTON)
        self.pause()
        self.keyboard.press("down")
        self.keyboard.press("enter")
        self.on_desk("Nova pasta")
        self.pause(0.5)
        self.keyboard.type("beta")
        self.keyboard.press("enter")
        self.on_desk("beta")
        self.on_desk("Nova pasta", False)
        self.wait_for_place("beta", 0, 3)
        self.pointer.click(*self.icon("a.txt"))
        self.keyboard.press("f2")
        self.pause()
        self.keyboard.type("zeta")
        self.keyboard.press("enter")
        self.on_desk("zeta.txt")
        # In the same place, although its name now comes after all the others.
        self.wait_for_place("zeta.txt", 0, 1)
        self.pause()
        self.keyboard.press("ctrl", "c")
        self.pause()
        self.keyboard.press("ctrl", "v")
        self.on_desk("zeta 2.txt")
        self.pause(0.5)
        # Another one has this name there.
        (self.desk / "Projetos/zeta.txt").write_text("another")
        self.carry(self.icon("a.txt"), self.icon("Projetos"))
        self.pause(0.8)
        self.capture("desktop-conflict")
        self.keyboard.press("escape")
        self.pause(0.8)
        self.assertTrue((self.desk / "zeta.txt").exists())
        self.carry(self.icon("a.txt"), self.icon("Projetos"), held=("ctrl",))
        self.pause(0.8)
        self.keyboard.press("enter")
        self.on_desk("Projetos/zeta 2.txt")
        self.assertEqual((self.desk / "Projetos/zeta.txt").read_text(), "another")
        self.pause(0.5)
        self.pointer.click(*self.icon("a.txt"))
        self.keyboard.press("shift", "delete")
        self.pause(0.8)
        self.capture("desktop-delete")
        self.keyboard.press("enter")
        self.pause(0.6)
        self.assertTrue((self.desk / "zeta.txt").exists())
        # The desktop has the keyboard again.
        self.keyboard.press("alt", "enter")
        self.pause(0.8)
        self.capture("desktop-properties")
        self.keyboard.press("escape")
        self.pause(0.5)
        self.keyboard.press("shift", "delete")
        self.pause(0.8)
        self.keyboard.press("tab")
        self.keyboard.press("enter")
        self.on_desk("zeta.txt", False)
        self.assertEqual(self.trashed(), [])
        self.assertEqual(self.complaints(), [])

    def test_opens_folders(self):
        """Folders open in the files of Orla, from the desktop, the dock and the keys."""
        self.open_desktop()
        self.pointer.click(*self.icon("Projetos"), times=2)
        window = self.window_of("Projetos")
        self.scene.in_window(window, "w.closeWindow()")
        wait_for(lambda: not self.files(), "no window")
        self.pause(0.5)
        self.pointer.click(*self.dock_item(TRASH))
        window = self.window_of("Lixeira")
        self.scene.in_window(window, "w.closeWindow()")
        wait_for(lambda: not self.files(), "no window")
        self.pause(0.5)
        self.keyboard.press("meta", "e")
        wait_for(self.files, "the files by their keys", 20)
        self.assertEqual(self.complaints(), [])

    def show_in(self, method, *names, token="", times=1):
        """What a browser asks for with "show in the folder"."""
        addresses = [name if "://" in name else (self.home / name).as_uri() for name in names] * times
        subprocess.run(["busctl", f"--address={self.session.bus}", "call", "org.freedesktop.FileManager1",
                        "/org/freedesktop/FileManager1", "org.freedesktop.FileManager1", method, "ass", str(len(addresses)),
                        *addresses, token], check=True, timeout=20, capture_output=True)

    def test_shown_by_other_programs(self):
        """Spec 0027, R8: "show in the folder" of any program, in the application that the person chose for folders."""
        self.open_desktop()
        self.show_in("ShowItems", "Documentos/Lista de compras.txt")
        window = wait_for(self.files, "the window", 20)[0]
        self.assertEqual((window["title"], window["active"]), ("Documentos", True))
        self.pause(0.8)
        # It is selected: this puts it in the trash, and only it.
        self.keyboard.press("delete")
        self.wait_for_file("Documentos/Lista de compras.txt", False)
        self.assertEqual(self.names("Documentos"), ["Atalhos de teclado.txt", "Viagem"])
        # Two of the same folder, in the window that already has it, also when a folder is one of them.
        self.show_in("ShowItems", "Documentos/Atalhos de teclado.txt", "Documentos/Viagem")
        self.pause(0.8)
        self.assertEqual(len(self.files()), 1)
        self.capture("shown-by-another-program")
        self.keyboard.press("delete")
        wait_for(lambda: self.names("Documentos") == [], "both of them in the trash")
        # In another folder, the window that the person was using stays as it is.
        self.show_in("ShowItems", "Imagens/Dunas de dia.jpg")
        wait_for(lambda: sorted(w["title"] for w in self.files()) == ["Documentos", "Imagens"], "another window")
        self.assertTrue(next(w for w in self.files() if w["title"] == "Imagens")["active"])
        # A folder is opened, and not only shown in the one where it is.
        self.show_in("ShowFolders", "Música")
        wait_for(lambda: "Música" in {w["title"] for w in self.files()}, "the folder")
        self.show_in("ShowItemProperties", "Vídeos/Maré Alta.webm")
        wait_for(lambda: "Vídeos" in {w["title"] for w in self.files()}, "the folder of the video")
        self.pause(0.8)
        self.capture("properties-by-another-program")
        self.keyboard.press("escape")
        # Nonsense opens nothing, and nobody gets a hundred windows.
        count = len(self.files())
        self.show_in("ShowItems", "https://example.org/a", "file:///nada/disso", "file://other/tmp")
        self.show_in("ShowFolders", "file:///nada/disso")
        self.show_in("ShowFolders", "Downloads", times=100)
        wait_for(lambda: len(self.files()) >= count + 5, "some windows")
        self.pause(1.5)
        self.assertLessEqual(len(self.files()), count + 7)
        self.assertEqual(self.complaints(), [])

    def test_primary_monitor(self):
        """The icons are only on the primary one, and go with it."""
        self.open_desktop("a.txt", "b.txt", outputs=2)
        names = self.session.evaluate("workspace.screenOrder.map(s => s.name)")
        left = {name: self.session.evaluate(f"workspace.screens.find(s => s.name === '{name}').geometry.x") for name in names}
        self.pointer.click(*self.cell(0, 1, left[names[1]]))
        self.keyboard.press("delete")
        self.pause(0.6)
        self.assertEqual(self.trashed(), [])
        self.pointer.click(*self.cell(0, 1, left[names[0]]))
        self.keyboard.press("delete")
        self.wait_for_trash("a.txt")
        kscreen.configure(self.session, f"output.{names[1]}.priority.1", f"output.{names[0]}.priority.2")
        wait_for(lambda: self.session.evaluate("workspace.screenOrder[0].name") == names[1], "the other one as the primary")
        self.pause(1)
        self.pointer.click(*self.cell(0, 2, left[names[1]]))
        self.keyboard.press("delete")
        self.wait_for_trash("a.txt", "b.txt")
        self.assertEqual(self.complaints(), [])

    def test_long_work(self):
        """What takes long tells how far it is, over every window, and can be ended there."""
        self.open_desktop(folders=("Aos montes",))
        many = self.desk / "Aos montes"
        for number in range(MANY):
            (many / f"{number}.txt").write_text("x")
        surfaces = len(self.scene.surfaces())
        self.carry(self.icon("Aos montes"), self.icon("Projetos"), held=("ctrl",))
        wait_for(lambda: len(self.scene.surfaces()) > surfaces, "how far it is", 10)
        screen.capture(self.session).save(OUTPUT / "desktop-work.png")
        copied = self.desk / "Projetos/Aos montes"
        # The button is at the right of the meter, which is above the dock.
        self.pointer.click(*self.meter_button())
        wait_for(lambda: len(self.scene.surfaces()) == surfaces, "the end of it", 10)
        self.pause()
        self.assertLess(len(list(copied.iterdir())) if copied.exists() else 0, MANY)
        self.assertEqual(len(list(many.iterdir())), MANY)
        self.assertEqual(self.complaints(), [])

    def meter_button(self):
        """At the right of the meter, which is in the middle, above the dock."""
        dock = self.reference()["dock"][0]
        return dock[0] + dock[2] / 2 + 108, dock[1] - 63


if __name__ == "__main__":
    unittest.main()

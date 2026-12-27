#!/usr/bin/env python3
"""Spec 0025: the files of Orla in a real session: dragged between windows and programs, copied after the window was closed,
and opened with other programs. The home is only of the test."""

import subprocess
import sys
import unittest

from files_scene import FilesScene
from shell_scene import RIGHT_BUTTON, ROOT, wait_for

CLIENT = ROOT / "tests/shell/clients/file_program.py"

# A program that only tells with what it was opened.
OPENER = """#!/bin/sh
for file; do printf '%s\\n' "$file" >> "$HOME/opened"; done
"""
ENTRY = """[Desktop Entry]
Type=Application
Name={name}
Exec={program} %F
MimeType={types}
"""


class FilesTest(FilesScene):
    def test_windows(self):
        """One program with many windows. Opening it again brings the last one, with what was asked for."""
        self.open_files()
        first = self.show("Documentos")
        pid = self.files()[0]["pid"]
        self.start(str(self.home / "Imagens")).wait(10)
        wait_for(lambda: [w["title"] for w in self.files()] == ["Imagens"], "the other folder in the same window")
        self.keyboard.press("ctrl", "n")
        wait_for(lambda: len(self.files()) == 2, "another window")
        self.assertEqual({w["pid"] for w in self.files()}, {pid})
        self.assertEqual([w["title"] for w in self.files()], ["Imagens", "Imagens"])
        # A file is shown in its folder.
        self.start(str(self.home / "Documentos/Lista de compras.txt"))
        wait_for(lambda: sorted(w["title"] for w in self.files()) == ["Documentos", "Imagens"], "the folder of the file")
        self.scene.in_window(first, "w.closeWindow()")
        wait_for(lambda: len(self.files()) == 1, "the first one closed")
        self.pause(0.5)
        self.scene.in_window(self.files()[0]["id"], "w.closeWindow()")
        wait_for(lambda: not self.files(), "no window")
        self.wait_for_end(pid)
        self.assertEqual(self.complaints(), [])

    def test_drag(self):
        """Between two windows, into a folder, to a place of the side and to the trash."""
        self.open_files(size=(1920, 1080))
        one = self.show("Imagens", (20, 60))
        other = self.show("Documentos", (970, 400), more=True)
        # Into the other window: it leaves the first one, because it is the same disc.
        self.carry(self.tile(one, 0), self.tile(other, 6))
        self.wait_for_file("Documentos/Corrente à noite.jpg")
        self.wait_for_file("Imagens/Corrente à noite.jpg", False)
        self.pause(0.6)
        # With Control it stays where it was, whenever it is pressed.
        self.carry(self.tile(one, 0), self.tile(other, 6), held=("ctrl",))
        self.wait_for_file("Documentos/Corrente de dia.jpg")
        self.assertTrue((self.home / "Imagens/Corrente de dia.jpg").exists())
        self.pause(0.6)
        x, y = self.tile(other, 6)
        self.carry(self.tile(one, 1), (x, y), (x + 30, y + 10), later=("ctrl",))
        self.wait_for_file("Documentos/Dunas à noite.jpg")
        self.assertTrue((self.home / "Imagens/Dunas à noite.jpg").exists())
        self.pause(0.6)
        # Into a folder of the list, which is the first one.
        self.carry(self.tile(one, 1), self.tile(other, 0))
        self.wait_for_file("Documentos/Viagem/Dunas à noite.jpg")
        self.wait_for_file("Imagens/Dunas à noite.jpg", False)
        self.pause(0.6)
        self.carry(self.tile(one, 1), self.side(other, "Downloads"))
        self.wait_for_file("Downloads/Dunas de dia.jpg")
        self.pause(0.6)
        # The trash, after the music. It is where every program looks for it.
        x, y = self.side(other, "Música")
        self.carry(self.tile(one, 1), (x, y + 36))
        wait_for(lambda: (self.data / "Trash/files/Orla à noite.jpg").exists(), "it in the trash")
        self.assertTrue((self.data / "Trash/info/Orla à noite.jpg.trashinfo").exists())
        self.pause(0.6)
        # Into a folder of the same list. "Viagem" is there, with what came to it, and then the text after both pictures.
        listed = sorted(self.names("Documentos"), key=lambda name: (name != "Viagem", name.casefold()))
        self.carry(self.tile(other, listed.index("Lista de compras.txt")), self.tile(other, 0))
        self.wait_for_file("Documentos/Viagem/Lista de compras.txt")
        self.wait_for_file("Documentos/Lista de compras.txt", False)
        self.pause(0.6)
        # Let go where it was, nothing happens.
        before = self.names("Imagens")
        self.carry(self.tile(one, 0), self.tile(one, 7))
        self.pause(0.6)
        self.assertEqual(self.names("Imagens"), before)
        self.assertEqual(self.complaints(), [])

    def test_other_programs(self):
        """Files go to a program made with GTK, and come from it, by dragging and by the clipboard."""
        self.open_files(size=(1920, 1080))
        window = self.show("Documentos", (20, 60))
        given, report = self.home / "Dado.txt", self.home / "report"
        given.write_text("From the other one")
        program = self.start_application(sys.executable, CLIENT, report, given)
        self.scene.place(program, 1200, 200, 300, 300)
        self.pause(0.5)
        list_of = self.home / "Documentos/Lista de compras.txt"
        self.carry(self.tile(window, 2), (1350, 380))
        wait_for(lambda: report.exists() and report.read_text(), "the file in the other program")
        self.assertIn(str(list_of), report.read_text())
        self.assertTrue(list_of.exists())
        self.carry((1350, 380), self.tile(window, 6))
        self.wait_for_file("Documentos/Dado.txt")
        self.assertTrue(given.exists())
        self.pause(0.5)

        # Copied here and pasted there. Those of the desktop find it in their own way.
        report.unlink()
        self.pointer.click(*self.tile(window, 3))
        self.keyboard.press("ctrl", "c")
        self.pause(0.4)
        offered = self.paste("--list-types").split()
        for kind in ("text/uri-list", "x-special/gnome-copied-files", "application/x-kde-cutselection"):
            self.assertIn(kind, offered)
        self.assertEqual(self.paste("--type", "x-special/gnome-copied-files").splitlines(), ["copy", list_of.as_uri()])
        self.assertEqual(self.paste("--type", "application/x-kde-cutselection").strip(), "0")
        self.scene.in_window(program, "workspace.activeWindow = w")
        self.check_active(program)
        self.keyboard.press("ctrl", "v")
        wait_for(lambda: report.exists() and report.read_text() == f"paste {list_of}\n", "the file pasted there")
        # And the other way.
        self.keyboard.press("ctrl", "c")
        self.pause(0.3)
        (self.home / "Documentos/Dado.txt").unlink()
        self.scene.in_window(window, "workspace.activeWindow = w")
        self.check_active(window)
        self.keyboard.press("ctrl", "v")
        self.wait_for_file("Documentos/Dado.txt")
        # Cut in the other one, it leaves where it was.
        self.scene.in_window(program, "workspace.activeWindow = w")
        self.check_active(program)
        self.keyboard.press("ctrl", "x")
        self.pause(0.3)
        (self.home / "Documentos/Dado.txt").unlink()
        self.scene.in_window(window, "workspace.activeWindow = w")
        self.check_active(window)
        self.keyboard.press("ctrl", "v")
        self.wait_for_file("Documentos/Dado.txt")
        self.wait_for_file("Dado.txt", False)
        self.assertEqual(self.complaints(), [])

    def paste(self, *arguments):
        return subprocess.run(["wl-paste", "--no-newline", *arguments], env=self.session.environment, capture_output=True,
                              text=True, check=True, timeout=10, stdin=subprocess.DEVNULL).stdout

    def test_work_goes_on(self):
        """What was asked for ends with the window closed, and a question brings one back (R8)."""
        self.open_files()
        many = self.home / "Documentos/Aos montes"
        many.mkdir()
        for number in range(15000):
            (many / f"{number}.txt").write_text("x")
        (self.home / "Documentos/Zebra.txt").write_text("new")
        (self.home / "Downloads/Zebra.txt").write_text("old")
        window = self.show("Documentos")
        pid = self.files()[0]["pid"]
        self.pointer.click(*self.tile(window, 0))
        self.keyboard.hold("ctrl")
        self.pointer.click(*self.tile(window, 4))
        self.keyboard.release("ctrl")
        self.keyboard.press("ctrl", "c")
        self.pointer.click(*self.side(window, "Downloads"))
        wait_for(lambda: self.files()[0]["title"] == "Downloads", "the other folder")
        self.keyboard.press("ctrl", "v")
        copied = self.home / "Downloads/Aos montes"
        wait_for(lambda: copied.exists() and len(list(copied.iterdir())) > 100, "the beginning of the copy")
        self.scene.in_window(window, "w.closeWindow()")
        wait_for(lambda: not self.files(), "no window")
        self.assertLess(len(list(copied.iterdir())), 15000, "too few files to test it")
        # At the end there is a name that is already there. Somebody has to decide.
        again = wait_for(lambda: self.files(), "a window with the question", 60)[0]
        self.assertEqual(again["pid"], pid)
        self.assertEqual(len(list(copied.iterdir())), 15000)
        self.assertEqual((self.home / "Downloads/Zebra.txt").read_text(), "old")
        self.pause(0.8)
        self.keyboard.press("enter")
        self.wait_for_file("Downloads/Zebra 2.txt")
        self.assertEqual((self.home / "Downloads/Zebra.txt").read_text(), "old")
        self.scene.in_window(again["id"], "w.closeWindow()")
        self.wait_for_end(pid)
        self.assertEqual(self.complaints(), [])

    def test_opens_with_programs(self):
        """The program that the person chose opens each file. Nothing is run because somebody opened it (R12)."""
        self.open_files()
        programs = self.data / "applications"
        programs.mkdir(parents=True, exist_ok=True)
        opener = self.home / "opener"
        opener.write_text(OPENER)
        opener.chmod(0o755)
        (self.session.config / "mimeapps.list").write_text("[Default Applications]\ntext/plain=writer.desktop;\n")
        (programs / "writer.desktop").write_text(ENTRY.format(name="Writer", program=opener, types="text/plain;"))
        folder = self.home / "Documentos/Abrir"
        folder.mkdir()
        trap = f"#!/bin/sh\ntouch '{self.home}/executed'\n"
        (folder / "a.txt").write_text("x")
        (folder / "b.sh").write_text(trap)
        (folder / "c.desktop").write_text(f"[Desktop Entry]\nType=Application\nName=a\nIcon=folder\nExec=touch '{self.home}/executed'\n")
        (folder / "d com espaço & 100% #1.txt").write_text("x")
        for name in ("b.sh", "c.desktop"):
            (folder / name).chmod(0o755)
        window = self.show("Documentos/Abrir")
        opened = self.home / "opened"
        for number, name in enumerate(("a.txt", "b.sh", "c.desktop", "d com espaço & 100% #1.txt")):
            opened.unlink(missing_ok=True)
            self.pointer.click(*self.tile(window, number), times=2)
            wait_for(lambda: opened.exists() and opened.read_text().strip() == str(folder / name), f"{name} in the program", 15)
            self.pause(0.6)
        self.assertFalse((self.home / "executed").exists())
        # By the menu, with another one.
        self.pointer.click(*self.tile(window, 0), button=RIGHT_BUTTON)
        self.pause(0.3)
        self.keyboard.press("escape")
        self.assertEqual(self.complaints(), [])


if __name__ == "__main__":
    unittest.main()

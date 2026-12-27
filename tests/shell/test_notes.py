#!/usr/bin/env python3
"""Spec 0029, R3, R7 and R9: the notes of Orla in a real session: opened from the files, in more than one window, shown in
their folder, and ended while there is something to write. The home is only of the test."""

import json
import os
import signal
import unittest

from files_scene import FilesScene
from shell_scene import BUILD, ROOT, wait_for

NOTES = BUILD / "bin/orla-notes"
NAME = "orla-notes"
WHERE = json.loads((ROOT / "tests/visual/reference/notes.json").read_text())
SIZE = (780, 540)
DOCUMENT = "Documentos/Lista de compras.txt"


class NotesTest(FilesScene):
    def run_notes(self, *arguments):
        return self.session.start("env", "LANGUAGE=pt_BR", NOTES, *arguments, private_home=True, stderr=self.scene.log)

    def notes(self):
        return [window for window in self.scene.windows() if window["name"] == NAME]

    def titles(self):
        return sorted(window["title"] for window in self.notes())

    def show_note(self, name, place=(40, 60)):
        """A window with this document."""
        self.run_notes(str(self.home / name))
        title = name.split("/")[-1]
        window = wait_for(lambda: next((w for w in self.notes() if w["title"] == title), None), title, 20)
        self.scene.place(window["id"], *place, *SIZE)
        self.check_active(window["id"])
        self.pause(0.5)
        return window

    def read(self, name=DOCUMENT):
        return (self.home / name).read_text()

    def drafts(self):
        folder = self.home.parent / "state/orla/notes"
        state = self.session.environment.get("XDG_STATE_HOME")
        folder = folder if state is None else type(folder)(state) / "orla/notes"
        return [json.loads(file.read_text())["text"] for file in folder.glob("*.json")] if folder.exists() else []

    def end(self, window, how=None):
        if how is None:
            self.scene.in_window(window["id"], "w.closeWindow()")
        else:
            os.kill(window["pid"], how)
        self.wait_for_end(window["pid"])
        wait_for(lambda: not self.notes(), "no window", 5)

    def test_windows(self):
        """One program. A document that is open comes to the front, and another one has a window of its own."""
        self.open_files()
        first = self.show_note(DOCUMENT)
        self.capture("notes")
        self.run_notes(str(self.home / "Documentos/Atalhos de teclado.txt")).wait(10)
        wait_for(lambda: len(self.notes()) == 2, "another window")
        self.assertEqual({window["pid"] for window in self.notes()}, {first["pid"]})
        self.assertEqual(self.titles(), ["Atalhos de teclado.txt", "Lista de compras.txt"])
        other = next(window for window in self.notes() if window["id"] != first["id"])
        self.check_active(other["id"])
        self.run_notes(str(self.home / DOCUMENT)).wait(10)
        self.check_active(first["id"])
        self.pause(0.3)
        self.assertEqual(len(self.notes()), 2)
        # Without a document, the last one that was in use.
        self.run_notes().wait(10)
        self.pause(0.3)
        self.assertEqual(len(self.notes()), 2)
        self.check_active(first["id"])
        # What was just written is there when the window goes away.
        self.keyboard.press("x")
        self.scene.in_window(first["id"], "w.closeWindow()")
        wait_for(lambda: len(self.notes()) == 1, "it closed")
        self.assertTrue(self.read().startswith("xCafé"))
        self.scene.in_window(other["id"], "w.closeWindow()")
        self.wait_for_end(first["pid"])
        self.assertEqual(self.complaints(), [])

    def test_with_the_files(self):
        """A text opens here from the files, and its folder opens there."""
        self.open_files()
        files = self.show("Documentos/Viagem")
        self.pointer.click(*self.tile(files, 0), times=2)
        window = wait_for(lambda: next(iter(self.notes()), None), "the text", 20)
        self.assertEqual(window["title"], "O que levar.txt")
        self.scene.place(window["id"], 500, 300, *SIZE)
        self.check_active(window["id"])
        self.scene.in_window(files, "w.closeWindow()")
        wait_for(lambda: not self.files(), "no files")
        self.pause(0.5)
        # "Mostrar na pasta" is the fourth line of the menu.
        x, y, width, height = WHERE["text"]["tools"][3]
        self.pointer.click(500 + x + width / 2, 300 + y + height / 2)
        self.pause(0.5)
        self.capture("notes-menu")
        for _ in range(4):
            self.keyboard.press("down")
            self.pause(0.05)
        self.keyboard.press("enter")
        shown = wait_for(lambda: next(iter(self.files()), None), "the files", 20)
        wait_for(lambda: self.files()[0]["title"] == "Viagem", "the folder of the document")
        self.check_active(shown["id"])
        self.assertEqual(self.complaints(), [])

    def test_ends_with_something_to_write(self):
        """Asked to end, it writes first. When nothing can be written, the text waits until the next time."""
        self.open_files()
        before = self.read()
        window = self.show_note(DOCUMENT)
        self.keyboard.press("a")
        self.end(window, signal.SIGTERM)
        self.assertEqual(self.read(), "a" + before)

        window = self.show_note(DOCUMENT)
        folder = self.home / "Documentos"
        self.addCleanup(folder.chmod, 0o755)
        (self.home / DOCUMENT).chmod(0o444)
        folder.chmod(0o555)
        self.keyboard.press("b")
        wait_for(lambda: self.drafts() == ["ba" + before], "the text apart", 10)
        self.pause(0.5)
        self.capture("notes-unsaved")
        # Nobody asks it anything now.
        self.end(window, signal.SIGKILL)
        folder.chmod(0o755)
        (self.home / DOCUMENT).chmod(0o644)
        self.assertEqual(self.read(), "a" + before)
        self.assertEqual(self.drafts(), ["ba" + before])

        window = self.show_note(DOCUMENT)
        self.capture("notes-drafted")
        # Its file goes away too: the next time, the text is in the documents.
        self.end(window)
        (self.home / DOCUMENT).unlink()
        self.run_notes()
        wait_for(lambda: (self.home / DOCUMENT).exists(), "the text in the documents", 20)
        self.assertEqual(self.read(), "ba" + before)
        wait_for(lambda: self.titles() == ["Lista de compras.txt"], "it in the window", 10)
        self.assertEqual(self.drafts(), [])
        self.capture("notes-rescued")
        self.assertEqual(self.complaints(), [])


if __name__ == "__main__":
    unittest.main()

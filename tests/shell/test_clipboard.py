#!/usr/bin/env python3
"""Spec 0038: what was copied is still there after the program that copied it ended, and no secret is."""

import os
import signal
import unittest
from pathlib import Path

from files_scene import FilesScene
from shell_scene import BUILD, wait_for

DOCUMENT = "Documentos/Lista de compras.txt"
KEEPER = "orla-clipboard"


class ClipboardTest(FilesScene):
    def run_program(self, name, *arguments):
        return self.session.start("env", "LANGUAGE=pt_BR", BUILD / "bin" / name, *arguments, private_home=True,
                                  stderr=self.scene.log)

    def window_of(self, name):
        return wait_for(lambda: next((window for window in self.scene.windows() if window["name"] == name), None), name, 20)

    def keepers(self):
        """Those of this shell only."""
        children = Path(f"/proc/{self.scene.shell_pid()}/task").glob("*/children")
        return [int(pid) for file in children for pid in file.read_text().split()
                if Path(f"/proc/{pid}/comm").read_text().strip() == KEEPER]

    def copy_and_leave(self, *keys):
        self.run_program("orla-calculator")
        window = self.window_of("orla-calculator")
        self.check_active(window["id"])
        self.pause(0.6)
        for key in keys:
            self.keyboard.press(key)
        self.keyboard.press("ctrl", "c")
        self.pause(0.4)
        self.scene.in_window(window["id"], "w.closeWindow()")
        self.wait_for_end(window["pid"])

    def document(self):
        return (self.home / DOCUMENT).read_text()

    def test_stays_after_the_program(self):
        self.open_files()
        keeper = wait_for(self.keepers, "the program that keeps it", 10)
        self.assertEqual(len(keeper), 1)
        self.copy_and_leave("1", "2", "0", "+", "1", "2", "enter")
        self.run_program("orla-notes", str(self.home / DOCUMENT))
        note = self.window_of("orla-notes")
        self.check_active(note["id"])
        self.pause(0.6)
        self.keyboard.press("ctrl", "v")
        wait_for(lambda: self.document().startswith("132"), "the result in the text", 10)
        # A file that was cut, from a window that is not there any more.
        self.show("Documentos")
        folder = self.files()[0]
        self.keyboard.press("ctrl", "a")
        self.keyboard.press("ctrl", "x")
        self.pause(0.4)
        names = self.names("Documentos")
        self.scene.in_window(folder["id"], "w.closeWindow()")
        self.wait_for_end(folder["pid"])
        self.show("Imagens")
        self.keyboard.press("ctrl", "v")
        wait_for(lambda: set(names) <= set(self.names("Imagens")), "the files that were cut", 10)
        self.assertEqual(self.names("Documentos"), [])
        self.assertEqual(self.complaints(), [])

    def test_ends_with_the_shell(self):
        self.open_files()
        keeper = wait_for(self.keepers, "the program that keeps it", 10)[0]
        os.kill(self.scene.shell_pid(), signal.SIGKILL)
        self.wait_for_end(keeper)


if __name__ == "__main__":
    unittest.main()

#!/usr/bin/env python3
"""Spec 0030, R5 to R8: the calculator in a real session: found by what it does, used by keyboard and with the pointer,
and its result in another program."""

import json
import unittest

from files_scene import FilesScene
from shell_scene import BUILD, ROOT, wait_for

NAME = "orla-calculator"
WHERE = json.loads((ROOT / "tests/visual/reference/calculator.json").read_text())
PLACE, SIZE = (900, 200), (340, 540)
DOCUMENT = "Documentos/Lista de compras.txt"


class CalculatorTest(FilesScene):
    def windows(self, name=NAME):
        return [window for window in self.scene.windows() if window["name"] == name]

    def run_program(self, name, *arguments):
        return self.session.start("env", "LANGUAGE=pt_BR", BUILD / "bin" / name, *arguments, private_home=True,
                                  stderr=self.scene.log)

    def launch(self, word):
        self.scene.command("ToggleLauncher")
        self.pause(0.6)
        for letter in word:
            self.keyboard.press(letter)
        self.pause(0.6)
        self.keyboard.press("enter")

    def click(self, state, name):
        area = next(area for text, area, _ in WHERE[state]["keys"] if text == name)
        self.pointer.click(PLACE[0] + area[0] + area[2] / 2, PLACE[1] + area[1] + area[3] / 2)
        self.pause(0.1)

    def test_from_the_launcher_to_a_document(self):
        self.open_files()
        # One of its key words, not its name.
        self.launch("porcentagem")
        window = wait_for(lambda: next(iter(self.windows()), None), "the calculator", 20)
        self.assertEqual(window["title"], "Calculadora")
        self.scene.place(window["id"], *PLACE, *SIZE)
        self.check_active(window["id"])
        self.pause(0.4)
        # The keys of the numbers, and those of the window.
        for key in ("1", "2", "0", "+", "1", "0"):
            self.keyboard.press(key)
        self.click("basic", "%")
        self.click("basic", "Igual")
        self.capture("calculator")
        self.keyboard.press("ctrl", "c")
        self.pause(0.3)
        self.run_program("orla-notes", str(self.home / DOCUMENT))
        note = wait_for(lambda: next(iter(self.windows("orla-notes")), None), "the text", 20)
        self.scene.place(note["id"], 40, 60, 780, 540)
        self.check_active(note["id"])
        self.pause(0.6)
        self.keyboard.press("ctrl", "v")
        wait_for(lambda: (self.home / DOCUMENT).read_text().startswith("132"), "the result in the text", 10)
        # Opening it again brings the only window to the front, with what was in it.
        self.launch("calcul")
        self.check_active(window["id"])
        self.pause(0.3)
        self.assertEqual(len(self.windows()), 1)
        self.keyboard.press("+")
        self.keyboard.press("8")
        self.keyboard.press("ctrl", "c")
        self.scene.in_window(note["id"], "workspace.activeWindow = w")
        self.check_active(note["id"])
        self.keyboard.press("ctrl", "v")
        wait_for(lambda: (self.home / DOCUMENT).read_text().startswith("132140"), "the next result", 10)
        # The mode is there the next time, and the calculation is not.
        self.scene.in_window(window["id"], "workspace.activeWindow = w")
        x, y, width, height = WHERE["basic"]["segments"][1]
        self.pointer.click(PLACE[0] + x + width / 2, PLACE[1] + y + height / 2)
        stored = self.session.config / "orlarc"
        wait_for(lambda: "[Calculator]" in stored.read_text(), "the mode")
        self.scene.in_window(window["id"], "w.closeWindow()")
        self.wait_for_end(window["pid"])
        self.run_program(NAME)
        window = wait_for(lambda: next(iter(self.windows()), None), "the calculator again", 20)
        self.scene.place(window["id"], *PLACE, *SIZE)
        self.check_active(window["id"])
        self.pause(0.4)
        self.click("science", "π")
        self.keyboard.press("ctrl", "c")
        self.pause(0.2)
        self.capture("calculator-scientific")
        self.scene.in_window(note["id"], "workspace.activeWindow = w")
        self.check_active(note["id"])
        self.keyboard.press("ctrl", "v")
        wait_for(lambda: (self.home / DOCUMENT).read_text().startswith("1321403,14159265359"), "what the other mode has", 10)
        self.assertNotIn("7+8", stored.read_text())
        self.assertEqual(self.complaints(), [])


if __name__ == "__main__":
    unittest.main()

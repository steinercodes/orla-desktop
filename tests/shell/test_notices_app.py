#!/usr/bin/env python3
"""Spec 0028, R2, R3, R5, R6, R7 and R10: the application of the notices in a real session, with the shell that keeps
them, the programs that send them, and what opens when a person turns to one."""

import json
import unittest

from notice_scene import NoticeScene
from quick_panel import OVERLAY
from shell_scene import BUILD, ROOT, wait_for

PROGRAM = BUILD / "bin/orla-notices"
NAME = "orla-notices"
WHERE = json.loads((ROOT / "tests/visual/reference/notices.json").read_text())
PLACE, SIZE = (40, 60), (560, 580)


class NoticesAppTest(NoticeScene):
    def run_app(self):
        return self.session.start("env", "LANGUAGE=pt_BR", PROGRAM, private_home=True, stderr=self.scene.log)

    def app(self):
        found = [window for window in self.scene.windows() if window["name"] == NAME]
        self.assertLessEqual(len(found), 1, "one window at most")
        return found[0] if found else None

    def show(self, **options):
        self.open(services=False, appearance={"Motion": False}, desktop={"Clock": False, "Widgets": ""}, **options)
        self.run_app()
        window = wait_for(self.app, "the application", 20)["id"]
        self.scene.place(window, *PLACE, *SIZE)
        self.check_active(window)
        self.pause(0.5)
        return window

    def at(self, area, dx=0.5):
        """A place of the prototype, in the window of the application."""
        x, y, width, height = area
        return PLACE[0] + x + width * dx, PLACE[1] + y + height / 2

    def foot(self, name):
        return self.at(next(area for text, area, _ in WHERE["list"]["foot"] if text == name))

    def tool(self, number):
        return self.at(WHERE["list"]["tools"][number])

    def row(self, number, state="list"):
        return self.at(WHERE[state]["rows"][number]["title"])

    def states(self):
        """Whether each one was read, the newest first."""
        return [one["read"] for one in json.loads(self.file.read_text())["notices"]] if self.file.exists() else []

    def test_opens_who_sent_it(self):
        """A click brings the application of the notice to the front, and one of its buttons answers its program."""
        window = self.show()
        self.assertEqual(self.app()["title"], "Avisos")
        writer = self.start_application("alacritty", "-e", "sh")
        self.scene.in_window(writer, "w.minimized = true")
        self.tell("-a", "Alacritty", "Compilação concluída", "O projeto terminou em 42 s.")
        self.check_stored("Compilação concluída")
        self.check_cards(False, 12)
        self.scene.in_window(window, "workspace.activeWindow = w")
        self.check_active(window)
        self.capture("notices-app")
        self.pointer.click(*self.row(0))
        self.check_active(writer)
        wait_for(lambda: self.states() == [True], "it as read", 5)
        # What the program itself does, with its button.
        self.scene.in_window(window, "workspace.activeWindow = w")
        self.check_active(window)
        program = self.tell("-A", "folder=Abrir pasta", "-h", "boolean:transient:false", "Cópia de segurança", "Faltam 3 GB.", wait=False)
        self.check_stored("Cópia de segurança", "Compilação concluída")
        self.pause(0.5)
        # Two applications: the buttons of the filter are there too. The one of the notice is under its text.
        x, y, _, height = WHERE["filters"]["rows"][0]["place"]
        self.capture("notices-app-button")
        self.pointer.click(PLACE[0] + 75 + 30, PLACE[1] + y + height + 8 + 6)
        self.assertEqual(program.communicate(timeout=10)[0].strip(), "folder")
        self.assertEqual(self.complaints(), [])

    def test_leads_to_the_settings(self):
        """Its button, and a notice of Orla. Both take the focus."""
        window = self.show()
        self.pointer.click(*self.foot("Preferências"))
        settings = wait_for(lambda: [one for one in self.scene.applications() if one["name"] == "orla-settings" and one["active"]],
                            "the settings in front", 20)[0]["id"]
        self.pause(0.6)
        self.capture("notices-app-preferences")
        self.scene.in_window(settings, "w.closeWindow()")
        self.check_active(window)
        # The person is told once more by the shell itself.
        self.scene.kill_shell()
        self.pause(0.5)
        self.capture("notices-app-without-shell")
        self.file.parent.mkdir(parents=True, exist_ok=True)
        self.file.write_text(json.dumps({"version": 1, "notices": [{"id": "orla-energy", "sender": "orla", "application": "",
            "name": "Orla", "icon": "", "title": "Bateria baixa", "body": "Restam 12%.", "at": "2026-12-23T12:00:00.000Z",
            "read": False, "urgent": False, "lock": ""}]}))
        self.scene.open()
        self.pause(1)
        self.scene.in_window(window, "workspace.activeWindow = w")
        self.check_active(window)
        self.capture("notices-app-of-orla")
        self.pointer.click(*self.row(0))
        wait_for(lambda: [one for one in self.scene.applications() if one["name"] == "orla-settings" and one["active"]],
                 "the settings in front", 20)
        self.assertEqual(self.complaints(), [])

    def test_test_notice(self):
        """It arrives as any other: on the screen, or in silence."""
        self.show()
        self.pointer.click(*self.foot("Enviar aviso de teste"))
        self.check_cards()
        self.capture("notices-app-test")
        self.check_stored("Aviso de teste")
        self.check_cards(False, 12)
        self.pointer.click(*self.tool(0))
        wait_for(lambda: "Quiet=true" in self.scene.preferences.read_text(), "do not disturb", 5)
        self.pause(0.5)
        self.pointer.click(*self.foot("Enviar aviso de teste"))
        self.pause(1)
        self.assertFalse(self.cards())
        self.check_stored("Aviso de teste")
        self.capture("notices-app-quiet")
        self.assertEqual(self.complaints(), [])

    def test_both_places(self):
        """What is done in the application is seen in the panel, and the other way round."""
        window = self.show()
        for title in ("Um", "Dois", "Três"):
            self.tell("-a", "Alacritty", title, "Texto")
        self.check_stored("Três", "Dois", "Um")
        self.check_cards(False, 15)
        self.scene.in_window(window, "workspace.activeWindow = w")
        self.pointer.click(*self.at(WHERE["list"]["rows"][0]["remove"]))
        self.check_stored("Dois", "Um")
        self.pointer.click(*self.tool(1))
        wait_for(lambda: self.states() == [True, True], "both as read", 5)
        self.closed = len(self.scene.surfaces())
        self.open_calendar()
        self.capture("notices-app-and-panel")
        # Previous, next, the day, its way to the calendar, the three buttons, and the first notice.
        for _ in range(8):
            self.press("tab")
        self.press("delete")
        self.check_stored("Um")
        self.press("escape")
        self.check_closed()
        self.check_active(window)
        self.pointer.click(*self.tool(2))
        wait_for(lambda: not self.file.exists(), "no history", 5)
        self.pause(0.5)
        self.capture("notices-app-empty")
        self.assertEqual(self.complaints(), [])

    def test_once(self):
        """Opening it again brings the same window, and the menu of applications has it."""
        window = self.show()
        self.scene.in_window(window, "w.minimized = true")
        self.assertEqual(self.run_app().wait(15), 0)
        self.check_active(window)
        self.scene.in_window(window, "w.closeWindow()")
        wait_for(lambda: self.app() is None, "no window", 5)
        self.keyboard.press("meta", "k")
        wait_for(lambda: any(one["layer"] == OVERLAY and one["active"] for one in self.scene.surfaces()), "the menu", 5)
        self.keyboard.type("avisos")
        self.pause(0.5)
        self.capture("notices-app-launcher")
        self.keyboard.press("enter")
        wait_for(lambda: self.app() and self.app()["active"], "the application again", 20)
        self.assertEqual(self.complaints(), [])


if __name__ == "__main__":
    unittest.main(verbosity=2)

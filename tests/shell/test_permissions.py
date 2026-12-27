#!/usr/bin/env python3
"""Spec 0020, R8 and R9: what the shell asks for polkit, with a polkit that only exists for the test. The shell of
these sessions has an invented conversation about the password, so none of them reaches PAM of this computer."""

import time
import unittest

from quick_panel import QuickPanel
from shell_scene import BUILD, wait_for
from simulated_services import SimulatedServices

PASSWORD = "orla-teste"  # Of tests/support/fake_conversation.cpp.
REQUEST = "É preciso autenticar para instalar pacotes"


class PermissionsTest(QuickPanel):
    def open(self, *arguments, system=("permissions",), **options):
        scene = super().open(*arguments, system=system, appearance={"Motion": False}, **options)
        self.assertEqual(self.check_asked("permissions", "agent")[2], "unix-session")
        return scene

    def ask(self, kind="usual", message=REQUEST, *command):
        self.services.tell("permissions", "ask", kind, message, *command)

    def check_answer(self, cookie, result):
        self.assertEqual(self.check_asked("permissions", "answer", cookie)[3], result)

    def test_allowed(self):
        """Over everything, with the keyboard, and it goes back to the window (R8)."""
        scene = self.open()
        window = self.start_application()
        scene.in_window(window, "w.fullScreen = true")
        self.pause(0.5)
        self.ask("usual", REQUEST, "/usr/bin/pacman -S orla")
        self.check_question()
        self.capture("permissions-question")
        self.assertIsNone(scene.active())
        self.keyboard.type("senha-errada")
        self.keyboard.press("enter")
        self.pause(0.8)
        self.check_question()
        self.capture("permissions-wrong")
        self.keyboard.type(PASSWORD)
        self.keyboard.press("enter")
        self.check_answer("usual-1", "allowed")
        self.check_question(False)
        self.check_active(window)
        self.check_nowhere("senha-errada")
        self.check_nowhere(PASSWORD)
        self.assertEqual(self.complaints(), [])

    def test_refused(self):
        """By Escape, and by whoever asked (R8)."""
        self.open()
        window = self.start_application()
        self.ask()
        self.check_question()
        self.keyboard.press("escape")
        self.check_answer("usual-1", "cancelled")
        self.check_question(False)
        self.check_active(window)
        self.ask()
        self.check_question()
        self.keyboard.type("orla")
        self.services.tell("permissions", "withdraw", "usual-2")
        self.check_answer("usual-2", "cancelled")
        self.check_question(False)
        self.check_active(window)
        # Three wrong ones are enough, and a message says so.
        self.ask()
        self.check_question()
        for _ in range(3):
            self.keyboard.type("errada")
            self.keyboard.press("enter")
            self.pause(0.9)
        self.check_answer("usual-3", "denied")
        self.capture("permissions-denied")
        self.check_question(False)
        self.assertEqual(self.complaints(), [])

    def test_one_after_the_other(self):
        """Two programs at once, while the person is in the panel (R8)."""
        self.open()
        self.open_panel()
        self.ask("code", "A primeira")
        self.ask("finger", "A segunda")
        self.check_question()
        self.keyboard.type(PASSWORD)
        self.keyboard.press("enter")
        self.pause(0.6)
        self.capture("permissions-code")
        self.keyboard.type("246810")
        self.keyboard.press("enter")
        self.check_answer("code-1", "allowed")
        self.pause(0.3)
        self.capture("permissions-finger")
        self.check_answer("finger-2", "allowed")
        self.check_question(False)
        self.assertTrue(self.is_open(), "the panel is still there")
        self.assertEqual(self.complaints(), [])

    def test_other_account(self):
        self.open()
        self.services.tell("permissions", "accounts", 0, 1000)
        self.ask()
        self.check_question()
        self.capture("permissions-accounts")
        # From the text: the button that shows it, and the other account.
        self.keyboard.press("tab")
        self.keyboard.press("tab")
        self.keyboard.press("space")
        self.pause(0.6)
        self.capture("permissions-other-account")
        self.keyboard.type(PASSWORD)
        self.keyboard.press("enter")
        self.check_answer("usual-1", "allowed")
        self.assertEqual(self.complaints(), [])

    def test_never_for_the_computer(self):
        """While Orla is developed, it does not answer for a session with real services (R9)."""
        services = SimulatedServices(system=("permissions",))
        self.addCleanup(services.close)
        self.services = services
        super(QuickPanel, self).open(services=services, loaded=services.preload(BUILD) | {"ORLA_SERVICE_MODE": "host"})
        self.assertIsNone(services.was_asked("permissions", "agent", patience=2))
        self.assertEqual(self.complaints(), [])

    def test_the_shell_ends_while_it_asks(self):
        """The next one asks again from the beginning, and polkit was told (R8)."""
        scene = self.open()
        self.ask()
        self.check_question()
        scene.kill_shell()
        self.assertIsNotNone(self.services.was_asked("permissions", "answer", "usual-1", patience=8))
        time.sleep(0.5)
        scene.open()
        self.check_asked("permissions", "agent")
        self.ask()
        wait_for(self.in_question, "the question of the new shell", 8)


if __name__ == "__main__":
    unittest.main(verbosity=2)

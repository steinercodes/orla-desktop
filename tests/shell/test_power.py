#!/usr/bin/env python3
"""Spec 0019: the battery, the modes of energy and what ends the session of the computer, with services that only exist for
the test. An order to turn off reaches one of them, and never this computer."""

import subprocess
import sys
import unittest

from quick_panel import OVERLAY, QuickPanel
from shell_scene import ROOT, wait_for

STUBBORN = ROOT / "tests/support/stubborn_window.py"
# In the menu of the gear, from its first entry. Nothing can lock here.
LEAVE, SUSPEND, RESTART, TURN_OFF = range(4)


class PowerTest(QuickPanel):
    def open(self, *arguments, system=("power",), **options):
        return super().open(*arguments, system=system, appearance={"Motion": False}, **options)

    def tell(self, *order):
        self.services.tell("power", *order)

    def check_asked(self, *wanted, patience=8):
        self.assertIsNotNone(self.services.was_asked("power", *wanted, patience=patience),
                             f"nobody asked for {wanted}: {self.services.asked}")

    def check_not_asked(self, *wanted):
        self.assertIsNone(self.services.was_asked("power", *wanted, patience=1), f"somebody asked for {wanted}")

    def choose(self, entry):
        """In the menu of the gear, by the keyboard."""
        self.pointer.click(1410, 25)
        self.pause()
        for _ in range(entry + 1):
            self.keyboard.press("down")
        self.keyboard.press("enter")

    def in_question(self):
        """It covers the whole monitor, and has the keyboard."""
        return any(one["layer"] == OVERLAY and one["area"][2:] == list(self.size) and one["active"] for one in self.scene.surfaces())

    def check_question(self, there=True):
        wait_for(lambda: self.in_question() == there, "a question" if there else "no question", 8)
        self.pause(0.8 if there else 0.2)  # An Enter in the first moment is not an answer.

    def preference(self, group, key):
        return subprocess.run(["kreadconfig6", "--file", "orlarc", "--group", group, "--key", key], env=self.session.environment,
                              capture_output=True, text=True, timeout=10).stdout.strip()

    def test_battery(self):
        """It is in the bar and in the panel, and Orla tells once when it is low (R2, R4)."""
        self.open()
        self.capture("power-bar")
        cards = len(self.scene.surfaces())
        self.tell("battery", "discharging", 19, 40)
        wait_for(lambda: len(self.scene.surfaces()) > cards, "a notice", 5)
        self.capture("power-low")
        self.tell("battery", "charging", 19, 90)
        wait_for(lambda: len(self.scene.surfaces()) == cards, "no notice any more", 5)
        self.assertEqual(self.complaints(), [])

    def test_modes(self):
        """The choice changes the computer and Orla, and another program does too (R5)."""
        scene = self.open()
        self.run_settings("power")
        self.capture("power-settings")
        self.keyboard.press("ctrl", "f")
        self.keyboard.type("economia")  # The one of the first page.
        self.pause(0.15)
        self.keyboard.press("enter")
        self.pause(0.25)
        self.keyboard.press("space")
        self.check_asked("profile", "power-saver")
        wait_for(lambda: self.preference("Appearance", "PowerSaving") == "true", "Orla that saves energy", 5)
        self.capture("power-saving")
        self.tell("profile", "performance")
        wait_for(lambda: self.preference("Appearance", "PowerSaving") == "false", "Orla with all of its effects", 5)
        self.assertEqual(len(scene.applications()), 1)
        self.assertEqual(self.complaints(), [])

    def test_turns_off(self):
        """Only after the answer, and with every window closed (R6)."""
        scene = self.open()
        self.start_application()
        self.choose(TURN_OFF)
        self.check_question()
        self.capture("power-question")
        self.keyboard.press("escape")
        self.check_question(False)
        self.check_not_asked("turn-off")
        self.assertEqual(len(scene.applications()), 1)
        self.choose(TURN_OFF)
        self.check_question()
        self.keyboard.press("enter")
        self.check_asked("turn-off")
        self.assertEqual(scene.applications(), [])
        self.assertEqual(self.complaints(), [])

    def test_from_the_panels(self):
        """The buttons of the menu of applications and of the quick panel, by the keyboard (R13)."""
        self.open()
        self.open_panel()
        # The last control, from the first one.
        self.keyboard.press("shift", "tab")
        self.keyboard.press("space")
        self.check_question()
        self.keyboard.press("escape")
        self.check_question(False)
        self.scene.command("ToggleLauncher")
        self.pause(0.6)
        self.keyboard.press("shift", "tab")
        self.keyboard.press("shift", "tab")
        self.keyboard.press("space")
        self.check_question()
        self.keyboard.press("enter")
        self.check_asked("restart")
        self.assertEqual(self.complaints(), [])

    def test_window_that_stays(self):
        """It stops everything, and a second time does it anyway (R6)."""
        scene = self.open()
        self.start_application(sys.executable, str(STUBBORN))
        surfaces = len(scene.surfaces())
        self.choose(RESTART)
        self.check_question()
        self.keyboard.press("enter")
        self.check_question(False)
        wait_for(lambda: len(scene.surfaces()) > surfaces, "a message", 10)
        self.capture("power-stays")
        self.check_not_asked("restart")
        self.assertEqual(len(scene.applications()), 1)
        self.choose(RESTART)
        self.check_question()
        self.keyboard.press("enter")
        self.check_asked("restart")
        self.assertEqual(self.complaints(), [])

    def test_blocked(self):
        """A program that is at something important is on the question, and there is nothing to confirm (R7)."""
        scene = self.open()
        self.start_application()
        self.tell("block", "shutdown", "Pacman", "Atualizando os pacotes do sistema")
        self.choose(TURN_OFF)
        self.check_question()
        self.capture("power-blocked")
        self.keyboard.press("enter")
        self.check_question(False)
        self.check_not_asked("turn-off")
        self.assertEqual(len(scene.applications()), 1)
        # Suspending is something else.
        self.choose(SUSPEND)
        self.check_asked("suspend")
        self.assertEqual(self.complaints(), [])

    def test_refused(self):
        scene = self.open()
        surfaces = len(scene.surfaces())
        self.tell("refuse")
        self.choose(SUSPEND)
        self.check_asked("suspend")
        wait_for(lambda: len(scene.surfaces()) > surfaces, "a message", 5)
        self.assertEqual([line for line in self.complaints() if "did not accept" not in line], [])


if __name__ == "__main__":
    unittest.main(verbosity=2)

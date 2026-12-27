#!/usr/bin/env python3
"""Spec 0024: the account of the person in the shell and in the settings, and the way to another one. The accounts, the
login screen and the lock of the compositor only exist for the test."""

import unittest

from shell_scene import BUILD, change_preference, wait_for
from test_lock import LockTest

SETTINGS = BUILD / "bin/orla-settings"
SYSTEM = ("accounts", "hostname", "gdm", "power", "wifi")
# From the corner of the window of the settings (tests/visual/reference/settings.json).
SAIL = (511, 239)
# The account in the foot of the launcher, in 1440 × 900.
ACCOUNT = (395, 750)


class AccountsTest(LockTest):
    def open_settings(self, section):
        self.session.start(SETTINGS, section, private_home=True, stderr=self.scene.log)
        window = wait_for(lambda: next((w for w in self.scene.windows() if w["name"] == "orla-settings" and w["active"]), None),
                          "the settings")
        self.pause(0.6)
        return window

    def test_picture_is_the_same_everywhere(self):
        """In the settings, in the launcher, on the lock screen and in the service that the login screen asks (R2)."""
        self.open(system=SYSTEM)
        window = self.open_settings("user")
        self.pointer.click(window["area"][0] + SAIL[0], window["area"][1] + SAIL[1])
        self.check_asked("accounts", "icon", "visitante", True)
        self.capture("accounts-settings")
        wait_for(lambda: self.written("Greeter", "LnF", "Appearance", "FaceSymbol") == "fSail", "the picture for the lock", 5)
        self.scene.command("ToggleLauncher")
        self.pause(0.6)
        self.capture("accounts-launcher")
        self.keyboard.press("escape")
        self.pause()
        # A photograph is read by the lock screen itself.
        change_preference(self.session, "Account", "Face", "serra")
        change_preference(self.session, "Account", "Color", "coral")
        wait_for(lambda: self.written("Greeter", "LnF", "Appearance", "FacePicture").endswith("serra-l.jpg"), "the photograph", 5)
        wait_for(lambda: self.written("Greeter", "LnF", "Appearance", "FaceAccent") == "coral", "its color", 5)
        self.lock_session()
        self.keyboard.press("space")
        self.pause(0.8)
        self.capture("accounts-lock")
        self.enter()
        self.check_opens()
        self.assertEqual(self.complaints(), [])

    def test_launcher_leads_to_the_account(self):
        self.open(system=SYSTEM)
        self.scene.command("ToggleLauncher")
        self.pause(0.6)
        self.pointer.click(*ACCOUNT)
        wait_for(lambda: any(w["name"] == "orla-settings" and w["active"] for w in self.scene.windows()), "the settings", 10)
        self.pause(0.6)
        self.capture("accounts-from-launcher")
        self.assertEqual(self.complaints(), [])

    def test_password_of_a_new_account(self):
        """It only leaves the settings as a hash, for the service. Not in a file, a journal or an argument (R5, R6)."""
        password = "areia fina 3"
        self.open(system=SYSTEM)
        self.open_settings("user")
        self.find("Nova conta")
        self.keyboard.press("space")
        self.pause(0.5)
        for answer in ("Bento Farol", password, password):
            self.keyboard.type(answer)
            self.pause(0.2)
            self.capture("accounts-new")
            self.keyboard.press("enter")
            self.pause(0.5)
        self.check_asked("accounts", "create", "bento", "Bento Farol")
        told = self.services.was_asked("accounts", "password", "bento")
        self.assertTrue(told[3].startswith("$"), told)
        self.check_nowhere(password)
        self.assertEqual(self.complaints(), [])

    def switch(self):
        """In the menu of the gear, the last button of the bar."""
        self.scene.command("FocusBar")
        self.pause()
        self.keyboard.press("left")
        self.keyboard.press("enter")
        self.pause()
        self.capture("accounts-menu")
        for _ in range(self.LINES_AFTER + 1):
            self.keyboard.press("up")
        self.keyboard.press("enter")

    # Leave, suspend, restart and turn off.
    LINES_AFTER = 4

    def test_switch_only_after_the_lock(self):
        """(R8) First what is open is closed to everybody, and only then somebody else can be there."""
        self.open(system=SYSTEM)
        self.lock.tell("slow", "700")
        self.switch()
        self.lock.wait("lock")
        self.assertIsNone(self.services.was_asked("gdm", "display", patience=0.4))
        self.check_asked("gdm", "display")
        self.lock.tell("unlock")
        # One that was left there comes back.
        self.services.tell("power", "greeter")
        self.lock.tell("slow", "0")
        self.pause()
        self.switch()
        self.check_asked("power", "activate", "c9")
        self.lock.tell("unlock")
        # And without a lock there is no change.
        self.lock.tell("refuse")
        self.pause()
        self.switch()
        self.lock.wait("lock")
        self.assertIsNone(self.services.was_asked("power", "activate", patience=1))
        self.capture("accounts-refused")


if __name__ == "__main__":
    unittest.main(verbosity=2)

#!/usr/bin/env python3
"""Spec 0023, R3: how Orla looks, for the applications that ask the portal."""

import json
from pathlib import Path
import sys
import time
import unittest

from gi.repository import GLib

from portal_scene import PortalScene

NAMESPACE = "org.freedesktop.appearance"
NOBODY, DARK, LIGHT = 0, 1, 2
MARE = (11, 116, 128)  # The accent of the light theme.
PATIENCE = 1  # Second, for a change to reach an application.


class SettingsTest(unittest.TestCase):
    def setUp(self):
        self.scene = PortalScene({"Settings": "orla"})
        self.addCleanup(self.scene.close)
        self.client = self.scene.client

    def values(self):
        return self.client.call("Settings", "ReadAll", "as", [NAMESPACE])[0].get(NAMESPACE)

    def test_tells_the_appearance_of_orla(self):
        values = self.values()
        self.assertEqual((values["color-scheme"], values["contrast"], values["reduced-motion"]), (LIGHT, 0, 0))
        self.assertEqual(tuple(round(part * 255) for part in values["accent-color"]), MARE)
        self.assertEqual(self.client.call("Settings", "ReadOne", "ss", NAMESPACE, "color-scheme"), (LIGHT,))
        # What other desktops have is not here, and whoever asks for it gets an error of the standard.
        self.assertEqual(self.client.call("Settings", "ReadAll", "as", ["org.gnome.*"]), ({},))
        with self.assertRaisesRegex(GLib.Error, "NotFound"):
            self.client.call("Settings", "ReadOne", "ss", NAMESPACE, "font")

    def test_each_change_is_told_once(self):
        heard = self.client.follow("Settings", "SettingChanged")
        for preferences, expected in (({"Theme": "dark"}, {"color-scheme": DARK, "accent-color": None}),
                                      ({"HighContrast": True}, {"contrast": 1}),
                                      ({"Motion": False}, {"reduced-motion": 1}),
                                      ({"Accent": "coral"}, {"accent-color": None})):
            with self.subTest(**preferences):
                del heard[:]
                self.scene.services.set_appearance(**preferences)
                started = time.monotonic()
                while len(heard) < len(expected) and time.monotonic() < started + PATIENCE:
                    self.client.listen()
                    time.sleep(0.01)
                time.sleep(0.3)
                self.client.listen()
                told = {key: value for _, key, value in heard}
                # High contrast also changes the accent.
                self.assertEqual({key: told.get(key) if wanted is not None else None for key, wanted in expected.items()}, expected)
                self.assertLessEqual(set(expected), set(told))
                self.assertEqual(len(heard), len(told))
                self.assertEqual({key: self.values()[key] for key in told}, told)

    def test_a_real_program_follows(self):
        written = self.scene.session.home / "look.json"
        self.scene.services.start("themed", sys.executable, "-W", "ignore", Path(__file__).with_name("themed_program.py"), written)
        look = lambda: json.loads(written.read_text())  # noqa: E731
        self.scene.until(written.exists, "the program", 20)
        self.assertEqual((look()["dark"], look()["highContrast"]), (False, False))
        self.scene.services.set_appearance(Theme="dark")
        self.scene.until(lambda: look()["dark"], "the dark theme", PATIENCE)
        self.scene.services.set_appearance(HighContrast=True)
        self.scene.until(lambda: look()["highContrast"], "the high contrast", PATIENCE)
        accent = look()["accent"]
        self.scene.services.set_appearance(Theme="light", Accent="coral")
        self.scene.until(lambda: not look()["dark"] and look()["accent"] != accent, "the light theme and the accent", PATIENCE)
        self.assertEqual(self.scene.complaints(), [])


if __name__ == "__main__":
    unittest.main()

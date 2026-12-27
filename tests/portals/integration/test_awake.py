#!/usr/bin/env python3
"""Spec 0023, R7: a program that plays something keeps the monitors on, for as long as it is there."""

import subprocess
import time
import unittest

from gi.repository import GLib

from portal_scene import PortalScene, change_preference
from sandbox import SandboxedApp

SANDBOXED = "org.example.Player"
MINUTE = 60


class AwakeTest(unittest.TestCase):
    def setUp(self):
        self.scene = PortalScene({"Inhibit": "orla"}, shell=True)
        self.addCleanup(self.scene.close)

    def on(self):
        answer = subprocess.run(["kscreen-doctor", "--dpms", "show"], env=self.scene.session.environment,
                                capture_output=True, text=True, timeout=10)
        return "off" not in (answer.stdout + answer.stderr).lower()

    def held(self):
        return self.scene.services.busctl(
            "org.kde.Solid.PowerManagement.PolicyAgent", "/org/kde/Solid/PowerManagement/PolicyAgent",
            "org.kde.Solid.PowerManagement.PolicyAgent", "HasInhibition", "u", "4")[0]

    def test_sandboxed_player_keeps_the_monitors_on(self):
        self.assertFalse(self.held())
        application = SandboxedApp(self.scene, SANDBOXED, "awake", str(MINUTE + 12))
        self.addCleanup(application.close)
        self.scene.until(self.held, "the request")
        change_preference(self.scene.session, "Power", "ScreenOff", "1")
        self.scene.pointer.move(300, 300)
        time.sleep(MINUTE + 8)
        self.assertTrue(self.on())
        self.assertEqual(application.report(), {})
        # It ended without taking the request back.
        self.scene.until(lambda: not self.held(), "the end of the request")
        self.scene.until(lambda: not self.on(), "the monitors off", MINUTE + 15)
        self.assertEqual(self.scene.complaints(), [])

    def test_ends_with_the_request_and_with_the_programs(self):
        first, second = self.scene.client, self.scene.application()
        reason = {"reason": GLib.Variant("s", "Um filme " * 200)}
        request = first.request("Inhibit", "Inhibit", "su", "", 8, **reason)
        second.request("Inhibit", "Inhibit", "su", "", 8 | 4, **reason)
        self.scene.until(self.held, "the requests")
        request.close()
        time.sleep(0.5)
        self.assertTrue(self.held())
        second.close()
        self.scene.until(lambda: not self.held(), "the end of both")
        # Without the part about the monitors it is accepted, and there is nothing to keep.
        self.scene.application().request("Inhibit", "Inhibit", "su", "", 1)
        time.sleep(0.5)
        self.assertFalse(self.held())
        third = self.scene.application()
        third.request("Inhibit", "Inhibit", "su", "", 8)
        self.scene.until(self.held, "another request")
        self.scene.services.stop("orla")
        self.scene.until(lambda: not self.held(), "the end of the portal")


if __name__ == "__main__":
    unittest.main()

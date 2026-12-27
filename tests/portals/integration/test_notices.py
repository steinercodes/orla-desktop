#!/usr/bin/env python3
"""Spec 0023, R4 and R9: the notices of applications that only reach the session through the portal, in the shell of Orla."""

import json
from pathlib import Path
import time
import unittest

from gi.repository import GLib

from portal_scene import PortalScene
from sandbox import SandboxedApp

SANDBOXED = "org.example.Meeting"
WIDTH = 350  # Of the cards, in the bottom right corner.


class NoticesTest(unittest.TestCase):
    def setUp(self):
        self.scene = PortalScene({"Notification": "orla"}, shell=True)
        self.addCleanup(self.scene.close)
        self.scene.install_entry(SANDBOXED, "Reuniões", StartupNotify="true")
        time.sleep(3)  # Until the list of applications is read again.
        self.file = Path(self.scene.session.environment["XDG_STATE_HOME"]) / "orla/notices.json"

    def stored(self):
        return json.loads(self.file.read_text())["notices"] if self.file.exists() else []

    def card(self):
        """The window of the cards of the shell."""
        found = [w for w in self.scene.windows("orla-shell") if w["x"] > 900 and w["width"] < 500 and w["height"] > 800]
        return found[0] if found else None

    def check_report(self, application, name, action, target):
        report = application.report()
        self.assertEqual(len(report["heard"]), 1)
        (number, heard, parameters) = report["heard"][0]
        self.assertEqual((number, heard, parameters[:-1]), ("meeting", action, target))
        # Lets its window come to the front.
        self.assertTrue(parameters[-1]["activation-token"], name)

    def send(self):
        application = SandboxedApp(self.scene, SANDBOXED, "notice", str(self.picture()))
        self.addCleanup(application.close)
        self.scene.until(self.card, "the card", 15)
        self.scene.until(lambda: len(self.stored()) == 1, "only one notice in the list")
        return application

    def picture(self):
        """Any that a sandbox also has."""
        return next(path for path in sorted(Path("/usr/share/icons/hicolor/48x48/apps").glob("*.png")))

    def test_a_sandboxed_application_tells_something_and_gets_the_answer(self):
        application = self.send()
        notice = self.stored()[0]
        self.assertEqual((notice["name"], notice["title"], notice["body"]),
                         ("Reuniões", "Reunião às 15h", "Sala <b>azul</b>, com a equipe."))
        picture = self.scene.capture()
        picture.save(str(self.scene.output("notice")))
        # The first of its two buttons.
        self.scene.pointer.click(*self.button())
        self.check_report(application, "the button", "join", ["azul"])
        self.scene.until(lambda: not self.card(), "the card to leave")
        self.assertEqual(self.scene.complaints(), [])

    def button(self):
        return 1440 - 14 - WIDTH + 14 + 34 + 12 + 30, 886 - 14 - 14

    def test_the_notice_itself_is_also_an_answer(self):
        application = self.send()
        x, y = self.button()
        self.scene.pointer.click(x + 120, y - 60)
        self.check_report(application, "the notice", "show", ["meeting-7"])

    def test_too_much_does_not_stop_anybody(self):
        client = self.scene.application(SANDBOXED)
        text = lambda value: GLib.Variant("s", value)  # noqa: E731
        for number in range(400):
            client.call("Notification", "AddNotification", "sa{sv}", f"n{number}",
                        {"title": text("Título " * 500), "body": text("texto " * 5000)})
        self.scene.until(lambda: self.stored(), "the first ones")
        self.assertLessEqual(len(self.stored()), 60)
        # Both still answer.
        self.assertTrue(client.call("Notification", "RemoveNotification", "s", "n1") == ())
        self.assertIsNone(self.scene.services.processes["orla"].poll())
        self.assertTrue(self.scene.services.busctl("org.freedesktop.Notifications", "/org/freedesktop/Notifications",
                                                   "org.freedesktop.Notifications", "GetCapabilities"))


if __name__ == "__main__":
    unittest.main()

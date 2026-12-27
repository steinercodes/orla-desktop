#!/usr/bin/env python3
"""Our own permission and capture screens in the nested session, which does not declare itself to be KDE."""

import unittest

from portal_client import ACCEPTED, CANCELLED
from portal_scene import PortalScene, delivered_file
from portal_services import CONSENT
import screen


class ConsentTest(unittest.TestCase):
    def setUp(self):
        self.scene = PortalScene(CONSENT)
        self.addCleanup(self.scene.close)
        self.window = self.scene.open_window()

    def pictures(self):
        return sorted(self.scene.services.pictures.rglob("*.png"))

    def stored(self, app_id=""):
        """What the permission store remembers about screenshots, by application."""
        _, permissions = self.scene.services.busctl(
            "org.freedesktop.impl.portal.PermissionStore", "/org/freedesktop/impl/portal/PermissionStore",
            "org.freedesktop.impl.portal.PermissionStore", "Lookup", "ss", "screenshot", "screenshot")[::-1]
        return permissions.get(app_id)

    def test_the_session_is_not_kde(self):
        self.assertEqual(self.scene.services.environment["XDG_CURRENT_DESKTOP"], "OrlaDev")

    def test_the_first_key_refuses_and_no_picture_exists(self):
        request = self.scene.client.screenshot()
        self.scene.dialog()
        self.scene.keyboard.press("enter")
        self.assertNotEqual(request.wait()[0], ACCEPTED)
        self.assertEqual(self.pictures(), [])

    def test_a_key_pressed_too_early_does_nothing(self):
        """Somebody typing when the question appears must not answer it."""
        request = self.scene.client.screenshot()
        for _ in range(12):
            self.scene.keyboard.press("space")
        self.assertFalse(request.answered() and request.reply[0] == ACCEPTED)
        if not request.answered():
            self.scene.dialog()
            self.scene.keyboard.press("escape")
        self.assertNotEqual(request.wait()[0], ACCEPTED)
        self.assertEqual(self.pictures(), [])

    def test_allowed_picture_shows_the_nested_session_without_the_question(self):
        before = self.scene.capture()
        request = self.scene.client.screenshot()
        self.scene.allow()
        code, result = request.wait()
        self.assertEqual(code, ACCEPTED)
        path = delivered_file(result)
        self.assertEqual(self.pictures(), [path])
        picture = screen.Image.load(path)
        self.assertEqual((picture.width, picture.height), (1440, 900))
        # The window changes only where it shows that it has the keyboard.
        for region in ((0, 0, 1440, 370), (0, 430, 1440, 470)):
            self.assertEqual(picture.crop(*region).data, before.crop(*region).data)

    def test_an_unidentified_program_is_asked_every_time(self):
        for _ in range(3):
            request = self.scene.client.screenshot()
            self.scene.allow()
            self.assertEqual(request.wait()[0], ACCEPTED)
            self.assertEqual(self.stored(), ["ask"])
        self.assertEqual(len(self.pictures()), 3)

    def test_escape_is_not_remembered_as_a_refusal(self):
        for _ in range(2):
            request = self.scene.client.screenshot()
            self.scene.dialog()
            self.scene.keyboard.press("escape")
            self.assertNotEqual(request.wait()[0], ACCEPTED)
        self.assertEqual(self.stored(), ["ask"])
        self.assertEqual(self.pictures(), [])

    def test_escape_leaves_an_identified_program_free_to_ask_again(self):
        self.scene.install_entry("org.example.Known", "Known program")
        known = self.scene.application("org.example.Known")
        for _ in range(2):
            request = known.screenshot()
            self.scene.dialog()
            self.scene.keyboard.press("escape")
            self.assertNotEqual(request.wait()[0], ACCEPTED)
            self.assertIsNone(self.stored("org.example.Known"))

    def test_allowing_an_identified_program_is_remembered_until_revoked(self):
        """The central service stores this answer by itself. It is a permission that the user can take back."""
        self.scene.install_entry("org.example.Known", "Known program")
        known = self.scene.application("org.example.Known")
        request = known.screenshot()
        self.scene.allow()
        self.assertEqual(request.wait()[0], ACCEPTED)
        self.assertEqual(self.stored("org.example.Known"), ["yes"])
        self.assertEqual(known.screenshot().wait()[0], ACCEPTED)
        # Only for that program.
        request = self.scene.client.screenshot()
        self.scene.dialog()
        self.scene.keyboard.press("escape")
        self.assertNotEqual(request.wait()[0], ACCEPTED)
        self.scene.services.busctl(
            "org.freedesktop.impl.portal.PermissionStore", "/org/freedesktop/impl/portal/PermissionStore",
            "org.freedesktop.impl.portal.PermissionStore", "DeletePermission", "sss", "screenshot", "screenshot",
            "org.example.Known")
        request = known.screenshot()
        self.scene.dialog()
        self.scene.keyboard.press("enter")
        self.assertNotEqual(request.wait()[0], ACCEPTED)
        self.assertEqual(len(self.pictures()), 2)

    def test_interactive_capture_asks_and_can_be_cancelled(self):
        request = self.scene.client.screenshot(interactive=True)
        self.scene.dialog()
        self.scene.keyboard.press("escape")
        self.assertEqual(request.wait()[0], CANCELLED)
        request = self.scene.client.screenshot(interactive=True)
        self.scene.choose(1)
        code, result = request.wait()
        self.assertEqual(code, ACCEPTED)
        self.assertEqual(self.pictures(), [delivered_file(result)])

    def test_questions_wait_for_each_other(self):
        first, second = self.scene.client, self.scene.application()
        requests = [first.screenshot(interactive=True), second.screenshot(interactive=True)]
        question = self.scene.dialog()
        self.scene.keyboard.press("escape")
        requests[0].wait()
        self.assertFalse(requests[1].answered())
        self.scene.dialog(after=question["id"])
        self.scene.keyboard.press("escape")
        self.assertEqual(requests[1].wait()[0], CANCELLED)

    def test_the_question_leaves_with_the_program_that_asked(self):
        program = self.scene.application()
        program.screenshot(interactive=True)
        self.scene.dialog()
        program.close()
        self.scene.until(lambda: not self.scene.dialog_visible(), "the question to leave")
        self.assertEqual(self.pictures(), [])


if __name__ == "__main__":
    unittest.main()

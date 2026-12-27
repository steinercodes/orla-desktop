#!/usr/bin/env python3
"""Screen sharing with real pictures over PipeWire, chosen and ended in our own screens."""

import time
import unittest

from portal_client import ACCEPTED, CANCELLED, MONITOR, WINDOW
from portal_scene import PortalScene, StreamReader
from portal_services import CONFIGURED, CONSENT

CYCLES = 20
TITLE_BAR = 36


class SharingScene(unittest.TestCase):
    interfaces, options = CONSENT, {}

    def setUp(self):
        self.scene = PortalScene(self.interfaces, **self.options)
        self.addCleanup(self.scene.close)
        self.window = self.scene.open_window()

    def share(self, position, client=None, **options):
        client = client or self.scene.client
        session = client.create_share(**options)
        request = client.start_share(session)
        self.scene.choose(position)
        code, result = request.wait()
        self.assertEqual(code, ACCEPTED)
        self.assertEqual(len(result["streams"]), 1)
        return session, result["streams"][0]

    def watch(self, session, stream, client=None):
        reader = StreamReader(client or self.scene.client, session, stream)
        self.addCleanup(reader.close)
        return reader

    def assert_nothing_shared(self):
        self.scene.until(lambda: not self.scene.services.video_nodes(), "streams to end")
        self.scene.until(lambda: not self.scene.notices(), "the notice to leave")


class SharingTest(SharingScene):
    def test_refused_sharing_creates_no_stream(self):
        for key in ("escape", "enter"):
            session = self.scene.client.create_share()
            request = self.scene.client.start_share(session)
            self.scene.dialog()
            self.scene.keyboard.press(key)
            self.assertEqual(request.wait(), (CANCELLED, {}))
            self.assert_nothing_shared()

    def test_monitor_shows_the_screen_but_not_our_own_windows(self):
        """KWin leaves out the windows of the program that asked for the stream, so viewers see no notice."""
        without_notice = self.scene.capture()
        session, stream = self.share(1)
        self.assertEqual(stream[1]["source_type"], MONITOR)
        self.assertEqual(stream[1]["size"], (1440, 900))
        notice = self.scene.until(self.scene.notices, "the notice")[0]
        reader = self.watch(session, stream)
        picture = reader.newest()
        corner = [int(notice[key]) for key in ("x", "y", "width", "height")]
        self.assertNotEqual(self.scene.capture().crop(*corner).data, without_notice.crop(*corner).data)
        # The text field has a blinking cursor.
        for region in ((0, 0, 1440, 370), (0, 430, 1440, 470)):
            self.assertEqual(picture.crop(*region).data, without_notice.crop(*region).data)
        # Not even the next question, with the names of the other windows.
        known = len(reader.frames())
        self.scene.client.screenshot(interactive=True)
        self.scene.dialog()
        self.scene.until(lambda: len(reader.frames()) > known, "a later picture")
        self.assertEqual(reader.newest().crop(0, 430, 1440, 470).data, without_notice.crop(0, 430, 1440, 470).data)

    def test_window_shows_only_that_window_while_another_covers_it(self):
        session, stream = self.share(2)
        self.assertEqual(stream[1]["source_type"], WINDOW)
        reader = self.watch(session, stream)
        alone = reader.newest()
        self.assertEqual((alone.width, alone.height), (self.window["width"], self.window["height"]))
        known = len(reader.frames())
        cover = self.scene.open_window()
        self.assertTrue(cover["active"])
        self.assertLess(abs(cover["x"] - self.window["x"]), 100)
        self.scene.keyboard.type("secret")
        # The covered window lost the keyboard, which it also shows in its title bar and text field.
        covered = reader.newest(known + 1)
        body = (0, 220, alone.width, alone.height - 230)
        self.assertEqual(covered.crop(*body).data, alone.crop(*body).data)
        self.assertNotEqual(self.scene.capture().crop(400, 232, 640, 436).data, covered.data)

    def test_ends_from_the_notice(self):
        session, stream = self.share(2)
        self.watch(session, stream).newest()
        self.scene.stop_sharing()
        self.scene.until(lambda: self.scene.client.session_closed(session), "the application to be told")
        self.assert_nothing_shared()

    def test_ends_when_the_application_closes_or_crashes(self):
        session, _ = self.share(2)
        self.scene.client.close_share(session)
        self.assert_nothing_shared()
        crashing = self.scene.application()
        self.share(1, crashing)
        self.scene.until(self.scene.notices, "the notice")
        crashing.close()
        self.assert_nothing_shared()

    def test_session_that_closes_before_the_picture(self):
        """KWin may not have answered yet. The application gets an answer either way, and nothing stays shared."""
        for _ in range(6):
            session = self.scene.client.create_share()
            request = self.scene.client.start_share(session)
            self.scene.choose(1)
            self.scene.client.close_share(session)
            self.assertIn(request.wait()[0], (ACCEPTED, CANCELLED))
            self.assert_nothing_shared()

    def test_ends_with_the_shared_window(self):
        session, stream = self.share(2)
        self.scene.session.evaluate(
            f"(workspace.stackingOrder.find(w => w.internalId.toString() === '{self.window['id']}').closeWindow(), 0)")
        self.scene.until(lambda: self.scene.client.session_closed(session), "the application to be told")
        self.assert_nothing_shared()

    def test_notice_says_who_and_what_over_a_full_screen_window(self):
        self.scene.install_entry("org.example.Meeting", "Reuniões")
        meeting = self.scene.application("org.example.Meeting")
        self.share(2, meeting)
        self.scene.session.evaluate(
            f"workspace.stackingOrder.find(w => w.internalId.toString() === '{self.window['id']}').fullScreen = true")
        self.scene.until(lambda: self.scene.windows("orla-nested-client")[0]["width"] == 1440, "full screen")
        notice = self.scene.until(self.scene.notices, "the notice")[0]
        region = (int(notice["x"]) + 72, int(notice["y"] + notice["height"]) - 60, 180, 40)
        # Above the window: its flat background does not have this many colours.
        shown = self.scene.capture().crop(*region)
        self.assertGreater(len({shown.data[i:i + 3] for i in range(0, len(shown.data), 3)}), 20)
        self.assertTrue(self.scene.windows("orla-nested-client")[0]["active"])
        self.scene.stop_sharing()
        self.assert_nothing_shared()

    def test_the_notice_becomes_only_its_mark_and_opens_under_the_pointer(self):
        """A long meeting would otherwise have a corner that nobody can see. The mark stays for as long as the sharing."""
        self.share(2)
        notice = self.scene.until(self.scene.notices, "the notice")[0]
        words = (int(notice["x"]) + 72, int(notice["y"] + notice["height"]) - 60, 180, 40)
        before = self.scene.capture().crop(*words).data
        self.assertGreater(len(set(before)), 20)
        self.scene.until(lambda: len(set(self.scene.capture().crop(*words).data)) < 20, "only the mark", 12)
        self.assertEqual(self.scene.marks(), 1)
        self.scene.pointer.move(notice["x"] + 41, notice["y"] + notice["height"] - 41)
        self.scene.until(lambda: self.scene.capture().crop(*words).data == before, "the words again")
        self.scene.stop_sharing()
        self.assert_nothing_shared()

    def test_two_applications_get_one_notice_each_and_end_separately(self):
        other = self.scene.application()
        first, _ = self.share(2)
        second, _ = self.share(1, other)
        self.scene.until(lambda: self.scene.marks() == 2, "two notices")
        self.scene.client.close_share(first)
        self.scene.until(lambda: self.scene.marks() == 1, "one notice")
        self.assertFalse(other.session_closed(second))
        other.close_share(second)
        self.assert_nothing_shared()

    def test_nothing_is_remembered_between_sessions(self):
        """Permission is per sharing: the same application is asked again."""
        session, _ = self.share(2)
        self.scene.client.close_share(session)
        session = self.scene.client.create_share()
        request = self.scene.client.start_share(session)
        self.scene.dialog()
        self.assertFalse(request.answered())
        self.scene.keyboard.press("escape")
        self.assertEqual(request.wait()[0], CANCELLED)

    def test_twenty_cycles_leave_no_stream(self):
        for cycle in range(CYCLES):
            with self.subTest(cycle=cycle):
                session, stream = self.share(1 + cycle % 2)
                reader = StreamReader(self.scene.client, session, stream)
                try:
                    reader.newest()
                finally:
                    reader.close()
                self.scene.client.close_share(session)
                self.assert_nothing_shared()
        self.assertIsNone(self.scene.services.processes["orla"].poll())
        self.assertEqual(self.scene.complaints(), [])


class WithTheShellTest(SharingScene):
    interfaces, options = CONFIGURED, {"shell": True}

    def test_ends_from_the_list_by_keyboard(self):
        """The notice on the screen never takes the keyboard, so there is a button in the list of the shell too (R11)."""
        session, _ = self.share(1)
        self.scene.keyboard.press("meta", "n")
        time.sleep(1)
        # Previous, next, the day and the button of the calendar, the three of the list, the notice and its own button.
        for _ in range(9):
            self.scene.keyboard.press("tab")
        self.scene.capture().save(str(self.scene.output("sharing-in-the-list")))
        self.scene.keyboard.press("enter")
        self.scene.until(lambda: self.scene.client.session_closed(session), "the application to be told")
        self.assert_nothing_shared()
        self.assertEqual(self.scene.complaints(), [])


if __name__ == "__main__":
    unittest.main()

#!/usr/bin/env python3
"""Spec 0032, R5, R6 and R7: what the person writes in the calendar is at once in the rest of the session, which tells it
once when it begins, and leads back to its day."""

from datetime import datetime, timedelta
import json
from pathlib import Path
import unittest

from notice_scene import NoticeScene
from shell_scene import REFERENCE, ROOT, wait_for
from test_notices import BOTTOM, CARD_X

NAME = "orla-calendar"
WHERE = json.loads((ROOT / "tests/visual/reference/calendar.json").read_text())
PLACE, SIZE = (520, 130), (900, 610)
AGENDA = [round(value) for value in REFERENCE["ilhas 1440x900"]["widget"][1]]


class CalendarTest(NoticeScene):
    def windows(self):
        return [window for window in self.scene.windows() if window["name"] == NAME]

    def window(self):
        window = wait_for(lambda: next(iter(self.windows()), None), "the calendar", 20)
        self.assertEqual(window["title"], "Calendário")
        self.scene.place(window["id"], *PLACE, *SIZE)
        self.check_active(window["id"])
        self.pause(0.5)
        return window

    @property
    def events(self):
        return Path(self.session.environment["XDG_DATA_HOME"]) / "orla/calendar.ics"

    def written(self):
        return self.events.read_text() if self.events.exists() else ""

    def write(self, *lines):
        """As another program does: "id 20261224T153000 title"."""
        self.events.parent.mkdir(parents=True, exist_ok=True)
        events = "".join(f"BEGIN:VEVENT\r\nUID:{uid}\r\nDTSTAMP:20261201T000000Z\r\nDTSTART:{start}\r\nSUMMARY:{title}\r\nEND:VEVENT\r\n"
                         for uid, start, title in (line.split(" ", 2) for line in lines))
        self.events.write_text(f"BEGIN:VCALENDAR\r\nVERSION:2.0\r\nPRODID:-//Test//EN\r\n{events}END:VCALENDAR\r\n")

    def type(self, text):
        for letter in text:
            self.keyboard.press(letter)

    def add(self, title, time=""):
        """On the day that is chosen in the window."""
        self.press("n")
        self.pause()
        self.type(title)
        self.press("tab")
        self.press("tab")
        self.type(time)
        self.press("enter")
        self.pause()

    def agenda(self, name):
        """How "A seguir" looks. It may be higher than the one of the prototype."""
        x, y, width, height = AGENDA
        return self.capture(name).crop(x + 12, y + 8, width - 24, height - 16)

    def test_from_the_desktop_to_the_notice(self):
        # Without motion: a picture waits until nothing moves.
        scene = self.open(services=False, supervised=True, appearance={"Motion": False})
        before = self.agenda("calendar-agenda-before")
        self.pointer.click(AGENDA[0] + 60, AGENDA[1] + 30)
        window = self.window()
        now = datetime.now()
        start = now.replace(second=0, microsecond=0) + timedelta(minutes=1 if now.second < 40 else 2)
        if start.date() != now.date():
            self.skipTest("Midnight is too close")
        self.add("dentista", start.strftime("%H%M"))
        wait_for(lambda: "SUMMARY:dentista" in self.written(), "the event in the file")
        self.assertIn(start.strftime("DTSTART:%Y%m%dT%H%M00"), self.written())
        self.assertEqual(self.events.stat().st_mode & 0o777, 0o600)
        self.capture("calendar")
        # The desktop knows it at once.
        wait_for(lambda: not self.agenda("calendar-agenda").same_as(before), "the event in the desktop", 5)
        scene.in_window(window["id"], "w.closeWindow()")
        wait_for(lambda: not self.windows(), "the end of the window")
        self.assertFalse(self.cards())
        # With the application closed.
        self.check_cards(patience=(start - datetime.now()).total_seconds() + 5)
        self.assertGreaterEqual(datetime.now(), start)
        self.check_stored("dentista")
        [told] = json.loads(self.file.read_text())["notices"]
        self.assertEqual(told["body"], f"Começa agora, às {start:%H:%M}")
        self.capture("calendar-reminder")
        self.pointer.click(CARD_X, BOTTOM - 40)
        self.window()
        self.check_cards(False)
        self.assertEqual(self.complaints(), [])
        # Another start of the shell does not tell it again.
        scene.kill_shell()
        self.pause(3)
        self.check_stored("dentista")
        self.assertFalse(self.cards())

    def test_from_the_panel(self):
        self.open(services=False, appearance={"Motion": False})
        self.open_calendar()
        # The day after today, by keyboard.
        for key in ("tab", "tab", "tab", "right", "tab"):
            self.press(key)
        self.capture("calendar-panel")
        self.press("enter")
        window = self.window()
        wait_for(lambda: not self.is_open(), "the end of the panel", 5)
        self.add("mercado")
        tomorrow = datetime.now() + timedelta(days=1)
        wait_for(lambda: "SUMMARY:mercado" in self.written(), "the event of tomorrow")
        self.assertIn(f"DTSTART;VALUE=DATE:{tomorrow:%Y%m%d}", self.written())
        # Another program changes the file, and the window and the day of the panel follow.
        self.write(f"one {tomorrow:%Y%m%d}T080000 Feira")
        self.pause(1)
        self.capture("calendar-changed")
        self.open_calendar()
        self.capture("calendar-panel-changed")
        # The same window goes to another day.
        for key in ("tab", "tab", "tab", "down", "tab"):
            self.press(key)
        self.press("enter")
        self.check_active(window["id"])
        self.assertEqual(len(self.windows()), 1)
        self.add("cinema")
        week = datetime.now() + timedelta(days=7)
        wait_for(lambda: "SUMMARY:cinema" in self.written(), "the event of the next week")
        self.assertIn(f"{week:%Y%m%d}", self.written())
        self.assertIn("SUMMARY:Feira", self.written())
        self.assertEqual(self.complaints(), [])

    def test_late(self):
        """The computer was off when it began. What was yesterday is no news."""
        now = datetime.now()
        if now.hour < 1:
            self.skipTest("There was no hour before in this day")
        start = now - timedelta(minutes=30)
        yesterday = now - timedelta(days=1)

        def prepare(session):
            self.session = session
            self.write(f"one {start:%Y%m%dT%H%M}00 Consulta", f"two {yesterday:%Y%m%d}T100000 Ontem", f"three {now:%Y%m%d} Hoje")

        self.open(services=False, prepare=prepare)
        self.check_cards()
        self.check_stored("Consulta")
        [told] = json.loads(self.file.read_text())["notices"]
        self.assertEqual(told["body"], f"Começou às {start:%H:%M}")
        self.assertEqual(self.complaints(), [])


if __name__ == "__main__":
    unittest.main()

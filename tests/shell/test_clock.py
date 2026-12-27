#!/usr/bin/env python3
"""Spec 0031, R4, R5 and R7: the timer rings without any window, once, and its notice leads to it. The clock of the
desktop opens the application."""

import json
from pathlib import Path
import time
import unittest

from notice_scene import NoticeScene
from shell_scene import BUILD, REFERENCE, ROOT, wait_for
from test_notices import BOTTOM, CARD_X

NAME = "orla-clock"
WHERE = json.loads((ROOT / "tests/visual/reference/clock.json").read_text())
PLACE, SIZE = (300, 120), (580, 540)
STORED = "Tempo esgotado"


def moment():
    """As Moment::text() of src/services/moment.cpp."""
    start = Path("/proc/sys/kernel/random/boot_id").read_text().strip()
    return f"{start} {time.clock_gettime_ns(time.CLOCK_BOOTTIME) // 10**6} {time.time_ns() // 10**6}"


class ClockTest(NoticeScene):
    def windows(self):
        return [window for window in self.scene.windows() if window["name"] == NAME]

    def window(self):
        window = wait_for(lambda: next(iter(self.windows()), None), "the clock", 20)
        self.scene.place(window["id"], *PLACE, *SIZE)
        self.check_active(window["id"])
        self.pause(0.5)
        return window

    def click(self, area, dx=0.5):
        self.pointer.click(PLACE[0] + area[0] + area[2] * dx, PLACE[1] + area[1] + area[3] / 2)
        self.pause()

    def button(self, state, name):
        return next(area for text, area, _ in WHERE[state]["buttons"] if text == name)

    def preferences(self):
        return (self.session.config / "orlarc").read_text()

    def start_timer(self, seconds):
        """As the application stores it."""
        self.scene.change("Timer", Total="60", Left=str(int(seconds * 1000)), Started=moment())

    def is_running(self):
        return any(line.startswith("Started=") and len(line) > 10 for line in self.preferences().split("[Timer]")[-1].split("[")[0].splitlines())

    def test_rings_without_a_window(self):
        # Without motion: a picture waits until nothing moves.
        scene = self.open(services=False, appearance={"Motion": False})
        left, top, *_ = REFERENCE["ilhas 1440x900"]["widget"][0]
        x, y = left + 60, top + 40
        self.pointer.click(x, y)
        window = self.window()
        self.assertEqual(window["title"], "Relógio")
        self.capture("clock")
        # The timer of one minute begins in the window, which then goes away.
        self.click(WHERE["world"]["segments"][2][0])
        self.click(self.button("timer", "1 min"))
        self.click(self.button("timer", "Iniciar"))
        wait_for(self.is_running, "the timer")
        self.capture("clock-timer")
        scene.in_window(window["id"], "w.closeWindow()")
        wait_for(lambda: not self.windows(), "the end of the window")
        self.assertIn("Total=60", self.preferences())
        # Not a minute, but as if most of it had passed.
        self.start_timer(2.5)
        self.assertFalse(self.cards())
        self.pause(1)
        self.assertFalse(self.cards())
        self.check_cards()
        self.assertFalse(self.is_running())
        self.check_stored(STORED)
        self.capture("clock-ended")
        # It waits for the person, and leads to the timer.
        self.pause(6)
        self.assertTrue(self.cards())
        self.pointer.click(CARD_X + 100, BOTTOM - 40)
        window = self.window()
        self.check_cards(False)
        self.capture("clock-from-the-notice")
        self.click(self.button("timer", "Iniciar"))
        wait_for(self.is_running, "the timer again: the page is another one")
        # The clock of the desktop brings back the same window, where it was.
        scene.in_window(window["id"], "w.minimized = true")
        self.pause()
        self.pointer.click(x, y)
        self.check_active(window["id"])
        self.assertEqual(len(self.windows()), 1)
        self.assertEqual(self.complaints(), [])

    def test_rings_once(self):
        """In do not disturb, after a new start of the shell, and never twice."""
        scene = self.open(services=False, supervised=True)
        scene.change("Notices", Quiet=True)
        self.start_timer(4)
        self.pause(0.5)
        scene.kill_shell()
        wait_for(self.cards, "the end of the time, told by the next shell", 20)
        self.check_stored(STORED)
        self.assertFalse(self.is_running())
        scene.kill_shell()
        self.pause(4)
        self.check_stored(STORED)
        self.assertFalse(self.cards())

    def test_ended_long_ago(self):
        """As after a night in which the computer was off."""
        scene = self.open(services=False)
        calendar = moment().split()[2]
        scene.change("Timer", Total="600", Left="600000", Started=f"another-start 5 {int(calendar) - 7_200_000}")
        self.check_cards()
        self.capture("clock-ended-long-ago")
        self.check_stored(STORED)
        [told] = json.loads(self.file.read_text())["notices"]
        ended = time.strftime("%H:%M", time.localtime(int(calendar) / 1000 - 6600))
        self.assertTrue(told["body"].startswith("O temporizador de 10:00 terminou às ") and told["body"].endswith(f"{ended}."), told["body"])
        self.assertEqual(self.complaints(), [])


if __name__ == "__main__":
    unittest.main()

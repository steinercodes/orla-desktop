"""Notices of real programs in a session, and where they are kept (specs 0018 and 0028)."""

import json
from pathlib import Path
import subprocess
import sys

from quick_panel import OVERLAY, QuickPanel
from shell_scene import ROOT, wait_for

PROGRAM = ROOT / "tests/support/notice_program.py"


class NoticeScene(QuickPanel):
    def press(self, *keys):
        self.keyboard.press(*keys)
        self.pause(0.1)

    def tell(self, *arguments, wait=True):
        program = self.session.start("notify-send", *arguments, stdout=subprocess.PIPE, text=True)
        if wait:
            self.assertEqual(program.wait(10), 0)
        return program

    def run_program(self, *arguments):
        return self.session.start(sys.executable, str(PROGRAM), *map(str, arguments))

    @property
    def file(self):
        return Path(self.session.environment["XDG_STATE_HOME"]) / "orla/notices.json"

    def stored(self):
        """The titles in the history, the newest first."""
        return [one["title"] for one in json.loads(self.file.read_text())["notices"]] if self.file.exists() else []

    def check_stored(self, *titles):
        wait_for(lambda: self.stored() == list(titles), f"{titles} in the history, not {self.stored()}", 5)

    def cards(self):
        """Whether there is any: their window covers the edge of the monitor."""
        return any(w["layer"] == OVERLAY and w["area"][3] >= 800 and w["area"][2] < 500 for w in self.scene.surfaces())

    def check_cards(self, wanted=True, patience=5):
        wait_for(lambda: self.cards() == wanted, "a card" if wanted else "no card", patience)
        self.pause(0.4)

    def open_calendar(self, style="ilhas"):
        self.pointer.click(*self.time(style))
        wait_for(self.is_open, "the calendar", 5)
        self.pause()

    def time(self, style="ilhas"):
        """The middle of the button with the time."""
        reference = self.reference(style)
        x, y, width, height = reference["times"][0]
        return x + width / 2, y + height / 2

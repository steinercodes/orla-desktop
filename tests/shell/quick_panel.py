"""The quick panel, and what the shell asks, in a session whose services only exist for the test (specs 0016 to 0020)."""

import re
import subprocess

from placed_windows import PlacedWindows
from shell_scene import BUILD, wait_for
from simulated_services import SimulatedServices

SETTINGS = BUILD / "bin/orla-settings"
OVERLAY = 9  # Of KWin.


class QuickPanel(PlacedWindows):
    panels = 0

    def open(self, *arguments, services=True, system=(), **options):
        if services:
            self.services = SimulatedServices(system=system)
            self.addCleanup(self.services.close)
            options["services"] = self.services
            if "permissions" in system:
                options["loaded"] = self.services.preload(BUILD)
        scene = super().open(*arguments, **options)
        if services:
            # Late, because the sound server gives a new device a volume of its own at first.
            self.services.pactl("set-sink-volume", "orla.speakers", "50%")
            self.check_volume(50)
        self.pause(0.5)
        self.closed = len(scene.surfaces())
        return scene

    def volume(self, output="orla.speakers"):
        return int(re.search(r"(\d+)%", self.services.pactl("get-sink-volume", output))[1])

    def muted(self, output="orla.speakers"):
        return "yes" in self.services.pactl("get-sink-mute", output)

    def check_volume(self, expected):
        wait_for(lambda: self.volume() == expected, f"the volume at {expected}, not {self.volume()}", 5)

    def button(self, style="ilhas"):
        """The middle of the button of the panel."""
        x, y, width, height = self.reference(style)["states"][0]
        return x + width / 2, y + height / 2

    def is_open(self):
        return len(self.scene.surfaces()) > self.closed

    def open_panel(self, style="ilhas"):
        self.pointer.click(*self.button(style))
        wait_for(self.is_open, "the panel", 5)
        self.panels = 1
        self.pause()

    def check_closed(self):
        wait_for(lambda: not self.is_open(), "no panel", 5)
        self.panels = 0

    def go(self, number):
        for _ in range(number + 1):
            self.keyboard.press("tab")

    def in_question(self):
        """It covers a whole monitor, over everything, as the panel that it may come from. Only one of them has the
        keyboard, and with the panel closed there is no other."""
        whole = [one for one in self.scene.surfaces() if one["layer"] == OVERLAY and one["area"][2:] == list(self.size)]
        return any(one["active"] for one in whole) and len(whole) > self.panels

    def check_question(self, there=True):
        wait_for(lambda: self.in_question() == there, "a question" if there else "no question", 8)
        self.pause()

    def check_asked(self, *wanted, patience=8):
        found = self.services.was_asked(*wanted, patience=patience)
        self.assertIsNotNone(found, f"nobody asked for {wanted}: {self.services.asked}")
        return found

    def run_settings(self, *arguments):
        self.session.start(SETTINGS, *arguments, private_home=True, stderr=self.scene.log)
        window = wait_for(lambda: [one for one in self.scene.applications() if one["name"] == "orla-settings" and one["active"]],
                          "the settings", 15)[0]["id"]
        self.pause(0.6)
        return window

    def find(self, text):
        """By keyboard, as a person can: the first setting with this text gets the focus."""
        self.keyboard.press("ctrl", "f")
        self.keyboard.type(text)
        self.pause(0.15)
        self.keyboard.press("enter")
        self.pause(0.25)

    def check_nowhere(self, secret):
        """Not in any file of the session, nor in what the programs wrote, nor in how they were called (R5)."""
        found = subprocess.run(["grep", "--recursive", "--files-with-matches", "--text", "--fixed-strings", "--regexp", secret,
                                self.session.directory(), self.session.config, self.session.home, self.log_path,
                                self.services.runtime.path], capture_output=True, text=True, timeout=30).stdout
        self.assertEqual(found, "")
        journal = subprocess.run(["journalctl", "--user", "--since=-10min", "--output=cat", "--no-pager"], capture_output=True, text=True,
                                 timeout=30).stdout
        self.assertNotIn(secret, journal)
        calls = subprocess.run(["ps", "-u", "--no-headers", "-eo", "args"], capture_output=True, text=True, timeout=10).stdout
        self.assertNotIn(secret, calls.replace(f"--regexp {secret}", ""))

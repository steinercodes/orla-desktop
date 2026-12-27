#!/usr/bin/env python3
"""Spec 0019: the monitors in a real session. The compositor has them only inside of the test, and what the settings change goes
back on its own when nobody says that it is good."""

import itertools
import json
import math
import os
import subprocess
import sys
import time
import unittest

from quick_panel import OVERLAY, SETTINGS, QuickPanel
from shell_scene import ROOT, wait_for
import kscreen

VIDEO = ROOT / "tests/support/video_window.py"
PATIENCE = 15  # Seconds, of DisplayKeeper.


class DisplaysTest(QuickPanel):
    def open(self, *arguments, **options):
        return super().open(*arguments, appearance={"Motion": False}, **options)

    def monitors(self):
        answer = subprocess.run(["kscreen-doctor", "--json"], env={**self.session.environment, "KSCREEN_BACKEND_INPROCESS": "1"},
                                capture_output=True, text=True, timeout=15, check=True)
        return {one["name"]: one for one in json.loads(answer.stdout)["outputs"]}

    def check_monitor(self, name, patience=5, **expected):
        def actual():
            one = self.monitors()[name]
            return {key: one[key] for key in expected}
        wait_for(lambda: actual() == expected, f"{name} with {expected}, not {actual()}", patience)

    def change(self, name, what, kind, value):
        """What the settings ask from the shell."""
        answer = subprocess.run(["busctl", f"--address={self.session.bus}", "call", "org.orla.Shell", "/org/orla/Displays",
                                 "org.orla.Displays", "Change", "ssv", name, what, kind, value],
                                capture_output=True, text=True, timeout=10, check=True)
        return answer.stdout.strip() == "b true"

    def asked(self):
        return any(one["layer"] == OVERLAY and one["active"] for one in self.scene.surfaces())

    def check_question(self, there=True, patience=5):
        wait_for(lambda: self.asked() == there, "a question" if there else "no question", patience)
        self.pause(0.8 if there else 0.2)

    def modes(self):
        """Whether each monitor shines."""
        answer = subprocess.run(["kscreen-doctor", "--dpms", "show"], env=self.session.environment, capture_output=True, text=True,
                                timeout=15, check=True)
        return [line.rsplit(" ", 1)[1] for line in answer.stdout.splitlines()]

    def test_goes_back(self):
        """With Escape, and also when nobody says anything (R11)."""
        self.open(outputs=2)
        first, second = sorted(self.monitors())
        for what, kind, value, changed, before in (("scale", "i", "150", {"scale": 1.5}, {"scale": 1}),
                                                   ("rotation", "i", "90", {"rotation": 2}, {"rotation": 1}),
                                                   ("on", "b", "false", {"enabled": False}, {"enabled": True})):
            self.assertTrue(self.change(second, what, kind, value))
            self.check_monitor(second, **changed)
            self.check_question()
            self.keyboard.press("escape")
            self.check_question(False)
            self.check_monitor(second, **before, pos={"x": 1440, "y": 0})
        started = time.monotonic()
        self.assertTrue(self.change(first, "scale", "i", "125"))
        self.check_question()
        self.capture("displays-question", first)
        self.check_monitor(first, PATIENCE + 3, scale=1)
        self.assertGreater(time.monotonic() - started, PATIENCE - 2)
        self.check_question(False)
        self.assertEqual(self.complaints(), [])

    def test_who_writes_goes_on(self):
        """A monitor that comes brings new windows of the shell. None of them takes the keyboard, not even for a moment."""
        self.open(outputs=2)
        second = sorted(self.monitors())[1]
        self.assertTrue(self.change(second, "on", "b", "false"))
        self.check_question()
        self.keyboard.press("enter")
        self.check_question(False)
        window = self.start_application("alacritty", "-e", "sh")
        for on in ("true", "false", "true"):
            self.assertTrue(self.change(second, "on", "b", on))
            self.check_monitor(second, enabled=on == "true")
            self.check_question()
            self.keyboard.press("enter")
            self.check_question(False)
            self.scene.wait_for_surfaces()
            self.assertEqual([one["id"] for one in self.scene.windows() if one["active"]], [window])
        self.assertEqual(self.complaints(), [])

    def test_places(self):
        """Without a gap and without a question, except for the same picture twice (R12)."""
        self.open(outputs=2)
        first, second = sorted(self.monitors())
        self.change(second, "place", "s", f"left:{first}")
        self.check_monitor(first, pos={"x": 1440, "y": 0})
        self.check_monitor(second, pos={"x": 0, "y": 0})
        self.change(second, "place", "s", f"below:{first}")
        self.check_monitor(second, pos={"x": 0, "y": 900})
        self.change(second, "primary", "b", "true")
        self.check_monitor(second, priority=1)
        self.pause()
        self.assertFalse(self.asked())
        self.change(first, "place", "s", f"same:{second}")
        self.check_question()
        self.keyboard.press("enter")
        self.check_question(False)
        self.check_monitor(first, replicationSource=self.monitors()[second]["id"])
        self.assertEqual(self.complaints(), [])

    def test_scales_side_by_side(self):
        """A surface at the border of two monitors could go from one scale to the other without an end, and the shell stopped."""
        self.open(outputs=2)
        first, second = sorted(self.monitors())
        width, height = self.size
        for one, other in itertools.product((100, 125, 150, 175), repeat=2):
            for place, position in (("right", (math.ceil(width * 100 / one), 0)), ("below", (0, math.ceil(height * 100 / one)))):
                kscreen.configure(self.session, f"output.{first}.scale.{one / 100}", f"output.{second}.scale.{other / 100}",
                                  f"output.{second}.position.{position[0]},{position[1]}")
                self.pause(0.5)
                # It does not have this scale, and says so at once.
                self.assertFalse(self.change(first, "scale", "i", "777"), (one, other, place))
        self.assertEqual(self.complaints(), [])

    def test_refuses(self):
        """What the monitor does not have, and a session without any picture (R12)."""
        self.open()
        [only] = self.monitors()
        before = self.monitors()
        for change in ((only, "on", "b", "false"), (only, "scale", "i", "777"), (only, "size", "s", "9x9"), ("DP-9", "scale", "i", "150"),
                       (only, "place", "s", f"left:{only}"), (only, "format", "b", "true")):
            self.assertFalse(self.change(*change), change)
        self.pause()
        self.assertFalse(self.asked())
        self.assertEqual(self.monitors(), before)
        self.assertEqual(self.complaints(), [])

    def test_from_the_settings(self):
        """By the keyboard, and the window of the settings stays there."""
        scene = self.open()
        [only] = self.monitors()
        self.session.start(SETTINGS, "screen", private_home=True, stderr=scene.log)
        wait_for(lambda: any(one["name"] == "orla-settings" and one["active"] for one in scene.applications()), "the settings", 15)
        self.pause(0.6)
        self.keyboard.press("ctrl", "f")
        self.keyboard.type("tamanho de tudo")
        self.pause(0.15)
        self.keyboard.press("enter")
        self.pause(0.25)
        self.capture("displays-settings")
        self.keyboard.press("down")
        self.pause()
        self.keyboard.press("down")
        self.keyboard.press("enter")
        self.check_question()
        self.keyboard.press("enter")
        self.check_question(False)
        self.assertGreater(self.monitors()[only]["scale"], 1)
        self.capture("displays-larger")
        self.assertEqual(len(scene.applications()), 1)
        self.assertEqual(self.complaints(), [])

    def test_next_session(self):
        """It is as the person left it (R10)."""
        self.open(profile=f"test-{os.getpid()}")
        [only] = self.monitors()
        self.assertTrue(self.change(only, "scale", "i", "125"))
        self.check_question()
        self.keyboard.press("enter")
        self.check_question(False)
        self.check_monitor(only, scale=1.25)
        self.services.close()
        self.open_again()
        self.check_monitor(only, scale=1.25)
        self.assertEqual(self.complaints(), [])

    def test_video_keeps_the_screen_on(self):
        """R9"""
        self.open()
        self.scene.change("Power", ScreenOff=1)
        self.start_application(sys.executable, str(VIDEO))
        self.pause(70)
        self.assertEqual(self.modes(), ["on"])
        self.assertEqual(self.complaints(), [])

    def test_turns_the_screen_off(self):
        """After the time that the person chose without the pointer and the keyboard, and any of them turns it on (R9)."""
        self.open(outputs=2)
        self.scene.change("Power", ScreenOff=1)
        started = time.monotonic()
        self.assertEqual(self.modes(), ["on", "on"])
        wait_for(lambda: self.modes() == ["off", "off"], "both monitors off", 75, 1)
        self.assertGreater(time.monotonic() - started, 50)
        self.pointer.move(200, 200)
        wait_for(lambda: self.modes() == ["on", "on"], "both monitors on", 5)
        self.assertEqual(self.complaints(), [])


if __name__ == "__main__":
    unittest.main(verbosity=2)

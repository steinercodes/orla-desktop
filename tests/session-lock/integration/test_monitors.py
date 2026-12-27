#!/usr/bin/env python3
"""R8: the lock on several monitors, with different scales, that come and go while it is locked.

    python3 tests/session-lock/integration/test_monitors.py
"""

from pathlib import Path
import sys
import time
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "lab"))
import lab  # noqa: E402

if lab.is_inside():
    import kscreen
    from lock_case import (
        TEST_PASSWORD, LockCase, close_to, contains, greeter, pointer, screen, settled_screen, wait_for)
else:
    LockCase = unittest.TestCase

RED = (255, 0, 0)


class MonitorsTest(LockCase):
    def setUp(self):
        self.lab = self.session(options=("--output-count", "2"))
        self.first, self.second = self.names()
        self.windows = [self.window(self.lab, "fullscreen") for _ in range(2)]

    def names(self):
        return self.lab.evaluate("workspace.screens.map(s => s.name)")

    def configure(self, *settings):
        kscreen.configure(self.lab, *settings)

    def switch(self, name, on):
        self.configure(f"output.{name}.{'enable' if on else 'disable'}")
        wait_for(lambda: (name in self.names()) == on, f"{name} {on}")

    def assert_locked_on(self, name):
        """Nothing of the session, and our wallpaper instead of an empty monitor."""
        def drawn():
            image = screen.capture(self.lab, name)
            self.assertFalse(contains(image, RED), name)
            return not close_to(image.pixel(20, image.height // 2), (0, 0, 0), 12)

        wait_for(drawn, f"the lock screen on {name}")

    def test_every_monitor_is_covered_and_takes_the_answer(self):
        self.configure(f"output.{self.second}.scale.1.5")
        self.lab.lock()
        for name in (self.first, self.second):
            self.assert_locked_on(name)
            self.save(self.lab, f"monitor-{name}", name)
        keyboard = pointer.Keyboard(self.lab)
        keyboard.type(TEST_PASSWORD)
        time.sleep(1)
        # One conversation: the same answer, still hidden, on both.
        both = [screen.settled_capture(self.lab, name) for name in (self.first, self.second)]
        for name, image in zip(("first", "second"), both):
            image.save(lab.OUTPUT / f"typed-{name}.png")
        keyboard.press("enter")
        self.lab.wait_until_unlocked()

    def test_monitor_connected_while_locked_is_covered_at_once(self):
        self.switch(self.second, False)
        self.lab.lock()
        settled_screen(self.lab)
        for _ in range(3):
            self.switch(self.second, True)
            end = time.monotonic() + 1
            while time.monotonic() < end:
                self.assertFalse(contains(screen.capture(self.lab, self.second), RED))
            self.assert_locked_on(self.second)
            self.assert_stays_locked(self.lab, 0.3)
            self.switch(self.second, False)
            self.assert_locked_on(self.first)
        self.assertIsNotNone(greeter())
        self.unlock(self.lab)

    def test_primary_monitor_lost_while_typing(self):
        self.lab.lock()
        for name in (self.first, self.second):
            self.assert_locked_on(name)
        keyboard = pointer.Keyboard(self.lab)
        keyboard.type(TEST_PASSWORD[:4])
        self.switch(self.first, False)
        time.sleep(1)
        self.assert_stays_locked(self.lab)
        keyboard.type(TEST_PASSWORD[4:])
        keyboard.press("enter")
        self.lab.wait_until_unlocked()

    def test_all_monitors_lost_and_back(self):
        self.lab.lock()
        self.assert_locked_on(self.first)
        self.switch(self.second, False)
        self.configure(f"output.{self.first}.disable")
        time.sleep(1)
        self.assertTrue(self.lab.is_locked())
        self.configure(f"output.{self.first}.enable")
        wait_for(lambda: self.first in self.names(), "the monitor again")
        self.assert_locked_on(self.first)
        self.unlock(self.lab)


if __name__ == "__main__":
    lab.main(__file__)

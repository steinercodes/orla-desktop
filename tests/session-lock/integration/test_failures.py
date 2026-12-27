#!/usr/bin/env python3
"""R6: what happens to the lock when a part of it fails. Bad results are measured too, and named as limitations.

    python3 tests/session-lock/integration/test_failures.py
"""

import os
from pathlib import Path
import signal
import sys
import time
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "lab"))
import lab  # noqa: E402

if lab.is_inside():
    from lab_session import WORKER, processes
    from lock_case import (
        GREETER, TEST_PASSWORD, LockCase, contains, greeter, package_copy, screen, screen_name, settled_screen, wait_for)
else:
    LockCase = unittest.TestCase

BROKEN = "import QtQuick\nItem { this is not QML }\n"
RED = (255, 0, 0)


class BrokenScreenTest(LockCase):
    def locked_with(self, changes):
        session = self.session(prepare=lambda session: package_copy(session, changes))
        session.lock()
        return session, screen_name(settled_screen(session))

    def test_error_in_the_designed_screen_shows_our_plain_one(self):
        for name in ("scene/LockScene.qml", "scene/AnswerField.qml", "scene/LockText.qml"):
            with self.subTest(name):
                session, shown = self.locked_with({name: BROKEN})
                self.assertEqual(shown, "plain")
                self.answer(session, "errada")
                self.wait_for_attempts(session, "wrong")
                self.assert_stays_locked(session)
                self.save(session, "plain-screen")
                self.unlock(session)

    def assert_only_the_system_unlocks(self, session):
        """The last screen of the locker 6.8.4 answers before its own question is open, so it never gets through."""
        for _ in range(3):
            self.answer(session, TEST_PASSWORD)
            time.sleep(2)
        self.assertTrue(session.is_locked())
        self.assertEqual(session.attempts(), [])
        session.logind.signal("Unlock")
        session.wait_until_unlocked()

    def test_limitation_error_in_the_contract_leaves_a_screen_that_cannot_unlock(self):
        for name in ("LockScreen.qml", "LockSession.qml"):
            with self.subTest(name):
                session, shown = self.locked_with({name: BROKEN})
                self.assertEqual(shown, "kde")
                self.assert_only_the_system_unlocks(session)

    def test_limitation_missing_package_leaves_a_screen_that_cannot_unlock(self):
        session = self.session(package=None)
        session.lock()
        self.assertEqual(screen_name(self.save(session, "missing-package")), "kde")
        self.assert_only_the_system_unlocks(session)


class CrashTest(LockCase):
    def crash(self, session, number=signal.SIGKILL):
        """End the screen and look at every moment until it is back."""
        old = greeter()
        os.kill(old, number)
        end = time.monotonic() + 10
        while time.monotonic() < end:
            self.assertTrue(session.is_locked())
            self.assertFalse(contains(screen.capture(session), RED))
            if greeter() not in (None, old):
                return True
        return False

    def test_screen_comes_back_after_a_crash(self):
        for number in (signal.SIGKILL, signal.SIGSEGV):
            with self.subTest(number):
                session = self.session()
                self.window(session, "fullscreen")
                self.assert_shown(session, RED)
                session.lock()
                settled_screen(session)
                self.assertTrue(self.crash(session, number))
                image = self.save(session, "after-crash")
                self.assertEqual(screen_name(image), "orla")
                self.unlock(session)

    def test_crash_while_the_password_is_checked(self):
        session = self.locked_session()
        for program in (WORKER, GREETER):
            self.answer(session, "errada")
            for pid in processes(program):
                os.kill(pid, signal.SIGKILL)
            self.assert_stays_locked(session, 4)
        settled_screen(session)
        self.unlock(session)

    def test_lost_authentication_process_comes_back(self):
        session = self.locked_session()
        for pid in processes(WORKER):
            os.kill(pid, signal.SIGKILL)
        self.assert_stays_locked(session)
        self.unlock(session)

    def test_after_four_crashes_only_the_system_unlocks(self):
        session = self.session()
        self.window(session, "fullscreen")
        session.lock()
        returned = [self.crash(session) for _ in range(4)]
        self.assertEqual(returned, [True, True, True, False])
        image = screen.settled_capture(session)
        image.save(lab.OUTPUT / "emergency.png")
        self.assertIsNone(greeter())
        self.assertFalse(contains(image, RED))
        self.assertTrue(contains(image, (0, 0, 0)))
        self.assert_stays_locked(session)
        session.logind.signal("Unlock")
        session.wait_until_unlocked()

    def test_compositor_that_restarts_is_locked_again(self):
        session = self.locked_session()
        session.kwin.kill()
        session.kwin.wait()
        self.assertTrue(session.logind.locked)
        session.socket.unlink(missing_ok=True)
        session.start_kwin()
        wait_for(session.is_locked, "lock after the restart", 5)
        self.assertEqual(screen_name(settled_screen(session)), "orla")
        self.unlock(session)


if __name__ == "__main__":
    lab.main(__file__)

#!/usr/bin/env python3
"""R6, the worst case: the locker program is missing or cannot start.

    python3 tests/session-lock/integration/test_missing_locker.py
"""

from pathlib import Path
import sys
import time
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "lab"))
import lab  # noqa: E402

if lab.is_inside():
    from lock_case import LockCase
else:
    LockCase = unittest.TestCase


class MissingLockerTest(LockCase):
    def test_limitation_the_session_does_not_stay_locked(self):
        """KWin 6.8.4 gives up and unlocks. This is why the Orla session must refuse to start without the locker."""
        session = self.session()
        session.logind.signal("Lock")
        time.sleep(3)
        self.assertFalse(session.is_locked())
        self.assertIn("Greeter Process not available", session.output())
        self.assertEqual(session.logind.hints[-1:], [False])


if __name__ == "__main__":
    lab.main(__file__, hidden=["/usr/lib/kscreenlocker_greet"])

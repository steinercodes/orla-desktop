#!/usr/bin/env python3
"""R1: nothing of the host's accounts, sessions or passwords is reachable. Runs before any lock is tried."""

import os
from pathlib import Path
import pwd
import subprocess
import sys
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "lab"))
import lab  # noqa: E402


class IsolationTest(unittest.TestCase):
    def test_no_known_way_to_the_host(self):
        self.assertEqual(lab.problems(), [])

    def test_the_real_account_is_unknown(self):
        self.assertEqual([entry.pw_name for entry in pwd.getpwall()], [lab.ACCOUNT])

    def test_the_real_session_manager_does_not_answer(self):
        result = subprocess.run(["loginctl", "list-sessions"], capture_output=True, text=True)
        self.assertNotEqual(result.returncode, 0)

    def test_no_host_process_is_visible(self):
        names = {Path(f"/proc/{pid}/comm").read_text().strip() for pid in os.listdir("/proc") if pid.isdigit()}
        self.assertLessEqual(names, {"bwrap", "python3"})

    def test_no_socket_of_the_host_is_visible(self):
        self.assertEqual([str(path) for path in Path("/run").rglob("*") if path.is_socket()], [])

    def test_the_system_and_the_project_are_read_only(self):
        for path in ("/usr", "/etc/pam.d", "/usr/lib/pam.d", "/orla", "/orla/tests/session-lock"):
            with self.assertRaises(OSError, msg=path):
                (Path(path) / "written-by-test").touch()

    def test_programs_cannot_gain_privileges(self):
        status = Path("/proc/self/status").read_text()
        self.assertIn("NoNewPrivs:\t1", status)
        self.assertIn("CapEff:\t0000000000000000", status)


if __name__ == "__main__":
    lab.main(__file__)

#!/usr/bin/env python3
"""Spec 0042: packages/signing_key.sh as a person runs it. Only GitHub is not real: its secrets are files of a folder."""

import os
from pathlib import Path
import subprocess
import tempfile
import unittest

SCRIPT = Path(__file__).resolve().parents[2] / "packages/signing_key.sh"
PASSWORD = "só  para este \"teste\" $HOME\\"

GH = """#!/bin/bash
[[ "$1 $2 $4 $5 $6 $7" == "secret set --repo somebody/orla-desktop --env packages" ]] || exit 1
echo "$*" >> "${0%/*}/said"
cat > "${0%/*}/$3"
"""


class SigningKeyTest(unittest.TestCase):
    def setUp(self):
        folder = tempfile.TemporaryDirectory(prefix="orla-key-", dir="/tmp")
        self.addCleanup(folder.cleanup)
        self.folder = Path(folder.name)
        self.programs = self.folder / "programs"
        self.programs.mkdir()
        (self.programs / "gh").write_text(GH)
        (self.programs / "gh").chmod(0o755)
        self.whole = self.folder / "whole"

    def run_script(self, *arguments, typed=(), **environment):
        # In a session of its own there is no terminal, and so no window or question that this test does not know.
        known = {**os.environ, "PATH": f"{self.programs}:{os.environ['PATH']}", "ORLA_KEY_MAIL": "orla@example.invalid"}
        return subprocess.run([SCRIPT, *arguments], env={**known, **environment}, input="".join(f"{line}\n" for line in typed),
                              capture_output=True, text=True, start_new_session=True, timeout=60)

    def keys(self, home):
        said = subprocess.run(["gpg", "--homedir", home, "--batch", "--with-colons", "--list-secret-keys"], capture_output=True, text=True, check=True)
        lines = [line.split(":") for line in said.stdout.splitlines()]
        # What each one may do, and "#" where the secret itself is missing.
        return [(line[0], line[11].lower()[:1], line[14]) for line in lines if line[0] in ("sec", "ssb")]

    def secrets(self):
        return {path.name: path.read_text() for path in self.programs.glob("ORLA_*")}

    def test_made_given_and_used(self):
        # First two that are not the same, then a short one.
        made = self.run_script("new", self.whole, typed=(PASSWORD, "another", "short", "short", PASSWORD, PASSWORD), ORLA_REPOSITORY="somebody/orla-desktop")
        self.addCleanup(subprocess.run, ["gpgconf", "--homedir", self.whole / "gnupg", "--kill", "all"])
        self.assertEqual(made.returncode, 0, made.stderr)
        self.assertEqual(self.keys(self.whole / "gnupg"), [("sec", "c", "+"), ("ssb", "s", "+")])
        self.assertEqual({entry.name for entry in self.whole.iterdir()}, {"gnupg", "orla.asc", "github-secret.asc", "revocation.asc"})
        self.assertEqual(self.whole.stat().st_mode & 0o077, 0)
        given = self.secrets()
        self.assertEqual(given, {"ORLA_SIGNING_KEY": (self.whole / "github-secret.asc").read_text(), "ORLA_SIGNING_PASSPHRASE": PASSWORD})
        self.assertNotIn(PASSWORD, made.stdout + made.stderr + (self.programs / "said").read_text())

        # In GitHub: only the part that signs.
        home = self.folder / "github"
        home.mkdir(mode=0o700)
        self.addCleanup(subprocess.run, ["gpgconf", "--homedir", home, "--kill", "all"])
        used = self.run_script("use", CI="true", GNUPGHOME=str(home), **given)
        self.assertEqual(used.returncode, 0, used.stderr)
        self.assertIn(used.stdout.strip(), made.stdout)
        self.assertEqual(self.keys(home), [("sec", "c", "#"), ("ssb", "s", "+")])

    def test_given_later(self):
        self.assertEqual(self.run_script("new", self.whole, typed=(PASSWORD, PASSWORD)).returncode, 0)
        self.assertEqual(self.secrets(), {})
        wrong = self.run_script("give", self.whole, typed=("not the password",), ORLA_REPOSITORY="somebody/orla-desktop")
        self.assertNotEqual(wrong.returncode, 0)
        self.assertEqual(self.secrets(), {})
        right = self.run_script("give", self.whole, typed=(PASSWORD,), ORLA_REPOSITORY="somebody/orla-desktop")
        self.assertEqual(right.returncode, 0, right.stderr)
        self.assertEqual(self.secrets()["ORLA_SIGNING_PASSPHRASE"], PASSWORD)

    def test_never_over_another_one(self):
        self.whole.mkdir()
        self.assertEqual(self.run_script("new", self.whole).returncode, 1)
        self.assertEqual(list(self.whole.iterdir()), [])


if __name__ == "__main__":
    unittest.main()

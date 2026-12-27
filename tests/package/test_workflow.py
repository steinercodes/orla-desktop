#!/usr/bin/env python3
"""Spec 0042: the steps of .github/workflows/package.yml, run here as GitHub would, in systems of Arch Linux that are thrown
away. Only what GitHub itself gives is not real: its release is a folder, and its actions are copies of files.

Usage: test_workflow.py [PACKAGE]

It needs the network and the folder that packages/build.sh --clean makes. With PACKAGE, which has to be a clean one, only
makepkg is not real: it hands out that one, as if it had been built there. Without it everything is, and that takes some
minutes more.
"""

import os
from pathlib import Path
import re
import shutil
import subprocess
import sys
import tempfile
import unittest

import yaml

ROOT = Path(__file__).resolve().parents[2]
CLEAN = Path(os.environ.get("ORLA_CLEAN", ROOT / "build/clean"))
BUILT = Path(sys.argv.pop(1)).resolve() if len(sys.argv) > 1 and Path(sys.argv[1]).is_file() else None
INSIDE = ["unshare", "--map-auto", "--map-root-user"]
WORK = "/__w/orla-desktop/orla-desktop"
TEMPORARY = "/__w/_temp"
PASSWORD = "only for this test"

GH = """#!/bin/bash
# Stands for the program of GitHub: each release is a folder.
set -euo pipefail
: "${GH_TOKEN:?}" "${GH_REPO:?}"
echo "gh $*" >> /github/said
[[ $1 == release ]]
command=$2
shift 2
case $command in
    list) ls /github/releases ;;
    create) mkdir "/github/releases/$1" ;;
    download) [[ $2 == --dir ]]; cp "/github/releases/$1"/* "$3" ;;
    upload) [[ $2 == --clobber ]]; cp -- "${@:3}" "/github/releases/$1/" ;;
esac
"""

MAKEPKG = """#!/bin/bash
# Stands for makepkg: the package that is there already, which says that it was built here.
set -euo pipefail
: "${PKGDEST:?}" "${BUILDDIR:?}"
[[ -f PKGBUILD ]]
cd "$(mktemp -d)"
bsdtar -xf /github/built/*.pkg.tar.zst
sed -i "s|^builddir = .*|builddir = $BUILDDIR|; s|^startdir = .*|startdir = $OLDPWD|" .BUILDINFO
rm -f .MTREE
bsdtar --uid 0 --gid 0 --uname root --gname root --zstd -cf "$PKGDEST/$(basename /github/built/*.pkg.tar.zst)" .PKGINFO .BUILDINFO *
"""


def inside(*command, **options):
    done = subprocess.run([*INSIDE, *map(str, command)], capture_output=True, text=True, **options)
    if done.returncode:
        raise AssertionError(f"{command} ended with {done.returncode}:\n{done.stdout[-3000:]}{done.stderr[-3000:]}")
    return done.stdout


class WorkflowTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.workflow = yaml.safe_load((ROOT / ".github/workflows/package.yml").read_text())
        folder = Path(tempfile.mkdtemp(prefix="workflow-", dir=CLEAN))
        cls.addClassCleanup(inside, "rm", "-rf", folder)
        cls.folder = folder
        cls.version = re.search(r"^pkgver=(.*)$", (ROOT / "packages/orla-desktop/PKGBUILD").read_text(), re.MULTILINE)[1]
        cls.releases = folder / "releases"
        cls.releases.mkdir()
        # As the image that GitHub starts: the programs to build with, a mirror and the keys.
        cls.image = folder / "image"
        cls.image.mkdir()
        subprocess.run(["pacstrap", "-N", "-c", "-G", "-M", "-C", CLEAN / "pacman.conf", cls.image, "base", "base-devel"], cwd=CLEAN, check=True,
                       stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
        inside("sh", "-c", f"echo 'Server = https://geo.mirror.pkgbuild.com/$repo/os/$arch' > {cls.image}/etc/pacman.d/mirrorlist; "
                           f"cp --reflink=auto {CLEAN}/cache/*.pkg.tar.zst* {cls.image}/var/cache/pacman/pkg/")
        subprocess.run(["arch-chroot", "-N", cls.image, "sh", "-c", "pacman-key --init && pacman-key --populate"], check=True, capture_output=True)
        # The public repository, with one version.
        cls.source = folder / "source"
        environment = {**os.environ, "ORLA_PUBLIC_MAIL": "orla@example.invalid"}
        subprocess.run([ROOT / "tools/public_copy.sh", cls.source, "Orla Desktop"], check=True, env=environment, stdout=subprocess.DEVNULL)
        subprocess.run(["git", "-C", cls.source, "tag", "v0.0.9", "HEAD"], check=True)
        subprocess.run(["git", "-C", cls.source, "tag", f"v{cls.version}", "HEAD"], check=True)
        # The key, made as a person does.
        cls.key_folder = folder / "key"
        said = subprocess.run([ROOT / "packages/signing_key.sh", "new", cls.key_folder], check=True, capture_output=True, text=True,
                              input=f"{PASSWORD}\n" * 2, env={**environment, "ORLA_KEY_MAIL": "orla@example.invalid"}).stdout
        cls.key = re.search(r"Fingerprint.*: (\w{40})", said)[1]

    def value(self, text, outputs):
        """Of the expressions that the file uses. Any other one is a failure here."""
        known = {"github.token": "a-token", "github.repository": "somebody/orla-desktop", "runner.temp": TEMPORARY,
                 "secrets.ORLA_SIGNING_KEY": (self.key_folder / "github-secret.asc").read_text(), "secrets.ORLA_SIGNING_PASSPHRASE": PASSWORD,
                 "steps.look.outputs.release": outputs.get("release", ""), "needs.build.outputs.release": outputs.get("release", "")}
        return re.sub(r"\$\{\{ (.*?) \}\}", lambda found: known[found[1]], str(text))

    def job(self, name, outputs=None, built=None):
        """Runs one job in a system of its own. Returns what it leaves for the others."""
        job, outputs = self.workflow["jobs"][name], outputs or {}
        system = self.folder / name
        inside("sh", "-c", f"rm -rf {system}; cp -a --reflink=auto {self.image} {system}; mkdir -p {system}{WORK} {system}{TEMPORARY} "
                           f"{system}/github/home; cp -r {self.releases} {system}/github/releases")
        inside("tee", system / "usr/local/bin/gh", input=GH)
        inside("chmod", "755", system / "usr/local/bin/gh")
        if built:
            inside("tee", system / "usr/local/bin/makepkg", input=MAKEPKG)
            inside("sh", "-c", f"chmod 755 {system}/usr/local/bin/makepkg; mkdir {system}/github/built; cp {built} {system}/github/built/")
        common = {"HOME": "/github/home", "CI": "true", "PATH": "/usr/local/sbin:/usr/local/bin:/usr/bin", "RUNNER_TEMP": TEMPORARY,
                  "GITHUB_OUTPUT": "/github/output", "LANG": "C.UTF-8"}
        common |= {key: self.value(text, outputs) for key, text in self.workflow["env"].items()}
        for step in job["steps"]:
            condition = step.get("if")
            self.assertIn(condition, (None, "steps.look.outputs.release != ''"))
            if condition and not outputs.get("release"):
                continue
            action = step.get("uses", "").split("@")[0]
            if action == "actions/checkout":
                inside("sh", "-c", f"rmdir {system}{WORK}; git clone -q --no-local {self.source} {system}{WORK}")
            elif action == "actions/upload-artifact":
                inside("sh", "-c", f"tar -C {system}{self.value(step['with']['path'], outputs)} -cf {self.folder}/artifact.tar .")
            elif action == "actions/download-artifact":
                place = f"{system}{self.value(step['with']['path'], outputs)}"
                inside("sh", "-c", f"mkdir -p {place}; tar -C {place} -xf {self.folder}/artifact.tar")
            else:
                self.assertEqual(action, "")
                script = step["run"]
                self.assertNotIn("${{", script)  # Those words would become part of the program.
                environment = common | {key: self.value(text, outputs) for key, text in step.get("env", {}).items()}
                inside("tee", system / "github/step.sh", input=script)
                done = subprocess.run(["arch-chroot", "-N", system, "env", "-i", f"--chdir={WORK}", *(f"{key}={text}" for key, text in environment.items()),
                                       "bash", "--noprofile", "--norc", "-eo", "pipefail", "/github/step.sh"], capture_output=True, text=True)
                self.said = done.stdout + done.stderr
                self.assertNotIn(PASSWORD, self.said)
                self.assertNotIn("PRIVATE KEY", self.said)
                self.assertEqual(done.returncode, 0, f"{step['name']}:\n{self.said[-4000:]}")
                if step.get("id"):
                    outputs = dict(line.split("=", 1) for line in inside("cat", system / "github/output").splitlines())
        shutil.rmtree(self.releases)
        subprocess.run(f"{' '.join(INSIDE)} tar -C {system}/github -cf - releases | tar -C {self.folder} --no-same-owner -xf -", shell=True, check=True)
        return outputs

    def published(self):
        place = self.releases / "x86_64"
        return {path.name for path in place.iterdir()} if place.exists() else set()

    def listed(self):
        """What pacman finds in the list, whose signature has to be of the key."""
        place = self.releases / "x86_64"
        home = self.folder / "reader"
        shutil.rmtree(home, ignore_errors=True)
        home.mkdir(mode=0o700)
        reader = ["gpg", "--homedir", home, "--batch", "--status-fd", "1"]
        subprocess.run([*reader, "--import", place / "orla.asc"], check=True, capture_output=True)
        for name in ("orla.db", "orla.files", *(name for name in self.published() if name.endswith(".zst"))):
            said = subprocess.run([*reader, "--verify", place / f"{name}.sig", place / name], capture_output=True, text=True, check=True).stdout
            self.assertRegex(said, rf"VALIDSIG .* {self.key}\n", name)
        subprocess.run(["gpgconf", "--homedir", home, "--kill", "all"], check=False)
        names = subprocess.run(["bsdtar", "-tf", place / "orla.db"], capture_output=True, text=True, check=True).stdout.splitlines()
        return [name for name in names if name.endswith("/")]

    def test_workflow(self):
        # The first time.
        outputs = self.job("build", built=BUILT)
        self.assertEqual(outputs, {"release": "1"})
        self.assertEqual(self.published(), set())  # Without the key, nothing is published.
        self.job("publish", outputs)
        first = f"orla-desktop-{self.version}-1-x86_64.pkg.tar.zst"
        self.assertEqual(self.published(), {first, f"{first}.sig", "orla.asc", *(f"orla.{kind}{end}" for kind in ("db", "files", "db.tar.zst", "files.tar.zst")
                                                                                 for end in ("", ".sig"))})
        self.assertEqual(self.listed(), [f"orla-desktop-{self.version}-1/"])
        kept = (self.releases / "x86_64" / first).read_bytes()

        # Another day, with nothing new.
        self.assertEqual(self.job("build"), {"release": ""})

        # A package that was built for an older KWin, as if Arch Linux had a new one now.
        changed = self.folder / "changed"
        changed.mkdir()
        subprocess.run(["bsdtar", "-xf", self.releases / "x86_64" / first, "-C", changed], check=True)
        (changed / ".MTREE").unlink(missing_ok=True)  # Gone already when makepkg was not real.

        def pack(target):
            names = [".PKGINFO", *sorted(part.name for part in changed.iterdir() if part.name != ".PKGINFO")]
            subprocess.run(["bsdtar", "--uid", "0", "--gid", "0", "--uname", "root", "--gname", "root", "--zstd", "-cf", target, *names], cwd=changed, check=True)
        fits = (changed / "usr/lib/orla/built-for").read_text()
        (changed / "usr/lib/orla/built-for").write_text("kwin 6.8.0-1\n")
        pack(self.releases / "x86_64" / first)
        # Built again. Here only its number changes.
        (changed / "usr/lib/orla/built-for").write_text(fits)
        information = changed / ".PKGINFO"
        information.write_text(information.read_text().replace(f"pkgver = {self.version}-1\n", f"pkgver = {self.version}-2\n"))
        second = first.replace("-1-x86_64", "-2-x86_64")
        pack(self.folder / second)
        outputs = self.job("build", built=self.folder / second)
        self.assertEqual(outputs, {"release": "2"})
        (self.releases / "x86_64" / first).write_bytes(kept)

        before = {name: (self.releases / "x86_64" / name).read_bytes() for name in self.published()}
        self.job("publish", outputs)
        self.assertEqual(self.published(), before.keys() | {second, f"{second}.sig"})
        self.assertEqual(self.listed(), [f"orla-desktop-{self.version}-2/"])
        # The one of before stays as it was, for whoever wants to go back.
        for name in (first, f"{first}.sig", "orla.asc"):
            self.assertEqual((self.releases / "x86_64" / name).read_bytes(), before[name], name)

        # A new version of Orla, whose number starts as the one of before does.
        newer = f"{self.version}0"
        recipe = self.source / "packages/orla-desktop/PKGBUILD"
        recipe.write_text(recipe.read_text().replace(f"pkgver={self.version}\n", f"pkgver={newer}\n"))
        subprocess.run(["git", "-C", self.source, "commit", "-qam", "Another version"], check=True)
        subprocess.run(["git", "-C", self.source, "tag", f"v{newer}"], check=True)
        information.write_text(information.read_text().replace(f"pkgver = {self.version}-2\n", f"pkgver = {newer}-1\n"))
        third = f"orla-desktop-{newer}-1-x86_64.pkg.tar.zst"
        pack(self.folder / third)
        before = self.published()
        outputs = self.job("build", built=self.folder / third)
        self.assertEqual(outputs, {"release": "1"})
        self.job("publish", outputs)
        self.assertEqual(self.published(), before | {third, f"{third}.sig"})
        self.assertEqual(self.listed(), [f"orla-desktop-{newer}-1/"])


if __name__ == "__main__":
    unittest.main(verbosity=2)

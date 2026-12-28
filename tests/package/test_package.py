#!/usr/bin/env python3
"""Spec 0035: the package of Orla, installed, updated and removed in a copy of this computer that is thrown away.

Usage: test_package.py PACKAGE [TEST...], with a file that packages/build.sh made.
"""

import os
from pathlib import Path
import re
import shutil
import subprocess
import sys
import tempfile
import time
import unittest

ROOT = Path(__file__).resolve().parents[2]
PACKAGE = Path(sys.argv.pop(1)).resolve()
OUTPUT = PACKAGE.parent / "output"
NAME = "orla-desktop"
# What the package has besides of the files of the build.
OWN_FILES = {"usr/lib/orla/built-for", "usr/lib/orla/orla-fit", "usr/share/libalpm/hooks/orla-fit.hook"}
# Written again by pacman and its hooks from what all of the packages have.
CACHES = {"usr/share/applications/mimeinfo.cache", "usr/share/applications/intent.cache",
          "usr/share/icons/hicolor/icon-theme.cache", "etc/ld.so.cache"}
APPLICATIONS = {"calculator": "Calculadora", "calendar": "Calendário", "clock": "Relógio", "files": "Arquivos", "gallery": "Galeria",
                "notes": "Notas", "notices": "Avisos", "player": "Mídia", "settings": "Configurações"}

from disposable_system import DisposableSystem  # noqa: E402


def says(*command, **options):
    return subprocess.run([str(part) for part in command], capture_output=True, text=True, check=True, **options).stdout


def owner(path):
    result = subprocess.run(["pacman", "-Qqo", path], capture_output=True, text=True)
    return result.stdout.split()[0] if result.returncode == 0 else None


def unpack(folder):
    subprocess.run(["bsdtar", "-xf", PACKAGE, "-C", folder], check=True)
    return folder


def facts(folder):
    """Of .PKGINFO, with every value of each name."""
    found = {}
    for line in (folder / ".PKGINFO").read_text().splitlines():
        if " = " in line and not line.startswith("#"):
            name, value = line.split(" = ", 1)
            found.setdefault(name, []).append(value)
    return found


class PackageCase(unittest.TestCase):
    def folder(self):
        folder = tempfile.TemporaryDirectory(prefix="orla-package-", dir="/tmp")
        self.addCleanup(folder.cleanup)
        return Path(folder.name)


class ContentsTest(PackageCase):
    def setUp(self):
        self.stage = unpack(self.folder())
        self.files = {str(path.relative_to(self.stage)): path for path in self.stage.rglob("*")
                      if not path.is_dir() and not path.name.startswith(".")}
        self.programs = {name: path for name, path in self.files.items() if path.read_bytes()[:4] == b"\x7fELF"}

    def test_files(self):
        """Those of the installation that the other tests know, in /usr, and none that can do more than who runs it."""
        expected = set((ROOT / "tests/session/installed_files.txt").read_text().split("\n")) - {""}
        self.assertEqual(set(self.files), expected | OWN_FILES)
        listed = says("bsdtar", "-tvf", PACKAGE).splitlines()
        for line in listed:
            mode, _, user, group = line.split()[:4]
            self.assertEqual((user, group), ("root", "root"), line)
            self.assertRegex(mode, r"^(d|-)rwxr-xr-x$|^-rw-r--r--$", line)

    def test_nothing_of_who_built_it(self):
        for name, path in self.files.items():
            for secret in (str(ROOT), str(Path.home()), str(PACKAGE.parent)):
                self.assertNotIn(secret.encode(), path.read_bytes(), f"{name} knows {secret}")

    def test_licenses(self):
        """That of Orla, and those of the parts of others. Nothing of the engine of the prototype, which has none."""
        self.assertEqual(facts(self.stage)["license"], ["GPL-3.0-or-later", "LGPL-2.1-or-later", "OFL-1.1"])
        for name in ("LICENCA-onest.txt", "LICENCA-jetbrains-mono.txt"):
            self.assertIn(f"usr/share/licenses/{NAME}/{name}", self.files)
        self.assertIn("GNU GENERAL PUBLIC LICENSE", (ROOT / "LICENSE").read_text())
        left = subprocess.run(["git", "-C", ROOT, "check-attr", "export-ignore", "design/support.js", "design/Main.dc.html", "referencias/01-login.jpg",
                               "design/img/orla-d.jpg"], capture_output=True, text=True)
        if left.returncode == 0:  # Not in a copy without the history.
            self.assertEqual([line.rsplit(": ", 1)[1] for line in left.stdout.splitlines()], ["set", "set", "set", "unspecified"])

    def test_dependencies(self):
        """The packages of every library and QML module are asked for by name, and not by chance."""
        asked = {re.split("[<>=]", name)[0] for name in facts(self.stage)["depend"]}
        own = {path.name for path in self.programs.values()}
        places = dict(re.findall(r"^\s+(\S+) .*x86-64.* => (\S+)$", says("ldconfig", "-p"), re.MULTILINE))
        needed = {}
        for name, path in self.programs.items():
            for library in re.findall(r"NEEDED.*\[(.*)\]", says("readelf", "-d", path)):
                if library not in own:
                    needed.setdefault(owner(places[library]), set()).add(f"{library} of {name}")
        modules = Path(says("qmake6", "-query", "QT_INSTALL_QML").strip())
        for folder in ("qml", "src", "apps", "kwin"):
            for path in (ROOT / folder).rglob("*.qml"):
                for module in re.findall(r"^\s*import (Qt[\w.]*)", path.read_text(), re.MULTILINE):
                    needed.setdefault(owner(modules / module.replace(".", "/") / "qmldir"), set()).add(f"{module} of {path.name}")
        self.assertEqual({package: uses for package, uses in needed.items() if package not in asked}, {})

    def test_every_dependency_exists(self):
        """In the lists of packages that this computer has."""
        known = facts(self.stage)
        names = [re.split("[<>=:]", name)[0] for name in known["depend"] + known["optdepend"] + known["makedepend"]]
        self.assertEqual(len(names), len(set(names)))
        for name in names:
            self.assertTrue(says("pacman", "-Si", name), name)


class SystemTest(PackageCase):
    def setUp(self):
        self.system = DisposableSystem()
        self.addCleanup(self.system.remove)

    def another_version(self, number, built_for, new_file=None, without=None):
        """The same package, as if it were another one."""
        folder = unpack(self.folder())
        information = folder / ".PKGINFO"
        information.write_text(re.sub(r"^pkgver = .*$", f"pkgver = {number}", information.read_text(), flags=re.MULTILINE))
        (folder / ".MTREE").unlink()
        (folder / "usr/lib/orla/built-for").write_text(built_for + "\n")
        if new_file:
            (folder / new_file).write_text("New\n")
        if without:
            (folder / without).unlink()
        package = self.folder() / f"{NAME}-{number}-x86_64.pkg.tar.zst"
        subprocess.run(["bsdtar", "--uid", "0", "--gid", "0", "--uname", "root", "--gname", "root", "--zstd", "-cf", package,
                        ".PKGINFO", *sorted(part.name for part in folder.iterdir() if part.name != ".PKGINFO")], cwd=folder, check=True)
        return package

    def session(self, home, look, **options):
        """One with the files that are installed now. Returns it with the program that looks at it."""
        os.environ["ORLA_STAGE"] = str(self.system.folder)
        for name in ("installed_session", "test_installed"):
            sys.modules.pop(name, None)
        sys.path[:0] = [str(ROOT / "tests/session")]
        import test_installed
        test_installed.OUTPUT = OUTPUT
        case = test_installed.InstalledTest("test_opens")
        self.addCleanup(case.doCleanups)
        session = case.open(home=home, **options)
        look(case, session)
        session.keep_home(home)
        session.stop()
        return session

    def test_install_update_and_remove(self):
        """With the preferences and the files of the person, which only the person changes."""
        system = self.system
        sessions = sorted(path.name for path in Path("/usr/share/wayland-sessions").glob("*.desktop") if path.name != "orla.desktop")
        home = self.folder()
        (home / ".config").mkdir()
        # Of a later version of Orla: a style and a preference that this one does not know.
        (home / ".config/orlarc").write_text("[Appearance]\nTheme=dark\nAccent=coral\nStyle=arquipelago\nTide=high\n[Desktop]\nWelcomed=true\n")
        (home / "Documentos").mkdir()
        (home / "Documentos/nota.md").write_text("Minha nota\n")

        said = system.install(PACKAGE)
        self.assertNotIn("error", said.lower())
        self.assertNotIn("warning", said.lower())
        self.assertIn("Checking whether Orla fits the system", said)
        self.assertNotIn("built", said)
        self.assertIn("0 missing files", system.pacman("-Qk", NAME))
        self.assertIn("0 altered files", system.pacman("-Qkk", NAME))
        listed = system.run("ls", "/usr/share/wayland-sessions").split()
        self.assertEqual(sorted(listed), sorted([*sessions, "orla.desktop"]))

        def first(case, session):
            case.capture("package-first")
            for name, title in APPLICATIONS.items():
                program = session.start(f"/usr/bin/orla-{name}")
                case_wait(lambda t=title: any(t in window["title"] for window in case.windows()), title)
                program.terminate()
                program.wait(10)
            case.assertNotIn("orla-parts", case.notices())
        self.session(home, first)
        kept = (home / ".config/orlarc").read_text()
        for line in ("Theme=dark", "Accent=coral", "Tide=high"):
            self.assertIn(line, kept)

        # Later: another version, for another KWin, with a file more and one less.
        later = self.another_version("0.2.0-1", "kwin 6.9.0-1", new_file="usr/lib/orla/orla-new", without="usr/bin/orla-clock")
        said = system.install(later)
        self.assertIn("Orla was built for kwin 6.9.0-1", said)
        self.assertTrue(system.run("ls", "/usr/lib/orla/orla-new"))
        self.assertIn("No such file", system.run("ls", "/usr/bin/orla-clock", check=False))
        self.session(home, lambda case, session: case.capture("package-later"))

        # And back.
        said = system.install(PACKAGE)
        self.assertIn("downgrading", said)
        self.assertNotIn("Orla was built", said)
        self.assertIn("No such file", system.run("ls", "/usr/lib/orla/orla-new", check=False))
        self.session(home, lambda case, session: case.capture("package-back"))
        self.assertIn("Tide=high", (home / ".config/orlarc").read_text())

        before = {path: path.read_bytes() for path in home.rglob("*") if path.is_file() and not path.is_symlink()}
        system.pacman("-Rn", NAME)
        after = {path: path.read_bytes() for path in home.rglob("*") if path.is_file() and not path.is_symlink()}
        self.assertEqual(before, after)
        self.assertEqual((home / "Documentos/nota.md").read_text(), "Minha nota\n")
        self.assertEqual(sorted(system.run("ls", "/usr/share/wayland-sessions").split()), sessions)
        self.assertEqual(system.changes() - CACHES, set())
        for cache in CACHES:
            self.assertNotIn(b"orla", (system.folder / cache).read_bytes().lower(), cache)

    @unittest.skipUnless("ORLA_UPDATES" in os.environ, "ORLA_UPDATES is the folder with the packages of an update of the system")
    def test_update_of_the_system(self):
        """The real one, with Orla as it was built before it."""
        self.system.install(PACKAGE)
        before = set(self.system.pacman("-Q").splitlines())
        # Some of them want accounts or services that are not in the copy, which has nothing to do with Orla.
        said = self.system.install(*sorted(Path(os.environ["ORLA_UPDATES"]).glob("*.pkg.tar.zst")))
        print(f"{len(set(self.system.pacman('-Q').splitlines()) - before)} packages are new, "
              f"with {self.system.run('pacman', '-Q', 'kwin').splitlines()[-1]}")
        print(said[said.index("Checking whether Orla fits the system"):])
        home = self.folder()

        def look(case, session):
            case.capture("package-updated")
            effects = [name for name in ("orla-corners", "orla-overview")
                       if case.kwin_says("/Effects", "org.kde.kwin.Effects", "isEffectLoaded", "s", name)]
            version = case.kwin_says("/KWin", "org.kde.KWin", "supportInformation").split("KWin version: ")[1].splitlines()[0]
            print(f"KWin {version}, with {effects}")
            program = session.start("/usr/bin/orla-settings", "look")
            case.wait_for_settings()
            program.terminate()
            program.wait(10)
        self.session(home, look)

    def test_does_not_fit(self):
        """What whoever updates is told, when a library or KWin is of another version. No update is refused for that."""
        self.system.install(PACKAGE)
        self.assertEqual(self.system.run("/usr/lib/orla/orla-fit"), "")
        # The same KWin that Arch Linux or CachyOS built again, and another one.
        number = says("pacman", "-Q", "kwin").split()[1].rsplit("-", 1)[0]
        for built, tells in ((f"{number}-99", False), (f"{number}-99.1", False), (f"{number}.1-1", True), (f"9.{number}-1", True)):
            said = self.system.run("sh", "-c", f"echo kwin {built} > /usr/lib/orla/built-for && /usr/lib/orla/orla-fit")
            self.assertEqual(f"Orla was built for kwin {built}" in said, tells, built)
        for library in ("libical.so.4.0", "libicuuc.so.78"):
            self.assertTrue(Path("/usr/lib", library).exists())
        said = self.system.run("sh", "-c", "rm /usr/lib/libical.so.4.0 && /usr/lib/orla/orla-fit")
        self.assertIn("\n  libical.so.4.0\n", said)
        self.assertIn("orla-desktop is built again", said)
        # It is there, but does not have everything anymore.
        said = self.system.run("sh", "-c", "echo 'int other;' | cc -shared -x c - -Wl,-soname,libical.so.4.0 -o /usr/lib/libical.so.4.0"
                                           " && /usr/lib/orla/orla-fit")
        self.assertRegex(said, r"another version now:\n(  ical\w+\n){5}The other sessions")

    def test_no_version_is_fixed(self):
        """An update of the whole system never has to wait for Orla."""
        for name in facts(unpack(self.folder()))["depend"]:
            self.assertNotRegex(name, r"(?<!>)=|<|\.so", name)


def case_wait(condition, what, timeout=20):
    end = time.monotonic() + timeout
    while not condition():
        if time.monotonic() > end:
            raise AssertionError(f"Waited too long for {what}")
        time.sleep(0.2)


if __name__ == "__main__":
    shutil.rmtree(OUTPUT, ignore_errors=True)
    unittest.main(verbosity=2)

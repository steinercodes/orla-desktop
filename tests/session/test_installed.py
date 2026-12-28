#!/usr/bin/env python3
"""Spec 0021, R1 to R9: a session that begins as the login begins it, with the files of an installation."""

import json
import os
from pathlib import Path
import re
import shutil
import signal
import subprocess
import sys
import tempfile
import time
import unittest

from installed_session import BUILD, ROOT, STAGE, InstalledSession, wait_for
from pointer import Keyboard
import screen

OUTPUT = BUILD / "tests/session/output"
SANITIZED = "ORLA_SANITIZE:BOOL=ON" in (BUILD / "CMakeCache.txt").read_text()
SURFACE = "orla-shell"
LOCKER = "/usr/lib/kscreenlocker_greet"


class InstalledTest(unittest.TestCase):
    def open(self, **options):
        self.session = InstalledSession(**options)
        self.addCleanup(self.session.stop)
        if options.get("wait", True):
            self.wait_for_shell()
        return self.session

    def windows(self):
        return self.session.evaluate("workspace.windowList().map(w => ({name: w.resourceName, title: w.caption, active: w.active}))")

    def wait_for_shell(self, timeout=40):
        # The background, the clock, the four reservations and the bar or the dock at least.
        def found():
            try:
                return sum(window["name"] == SURFACE for window in self.windows()) >= 7
            except (subprocess.SubprocessError, AssertionError, json.JSONDecodeError):
                return False
        wait_for(found, "the shell", timeout, 0.5)

    def wait_for_settings(self):
        """By the title, because KWin cannot see the name of a program in another sandbox."""
        wait_for(lambda: any(w["title"] == "Configurações" and w["active"] for w in self.windows()), "the settings", 20)

    def sheet_of_settings(self, name):
        """Some points of the opaque part of the window."""
        area = self.session.evaluate("workspace.windowList().filter(w => w.caption === 'Configurações')"
                                     ".map(w => [w.frameGeometry.x, w.frameGeometry.y, w.frameGeometry.width])")[0]
        self.assertEqual(area[2], 1000)
        picture = self.capture(name)
        return [picture.pixel(round(area[0]) + x, round(area[1]) + y) for y in range(140, 660, 4) for x in range(276, 976, 4)]

    @staticmethod
    def is_same(points, others):
        """But for the rounding of the graphics card."""
        return all(abs(a - b) <= 2 for point, other in zip(points, others, strict=True) for a, b in zip(point, other))

    def capture(self, name):
        OUTPUT.mkdir(parents=True, exist_ok=True)
        picture = screen.capture(self.session)
        picture.save(str(OUTPUT / f"{name}.png"))
        return picture

    def kwin_says(self, path, interface, method, *arguments):
        return self.session.call(path, interface, method, *arguments)[0]

    def night_light(self, name):
        return self.kwin_says("/org/kde/KWin/NightLight", "org.freedesktop.DBus.Properties", "Get", "ss",
                              "org.kde.KWin.NightLight", name)["data"]

    def test_opens(self):
        """The shell, the frame, the effects, the switcher and the settings, all from /usr (R9)."""
        session = self.open()
        for effect in ("orla-corners", "orla-overview"):
            self.assertTrue(self.kwin_says("/Effects", "org.kde.kwin.Effects", "isEffectLoaded", "s", effect), effect)
        self.assertTrue(self.kwin_says("/Scripting", "org.kde.kwin.Scripting", "isScriptLoaded", "s", "orla-windows"))
        session.start("/usr/bin/orla-settings", "look")
        self.wait_for_settings()
        time.sleep(1)
        self.capture("installed")
        self.assertIn("org.orla.decoration", self.kwin_says("/KWin", "org.kde.KWin", "supportInformation"))
        time.sleep(9)
        self.assertNotIn("orla-parts", self.notices())
        said = session.output()
        for bad in ("module \"Orla", "Failed to load", "No such file", "could not be found", str(BUILD)):
            self.assertNotIn(bad, said)

    def test_frame_follows_the_person(self):
        """KWin draws the frame, and has a place of its own for the preferences: found in the virtual machine (spec 0037)."""
        session = self.open(preferences="[Appearance]\nTheme=dark\nGlass=0\n")
        session.start("/usr/bin/orla-settings", "look")
        self.wait_for_settings()

        def frame(name):
            area = session.evaluate("workspace.windowList().filter(w => w.caption === 'Configurações').map(w => [w.frameGeometry.x, w.frameGeometry.y])")[0]
            return self.capture(name).pixel(round(area[0]) + 500, round(area[1]) + 20)
        wait_for(lambda: frame("installed-frame-dark") == (0x17, 0x24, 0x2a), "a dark frame", 10)
        session.start("/usr/bin/kwriteconfig6", "--notify", "--file", "orlarc", "--group", "Appearance", "--key", "Theme", "light")
        wait_for(lambda: frame("installed-frame-light") == (0xe6, 0xee, 0xee), "a light frame", 10)

    def test_list_of_applications(self):
        """KWin has another place for the preferences, and does not see the choices of the person. With the same file for the
        list of the applications, KWin and the shell would make it again without an end: found in the first session on a real
        computer (spec 0048)."""
        with tempfile.TemporaryDirectory() as home:
            config = Path(home) / ".config"
            config.mkdir()
            (config / "orlarc").write_text("[Desktop]\nWelcomed=true\n")
            (config / "mimeapps.list").write_text("[Default Applications]\ntext/plain=org.orla.Notes.desktop\n")
            session = self.open(home=home)

        def lists():
            return {file: file.stat().st_mtime_ns for file in (session.home / ".cache").rglob("ksycoca6*") if file.suffix != ".lock"}
        time.sleep(4)
        before = lists()
        self.assertTrue(before)
        found = set()
        for _ in range(50):
            found.add(frozenset(lists().items()))
            time.sleep(0.2)
        self.assertEqual(found, {frozenset(before.items())}, "The list of the applications is made again and again")

    def test_lock_screen(self):
        """The installed screen, with what the shell wrote for it (spec 0022). It is in an ordinary window with an invented
        authentication, so it locks nothing and asks nothing of PAM."""
        session = self.open(preferences="[Lock]\nClock=hands\nBlur=8\n")
        written = session.config / "orla/compositor/kscreenlockerrc"
        wait_for(lambda: written.exists() and "[Greeter][LnF][Appearance]" in written.read_text(), "the appearance of the lock", 20)
        time.sleep(0.5)
        look = dict(line.split("=", 1) for line in written.read_text().split("[Greeter][LnF][Appearance]\n")[1].split("\n\n")[0].splitlines())
        self.assertEqual((look["Clock"], look["Blur"]), ("hands", "8"))
        given = {name: value == "true" if value in ("true", "false") else int(value) if value.isdigit() else value
                 for name, value in look.items()}
        shutil.copy(ROOT / "tests/shell/clients/lock_window.qml", session.home)
        lock = session.start("/usr/lib/qt6/bin/qml", session.home / "lock_window.qml", "--",
                             "/usr/share/plasma/shells/org.orla.shell/contents/lockscreen/LockScreen.qml", json.dumps(given), stderr=session.log)
        wait_for(lambda: any(w["title"] == "Lock" and w["active"] for w in self.windows()), "the lock screen", 20)
        time.sleep(1)
        self.capture("installed-lock")
        said = session.output()
        for bad in ("module \"Orla", "is not installed", "No such file", "LockScene", "Cannot open"):
            self.assertNotIn(bad, said)
        keyboard = Keyboard(session)
        self.addCleanup(keyboard.close)
        keyboard.type("orla-teste")
        keyboard.press("enter")
        self.assertEqual(lock.wait(10), 0)

    def test_login(self):
        """The login screen, as greetd opens it (spec 0024). No service of accounts answers here, so it asks for the name."""
        session = self.open(login=True, wait=False)
        greetd = subprocess.Popen([sys.executable, ROOT / "tests/support/fake_greetd.py", session.directory_ / "greetd.sock"],
                                  text=True, stdin=subprocess.PIPE, stdout=subprocess.PIPE)
        self.addCleanup(greetd.communicate, "", 5)
        self.assertEqual(json.loads(greetd.stdout.readline())["type"], "ready")
        session.connect()
        wait_for(lambda: any(w["name"] == "orla-login" and w["active"] for w in self.windows()), "the login screen", 20)
        keyboard = Keyboard(session)
        self.addCleanup(keyboard.close)
        time.sleep(7)
        self.capture("installed-login")
        keyboard.type("visitante")
        keyboard.press("enter")
        self.assertEqual(json.loads(greetd.stdout.readline()), {"type": "create_session", "username": "visitante"})
        time.sleep(0.5)
        keyboard.type("onda azul")
        keyboard.press("enter")
        self.assertTrue(json.loads(greetd.stdout.readline())["right"])
        begun = json.loads(greetd.stdout.readline())
        self.assertEqual((begun["type"], begun["cmd"]), ("start_session", ["/usr/bin/orla-start"]))
        # greetd only opens the session after everything of this one ended.
        self.assertEqual(session.wait_until_it_ended(), 0)
        for program in ("/usr/bin/kwin_wayland", "/usr/lib/orla/orla-login"):
            self.assertIsNone(session.pid_of(program), program)
        # orla-start tells systemd nothing: its session belongs to who enters afterwards. KWin always tells its display.
        self.assertEqual([one for one in session.asked if one[0] != "SetEnvironment"], [])
        told = {entry.split("=")[0] for one in session.asked for entry in one[1]}
        self.assertLessEqual(told, {"WAYLAND_DISPLAY", "DISPLAY", "XAUTHORITY", "XDG_SESSION_TYPE"})
        said = session.output()
        for bad in ("module \"Orla", "is not installed", "No such file", "Cannot open", "onda azul", str(BUILD)):
            self.assertNotIn(bad, said)

    def test_environment(self):
        """What systemd is told, what KWin gets, and that nothing is left after the end (R3, R4, R7)."""
        session = self.open(preferences="[NightLight]\nNow=true\n")
        # KWin publishes its display on its own too.
        published = dict(entry.split("=", 1) for one in session.asked if one[0] == "SetEnvironment" for entry in one[1])
        self.assertEqual(published["XDG_CURRENT_DESKTOP"], "Orla")
        self.assertEqual(published["WAYLAND_DISPLAY"], session.environment["WAYLAND_DISPLAY"])
        self.assertIn("DISPLAY", published)
        started = [one[1] for one in session.asked if one[0] == "StartUnit"]
        self.assertEqual(started, ["orla-session.target"])
        # What KWin keeps, and what the shell changes for it, is apart from what Plasma uses.
        own = session.config / "orla/compositor"
        wait_for(lambda: (own / "kglobalshortcutsrc").exists(), "the shortcuts of KWin", 20)
        wait_for(lambda: "Active=true" in (own / "kwinrc").read_text(), "the night light in the file of KWin", 20)
        wait_for(lambda: self.night_light("enabled"), "the night light of KWin")
        self.assertFalse(list(session.config.glob("k*rc")))
        kwin = Path(f"/proc/{session.kwin}/cmdline").read_bytes().split(b"\0")
        self.assertIn(b"--locale1", kwin)
        os.kill(session.pid_of("/usr/bin/orla-start"), signal.SIGTERM)
        self.assertEqual(session.wait_until_it_ended(), 0)
        self.assertEqual([one[1] for one in session.asked if one[0] == "StopUnit"], ["orla-session.target"])
        withdrawn = next(one[1] for one in session.asked if one[0] == "UnsetEnvironment")
        self.assertEqual(set(published) - set(withdrawn), {"PATH", "LANG"})
        for program in ("/usr/bin/kwin_wayland", "/usr/bin/orla-shell", "/usr/lib/orla/orla-session"):
            self.assertIsNone(session.pid_of(program), program)

    def test_compositor_fails(self):
        """KWin comes back, and the shell and the applications of Orla with it (R5). They close when the session ends."""
        session = self.open()
        session.environment["QT_WAYLAND_RECONNECT"] = "1"  # As those that the shell opens.
        settings = session.start("/usr/bin/orla-settings", "look")
        self.wait_for_settings()
        time.sleep(1.5)
        drawn = self.sheet_of_settings("before-the-compositor-failed")
        supervisor = session.pid_of("/usr/lib/orla/orla-session")
        before = session.kwin
        shell = session.pid_of("/usr/bin/orla-shell")
        begin = time.monotonic()
        os.kill(before, signal.SIGKILL)
        wait_for(lambda: session.pid_of("/usr/bin/kwin_wayland") not in (None, before), "another KWin", 20)
        session.find_kwin()
        self.wait_for_shell()
        print(f"\nafter {time.monotonic() - begin:.1f} s")
        self.wait_for_settings()
        self.assertIsNone(settings.poll())
        # Another one, that knows the windows of this KWin and not those of the one that failed.
        self.assertNotIn(session.pid_of("/usr/bin/orla-shell"), (None, shell))
        wait_for(lambda: sum(one["windows"] for one in self.desktops()) == 1, "the window of the settings in the shell")
        # Qt forgets its shapes together with the graphics card. The pictures and the symbols have to be there again.
        wait_for(lambda: self.is_same(self.sheet_of_settings("after-the-compositor-failed"), drawn), "the same settings", 10, 0.5)
        self.assertEqual(session.pid_of("/usr/lib/orla/orla-session"), supervisor)
        self.assertEqual(len([one for one in session.asked if one[0] == "StartUnit"]), 1)
        os.kill(session.pid_of("/usr/bin/orla-start"), signal.SIGTERM)
        self.assertEqual(session.wait_until_it_ended(), 0)
        settings.wait(10)

    def portal(self, what, *arguments):
        """As any application asks the portals."""
        asking = self.session.start("busctl", f"--address={self.session.bus}", "--timeout=20", *what, "org.freedesktop.portal.Desktop",
                                    "/org/freedesktop/portal/desktop", *arguments, stdout=subprocess.PIPE, stderr=self.session.log, text=True)
        return asking.communicate(timeout=30)[0]

    def desktops(self):
        """As the shell tells them to the settings."""
        asking = self.session.start("busctl", f"--address={self.session.bus}", "--json=short", "call", "org.orla.Shell",
                                    "/org/orla/Shell", "org.orla.Shell", "State", stdout=subprocess.PIPE, text=True)
        said = asking.communicate(timeout=10)[0]
        return json.loads(json.loads(said)["data"][0])["desktops"] if said else []

    def has_owner(self, name):
        asking = self.session.start("busctl", f"--address={self.session.bus}", "call", "org.freedesktop.DBus", "/org/freedesktop/DBus",
                                    "org.freedesktop.DBus", "NameHasOwner", "s", name, stdout=subprocess.PIPE, text=True)
        return asking.communicate(timeout=10)[0].strip() == "b true"

    def test_portals(self):
        """The bus opens them when somebody asks, and again after they failed (spec 0023, R1 and R10)."""
        session = self.open(preferences="[Appearance]\nTheme=dark\n")

        def is_dark():
            return self.portal(["call"], "org.freedesktop.portal.Settings", "ReadOne", "ss", "org.freedesktop.appearance",
                               "color-scheme").strip() == "v u 1"

        self.assertTrue(is_dark())
        unit = session.units["orla-portal.service"]
        self.assertIsNone(unit.poll())
        offered = set(re.findall(r"^org\.freedesktop\.portal\.(\w+)\s", self.portal(["introspect", "--list"]), re.MULTILINE))
        self.assertLessEqual({"FileChooser", "Inhibit", "Notification", "OpenURI", "ScreenCast", "Screenshot", "Settings"}, offered)
        # Nobody answers for these, and other desktops do not do it in the place of Orla.
        self.assertFalse(offered & {"RemoteDesktop", "GlobalShortcuts", "Print", "Email", "Secret", "Wallpaper", "Background"})
        os.killpg(unit.pid, signal.SIGKILL)
        unit.wait(5)
        # What was asked before the bus knows that it is gone would get no answer.
        wait_for(lambda: not self.has_owner("org.freedesktop.impl.portal.desktop.orla"), "the end of the portals of Orla", 5, 0.02)
        self.assertTrue(is_dark())
        again = session.units["orla-portal.service"]
        self.assertIsNot(again, unit)
        # It belongs to the session, and does not stay after it.
        os.kill(session.pid_of("/usr/bin/orla-start"), signal.SIGTERM)
        self.assertEqual(session.wait_until_it_ended(), 0)
        again.wait(10)
        said = session.output()
        for bad in ("module \"Orla", "Failed to load", "App info not found", str(BUILD)):
            self.assertNotIn(bad, said)

    def test_other_programs(self):
        """The files for the other programs: the window where a person chooses, and "show in folder" (spec 0027)."""
        session = self.open()
        folder = session.home / "Papéis"
        folder.mkdir()
        for name in ("a.txt", "b.txt"):
            (folder / name).write_text("one")
        titles = lambda: [w["title"] for w in self.windows() if w["active"]]  # noqa: E731
        program = session.home / "chooser_program.py"
        shutil.copy(ROOT / "tests/portals/integration/chooser_program.py", program)
        session.start("env", "GDK_DEBUG=portals", "python3", "-W", "ignore", program, session.home / "report", "open", folder,
                      stderr=session.log)
        wait_for(lambda: any(title.endswith(": Um arquivo") for title in titles()), "the window that chooses", 30, 0.3)
        time.sleep(1)
        self.capture("installed-chooser")
        keyboard = Keyboard(session)
        self.addCleanup(keyboard.close)
        keyboard.press("ctrl", "a")
        keyboard.press("escape")
        wait_for((session.home / "report").exists, "the answer", 10)
        self.assertTrue((session.home / "report").read_text().startswith("nothing"))

        # The service of another desktop is installed too, and it does not answer in the place of Orla.
        self.assertTrue(self.has_owner("org.freedesktop.FileManager1"))
        asking = session.start("busctl", f"--address={session.bus}", "call", "org.freedesktop.FileManager1", "/org/freedesktop/FileManager1",
                               "org.freedesktop.FileManager1", "ShowItems", "ass", "1", (folder / "b.txt").as_uri(), "", stderr=session.log)
        self.assertEqual(asking.wait(30), 0)
        wait_for(lambda: "Papéis" in titles(), "the folder", 20, 0.3)
        said = session.output()
        for bad in ("module \"Orla", "Failed to load", str(BUILD)):
            self.assertNotIn(bad, said)

    def test_shell_hangs(self):
        """It is noticed, ended and opened again. One that comes back in time stays (R6)."""
        session = self.open()
        shell = session.pid_of("/usr/bin/orla-shell")
        os.kill(shell, signal.SIGSTOP)
        time.sleep(15)
        os.kill(shell, signal.SIGCONT)
        time.sleep(20)
        self.assertEqual(session.pid_of("/usr/bin/orla-shell"), shell)
        os.kill(shell, signal.SIGSTOP)
        wait_for(lambda: session.pid_of("/usr/bin/orla-shell") not in (None, shell), "another shell", 45, 0.5)
        self.wait_for_shell()

    def notices(self):
        return json.dumps(self.session.call("/org/orla/Shell/Notices", "org.orla.Shell.Notices", "List",
                                            service="org.orla.Shell.Notices"))

    def test_older_than_the_compositor(self):
        """KWin refuses the parts that were made for another version. The session opens without them, and says why (spec 0035)."""
        effects = [f"/usr/lib/qt6/plugins/kwin/effects/plugins/{name}.so" for name in ("orla-corners", "orla-overview")]
        session = self.open(hidden=effects)
        wait_for(lambda: "orla-parts" in self.notices(), "the notice about the update", 30, 0.5)
        self.capture("installed-older")
        session.start("/usr/bin/orla-settings", "look")
        self.wait_for_settings()

    def test_nothing_to_lock_with(self):
        """KWin would open a locked session, so there is none (R1)."""
        session = self.open(hidden=(LOCKER,), wait=False)
        self.assertEqual(session.wait_until_it_ended(), 5)
        self.assertIn(LOCKER, session.output())
        self.assertEqual(session.asked, [])

    def test_inside_another_session(self):
        """Nothing changes there (R2)."""
        for options, message in (({"environment": {"WAYLAND_DISPLAY": "wayland-0"}}, "already inside"),
                                 ({"other_session": True}, "Another graphical session")):
            with self.subTest(message):
                session = self.open(wait=False, **options)
                self.assertEqual(session.wait_until_it_ended(), 6)
                self.assertIn(message, session.output())
                self.assertEqual(session.asked, [])


class FilesTest(unittest.TestCase):
    def test_places(self):
        """Every file where it belongs, and none that knows the project (R8)."""
        found = sorted(str(path.relative_to(STAGE)) for path in STAGE.rglob("*") if not path.is_dir())
        expected = (ROOT / "tests/session/installed_files.txt").read_text().splitlines()
        self.assertEqual(found, expected)
        if SANITIZED:
            return  # Its messages have the names of the sources.
        for name in found:
            content = (STAGE / name).read_bytes()
            for secret in (str(ROOT), str(BUILD), str(Path.home())):
                self.assertFalse(secret.encode() in content, f"{name} knows {secret}")

    def test_libraries(self):
        """Each program finds its libraries in the installation."""
        for path in STAGE.rglob("*"):
            if path.is_file() and path.read_bytes()[:4] == b"\x7fELF":
                paths = subprocess.run(["readelf", "-d", str(path)], capture_output=True, text=True, check=True).stdout
                for rpath in re.findall(r"R(?:UN)?PATH.*\[(.*)\]", paths):
                    self.assertTrue(all(part.startswith("$ORIGIN") or part == "/usr/lib/orla" for part in rpath.split(":")), f"{path}: {rpath}")

    def test_entry_of_the_login(self):
        entry = (STAGE / "usr/share/wayland-sessions/orla.desktop").read_text()
        self.assertIn("\nExec=/usr/bin/orla-start\n", entry)
        self.assertIn("\nDesktopNames=Orla\n", entry)


if __name__ == "__main__":
    unittest.main(verbosity=2)

#!/usr/bin/env python3
"""Spec 0022: the shell and the lock screen, with a lock of the compositor that only exists for the test and locks nothing.
The screen is in an ordinary window, with an invented authentication: no password of here ever reaches PAM."""

import json
from pathlib import Path
import subprocess
import sys
import threading
import unittest

from quick_panel import QuickPanel
from shell_scene import BUILD, ROOT, SANITIZED, wait_for
from listener import Listener
import picture_samples

FAKE_LOCK = ROOT / "tests/support/fake_lock.py"
WINDOW = ROOT / "tests/shell/clients/lock_window.qml"
SCREEN = ROOT / "src/lock/package/contents/lockscreen/LockScreen.qml"
PASSWORD = "orla-teste"  # Of the window.
SECRET = "Resultado do exame"


class Lock:
    """What the compositor of an installed session has."""

    def __init__(self, session):
        self.asked = []
        self.program = session.start(sys.executable, FAKE_LOCK, stdin=subprocess.PIPE, stdout=subprocess.PIPE, text=True)
        threading.Thread(target=self.listen, daemon=True).start()
        self.wait("ready")

    def listen(self):
        for line in self.program.stdout:
            self.asked.append(json.loads(line)[0])

    def wait(self, what, patience=8):
        wait_for(lambda: what in self.asked, f"{what} at the lock, not {self.asked}", patience)
        self.asked.remove(what)

    def tell(self, *order):
        self.program.stdin.write(" ".join(order) + "\n")
        self.program.stdin.flush()
        self.wait("obeyed")


class LockTest(QuickPanel):
    def open(self, *arguments, lock=None, system=("power", "wifi"), pictures=(), **options):
        """"lock" is what the person chose about it, and "pictures" the ones that were wallpapers before."""
        def prepare(session):
            folder = Path(session.environment["XDG_DATA_HOME"]) / "orla/wallpapers"
            for picture in pictures:
                folder.mkdir(parents=True, exist_ok=True)
                picture_samples.jpeg(folder / f"{picture}.jpg", 1440, 900, picture_samples.PALETTES["Praia 9"])
            self.lock = Lock(session)
            with open(session.config / "orlarc", "a", encoding="utf-8") as file:
                file.write("[Lock]\n" + "".join(f"{key}={value}\n" for key, value in (lock or {}).items()))
        return super().open(*arguments, prepare=prepare, system=system, appearance={"Motion": False}, **options)

    def ask(self, method, *arguments):
        """As the lock screen, or any other program of the account, asks the shell."""
        done = subprocess.run(["busctl", f"--address={self.session.bus}", "--json=short", "call", "org.orla.Shell",
                               "/org/orla/Lock", "org.orla.Lock", method, *(("s", *arguments) if arguments else ())],
                              capture_output=True, text=True, timeout=10)
        return json.loads(done.stdout)["data"][0] if done.returncode == 0 and done.stdout.strip() else done.stderr

    def content(self):
        text = self.ask("Content")
        return json.loads(text) if text else {}

    def tell(self, title, body):
        subprocess.run(["notify-send", "--app-name=Correio", title, body], env=self.session.environment, check=True, timeout=10)

    def written(self, *groups):
        """What the lock of the compositor and its screen read."""
        done = subprocess.run(["kreadconfig6", "--file", "kscreenlockerrc", *(part for group in groups[:-1] for part in ("--group", group)),
                               "--key", groups[-1]], env=self.session.environment, capture_output=True, text=True, timeout=10)
        return done.stdout.strip()

    def look(self):
        """As the program of the lock gives it to the screen: with the types of config.xml."""
        def read(name, kind):
            value = self.written("Greeter", "LnF", "Appearance", name)
            return value == "true" if kind is bool else kind(value)
        return {name: read(name, kind) for name, kind in {
            "Wallpaper": str, "Blur": int, "Clock": str, "Hours24": bool, "Dark": bool, "Accent": str, "CustomAccent": str,
            "Font": str, "TextScale": int, "HighContrast": bool, "ReducedMotion": bool, "PowerSaving": bool,
            "FaceSymbol": str, "FacePicture": str, "FaceAccent": str}.items()}

    def lock_session(self):
        """The compositor locks, and its screen appears."""
        subprocess.run(["busctl", f"--address={self.session.bus}", "call", "org.kde.screensaver", "/ScreenSaver",
                        "org.freedesktop.ScreenSaver", "Lock"], check=True, capture_output=True, timeout=10)
        self.show_lock()

    def show_lock(self):
        self.lock.wait("lock")
        wait_for(self.content, "something to show", 5)
        # The program of Qt has no sanitizer, and what it loads from this build wants one before everything else.
        library = subprocess.run(["gcc", "-print-file-name=libasan.so"], capture_output=True, text=True, check=True).stdout.strip() \
            if SANITIZED else ""
        self.screen = self.session.start("env", f"LD_PRELOAD={library}", "/usr/lib/qt6/bin/qml", "-I", BUILD / "qml", WINDOW, "--", SCREEN, json.dumps(self.look()),
                                         stderr=self.scene.log)
        wait_for(self.locked, "the lock screen", 15)
        self.pause(1)

    def locked(self):
        return any(one["title"] == "Lock" and one["active"] for one in self.scene.applications())

    def enter(self, password=PASSWORD):
        self.keyboard.type(password)
        self.pause(0.2)
        self.keyboard.press("enter")

    def check_opens(self):
        """The screen ends by itself, and with that the compositor opens the session."""
        wait_for(lambda: self.screen.poll() is not None, "the end of the lock screen", 8)
        self.lock.tell("unlock")
        wait_for(lambda: not self.content(), "nothing to show", 5)

    def test_shows_what_was_chosen(self):
        """With everything on, as in the prototype (R1, R2)."""
        self.open(lock={"Clock": "stacked", "Notices": "all", "Blur": 6, "Wallpaper": "serra"})
        self.tell(SECRET, "Chegou agora")
        self.pause(0.5)
        self.lock_session()
        self.capture("lock-face")
        [notice] = self.content()["notices"]
        self.assertEqual((notice["title"], notice["body"]), (SECRET, "Chegou agora"))
        listener = Listener(self.session.environment)
        self.pause(0.5)
        self.enter("senha-errada")
        self.pause(0.8)
        self.assertTrue(self.locked())
        self.capture("lock-wrong")
        self.pause(2.2)
        self.enter()
        self.check_opens()
        self.pause(1)
        self.assertEqual(listener.stop(), ["refused", "enter"])  # Spec 0045.
        self.assertEqual(self.complaints(), [])

    def test_picture_of_the_person(self):
        """The wallpaper of the desktop, when it is one of the person (spec 0033, R6)."""
        own = "own-0123456789abcdef"
        self.open(pictures=(own,), desktop={"Wallpaper": own})
        self.lock_session()
        self.assertTrue(self.look()["Wallpaper"].endswith(f"/orla/wallpapers/{own}.jpg"), self.look()["Wallpaper"])
        # Its sky, a little darker so that the clock is read.
        seen = self.capture("lock-own-picture").pixel(200, 306)
        for color, wanted in zip(seen, picture_samples.PALETTES["Praia 9"][0]):
            self.assertAlmostEqual(color, 255 * wanted * .88, delta=16, msg=str(seen))
        self.enter()
        self.check_opens()

    def test_hidden_content_does_not_leave_the_shell(self):
        """By default only the application is told, and without the shell the password is still asked for (R3, R4, R5)."""
        scene = self.open()
        self.tell(SECRET, "Chegou agora")
        self.pause(0.5)
        self.assertEqual(self.ask("Content"), "")
        self.assertIn("Access denied", self.ask("Act", "turnOff"))
        self.assertIsNone(self.services.was_asked("power", "turn-off", patience=1))
        self.lock_session()
        told = self.ask("Content")
        self.assertNotIn(SECRET, told)
        self.assertNotIn("Chegou agora", told)
        content = json.loads(told)
        self.assertEqual([(one["title"], one["body"]) for one in content["notices"]], [("Correio", "Novo aviso")])
        self.assertEqual((content.get("next"), content.get("media")), (None, None))
        self.capture("lock-private")
        # None at all, chosen in the middle of it.
        scene.change("Lock", Notices="none")
        wait_for(lambda: not self.content()["notices"] and self.content()["unread"] == 0, "no notice", 5)
        # The shell ends.
        scene.kill_shell()
        self.pause(1)
        self.enter()
        wait_for(lambda: self.screen.poll() is not None, "the end of the lock screen", 8)

    def test_notice_that_is_not_for_this_screen(self):
        """What the application itself says about it is stronger than what the person allows (spec 0023, R4)."""
        self.open(lock={"Notices": "all"})
        self.tell("Comum", "Texto")
        for title, value in {"Saldo": "sender", SECRET: "nothing"}.items():
            subprocess.run(["notify-send", "--app-name=Banco", f"--hint=string:x-orla-lock:{value}", title, "Detalhe"],
                           env=self.session.environment, check=True, timeout=10)
        self.pause(0.5)
        self.lock_session()
        told = self.ask("Content")
        for hidden in ("Saldo", SECRET, "Detalhe"):
            self.assertNotIn(hidden, told)
        content = json.loads(told)
        self.assertEqual([(one["title"], one["body"]) for one in content["notices"]], [("Banco", "Novo aviso"), ("Comum", "Texto")])
        self.assertEqual(content["unread"], 2)
        self.enter()
        self.check_opens()

    def test_notice_opens_after_the_password(self):
        """And not when the person gives up (R7)."""
        self.open(lock={"Notices": "all"})
        window = self.start_application("alacritty", "-e", "sh")
        self.start_application()
        subprocess.run(["notify-send", "--app-name=Alacritty", "--hint=string:desktop-entry:Alacritty", "Terminal", "Pronto"],
                       env=self.session.environment, check=True, timeout=10)
        self.pause(0.5)
        self.scene.in_window(window, "w.minimized = true")
        self.lock_session()
        # The first control of the screen.
        self.keyboard.press("tab")
        self.capture("lock-notice")
        self.keyboard.press("enter")
        self.pause(0.6)
        self.assertEqual(len(self.content()["notices"]), 1)
        self.enter()
        self.check_opens()
        wait_for(lambda: self.scene.active() is not None, "the application of the notice", 5)
        wait_for(lambda: not self.unread(), "the notice as read", 5)
        self.assertEqual(self.complaints(), [])

    def unread(self):
        file = Path(self.session.environment["XDG_STATE_HOME"]) / "orla/notices.json"
        return [one for one in json.loads(file.read_text())["notices"] if not one["read"]] if file.exists() else []

    def test_energy(self):
        """Asked for on the screen, confirmed there, and stopped by what is at something important (R6)."""
        self.open()
        self.services.tell("power", "block", "shutdown", "Atualização", "Gravando o sistema")
        self.lock_session()
        self.assertEqual(self.content()["actions"], ["suspend", "restart", "turnOff"])
        self.choose_energy(1)
        self.capture("lock-question")
        self.assertIsNone(self.services.was_asked("power", "restart", patience=1))
        self.keyboard.press("enter")
        self.pause(1)
        self.capture("lock-trouble")
        self.assertIn("Atualização", self.content()["trouble"]["text"])
        self.assertIsNone(self.services.was_asked("power", "restart", patience=1))
        self.keyboard.press("enter")
        self.services.tell("power", "unblock")
        self.pause()
        # Holding the key in the menu is not an answer to what comes after it.
        self.choose_energy(2, held=1.2)
        self.assertIsNone(self.services.was_asked("power", "turn-off", patience=0.5))
        self.keyboard.press("enter")
        self.check_asked("power", "turn-off")
        self.assertEqual(self.complaints(), [])

    def choose_energy(self, entry, held=0):
        """The button is the last control of the screen, and its menu begins at the first entry."""
        self.pointer.click(1440 - 18 - 22, 900 - 20 - 22)
        self.pause()
        for _ in range(entry):
            self.keyboard.press("down")
        self.keyboard.hold("enter")
        self.pause(held)
        self.keyboard.release("enter")
        self.pause()

    def check_locks(self):
        self.lock.wait("lock")
        self.lock.tell("unlock")
        self.pause()

    def test_places_that_lock(self):
        """The menus, the quick panel and the settings (R8), and the time reaches the lock at once (R9)."""
        self.open()
        # What the file says from the first moment.
        wait_for(lambda: self.written("Daemon", "Timeout") == "15", "the first time", 5)
        self.scene.command("ToggleLauncher")
        self.pause(0.6)
        self.capture("lock-launcher")
        for _ in range(3):
            self.keyboard.press("shift", "tab")
        self.keyboard.press("space")
        self.check_locks()
        self.pointer.click(1410, 25)
        self.pause()
        self.capture("lock-menu")
        self.keyboard.press("down")
        self.keyboard.press("enter")
        self.check_locks()
        self.open_panel()
        self.capture("lock-panel")
        self.keyboard.press("shift", "tab")
        self.keyboard.press("shift", "tab")
        self.keyboard.press("space")
        self.check_locks()
        self.check_closed()
        self.run_settings("lock")
        self.capture("lock-settings")
        self.lock.asked.clear()
        self.find("quando ficar parado")
        self.keyboard.press("space")
        self.pause()
        self.keyboard.press("up")
        self.keyboard.press("enter")
        self.lock.wait("configure")
        self.assertEqual(self.written("Daemon", "Timeout"), "5")
        self.find("ver como ficou")
        self.keyboard.press("space")
        self.lock.wait("lock")
        self.assertEqual(self.complaints(), [])

    def test_sleep_waits_for_the_lock(self):
        """And the button to turn off asks, but not on the lock screen (R9, R10)."""
        self.open()
        self.lock.tell("slow", "700")
        held = {self.check_asked("power", "inhibit")[2] for _ in range(2)}
        self.assertEqual(held, {"sleep", "handle-power-key"})
        self.keyboard.press("power")
        self.check_question()
        self.keyboard.press("escape")
        self.check_question(False)
        self.services.tell("power", "sleep")
        self.show_lock()
        self.check_asked("power", "released", "sleep")
        self.keyboard.press("power")
        self.pause(1)
        self.assertFalse(self.in_question())
        self.assertIsNone(self.services.was_asked("power", "turn-off", patience=1))
        self.assertEqual(self.complaints(), [])

    def test_without_a_lock(self):
        """As in the window for development: nothing offers it (R8)."""
        super().open(appearance={"Motion": False})
        self.scene.command("ToggleLauncher")
        self.pause(0.6)
        self.capture("lock-none")
        self.keyboard.press("escape")
        self.run_settings("lock")
        self.capture("lock-settings-none")
        self.assertEqual(self.complaints(), [])


if __name__ == "__main__":
    unittest.main()

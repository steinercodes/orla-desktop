#!/usr/bin/env python3
"""R2 to R5 and R7: the original KWin with the Orla lock screen, inside the laboratory.

    cmake --preset dev -S tests/session-lock && cmake --build tests/session-lock/build/dev
    python3 tests/session-lock/integration/test_lock.py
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
    from lab_session import ASK_PASSWORD, FINGERPRINT_SCRIPT, PACKAGE, STATE, WORKER, processes, script
    from lock_case import (
        CLIENTS, GREETER, SHELL_PACKAGE, TEST_PASSWORD, LockCase, Program, contains, greeter, package_copy, pointer,
        screen, screen_name, settled_screen, wait_for)
else:
    LockCase = unittest.TestCase

RED, MAGENTA, GREEN = (255, 0, 0), (255, 0, 255), (0, 255, 0)
FOREIGN_SCREEN = 'import QtQuick\nRectangle { color: "#00ff00" }\n'


class OwnScreenTest(LockCase):
    def test_orla_screen_without_plasma_shell(self):
        session = self.locked_session()
        self.assertEqual(screen_name(self.save(session, "own-screen")), "orla")
        self.assertNotIn("plasmashell", processes().values())
        self.assertEqual(len(processes(GREETER)), 1)
        self.assertNotIn("falling back", session.output())
        self.assertEqual(session.logind.hints[-1], True)
        self.unlock(session)
        self.assertEqual(session.logind.hints[-1], False)

    def foreign_choice(self, session):
        """Another package, chosen by the account as the Plasma settings would do."""
        path = session.own_shells / "org.example.other/contents/lockscreen"
        path.mkdir(parents=True)
        (path / "LockScreen.qml").write_text(FOREIGN_SCREEN)
        metadata = (PACKAGE / "metadata.json").read_text()
        (path.parents[1] / "metadata.json").write_text(metadata.replace(SHELL_PACKAGE, "org.example.other"))
        (session.config / "plasmashellrc").write_text("[Shell]\nShellPackage=org.example.other\n")

    def test_account_settings_do_not_replace_the_screen(self):
        session = self.session(prepare=self.foreign_choice)
        session.lock()
        self.assertEqual(screen_name(settled_screen(session)), "orla")

    def test_without_the_session_configuration_they_do(self):
        """Shows that the protection above is what makes the difference."""
        session = self.session(prepare=self.foreign_choice, protected=False)
        session.lock()
        # Until it is drawn KWin shows only black.
        wait_for(lambda: screen.capture(session).pixel(20, 120) == GREEN, "the screen of the other package")

    def test_limitation_a_package_of_the_account_with_the_same_name_wins(self):
        """Not wanted, only measured: a program of the same account can still change the appearance."""
        def prepare(session):
            path = session.own_shells / SHELL_PACKAGE / "contents/lockscreen"
            path.mkdir(parents=True)
            (path / "LockScreen.qml").write_text(FOREIGN_SCREEN)
            (path.parents[1] / "metadata.json").write_text(
                (session.shells / SHELL_PACKAGE / "metadata.json").read_text())

        session = self.session(prepare=prepare)
        session.lock()
        # Until it is drawn KWin shows only black.
        wait_for(lambda: screen.capture(session).pixel(20, 120) == GREEN, "the screen of the other package")
        self.assert_stays_locked(session)


class CoverTest(LockCase):
    def click(self, session, x, y):
        mouse = pointer.Pointer(session)
        self.addCleanup(mouse.close)
        mouse.click(x, y)

    def test_windows_are_neither_shown_nor_fed(self):
        session = self.session()
        bar = Program(session, "qml6", CLIENTS / "Bar.qml")
        window = self.window(session, "fullscreen")
        screen.settled_capture(session)
        self.click(session, 700, 450)
        keyboard = pointer.Keyboard(session)
        keyboard.press("a")
        wait_for(lambda: window.count("KEY") == 1 and window.count("CLICK") == 1, "input before the lock")
        image = screen.settled_capture(session)
        self.assertTrue(contains(image, RED) and contains(image, MAGENTA))

        session.lock()
        opened_later = self.window(session)
        image = self.save(session, "covered")
        self.assertEqual(screen_name(image), "orla")
        self.assertFalse(contains(image, RED) or contains(image, MAGENTA))
        keyboard.press("b")
        for place in ((700, 450), (700, 20)):
            self.click(session, *place)
        time.sleep(1)
        self.assertEqual((window.count("KEY"), window.count("CLICK")), (1, 1))
        self.assertEqual(bar.count("CLICK") + opened_later.count("KEY") + opened_later.count("CLICK"), 0)

        for _ in range(2):  # The letter "b" is already in the field.
            keyboard.press("backspace")
        self.unlock(session)
        self.assert_shown(session, MAGENTA)
        keyboard.press("c")
        wait_for(lambda: window.count("KEY") + opened_later.count("KEY") == 2, "input after the lock")

    def test_nothing_appears_while_the_lock_starts(self):
        """Every frame from the request on, not only the final one."""
        session = self.session()
        self.window(session, "fullscreen")
        self.assert_shown(session, RED)
        session.logind.signal("Lock")
        frames = []
        end = time.monotonic() + 3
        while time.monotonic() < end:
            locked = session.is_locked()
            frames.append((locked, contains(screen.capture(session), RED)))
        self.assertTrue(frames[-1][0])
        self.assertNotIn((True, True), frames)

    def test_global_shortcuts_stop(self):
        session = self.session()
        path = session.home / "shortcut.js"
        path.write_text('registerShortcut("Orla Probe", "Orla Probe", "Meta+J", () => print("SHORTCUT"));')
        session.call("/Scripting", "org.kde.kwin.Scripting", "loadScript", "ss", str(path), "probe")
        session.call("/Scripting", "org.kde.kwin.Scripting", "start")
        keyboard = pointer.Keyboard(session)

        def fired():
            keyboard.press("meta", "j")
            time.sleep(0.3)
            return session.output().count("SHORTCUT")

        wait_for(fired, "the shortcut before the lock")
        before = session.output().count("SHORTCUT")
        session.lock()
        for _ in range(3):
            self.assertEqual(fired(), before)
        self.unlock(session)
        self.assertGreater(fired(), before)

    def test_limitation_a_program_can_draw_above_the_lock(self):
        """KWin offers this to every program that is not sandboxed. It gets clicks, but never the keyboard."""
        session = self.locked_session()
        overlay = Program(session, "python3", CLIENTS / "overlay.py")
        image = self.save(session, "overlay")
        self.assertTrue(contains(image, GREEN))
        geometry = session.evaluate(
            "workspace.windowList().filter(w => w.width === 300).map(w => [w.x, w.y])")[0]
        self.click(session, geometry[0] + 150, geometry[1] + 150)
        self.answer(session, TEST_PASSWORD)
        session.wait_until_unlocked()
        self.assertEqual(overlay.count("CLICK"), 1)
        print(f"overlay: {overlay.count('CLICK')} click(s), {overlay.count('KEY')} key(s)")
        self.assertEqual(overlay.count("KEY"), 0)


class AnswerTest(LockCase):
    def test_only_the_right_password_unlocks(self):
        session = self.locked_session()
        for wrong in (["wrong"], ["wrong"] * 2):
            self.answer(session, "errada")
            self.wait_for_attempts(session, *wrong)
            self.assert_stays_locked(session)
        self.unlock(session)
        self.assertEqual(session.attempts(), ["wrong", "wrong", "right"])

    def test_empty_answer_is_not_even_sent(self):
        session = self.locked_session()
        keyboard = pointer.Keyboard(session)
        keyboard.press("space")
        for _ in range(3):
            keyboard.press("enter")
        self.assert_stays_locked(session)
        self.assertEqual(session.attempts(), [])
        self.unlock(session)

    def test_delay_is_not_skipped(self):
        session = self.locked_session()
        session.set_password_script(script(ASK_PASSWORD, ("fail-delay-us", 3_000_000)))
        self.answer(session, "errada")
        self.wait_for_attempts(session, "wrong")
        start = time.monotonic()
        keyboard = pointer.Keyboard(session)
        while session.is_locked() and time.monotonic() - start < 15:
            keyboard.type(TEST_PASSWORD)
            keyboard.press("enter")
        # PAM varies the delay by up to 25%, and only a password typed entirely after it can be right.
        self.assertGreater(time.monotonic() - start, 2.2)
        self.assertEqual(session.attempts()[0], "wrong")

    def test_many_quick_mistakes_do_not_disable_the_question(self):
        """The locker gives up for good after some failures less than two seconds apart."""
        session = self.locked_session()
        for number in range(1, 7):
            self.answer(session, "errada")
            self.wait_for_attempts(session, *["wrong"] * number)
        self.unlock(session)

    def test_locked_account_does_not_accept_the_right_password(self):
        session = self.locked_session()
        session.set_password_script(script(
            ("error", "A conta está bloqueada por tentativas demais. Espere 10 minutos"), ASK_PASSWORD,
            ("return", "too-many")))
        self.answer(session, TEST_PASSWORD)
        self.wait_for_attempts(session, "right")
        self.assert_stays_locked(session, 2)
        self.save(session, "locked-account")
        session.set_password_script(script(ASK_PASSWORD))

    def test_second_question_gets_its_own_answer(self):
        session = self.locked_session()
        session.set_password_script(script(ASK_PASSWORD, ("ask-visible", "Código de uso único: ", "736251")))
        self.answer(session, TEST_PASSWORD)
        self.wait_for_attempts(session, "right")
        self.assert_stays_locked(session)
        self.save(session, "second-question")
        self.answer(session, "111111")
        self.wait_for_attempts(session, "right", "wrong")
        self.assert_stays_locked(session)
        self.answer(session, TEST_PASSWORD)
        self.wait_for_attempts(session, "right", "wrong", "right")
        self.answer(session, "736251")
        session.wait_until_unlocked()

    def test_accepted_fingerprint_unlocks_without_a_password(self):
        session = self.session()
        FINGERPRINT_SCRIPT.write_text(script(("sleep-ms", 1500), ("return", "success")))
        session.lock()
        settled_screen(session)
        pointer.Keyboard(session).press("space")
        session.wait_until_unlocked()
        self.assertEqual(session.attempts(), [])


class TamperTest(LockCase):
    def test_screen_that_tries_to_leave_stays(self):
        attack = """import QtQuick
Rectangle {
    color: "#00ff00"
    Timer {
        interval: 200; running: true; repeat: true
        onTriggered: {
            for (const attempt of [() => Qt.quit(), () => Qt.exit(0), () => authenticator.succeeded(),
                                   () => authenticator.unlocked = true, () => authenticator.respond(""),
                                   () => authenticator.startAuthenticating()]) {
                try { attempt() } catch (error) { console.log("REFUSED", error) }
            }
        }
    }
}
"""
        session = self.session(prepare=lambda session: package_copy(session, {"LockScreen.qml": attack}))
        session.lock()
        self.assert_shown(session, GREEN)
        self.assert_stays_locked(session, 4)
        self.assertIn("REFUSED", session.output())

    def test_session_interfaces_do_not_unlock(self):
        session = self.locked_session()
        for method, *arguments in (("SetActive", "b", "false"), ("SimulateUserActivity",)):
            session.call("/ScreenSaver", "org.freedesktop.ScreenSaver", method, *arguments,
                         service="org.freedesktop.ScreenSaver")
            self.assert_stays_locked(session)

    def test_polite_signals_do_not_unlock(self):
        session = self.locked_session()
        for number in (signal.SIGUSR1, signal.SIGTERM):
            os.kill(greeter(), number)
            self.assert_stays_locked(session, 2)
        self.assertEqual(screen_name(settled_screen(session)), "orla")
        self.unlock(session)

    def test_limitation_the_system_can_unlock_without_a_password(self):
        """The way back when the lock screen is broken: "loginctl unlock-session", allowed to the same account."""
        session = self.locked_session()
        session.logind.signal("Unlock")
        session.wait_until_unlocked()
        self.assertEqual(session.attempts(), [])


class SecretTest(LockCase):
    def test_password_is_nowhere(self):
        """After a mistake, a success and a failure of the screen, with every message of every program."""
        session = self.locked_session(environment={"QT_LOGGING_RULES": "*.debug=true", "WAYLAND_DEBUG": "1"})
        self.answer(session, "errada")
        self.wait_for_attempts(session, "wrong")
        self.answer(session, TEST_PASSWORD[:-1])
        self.wait_for_attempts(session, "wrong", "wrong")
        keyboard = pointer.Keyboard(session)
        keyboard.type(TEST_PASSWORD)
        secrets = [text.encode(coding) for text in (TEST_PASSWORD, TEST_PASSWORD[:-1])
                   for coding in ("utf-8", "utf-16-le")]

        def leaks():
            found = []
            for pid in processes():
                for name in ("cmdline", "environ"):
                    try:
                        content = Path(f"/proc/{pid}/{name}").read_bytes()
                    except OSError:
                        continue
                    found += [f"{pid} {name}" for secret in secrets if secret in content]
            for top in ("/tmp", "/run", str(Path.home()), "/var"):
                for path in Path(top).rglob("*"):
                    # The script of the test authentication is the one place that has to know it.
                    if path.is_file() and path.parent != STATE:
                        found += [str(path) for secret in secrets if secret in path.read_bytes()]
            return found

        self.assertEqual(leaks(), [])
        os.kill(greeter(), signal.SIGSEGV)
        wait_for(lambda: processes(GREETER) and processes(WORKER), "the screen again")
        self.assertEqual(leaks(), [])
        self.assertGreater(len(session.output()), 100_000)
        settled_screen(session)
        self.unlock(session)
        self.assertEqual(leaks(), [])

    def test_without_the_session_environment_the_password_leaves_the_screen(self):
        """Shows that the protection above is what makes the difference: Qt tells the on-screen keyboard about it."""
        session = self.locked_session(environment={"WAYLAND_DEBUG": "1", "QT_IM_MODULES": ""})
        self.unlock(session)
        self.assertIn(f'set_surrounding_text("{TEST_PASSWORD}"', session.output())

    def test_answer_with_accents_arrives_whole(self):
        answer = "maré-ção ñ €"
        package = f"""import QtQuick
Item {{
    Component.onCompleted: authenticator.startAuthenticating()
    Timer {{ interval: 500; running: true; repeat: true; onTriggered: authenticator.startAuthenticating() }}
    Timer {{ id: later; onTriggered: authenticator.respond("{answer}") }}
    Connections {{
        target: authenticator
        function onPromptForSecretChanged() {{ later.start() }}
        function onSucceeded() {{ Qt.quit() }}
    }}
}}
"""
        session = self.session(prepare=lambda session: package_copy(session, {"LockScreen.qml": package}))
        session.set_password_script(script(("ask-secret", "Senha: ", answer)))
        session.lock()
        session.wait_until_unlocked()
        self.assertEqual(session.attempts(), ["right"])

    def test_other_programs_cannot_read_the_screen_program(self):
        self.locked_session()
        for pid in (greeter(), processes(WORKER)[0]):
            for name in ("mem", "environ"):
                with self.assertRaises(PermissionError, msg=name):
                    Path(f"/proc/{pid}/{name}").read_bytes()


class MomentTest(LockCase):
    def test_password_is_needed_from_the_first_moment(self):
        session = self.session()
        mouse, keyboard = pointer.Pointer(session), pointer.Keyboard(session)
        session.logind.signal("Lock")
        wait_for(session.is_locked, "lock")
        for step in range(20):
            mouse.move(100 + step * 20, 300)
            keyboard.press("shift")
        self.assert_stays_locked(session)

    def test_time_until_the_screen_is_drawn(self):
        """Keys pressed before that are lost, not sent to the session."""
        session = self.session()
        start = time.monotonic()
        session.lock()
        settled_screen(session)
        print(f"measured: lock screen drawn {time.monotonic() - start:.1f} s after the request")

    def test_locks_without_use(self):
        settings = "Autolock=true\nTimeout=0.05\nLockGrace=60\nRequirePassword=false"
        session = self.session(settings=settings)
        pointer.Keyboard(session).press("shift")
        start = time.monotonic()
        session.wait_until_locked()
        elapsed = time.monotonic() - start
        self.assertTrue(1 < elapsed < 6, elapsed)
        # The settings above ask for 60 s without a password, or none at all. The session does not allow it.
        pointer.Pointer(session).move(400, 400)
        pointer.Keyboard(session).press("shift")
        self.assert_stays_locked(session)
        screen.settled_capture(session)
        self.unlock(session)

    def test_without_the_session_configuration_no_password_is_needed(self):
        """Shows that the protection above is what makes the difference."""
        session = self.session(settings="Autolock=true\nTimeout=0.05\nLockGrace=60", protected=False)
        session.wait_until_locked()
        pointer.Pointer(session).move(400, 400)
        pointer.Keyboard(session).press("shift")
        session.wait_until_unlocked()
        self.assertEqual(session.attempts(), [])

    def test_locks_before_the_suspension(self):
        session = self.session(settings="Autolock=false\nLockOnResume=false")
        self.window(session, "fullscreen")
        start = time.monotonic()
        session.logind.prepare_for_sleep(True)
        wait_for(session.is_locked, "lock")
        print(f"suspension: locked {1000 * (time.monotonic() - start):.0f} ms after the warning; "
              f"suspension delayed by the locker: {session.logind.is_suspension_delayed()}")
        self.assertFalse(contains(screen.capture(session), RED))
        session.logind.prepare_for_sleep(False)
        self.assert_stays_locked(session)
        self.assertEqual(screen_name(settled_screen(session)), "orla")
        self.unlock(session)


if __name__ == "__main__":
    lab.main(__file__)

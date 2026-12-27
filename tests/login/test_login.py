#!/usr/bin/env python3
"""Spec 0024: the login screen inside of a nested session, with a greetd and accounts that only exist for the test. No
password of here reaches PAM, and no session begins."""

import json
import os
from pathlib import Path
import subprocess
import sys
import tempfile
import threading
import time
import unittest

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tests/support"))
from nested_session import NestedSession, wait_for  # noqa: E402
from pointer import Keyboard, Pointer  # noqa: E402
import screen  # noqa: E402
from simulated_services import SimulatedServices  # noqa: E402

BUILD = Path(os.environ.get("ORLA_BUILD_DIR", ROOT / "build/dev"))
SANITIZED = "ORLA_SANITIZE:BOOL=ON" in (BUILD / "CMakeCache.txt").read_text()
LOGIN = BUILD / "lib/orla/orla-login"
OUTPUT = BUILD / "tests/login/output"
PASSWORD = "onda azul"  # Of fake_greetd.py.
SESSIONS = {
    "orla": "Name=Orla\nExec=/usr/bin/orla-start\nDesktopNames=Orla\n",
    "gnome": "Name=GNOME\nExec=/usr/bin/gnome-session\nDesktopNames=GNOME\n",
}
# In 1440 × 900, as design/Bloqueio.dc.html has them.
CHIP = (90, 852)
SESSION_BUTTON = (1306, 858)
ACCESS_BUTTON = (1352, 858)


class Greetd:
    def __init__(self, socket):
        self.heard = []
        self.program = subprocess.Popen([sys.executable, ROOT / "tests/support/fake_greetd.py", socket], text=True,
                                        stdin=subprocess.PIPE, stdout=subprocess.PIPE)
        threading.Thread(target=self.listen, daemon=True).start()
        self.wait("ready")

    def listen(self):
        for line in self.program.stdout:
            self.heard.append(json.loads(line))

    def wait(self, kind, patience=10, **wanted):
        """The first request of this kind that nobody read yet. It forgets those before it."""
        def find():
            for place, one in enumerate(self.heard):
                if one["type"] == kind and all(one.get(name) == value for name, value in wanted.items()):
                    del self.heard[:place + 1]
                    return one
            return None
        return wait_for(find, f"{kind} {wanted} at greetd, not {self.heard}", patience)

    def tell(self, *order):
        self.program.stdin.write("\t".join(order) + "\n")
        self.program.stdin.flush()
        self.wait("obeyed")

    def close(self):
        self.program.stdin.close()
        self.program.wait(5)
        self.program.stdout.close()


class LoginTest(unittest.TestCase):
    def open(self, sessions=("orla",), options=(), system=("people", "power", "wifi")):
        self.folder = Path(self.enterContext(tempfile.TemporaryDirectory(prefix="orla-login-")))
        (self.folder / "wayland-sessions").mkdir()
        for name in sessions:
            (self.folder / f"wayland-sessions/{name}.desktop").write_text("[Desktop Entry]\n" + SESSIONS[name])
        self.greetd = Greetd(self.folder / "greetd.sock")
        self.addCleanup(self.greetd.close)
        self.services = SimulatedServices(system=system)
        self.addCleanup(self.services.close)
        self.session = NestedSession(environment=self.services.environment, options=(
            "--virtual", "--services", "inherited", *options, *(("--qml-path", BUILD / "qml") if not SANITIZED else ())))
        self.addCleanup(self.session.stop)
        self.start()
        self.pointer = Pointer(self.session)
        self.addCleanup(self.pointer.close)
        self.keyboard = Keyboard(self.session)
        self.addCleanup(self.keyboard.close)
        # The first press of a new session can be lost.
        self.pointer.move(700, 100)
        time.sleep(0.5)

    def start(self):
        self.program = self.session.start("env", f"GREETD_SOCK={self.folder / 'greetd.sock'}", f"XDG_DATA_DIRS={self.folder}",
                                          f"XDG_STATE_HOME={self.folder}", "QT_FORCE_STDERR_LOGGING=1", LOGIN,
                                          private_home=True, stderr=subprocess.PIPE)
        self.said = b""
        threading.Thread(target=self.follow, args=(self.program,), daemon=True).start()
        monitors = self.session.evaluate("workspace.screens.length")
        wait_for(lambda: len(self.windows()) == monitors, "the login on every monitor")

    def follow(self, program):
        for line in program.stderr:
            self.said += line
        program.stderr.close()

    def windows(self):
        return self.session.evaluate("workspace.windowList().filter(w => w.resourceName === 'orla-login').map(w => "
                                     "[w.frameGeometry.x, w.frameGeometry.y, w.frameGeometry.width, w.frameGeometry.height, w.layer])")

    def look(self, name):
        OUTPUT.mkdir(parents=True, exist_ok=True)
        picture = screen.settled_capture(self.session)
        picture.save(OUTPUT / f"{name}.png")
        return picture

    def ready(self, user):
        self.greetd.wait("create_session", username=user)
        time.sleep(0.3)

    def write(self, text):
        self.keyboard.type(text)
        self.keyboard.press("enter")

    def ended(self):
        self.program.wait(10)
        self.assertNotIn(PASSWORD.encode(), self.said)
        return self.program.returncode

    def test_enters(self):
        self.open()
        self.ready("marina")
        self.assertEqual(self.windows(), [[0, 0, 1440, 900, 9]])
        self.look("login")
        self.write("farol 42")
        self.greetd.wait("post_auth_message_response", right=True, given=True)
        begun = self.greetd.wait("start_session")
        self.assertEqual(begun["cmd"], ["/usr/bin/orla-start"])
        self.assertEqual(begun["env"], ["XDG_SESSION_TYPE=wayland", "XDG_SESSION_DESKTOP=orla", "DESKTOP_SESSION=orla",
                                        "XDG_CURRENT_DESKTOP=Orla"])
        # greetd waits for its end.
        self.assertEqual(self.ended(), 0)

    def test_wrong_password(self):
        self.open()
        self.ready("marina")
        self.greetd.tell("slow", "400")
        self.write("farol")
        self.greetd.wait("post_auth_message_response", right=False)
        self.greetd.wait("cancel_session")
        self.ready("marina")
        self.look("wrong")
        self.write("farol 42")
        self.greetd.wait("start_session")
        self.assertEqual(self.ended(), 0)

    def test_another_account_and_session(self):
        self.open(sessions=("orla", "gnome"))
        self.ready("marina")
        self.pointer.click(*CHIP)
        self.greetd.wait("cancel_session")
        self.ready("visitante")
        self.pointer.click(*SESSION_BUTTON)
        time.sleep(0.4)
        self.look("sessions")
        # In the order of their names, with the one of Orla marked.
        self.keyboard.press("enter")
        time.sleep(0.3)
        # The keyboard is back at the password.
        self.write(PASSWORD)
        self.assertEqual(self.greetd.wait("start_session")["cmd"], ["/usr/bin/gnome-session"])
        self.assertEqual(self.ended(), 0)
        # The next time begins as this one ended.
        self.start()
        self.ready("visitante")
        self.write(PASSWORD)
        self.assertEqual(self.greetd.wait("start_session")["cmd"], ["/usr/bin/gnome-session"])
        self.assertEqual(self.ended(), 0)

    def test_what_else_the_system_asks(self):
        self.open()
        self.ready("marina")
        self.greetd.tell("ask", "Code of the device: ", "77")
        self.greetd.tell("tell", "info", "The computer restarts at midnight")
        # With what the system says from now on.
        self.keyboard.press("escape")
        self.greetd.wait("cancel_session")
        self.keyboard.press("enter")
        self.greetd.wait("create_session")
        self.greetd.wait("post_auth_message_response", given=False)
        time.sleep(0.3)
        self.look("message")
        self.write("farol 42")
        self.greetd.wait("post_auth_message_response", right=True, given=True)
        time.sleep(0.3)
        self.look("code")
        self.write("77")
        self.greetd.wait("start_session")
        self.assertEqual(self.ended(), 0)

    def test_session_that_does_not_begin(self):
        self.open()
        self.greetd.tell("refuse")
        self.write("farol 42")
        self.greetd.wait("start_session")
        self.greetd.wait("cancel_session")
        self.greetd.wait("create_session")
        time.sleep(0.3)
        self.look("refused")
        self.greetd.tell("accept")
        self.write("farol 42")
        self.greetd.wait("start_session")
        self.assertEqual(self.ended(), 0)

    def test_without_greetd(self):
        self.open()
        self.ready("marina")
        self.greetd.tell("end")
        self.assertEqual(self.ended(), 1)
        # Nobody else starts it.
        alone = subprocess.run([LOGIN], env={"PATH": "/usr/bin"}, capture_output=True, timeout=10)
        self.assertEqual(alone.returncode, 1)

    def test_without_the_list_of_accounts(self):
        """The service that has them is missing: nobody stays outside because of that."""
        self.open(system=("power", "wifi"))
        time.sleep(6)
        self.look("name")
        self.write("marina")
        self.ready("marina")
        self.write("farol 42")
        self.greetd.wait("start_session")
        self.assertEqual(self.ended(), 0)
        self.assertIn("User=marina", (self.folder / "orla-login").read_text())

    def test_every_monitor(self):
        self.open(options=("--outputs", "2"))
        self.ready("marina")
        self.assertEqual(sorted(area[0] for area in self.windows()), [0, 1440])
        self.look("monitors")
        # The same conversation on both.
        self.write("farol 42")
        self.greetd.wait("start_session")
        self.assertEqual(self.ended(), 0)

    def test_turns_off_after_a_question(self):
        self.open()
        self.ready("marina")
        self.pointer.click(1398, 858)
        time.sleep(0.3)
        # Suspend, restart and turn off. The last one asks first.
        self.keyboard.press("up")
        self.keyboard.press("enter")
        time.sleep(0.3)
        self.look("question")
        self.assertIsNone(self.services.was_asked("power", "turn-off", patience=0.3))
        self.keyboard.press("enter")
        self.assertIsNotNone(self.services.was_asked("power", "turn-off"))


if __name__ == "__main__":
    unittest.main()

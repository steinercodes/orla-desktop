"""orla-session with an invented shell: what it does when the shell ends, fails or is killed."""

import os
from pathlib import Path
import shutil
import signal
import socket
import subprocess
import sys
import tempfile
import threading
import time
import unittest

SESSION = Path(sys.argv.pop(1))
# Writes each start and its arguments, and then does what the test asked for with that number.
SHELL = """#!/bin/bash
trap 'echo closed >> "$ORLA_DIR/closed"; exit 0' TERM
echo "$$ $*" >> "$ORLA_DIR/starts"
number=$(wc -l < "$ORLA_DIR/starts")
{actions}
while true; do sleep 0.05; done
"""
# Asked when the shell does not open. Each start says what it was told, and then ends with that answer.
RECOVERY = """#!/bin/bash
trap 'exit 1' TERM
echo "$$ $*" >> "$ORLA_DIR/questions"
{answer}
"""

# Only the first start opens the applications of the session (spec 0014, R10).
FIRST, AGAIN, SAFE = "one two words --session-start", "one two words", "one two words --safe"


class Compositor:
    """An invented one, which answers as long as it should."""

    def __init__(self, path):
        self.path, self.answers, self.asked = path, True, 0
        self.held = []
        self.socket = socket.socket(socket.AF_UNIX)
        self.socket.bind(str(path))
        self.socket.listen()
        threading.Thread(target=self.serve, daemon=True).start()

    def serve(self):
        while True:
            try:
                connection = self.socket.accept()[0]
            except OSError:
                return
            self.asked += 1
            if self.answers:
                connection.sendall(connection.recv(12))
                connection.close()
            else:
                self.held.append(connection)

    def leave(self):
        """As KWin: first the programs, and only later the socket."""
        if self.path.exists():
            self.path.unlink()
            self.socket.shutdown(socket.SHUT_RDWR)
            self.socket.close()
        while self.held:
            self.held.pop().close()


class SupervisorTest(unittest.TestCase):
    def setUp(self):
        directory = tempfile.TemporaryDirectory()
        self.addCleanup(directory.cleanup)
        self.directory = Path(directory.name)
        self.compositor = Compositor(self.directory / "compositor")
        self.addCleanup(self.compositor.leave)

    def write(self, name, text):
        program = self.directory / name
        program.write_text(text)
        program.chmod(0o700)
        return program

    def open(self, actions="", answer="while true; do sleep 0.05; done", shell=None):
        """Beside of an invented recovery, which is where orla-session looks for it."""
        shell = shell or self.write("shell", SHELL.format(actions=actions))
        self.write("orla-recovery", RECOVERY.format(answer=answer))
        session = shutil.copy(SESSION, self.directory)
        self.session = subprocess.Popen([session, shell, "one", "two words"], stderr=subprocess.DEVNULL,
                                        env={**os.environ, "ORLA_DIR": str(self.directory),
                                             "XDG_RUNTIME_DIR": str(self.directory), "WAYLAND_DISPLAY": "compositor"})
        self.addCleanup(self.close)

    def close(self):
        if self.session.poll() is None:
            self.session.terminate()
            self.session.wait(5)

    def starts(self, count, name="starts"):
        """Waits for that many starts of the shell. Returns their process numbers and arguments."""
        deadline = time.monotonic() + 5
        while time.monotonic() < deadline:
            file = self.directory / name
            lines = file.read_text().splitlines() if file.exists() else []
            if len(lines) >= count:
                return [(int(line.split(" ", 1)[0]), line.split(" ", 1)[1]) for line in lines]
            time.sleep(0.02)
        self.fail(f"There were not {count} {name}")

    def program_without_its_library(self):
        """As after an update of a library that Orla was not built for."""
        source = self.write("source.c", "int gone(void);\nint main(void) { return gone(); }\n")
        library = self.library("int gone(void) { return 0; }\n")
        program = self.directory / "without-library"
        subprocess.run(["cc", source, library, f"-Wl,-rpath,{self.directory}", "-o", program], check=True)
        library.unlink()
        return program

    def library(self, content):
        file = self.directory / "libgone.so.4"
        subprocess.run(["cc", "-shared", "-x", "c", "-", "-Wl,-soname,libgone.so.4", "-o", file], check=True, input=content.encode())
        return file

    def program_without_its_symbol(self):
        """The library is there, but of a version that does not have everything anymore."""
        program = self.program_without_its_library()
        self.library("int stayed(void) { return 0; }\n")
        return program

    def test_leaving_the_shell_ends_the_session(self):
        self.open("sleep 0.1; exit 0")
        self.assertEqual(self.session.wait(5), 0)
        self.assertEqual([arguments for _, arguments in self.starts(1)], [FIRST])

    def test_killed_shell_returns_at_once(self):
        self.open()
        [(first, _)] = self.starts(1)
        before = time.monotonic()
        os.kill(first, signal.SIGKILL)
        self.assertEqual([arguments for _, arguments in self.starts(2)], [FIRST, AGAIN])
        self.assertLess(time.monotonic() - before, 1)
        self.assertIsNone(self.session.poll())

    def test_session_ends_with_its_compositor(self):
        self.open()
        [(first, _)] = self.starts(1)
        self.compositor.leave()
        os.kill(first, signal.SIGKILL)
        self.assertEqual(self.session.wait(5), 0)
        self.assertEqual(len(self.starts(1)), 1)

    def test_compositor_that_is_closing(self):
        """The shell loses it before the socket is gone. Opened again, it would fail without a compositor."""
        self.compositor.answers = False
        self.open()
        [(first, _)] = self.starts(1)
        os.kill(first, signal.SIGKILL)
        deadline = time.monotonic() + 5
        while not self.compositor.asked and time.monotonic() < deadline:
            time.sleep(0.02)
        time.sleep(0.3)
        self.assertEqual((self.compositor.asked, len(self.starts(1)), self.session.poll()), (1, 1, None))
        self.compositor.leave()
        self.assertEqual(self.session.wait(5), 0)
        self.assertEqual(len(self.starts(1)), 1)

    def test_compositor_that_comes_back(self):
        """After its failure, the connections wait until another one answers them."""
        self.compositor.answers = False
        self.open()
        [(first, _)] = self.starts(1)
        os.kill(first, signal.SIGKILL)
        time.sleep(0.3)
        self.assertEqual(len(self.starts(1)), 1)
        self.compositor.answers = True
        self.compositor.held.pop().close()
        self.assertEqual([arguments for _, arguments in self.starts(2)], [FIRST, AGAIN])

    def test_repeated_failures_use_the_safe_mode_and_then_ask(self):
        self.open("exit 1")
        self.assertEqual([arguments for _, arguments in self.starts(6)],
                         [FIRST, AGAIN, AGAIN, SAFE, SAFE, SAFE])
        self.assertEqual([told for _, told in self.starts(1, "questions")], [""])
        time.sleep(0.5)
        self.assertEqual(len(self.starts(6)), 6)
        self.assertIsNone(self.session.poll())
        # The end of the session does not wait for the answer.
        [(question, _)] = self.starts(1, "questions")
        self.session.terminate()
        self.assertEqual(self.session.wait(5), 0)
        self.assertFalse(Path(f"/proc/{question}").exists())

    def test_trying_again_begins_from_the_normal_mode(self):
        self.open("[[ $number -gt 6 ]] || exit 1", answer="exit 10")
        self.assertEqual([arguments for _, arguments in self.starts(7)][5:], [SAFE, AGAIN])
        time.sleep(0.3)
        self.assertEqual((len(self.starts(7)), len(self.starts(1, "questions"))), (7, 1))

    def test_ending_the_session_from_the_question(self):
        self.open("exit 1", answer="exit 0")
        self.assertEqual(self.session.wait(5), 0)
        self.assertEqual(len(self.starts(6)), 6)

    def test_no_answer_waits(self):
        """Closed without an answer, or with a failure of its own."""
        self.open("exit 1", answer="exit 1")
        self.starts(1, "questions")
        time.sleep(0.5)
        self.assertEqual(len(self.starts(6)), 6)
        self.assertIsNone(self.session.poll())

    def test_missing_library(self):
        """Opening it again would not help, so the question comes at once, with the name of the library."""
        self.open(shell=self.program_without_its_library())
        self.assertEqual([told for _, told in self.starts(1, "questions")], ["libgone.so.4"])
        self.assertFalse((self.directory / "starts").exists())

    def test_missing_symbol(self):
        self.open(shell=self.program_without_its_symbol())
        self.assertEqual([told for _, told in self.starts(1, "questions")], ["gone"])
        self.assertFalse((self.directory / "starts").exists())

    def test_nothing_can_be_shown(self):
        """The login is the only place from where the person can go on."""
        self.open(shell=self.program_without_its_library(), answer="exit 127")
        self.assertEqual(self.session.wait(5), 5)

    def test_safe_mode_that_works_stays(self):
        self.open('[[ $* == *--safe ]] || exit 1')
        self.starts(4)
        time.sleep(0.3)
        self.assertEqual(len(self.starts(4)), 4)

    def test_returning_to_the_normal_mode_is_not_a_failure(self):
        self.open('case $number in [123]) exit 1;; 4) exit 10;; [567]) exit 1;; esac')
        self.assertEqual([arguments for _, arguments in self.starts(8)],
                         [FIRST, AGAIN, AGAIN, SAFE, AGAIN, AGAIN, AGAIN, SAFE])

    def test_refusing_the_compositor_ends_the_session(self):
        self.open("exit 4")
        self.assertEqual(self.session.wait(5), 4)
        self.assertEqual(len(self.starts(1)), 1)

    def test_ending_the_session_closes_the_shell(self):
        self.open()
        [(shell, _)] = self.starts(1)
        self.session.terminate()
        self.assertEqual(self.session.wait(5), 0)
        self.assertEqual((self.directory / "closed").read_text(), "closed\n")
        self.assertFalse(Path(f"/proc/{shell}").exists())

    def test_missing_shell_is_refused(self):
        result = subprocess.run([SESSION, "/nonexistent"], capture_output=True, timeout=5)
        self.assertEqual(result.returncode, 2)


if __name__ == "__main__":
    unittest.main()

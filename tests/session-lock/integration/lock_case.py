"""What the lock tests share. Only imported inside the laboratory."""

import shutil
import subprocess
import time
import unittest

import lab
from lab_session import GREETER, LabSession, PACKAGE, PROOF, SHELL_PACKAGE, TEST_PASSWORD, processes
from nested_session import wait_for
import pointer
import screen

CLIENTS = PROOF / "integration/clients"
# One spot that no design element covers, and what each screen has there.
SPOT = (20, 120)
KDE_FALLBACK = (29, 153, 243)
PLAIN = (15, 48, 56)
QUIET_SECONDS = 1


def close_to(color, expected, tolerance=6):
    return all(abs(a - b) <= tolerance for a, b in zip(color, expected))


def screen_name(image):
    """Which lock screen a capture shows, or None when it is not one of them."""
    color = image.pixel(*SPOT)
    for name, expected in (("kde", KDE_FALLBACK), ("plain", PLAIN), ("empty", (0, 0, 0))):
        if close_to(color, expected):
            return name
    # The designed one has the handle above its hint, over the wallpaper. Larger text moves it up.
    handles = (image.pixel(720, y) for y in range(815, 842))
    return "orla" if any(min(color) > 200 and max(color) - min(color) < 25 for color in handles) else None


def settled_screen(session):
    """The lock screen when it is drawn. Until then KWin shows only black."""
    wait_for(lambda: screen_name(screen.capture(session)) != "empty", "a drawn lock screen")
    return screen.settled_capture(session)


def contains(image, color, tolerance=6):
    step = 7  # Smaller than any test window.
    return any(close_to(image.pixel(x, y), color, tolerance)
               for y in range(0, image.height, step) for x in range(0, image.width, step))


def package_copy(session, changes, name="changed"):
    """The real package with some of its files replaced, chosen in the place of the original."""
    target = session.directory / name
    shutil.copytree(PACKAGE, target)
    for file, text in changes.items():
        path = target / "contents/lockscreen" / file
        path.write_text(text)
    link = session.shells / SHELL_PACKAGE
    link.unlink(missing_ok=True)
    link.symlink_to(target)


class Program:
    """A test program of the session with its own output."""

    def __init__(self, session, *command):
        self.path = session.directory / f"program-{time.monotonic_ns()}"
        with self.path.open("wb") as file:
            self.process = session.start(*command, stdout=file, stderr=file)
        wait_for(lambda: "READY" in self.output() or self.process.poll() is not None, f"{command}")
        if self.process.poll() is not None:
            raise AssertionError(self.output())

    def output(self):
        return self.path.read_text(errors="replace")

    def count(self, word):
        return self.output().count(word)


class LockCase(unittest.TestCase):
    def session(self, **options):
        session = LabSession(**options)
        self.addCleanup(session.stop)
        return session

    def locked_session(self, **options):
        session = self.session(**options)
        session.lock()
        self.assertIsNotNone(screen_name(settled_screen(session)))
        return session

    def window(self, session, *arguments):
        return Program(session, "qml6", CLIENTS / "Window.qml", "--", *arguments)

    def assert_shown(self, session, color):
        """A window counts for KWin some time before its first picture."""
        wait_for(lambda: contains(screen.capture(session), color), f"a window in {color}")

    def answer(self, session, text):
        keyboard = pointer.Keyboard(session)
        self.addCleanup(keyboard.close)
        keyboard.type(text)
        keyboard.press("enter")

    def wait_for_attempts(self, session, *expected):
        wait_for(lambda: session.attempts() == list(expected), f"attempts {expected}")

    def unlock(self, session):
        self.answer(session, TEST_PASSWORD)
        session.wait_until_unlocked()

    def assert_stays_locked(self, session, seconds=QUIET_SECONDS):
        end = time.monotonic() + seconds
        while time.monotonic() < end:
            self.assertTrue(session.is_locked())
            time.sleep(0.05)

    def save(self, session, name, output=None):
        image = screen.settled_capture(session, output) if output else settled_screen(session)
        image.save(lab.OUTPUT / f"{name}.png")
        return image


def greeter():
    found = processes(GREETER)
    return found[0] if found else None


def run(*command, session):
    return subprocess.run([str(part) for part in command], env=session.environment, capture_output=True, text=True)

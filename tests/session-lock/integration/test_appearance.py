#!/usr/bin/env python3
"""R9: the lock screen beside the reference captures, and in the states that make it readable for more people.

    python3 tests/session-lock/integration/test_appearance.py
"""

from pathlib import Path
import sys
import time
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "lab"))
import lab  # noqa: E402

if lab.is_inside():
    from lab_session import PROOF
    from lock_case import LockCase, close_to, pointer, run, screen, screen_name, settled_screen, wait_for
else:
    LockCase = unittest.TestCase

REFERENCES = lab.INSIDE_ROOT / "referencias"


def difference(ours, reference, x=0, y=0, width=1440, height=900):
    """Mean distance per channel, from 0 to 255."""
    first, second = (image.crop(x, y, width, height).data for image in (ours, reference))
    return sum(abs(a - b) for a, b in zip(first, second)) / len(first)


def luminance(color):
    linear = [value / 3294.6 if value <= 10 else ((value / 255 + .055) / 1.055) ** 2.4 for value in color]
    return .2126 * linear[0] + .7152 * linear[1] + .0722 * linear[2]


def contrast(image, x, y, width, height):
    """Between the lightest and the darkest pixel of an area with text."""
    values = sorted(luminance(image.pixel(column, row)) for row in range(y, y + height) for column in range(x, x + width))
    return (values[-1] + .05) / (values[0] + .05)


class ReferenceTest(LockCase):
    # Name: (x, y, width, height, greatest accepted distance).
    AREAS = {
        "whole screen": (0, 0, 1440, 900, 4),
        "clock and date": (480, 80, 480, 220, 6),
        # Qt has no letters of 13.5 px, and its SVG reader does not cut the shine of the test icon.
        "cards": (520, 650, 400, 150, 11),
        "corners": (0, 820, 1440, 80, 4),
        "question": (560, 180, 320, 520, 6),
    }

    def compare(self, session, name, reference, areas):
        ours, theirs = settled_screen(session), screen.Image.load(REFERENCES / f"{reference}.jpg")
        ours.save(lab.OUTPUT / f"{name}.png")
        screen.stacked([theirs, ours]).save(lab.OUTPUT / f"{name}-beside-reference.png")
        found = {}
        for area in areas:
            *box, limit = self.AREAS[area]
            found[area] = round(difference(ours, theirs, *box), 1)
            with self.subTest(f"{name}: {area}"):
                self.assertLess(found[area], limit)
        print(f"measured: {reference} {found}")

    def test_beside_the_captures(self):
        session = self.session(package=PROOF / "integration/packages/reference")
        session.lock()
        self.compare(session, "04-lock", "04-bloqueio", ["whole screen", "clock and date", "cards", "corners"])
        keyboard = pointer.Keyboard(session)
        keyboard.press("space")
        time.sleep(1)
        self.compare(session, "01-question", "01-login", ["whole screen", "question"])
        self.answer(session, "errada")
        self.wait_for_attempts(session, "wrong")
        time.sleep(1)
        self.compare(session, "02-wrong", "02-login-senha-errada", ["whole screen", "question"])


class ReadableTest(LockCase):
    def question(self, name, **options):
        session = self.locked_session(**options)
        self.save(session, f"{name}-lock")
        pointer.Keyboard(session).press("space")
        time.sleep(1)
        return session, self.save(session, f"{name}-question")

    def test_high_contrast(self):
        session = self.session(appearance={"HighContrast": "true"})
        session.lock()
        wait_for(lambda: close_to(screen.capture(session).pixel(20, 120), (10, 17, 20)), "the plain background")
        image = screen.settled_capture(session)
        image.save(lab.OUTPUT / "high-contrast-lock.png")
        self.assertGreater(contrast(image, 560, 260, 320, 40), 12)
        pointer.Keyboard(session).press("space")
        time.sleep(1)
        image = screen.settled_capture(session)
        image.save(lab.OUTPUT / "high-contrast-question.png")
        self.assertGreater(contrast(image, 560, 450, 320, 200), 12)
        self.unlock(session)

    def test_larger_text(self):
        session, _ = self.question("larger-text", appearance={"TextScale": "135"})
        self.unlock(session)

    def test_without_the_graphics_card(self):
        """How the locker draws after a crash."""
        session, image = self.question("software", environment={"QT_QUICK_BACKEND": "software"})
        self.assertGreater(contrast(image, 560, 450, 320, 60), 4.5)
        self.unlock(session)

    def test_reduced_motion_moves_nothing(self):
        def frames(**appearance):
            session = self.locked_session(appearance=appearance)
            keyboard = pointer.Keyboard(session)
            keyboard.press("space")
            found = set()
            end = time.monotonic() + 1.2
            while time.monotonic() < end:
                found.add(screen.capture(session).crop(420, 60, 600, 300).data)
            return len(found)

        moving, still = frames(), frames(ReducedMotion="true")
        print(f"measured: {moving} different frames with motion, {still} without")
        self.assertGreater(moving, 3)
        self.assertLessEqual(still, 2)


class EscapeTest(LockCase):
    def test_limitation_escape_also_turns_the_monitor_off(self):
        """Done by the locker 6.8.4 itself. The key that turns it on again is not typed."""
        session = self.locked_session()

        def monitor():
            return run("kscreen-doctor", "--dpms", "show", session=session).stdout.split()[-1]

        keyboard = pointer.Keyboard(session)
        keyboard.type("mar")
        self.assertEqual(monitor(), "on")
        keyboard.press("escape")
        wait_for(lambda: monitor() == "off", "the monitor off")
        self.assert_stays_locked(session)
        keyboard.press("x")
        wait_for(lambda: monitor() == "on", "the monitor on again")
        self.assertEqual(screen_name(settled_screen(session)), "orla")
        self.unlock(session)
        self.assertEqual(session.attempts(), ["right"])


if __name__ == "__main__":
    lab.main(__file__)

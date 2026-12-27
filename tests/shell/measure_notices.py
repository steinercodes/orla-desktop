#!/usr/bin/env python3
"""Spec 0018, R13: what the notices and the calendar cost, at rest and in use, and how long the panel takes to appear.

Not a test, because the numbers depend on the computer. In a nested session without a window, for about two minutes:
    python3 tests/shell/measure_notices.py [release]
"""

import sys
import time

import measure  # Chooses the build, from the same argument.
from measure import memory, processor
from shell_scene import BUILD, ROOT, Keyboard, Pointer, ShellScene, wait_for

REST = measure.REST
ROUNDS = 3
OPENINGS = 25
PROGRAM = ROOT / "tests/support/notice_program.py"


def main():
    print(f"{BUILD.name}: 1440x900, one monitor, style Ilhas")
    scene = ShellScene(options=("--virtual", "--width", 1440, "--height", 900))
    keyboard, pointer = Keyboard(scene.session), Pointer(scene.session)
    shell = scene.shell_pid()
    try:
        pointer.move(700, 450)
        time.sleep(3)

        def rest():
            before = processor([shell])
            time.sleep(REST)
            return f"{(processor([shell]) - before) / REST:.1%}"

        def flood(count):
            begin = time.monotonic()
            if scene.session.start(sys.executable, PROGRAM, "flood", str(count)).wait(120) != 0:
                raise AssertionError("The program that sends notices failed")
            return time.monotonic() - begin

        closed = len(scene.surfaces())

        def openings(count):
            """How long each one takes to be on the screen."""
            times = []
            for _ in range(count):
                begin = time.monotonic()
                keyboard.press("meta", "n")
                wait_for(lambda: len(scene.surfaces()) > closed, "the panel", 5, 0.005)
                times.append((time.monotonic() - begin) * 1000)
                time.sleep(0.3)
                keyboard.press("escape")
                wait_for(lambda: len(scene.surfaces()) == closed, "no panel", 5)
            return f"{min(times):.0f} to {max(times):.0f} ms"

        def used():
            return f"{memory(shell)[0]:.0f} MiB of its own"

        print(f"without notices: at rest {rest()}, {used()}")
        print(f"on the screen {openings(10)} after the key (with the time of the measure itself)")
        flood(60)
        time.sleep(8)
        print(f"with 60 notices: at rest {rest()}, {used()}, on the screen {openings(10)} after the key")
        for number in range(1, ROUNDS + 1):
            openings(OPENINGS)
            print(f"after {number * OPENINGS} openings: {used()}")
        for number in range(1, ROUNDS + 1):
            spent = flood(1000)
            time.sleep(8)
            print(f"after {number * 1000} notices at once, each thousand in {spent:.1f} s: {used()}")
        print(f"in the end: at rest {rest()}")
    finally:
        keyboard.close()
        pointer.close()
        scene.stop()


if __name__ == "__main__":
    main()

#!/usr/bin/env python3
"""How long an application of Orla takes to open, what it uses while nobody touches it, and what some keys cost.

Not a test, because the numbers depend on the computer. In a nested session without a window, for about half a minute:
    python3 tests/shell/measure_apps.py release calculator [KEY…]
"""

import statistics
import sys
import time

import measure  # Chooses the build, from the first argument.
from pointer import Keyboard
from shell_scene import BUILD, ShellScene, wait_for
import file_samples

OPENINGS = 8
ROUNDS = 10
PAUSE = 0.1
REST = 6


def main():
    name, keys = "orla-" + sys.argv[2], sys.argv[3:]
    scene = ShellScene(options=("--virtual", "--width", 1440, "--height", 900),
                       prepare=lambda session: file_samples.fill(session.home, session.config))
    keyboard = Keyboard(scene.session)

    def windows():
        return [window for window in scene.windows() if window["name"] == name]

    def start():
        started = time.monotonic()
        program = scene.session.start("env", f"HOME={scene.session.home}", BUILD / "bin" / name, private_home=True)
        wait_for(lambda: windows() and windows()[0]["active"], name, 20, 0.005)
        return program, time.monotonic() - started

    def used(program):
        return "{:.0f} MiB of its own, {:.0f} with its part of what is shared".format(*measure.memory(program.pid))

    try:
        times = []
        for _ in range(OPENINGS):
            program, seconds = start()
            times.append(seconds)
            program.terminate()
            program.wait(10)
            wait_for(lambda: not windows(), "no window")
        program, _ = start()
        time.sleep(3)
        before = measure.processor([program.pid])
        time.sleep(REST)
        load = (measure.processor([program.pid]) - before) / REST
        print(f"{BUILD.name}: {name} opens in {statistics.median(times):.2f} s ({min(times):.2f} to {max(times):.2f}); "
              f"{used(program)}; at rest {100 * load:.1f} % of a processor")
        if keys:
            before = measure.processor([program.pid])
            for _ in range(ROUNDS):
                for key in keys:
                    keyboard.press(key)
                    time.sleep(PAUSE)
            each = 1000 * (measure.processor([program.pid]) - before) / (ROUNDS * len(keys))
            print(f"each key: {each:.1f} ms of a processor; then {used(program)}")
    finally:
        keyboard.close()
        scene.stop()


if __name__ == "__main__":
    main()

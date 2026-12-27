#!/usr/bin/env python3
"""Spec 0014, R17: the memory of the settings, the time that they take to open, and what they cost when nobody uses them.

Not a test, because the numbers depend on the computer. In a nested session without a window, for about a minute:
    python3 tests/shell/measure_settings.py [release]
"""

import statistics
import time

import measure  # Chooses the build, from the same argument.
from shell_scene import BUILD, ShellScene, wait_for

SECTIONS = ("style", "look", "wall", "bar", "dock", "desks", "windows", "keys", "apps", "time", "access", "about", "home")
OPENINGS = 8
ROUNDS = 4
REST = 6


class Settings:
    def __init__(self, scene):
        self.scene = scene
        self.program = None

    def run(self, section):
        return self.scene.session.start(BUILD / "bin/orla-settings", section, private_home=True)

    def window(self):
        return next((window for window in self.scene.windows() if window["name"] == "orla-settings"), None)

    def open(self):
        """The seconds until KWin has the window with its first picture."""
        started = time.monotonic()
        self.program = self.run("home")
        wait_for(lambda: self.window() and self.window()["active"], "the settings", 20, 0.005)
        return time.monotonic() - started

    def close(self):
        self.program.terminate()
        self.program.wait(5)
        wait_for(lambda: not self.window(), "no settings")

    def go(self, section):
        """The seconds until the program that asked for a section ends: the first one has the request then."""
        started = time.monotonic()
        self.run(section).wait(10)
        return time.monotonic() - started

    def memory(self):
        own, shared = measure.memory(self.program.pid)
        return f"{own:.0f} MiB of its own, {shared:.0f} with its part of what is shared"

    def load(self):
        before = measure.processor([self.program.pid])
        time.sleep(REST)
        return (measure.processor([self.program.pid]) - before) / REST


def main():
    scene = ShellScene(options=("--virtual", "--width", 1440, "--height", 900))
    try:
        settings = Settings(scene)
        times = []
        for _ in range(OPENINGS):
            times.append(settings.open())
            settings.close()
        print(f"{BUILD.name}: 1440x900. Open in {statistics.median(times):.2f} s, from {min(times):.2f} to {max(times):.2f}")
        settings.open()
        time.sleep(2)
        print(f"Start page: {settings.memory()}, {settings.load():.1%} of a processor at rest")
        for number in range(1, ROUNDS + 1):
            answers = []
            for section in SECTIONS:
                answers.append(settings.go(section))
                time.sleep(0.25)
            time.sleep(1)
            print(f"After all of the sections, {number} time(s): {settings.memory()}")
        print(f"Another section, from another program: {statistics.median(answers):.2f} s. At rest: {settings.load():.1%}")
    finally:
        scene.stop()


if __name__ == "__main__":
    main()

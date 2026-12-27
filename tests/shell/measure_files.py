#!/usr/bin/env python3
"""Spec 0025: the memory of the files, the time that a window and a large folder take, and what they cost at rest.

Not a test, because the numbers depend on the computer. In a nested session without a window, for about a minute:
    python3 tests/shell/measure_files.py [release]
"""

import statistics
import time

import measure  # Chooses the build, from the same argument.
from shell_scene import BUILD, ShellScene, wait_for
import file_samples

NAME = "orla-files"
OPENINGS = 8
ROUNDS = 5
MANY = 10000
REST = 6


class Files:
    def __init__(self, scene):
        self.scene = scene
        self.home = scene.session.home
        self.program = None

    def run(self, *arguments):
        return self.scene.session.start("env", f"HOME={self.home}", BUILD / "bin/orla-files", *arguments, private_home=True)

    def windows(self):
        return [window for window in self.scene.windows() if window["name"] == NAME]

    def open(self, folder):
        """The seconds until KWin has the window with its first picture."""
        started = time.monotonic()
        self.program = self.run(self.home / folder)
        wait_for(lambda: self.windows() and self.windows()[0]["active"], "the files", 20, 0.005)
        return time.monotonic() - started

    def close(self):
        self.program.terminate()
        self.program.wait(5)
        wait_for(lambda: not self.windows(), "no window")

    def memory(self):
        own, shared = measure.memory(self.program.pid)
        return f"{own:.0f} MiB of its own, {shared:.0f} with its part of what is shared"

    def load(self):
        before = measure.processor([self.program.pid])
        time.sleep(REST)
        return (measure.processor([self.program.pid]) - before) / REST

    def go(self, folder):
        """What the program works for another folder, in seconds of a processor."""
        before = measure.processor([self.program.pid])
        self.run(self.home / folder).wait(10)
        time.sleep(1.5)
        return measure.processor([self.program.pid]) - before


def main():
    scene = ShellScene(options=("--virtual", "--width", 1440, "--height", 900),
                       prepare=lambda session: file_samples.fill(session.home, session.config))
    try:
        files = Files(scene)
        many = files.home / "Muitos"
        many.mkdir()
        for number in range(MANY):
            (many / f"Arquivo {number}.txt").touch()
        times = []
        for _ in range(OPENINGS):
            times.append(files.open("Imagens"))
            files.close()
        print(f"{BUILD.name}: 1440x900. Open in {statistics.median(times):.2f} s, from {min(times):.2f} to {max(times):.2f}")
        files.open("Imagens")
        time.sleep(2)
        print(f"Ten pictures: {files.memory()}, {files.load():.1%} of a processor at rest")
        for number in range(1, ROUNDS + 1):
            work = files.go("Muitos")
            files.go("Documentos")
            files.go("Imagens")
            print(f"{MANY} files, {number} time(s): {work:.2f} s of a processor. After it: {files.memory()}")
        for _ in range(3):
            files.run("--new-window", files.home / "Imagens").wait(10)
        time.sleep(2)
        print(f"Four windows: {files.memory()}, {files.load():.1%} at rest")
    finally:
        scene.stop()


if __name__ == "__main__":
    main()

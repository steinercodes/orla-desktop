#!/usr/bin/env python3
"""Spec 0029, R12: the memory of the notes, the time that a window and a large text take, and what each key costs in it.

Not a test, because the numbers depend on the computer. In a nested session without a window, for about a minute:
    python3 tests/shell/measure_notes.py [release]
"""

import statistics
import time

import measure  # Chooses the build, from the same argument.
from pointer import Keyboard
from shell_scene import BUILD, ShellScene, wait_for
import file_samples

NAME = "orla-notes"
OPENINGS = 8
KEYS = 60
PAUSE = 0.1
REST = 6
LINE = "Uma linha de texto como outra qualquer, com acentos: maré, ação e avô.\n"


class Notes:
    def __init__(self, scene):
        self.scene = scene
        self.home = scene.session.home
        self.keyboard = Keyboard(scene.session)
        self.program = None

    def run(self, *arguments):
        return self.scene.session.start("env", f"HOME={self.home}", BUILD / "bin/orla-notes", *arguments, private_home=True)

    def windows(self):
        return [window for window in self.scene.windows() if window["name"] == NAME]

    def open(self, name):
        """The seconds until KWin has the window with its first picture."""
        started = time.monotonic()
        self.program = self.run(self.home / name)
        wait_for(lambda: self.windows() and self.windows()[0]["active"], "the notes", 20, 0.005)
        return time.monotonic() - started

    def close(self):
        self.program.terminate()
        self.program.wait(10)
        wait_for(lambda: not self.windows(), "no window")

    def memory(self):
        own, shared = measure.memory(self.program.pid)
        return f"{own:.0f} MiB of its own, {shared:.0f} with its part of what is shared"

    def work(self):
        return measure.processor([self.program.pid])

    def load(self):
        before = self.work()
        time.sleep(REST)
        return (self.work() - before) / REST

    def write(self):
        """What each key works, in milliseconds, without the time to save."""
        before = self.work()
        for _ in range(KEYS):
            self.keyboard.press("a")
            time.sleep(PAUSE)
        return 1000 * (self.work() - before) / KEYS


def main():
    scene = ShellScene(options=("--virtual", "--width", 1440, "--height", 900),
                       prepare=lambda session: file_samples.fill(session.home, session.config))
    try:
        notes = Notes(scene)
        documents = notes.home / "Documentos"
        short = "Documentos/Lista de compras.txt"
        times = []
        for _ in range(OPENINGS):
            times.append(notes.open(short))
            notes.close()
        print(f"{BUILD.name}: 1440x900. Open in {statistics.median(times):.2f} s, from {min(times):.2f} to {max(times):.2f}")
        notes.open(short)
        time.sleep(2)
        print(f"A short text: {notes.memory()}, {notes.load():.1%} of a processor at rest, {notes.write():.1f} ms for each key")
        notes.close()
        for size in (100_000, 1_000_000):
            text = LINE * (size // len(LINE.encode()))
            (documents / "Grande.txt").write_text(text)
            taken = notes.open("Documentos/Grande.txt")
            time.sleep(4)
            print(f"{len(text.encode()) // 1000} kB: open in {taken:.2f} s and {notes.work():.2f} s of a processor. {notes.memory()}, "
                  f"{notes.load():.1%} at rest, {notes.write():.1f} ms for each key at the beginning", end="")
            notes.keyboard.press("ctrl", "end")
            time.sleep(1)
            print(f" and {notes.write():.1f} at the end")
            notes.close()
            assert (documents / "Grande.txt").read_text().startswith("a" * KEYS + text[:20]), "it was not saved"
    finally:
        scene.stop()


if __name__ == "__main__":
    main()

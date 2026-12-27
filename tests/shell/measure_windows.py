#!/usr/bin/env python3
"""Spec 0013, R14: what the frame, the corners and the script cost, with one window and with ten.

Not a test, because the numbers depend on the computer. In nested sessions without a window, for about a minute:
    python3 tests/shell/measure_windows.py [release]
"""

from concurrent.futures import ThreadPoolExecutor
import math
from pathlib import Path
import time

import measure  # Chooses the build, from the same argument.
from shell_scene import BUILD, Pointer, ShellScene, wait_for

REST = 6
ROUNDS = 5
OPENINGS = 20


class Session:
    def __init__(self, **missing):
        self.scene = ShellScene(options=("--virtual", "--width", 1440, "--height", 900), **missing)
        self.pointer = Pointer(self.scene.session)
        self.pointer.move(720, 450)
        self.pids = {"shell": self.scene.process.pid, "KWin": self.scene.session.kwin}

    def open(self, count):
        """Those of a terminal that draws nothing after its first line."""
        for _ in range(count):
            before = len(self.scene.applications())
            self.scene.session.start("alacritty", "-e", "sleep", "600", private_home=True)
            self.scene.wait_for_applications(before + 1)
        time.sleep(1)

    def load(self, action):
        """Of a processor, in percent, while the action runs."""
        before = {name: measure.processor([pid]) for name, pid in self.pids.items()}
        start = time.monotonic()
        action()
        seconds = time.monotonic() - start
        return ", ".join(f"{name} {(measure.processor([pid]) - before[name]) / seconds:.1%}" for name, pid in self.pids.items())

    def memory(self):
        """What the program asked for itself. The complete account of KWin is not readable."""
        amounts = {}
        for name, pid in self.pids.items():
            status = dict(line.split(":", 1) for line in Path(f"/proc/{pid}/status").read_text().splitlines())
            amounts[name] = int(status["RssAnon"].split()[0]) / 1024
        return amounts

    def drag(self):
        """In a circle of 200 pixels, as fast as a mouse of 125 Hz."""
        window = self.scene.applications()[-1]["id"]
        self.scene.place(window, 450, 250, 500, 300)
        self.pointer.move(650, 262)
        self.pointer.press()
        end = time.monotonic() + REST
        while (left := end - time.monotonic()) > 0:
            self.pointer.move(650 + 200 * math.sin(left * 3), 362 - 100 * math.cos(left * 3))
            time.sleep(0.008)
        self.pointer.release()

    def close(self):
        self.pointer.close()
        self.scene.stop()


def describe(memory):
    return ", ".join(f"{name} {amount:.0f} MiB" for name, amount in memory.items())


def load(name, missing):
    session = Session(**missing)
    try:
        lines = []
        for count in (1, 10):
            session.open(count - len(session.scene.applications()))
            lines.append(f"{name}, {count} window(s): {describe(session.memory())}; at rest "
                         f"{session.load(lambda: time.sleep(REST))}; dragging {session.load(session.drag)}")
        return lines
    finally:
        session.close()


def openings():
    """The first ones fill caches, and do not count."""
    session = Session()
    try:
        amounts = []
        for _ in range(ROUNDS + 1):
            for _ in range(OPENINGS):
                terminal = session.scene.session.start("alacritty", "-e", "sleep", "600", private_home=True)
                wait_for(lambda: len(session.scene.applications()) == 1, "the window")
                terminal.terminate()
                wait_for(lambda: not session.scene.applications(), "no window")
            time.sleep(1)
            amounts.append(session.memory())
        return [f"after {OPENINGS * i} windows that closed again: {describe(amount)}" for i, amount in enumerate(amounts, 1)]
    finally:
        session.close()


def main():
    print(f"{BUILD.name}: 1440x900, one monitor, style Ilhas. Percent of one processor, memory of its own")
    with ThreadPoolExecutor() as pool:
        parts = [pool.submit(load, "Orla", {}), pool.submit(load, "without frame, corners and script", {"plugins": None, "data": None}),
                 pool.submit(openings)]
        for part in parts:
            print("\n".join(part.result()))


if __name__ == "__main__":
    main()

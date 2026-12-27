#!/usr/bin/env python3
"""Spec 0015, R14: what the overview costs when it opens, while it stays open and while a window is dragged there.

Not a test, because the numbers depend on the computer. In nested sessions without a window, for about a minute:
    python3 tests/shell/measure_overview.py [release]
"""

from concurrent.futures import ThreadPoolExecutor
import math
import time

import measure  # Chooses the build, from the same argument.
from measure_windows import REST, Session, describe
from shell_scene import BUILD, Keyboard, near, wait_for

ROUNDS = 5
OPENINGS = 20


class Overview(Session):
    def __init__(self):
        super().__init__()
        self.scene.change("Appearance", Motion=True)
        self.keyboard = Keyboard(self.scene.session)
        time.sleep(1)

    def is_open(self):
        return any(w["layer"] == 3 and near(w["area"], (0, 0, 1440, 900)) for w in self.scene.surfaces())

    def toggle(self, pause=0.45):
        """The movement takes 0.34 s."""
        self.keyboard.press("meta", "q")
        time.sleep(pause)

    def open_and_close(self):
        for _ in range(5):
            self.toggle()
            self.toggle()

    def drag(self):
        """In a circle of 100 pixels in the empty part under the desktops, as fast as a mouse of 125 Hz."""
        self.pointer.move(720, 500)
        time.sleep(0.2)
        self.pointer.press()
        end = time.monotonic() + REST
        while (left := end - time.monotonic()) > 0:
            self.pointer.move(720 + 100 * math.sin(left * 3), 480 - 100 * math.cos(left * 3))
            time.sleep(0.008)
        self.pointer.move(150, 235)
        self.pointer.release()

    def close(self):
        self.keyboard.close()
        super().close()


def load(count):
    session = Overview()
    try:
        session.open(count)
        opening = session.load(session.open_and_close)
        session.toggle(1.5)
        assert session.is_open()
        return [f"{count} window(s): opening and closing without a pause {opening}; at rest "
                f"{session.load(lambda: time.sleep(REST))}; dragging {session.load(session.drag)}"]
    finally:
        session.close()


def openings():
    """The first ones fill caches, and do not count."""
    session = Overview()
    try:
        session.open(3)
        amounts = [session.memory()]
        for _ in range(ROUNDS):
            for _ in range(OPENINGS):
                session.toggle(0.4)
                session.toggle(0.4)
            wait_for(lambda: not session.is_open(), "a closed overview")
            time.sleep(1)
            amounts.append(session.memory())
        return [f"after {OPENINGS * i} openings with 3 windows: {describe(amount)}" for i, amount in enumerate(amounts)]
    finally:
        session.close()


def main():
    print(f"{BUILD.name}: 1440x900, one monitor, style Ilhas, with motion. Percent of one processor, memory of its own")
    with ThreadPoolExecutor() as pool:
        parts = [pool.submit(load, count) for count in (1, 10)] + [pool.submit(openings)]
        for part in parts:
            print("\n".join(part.result()))


if __name__ == "__main__":
    main()

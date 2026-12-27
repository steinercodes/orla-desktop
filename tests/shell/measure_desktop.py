#!/usr/bin/env python3
"""Spec 0026: what the files on the desktop cost to the shell: memory, work at rest, and work when they change.

Not a test, because the numbers depend on the computer. In a nested session without a window, for about a minute:
    python3 tests/shell/measure_desktop.py [release]
"""

import shutil
import time

import measure  # Chooses the build, from the same argument.
from shell_scene import ShellScene
import file_samples

MANY = 1000
ROUNDS = 5
REST = 6


def main():
    for count in (0, 2, MANY):
        def prepare(session):
            file_samples.fill(session.home, session.config)
            desk = session.home / "Área de trabalho"
            if count == 0:
                shutil.rmtree(desk)
                desk.mkdir()
            for number in range(count if count == MANY else 0):
                (desk / f"Arquivo {number}.txt").touch()
            session.environment["HOME"] = str(session.home)

        started = time.monotonic()
        scene = ShellScene(options=("--virtual", "--width", 1440, "--height", 900), prepare=prepare, desktop={"Clock": False})
        try:
            pid = scene.process.pid
            print(f"{count} files on the desktop: the surfaces are there after {time.monotonic() - started:.1f} s with the compositor")
            time.sleep(3)
            own, shared = measure.memory(pid)
            print(f"  memory: {own:.0f} MiB of its own, {shared:.0f} with its part of what is shared")
            before = measure.processor([pid])
            time.sleep(REST)
            print(f"  at rest: {100 * (measure.processor([pid]) - before) / REST:.1f} % of a processor")
            desk = scene.session.home / "Área de trabalho"
            for number in range(ROUNDS):
                before = measure.processor([pid])
                for other in range(20):
                    (desk / f"Novo {number} {other}.txt").touch()
                time.sleep(2)
                for other in range(20):
                    (desk / f"Novo {number} {other}.txt").unlink()
                time.sleep(2)
                print(f"  twenty new ones that leave again, {number + 1}: {measure.processor([pid]) - before:.2f} s of a processor,"
                      f" then {measure.memory(pid)[0]:.0f} MiB")
        finally:
            scene.session.stop()


if __name__ == "__main__":
    main()

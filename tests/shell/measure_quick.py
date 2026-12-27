#!/usr/bin/env python3
"""Spec 0016, R12: what the quick panel and its services cost, at rest and in use, and how long it takes to appear.

Not a test, because the numbers depend on the computer. In a nested session without a window, for about a minute:
    python3 tests/shell/measure_quick.py [release]
"""

import subprocess
import sys
import time

import measure  # Chooses the build, from the same argument.
from measure import memory, processor
from shell_scene import BUILD, REFERENCE, ROOT, Keyboard, Pointer, ShellScene, wait_for
from simulated_services import SimulatedServices

REST = measure.REST
ROUNDS = 4
OPENINGS = 25


def main():
    print(f"{BUILD.name}: 1440x900, one monitor, style Ilhas, simulated sound server and one program that plays")
    services = SimulatedServices()
    scene = ShellScene(options=("--virtual", "--width", 1440, "--height", 900), services=services)
    keyboard, pointer = Keyboard(scene.session), Pointer(scene.session)
    pids = {"shell": [scene.shell_pid()], "KWin": [scene.session.kwin]}
    try:
        player = scene.session.start(sys.executable, ROOT / "tests/support/fake_player.py", "orla", "Player",
                                     stdin=subprocess.PIPE, stdout=subprocess.PIPE, text=True)
        player.stdin.write('title Aria\nartist Bach\nset PlaybackStatus "Playing"\n')
        player.stdin.flush()
        x, y, width, height = REFERENCE["quick"]["states"][0]
        pointer.move(700, 450)
        time.sleep(3)

        def load(action):
            before = {name: processor(group) for name, group in pids.items()}
            begin = time.monotonic()
            action()
            spent = time.monotonic() - begin
            return ", ".join(f"{name} {(processor(group) - before[name]) / spent:.1%}" for name, group in pids.items())

        def held():
            for number in range(100):
                keyboard.press("volumeup" if number // 10 % 2 else "volumedown")

        closed = len(scene.surfaces())
        toggle = lambda: pointer.click(x + width / 2, y + height / 2)  # noqa: E731
        print(f"at rest, closed: {load(lambda: time.sleep(REST))}")
        toggle()
        time.sleep(1)
        print(f"at rest, open: {load(lambda: time.sleep(REST))}")
        toggle()
        time.sleep(0.5)
        times = []
        for _ in range(10):
            begin = time.monotonic()
            toggle()
            wait_for(lambda: len(scene.surfaces()) > closed, "the panel", 5)
            times.append(time.monotonic() - begin)
            time.sleep(0.4)
            toggle()
            wait_for(lambda: len(scene.surfaces()) == closed, "no panel", 5)
        print(f"on the screen {min(times) * 1000:.0f} to {max(times) * 1000:.0f} ms after the press "
              "(with the time of the measure itself)")
        print(f"a volume key held, 100 steps: {load(held)}")
        time.sleep(2)
        for number in range(ROUNDS + 1):
            print(f"after {number * OPENINGS} openings: shell {memory(scene.shell_pid())[0]:.0f} MiB of its own")
            for _ in range(OPENINGS if number < ROUNDS else 0):
                toggle()
                time.sleep(0.15)
                toggle()
                time.sleep(0.15)
        scene.change("Sound", Mono=True)
        found = wait_for(lambda: subprocess.run(["pgrep", "--parent", str(scene.shell_pid()), "--full", "sound-filter"],
                                                capture_output=True, text=True).stdout.split(), "the filter", 5)
        time.sleep(1)
        pids["filter"] = [int(found[0])]
        silent = load(lambda: time.sleep(REST))
        tone = subprocess.Popen(["pacat", "--playback", "--raw", "--format=s16le", "--rate=48000", "--channels=2", "/dev/zero"],
                                env={**scene.session.environment, **services.environment})
        time.sleep(1)
        print(f"mono sound on, nothing playing: {silent}; playing: {load(lambda: time.sleep(REST))}; "
              f"the filter uses {memory(int(found[0]))[0]:.0f} MiB of its own")
        tone.terminate()
        tone.wait(5)
    finally:
        keyboard.close()
        pointer.close()
        scene.stop()
        services.close()


if __name__ == "__main__":
    main()

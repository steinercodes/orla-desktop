#!/usr/bin/env python3
"""Spec 0020, R15: what programs without a window and discs cost, and how long the settings take to measure a home folder.

Not a test, because the numbers depend on the computer. In a nested session without a window, for about a minute:
    python3 tests/shell/measure_background.py [release]
"""

import subprocess
import sys
import time

import measure  # Chooses the build, from the same argument.
from measure import REST, memory, processor
from shell_scene import BUILD, REFERENCE, ROOT, Keyboard, Pointer, ShellScene, wait_for
from simulated_services import SimulatedServices

INVENTED = ROOT / "tests/support/background_program.py"
TRAY = BUILD / "tests/shell/orla-tray-program"
# In the panel, by Tab: the disc has two buttons, and the programs come after them.
PROGRAMS = 10
ROUNDS = 4
OPENINGS = 25
FOLDERS, FILES = 100, 1000


def main():
    print(f"{BUILD.name}: 1440x900, one monitor, style Ilhas, a disc and four programs without a window")
    services = SimulatedServices(system=("discs",))
    scene = ShellScene(options=("--virtual", "--width", 1440, "--height", 900), services=services, appearance={"Motion": False})
    keyboard, pointer = Keyboard(scene.session), Pointer(scene.session)
    pids = {"shell": [scene.shell_pid()], "KWin": [scene.session.kwin]}

    def load(action=lambda: time.sleep(REST)):
        before = {name: processor(group) for name, group in pids.items()}
        begin = time.monotonic()
        action()
        spent = time.monotonic() - begin
        return ", ".join(f"{name} {(processor(group) - before[name]) / spent:.1%}" for name, group in pids.items())

    try:
        x, y, width, height = REFERENCE["quick"]["states"][0]
        pointer.move(700, 450)
        services.tell("discs", "put", "sda", "stick", 32_000_000_000, "VIAGEM")
        for command in ((TRAY,), (TRAY,), (TRAY,), (sys.executable, INVENTED, "usual")):
            scene.session.start(*command, private_home=True, stdin=subprocess.PIPE)
        time.sleep(12)  # The notice of the disc leaves too.
        closed = len(scene.surfaces())
        toggle = lambda: pointer.click(x + width / 2, y + height / 2)  # noqa: E731

        def open_menu():
            """The panel, its page and the menu of the first program."""
            toggle()
            time.sleep(0.2)
            for keys in (PROGRAMS, 2):
                for _ in range(keys):
                    keyboard.press("tab")
                keyboard.press("enter")
                time.sleep(0.15)

        def close():
            """The menu, and then the panel."""
            keyboard.press("escape")
            time.sleep(0.2)
            toggle()
            wait_for(lambda: len(scene.surfaces()) == closed, "no panel", 5)

        print(f"at rest, closed: {load()}")
        open_menu()
        wait_for(lambda: len(scene.surfaces()) == closed + 2, "the panel and the menu", 5)
        time.sleep(1)
        print(f"at rest, with a menu open: {load()}")
        close()
        for number in range(ROUNDS + 1):
            time.sleep(1)
            print(f"after {number * OPENINGS} openings of a menu: shell {memory(scene.shell_pid())[0]:.0f} MiB of its own")
            for _ in range(OPENINGS if number < ROUNDS else 0):
                open_menu()
                close()
        endless = scene.session.start(sys.executable, INVENTED, "endless", private_home=True, stdin=subprocess.PIPE)
        time.sleep(2)
        print(f"with a program that changes all the time: {load()}")
        endless.terminate()

        for folder in range(FOLDERS):
            directory = scene.session.home / "Fotos" / str(folder)
            directory.mkdir(parents=True)
            for file in range(FILES):
                (directory / f"{file}.jpg").touch()
        settings = scene.session.start(BUILD / "bin/orla-settings", "store", private_home=True)
        begin = time.monotonic()
        scene.wait_for_applications(1)
        shown = time.monotonic()
        last, quiet = processor([settings.pid]), time.monotonic()
        while time.monotonic() - quiet < 1:
            time.sleep(0.1)
            now = processor([settings.pid])
            if now - last > 0.02:
                last, quiet = now, time.monotonic()
        print(f"settings: window after {shown - begin:.2f} s, {FOLDERS * FILES} files measured within "
              f"{quiet - begin:.2f} s, {last:.2f} s of one core in all, {memory(settings.pid)[0]:.0f} MiB of its own")
        pids["settings"] = [settings.pid]
        print(f"at rest, with the section open: {load()}")
    finally:
        keyboard.close()
        pointer.close()
        scene.stop()
        services.close()


if __name__ == "__main__":
    main()

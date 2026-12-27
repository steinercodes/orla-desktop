#!/usr/bin/env python3
"""What a long day costs: the memory of the shell and of KWin while the same things are done again and again.

Not a test, because the numbers depend on the computer. In a nested session without a window, for about two minutes:
    python3 tests/shell/measure_endurance.py [release] [ROUNDS] [ACTION…]

The first rounds fill what is kept on purpose, as pictures and fonts. After them each round should cost nothing.
"""

from pathlib import Path
import subprocess
import sys
import time

from measure import processor
from nested_session import change_preference
from pointer import Keyboard, Pointer
from shell_scene import ShellScene, wait_for
from simulated_services import SimulatedServices
import file_samples



def memory(pid):
    """What it filled with its own data, in MiB. Of KWin the system tells no more than this."""
    rows = dict(line.split(":", 1) for line in Path(f"/proc/{pid}/status").read_text().splitlines())
    return int(rows["RssAnon"].split()[0]) / 1024


class Day:
    def __init__(self):
        self.services = SimulatedServices(system=("network", "bluetooth", "power", "accounts"))
        self.scene = ShellScene(options=("--virtual", "--width", 1440, "--height", 900), services=self.services,
                                prepare=lambda session: file_samples.fill(session.home, session.config))
        self.keyboard, self.pointer = Keyboard(self.scene.session), Pointer(self.scene.session)
        self.pointer.move(5, 450)
        time.sleep(3)

    def close(self):
        self.keyboard.close()
        self.pointer.close()
        self.scene.stop()
        self.services.close()

    def twice(self, *keys):
        """Opens and closes."""
        self.keyboard.press(*keys)
        time.sleep(0.25)
        self.keyboard.press("escape")
        time.sleep(0.2)

    def launcher(self):
        for _ in range(6):
            self.keyboard.press("meta")
            time.sleep(0.2)
            self.keyboard.type("no")
            time.sleep(0.3)
            self.keyboard.press("escape")
            self.keyboard.press("escape")
            time.sleep(0.2)

    def calendar(self):
        for _ in range(8):
            self.twice("meta", "n")

    def button(self, x):
        """The panel of one of the bar."""
        for _ in range(8):
            self.pointer.click(x, 25)
            time.sleep(0.25)
            self.keyboard.press("escape")
            time.sleep(0.2)
        self.pointer.move(5, 450)

    def quick(self):
        self.button(1370)

    def session_menu(self):
        self.button(1409)

    def orla_menu(self):
        self.button(30)

    def panels(self):
        """One after another."""
        for _ in range(4):
            self.twice("meta", "n")
            for x in (1370, 1409, 30):
                self.pointer.click(x, 25)
                time.sleep(0.25)
                self.keyboard.press("escape")
                time.sleep(0.2)
        self.pointer.move(5, 450)

    def overview(self):
        for _ in range(5):
            self.keyboard.press("meta", "q")
            time.sleep(0.4)
            self.keyboard.press("meta", "q")
            time.sleep(0.4)

    def windows(self):
        for _ in range(5):
            window = self.scene.session.start("alacritty", private_home=True)
            wait_for(self.scene.applications, "a window", 10)
            time.sleep(0.3)
            window.terminate()
            wait_for(lambda: not self.scene.applications(), "its end", 10)

    def desktops(self):
        for _ in range(8):
            self.keyboard.press("meta", "pagedown")
            time.sleep(0.15)
            self.keyboard.press("meta", "pageup")
            time.sleep(0.15)

    def volume(self):
        for _ in range(10):
            self.keyboard.press("volumeup")
            self.keyboard.press("volumedown")
            time.sleep(0.05)

    def theme(self):
        for theme in ("dark", "light") * 3:
            change_preference(self.scene.session, "Appearance", "Theme", theme)
            time.sleep(0.35)

    def notices(self):
        for number in range(12):
            subprocess.run(["notify-send", "--app-name", f"Programa {number % 4}", f"Aviso {number}", "Um texto qualquer"],
                           env=self.scene.session.environment, check=True, timeout=10)
        time.sleep(0.5)


ACTIONS = "launcher", "calendar", "quick", "session_menu", "orla_menu", "panels", "overview", "windows", "desktops", "volume", "theme", "notices"


def main():
    chosen = [name for name in sys.argv[1:] if name in ACTIONS] or ACTIONS
    rounds = next((int(argument) for argument in sys.argv[1:] if argument.isdigit()), 6)
    day = Day()
    try:
        pids = day.scene.process.pid, day.scene.session.kwin
        print(f"{'':10} {'shell':>16} {'KWin':>16}   MiB, and what was added")
        last = [memory(pid) for pid in pids]
        print(f"{'start':10} {last[0]:9.0f} {'':6} {last[1]:9.0f}")
        for name in chosen:
            for number in range(rounds):
                getattr(day, name)()
                time.sleep(0.4)
                used = [memory(pid) for pid in pids]
                print(f"{name if number == 0 else '':10} " + " ".join(f"{one:9.1f} {one - before:+6.1f}" for one, before in zip(used, last)),
                      flush=True)
                last = used
        time.sleep(5)
        before = [processor([pid]) for pid in pids]
        time.sleep(8)
        print("at rest", *(f"{(processor([pid]) - one) / 8:.2%}" for pid, one in zip(pids, before)))
    finally:
        day.close()


if __name__ == "__main__":
    main()

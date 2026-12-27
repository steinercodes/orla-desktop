#!/usr/bin/env python3
"""How fluid the movements of Orla are: every frame of the compositor, and what the programs did for each of them.

Not a test, because the numbers depend on the computer, which should have nothing else to do. What opens does so after a
rest, as when a person comes to it: the graphics card is asleep then, and takes longer than most movements to wake up. In a
nested session without a window, with the devices of the tests, for about three minutes:
    python3 tests/shell/measure_frames.py [release] [WIDTHxHEIGHT] [ACTION…]

For each action:
    answers   from the key, or the end of the click, to the first frame that shows something else, in ms (median and longest)
    frames    how many the compositor showed while something moved, and how many of these came too late
    longest   the longest time without a new one in the middle of a movement, in ms. One frame at 60 Hz is 16.7
    KWin      what it took to draw one, in ms (median, 95 %, longest)
    waits     how long the program was busy before it could draw the next one, in ms (95 %, longest)
"""

import math
import os
from pathlib import Path
import re
import shutil
import statistics
import sys
import tempfile
import time

import measure  # Chooses the build, from the first argument.  # noqa: F401
from pointer import Keyboard, Pointer
from shell_scene import BUILD, ShellScene, wait_for
from simulated_services import SimulatedServices
import file_samples

REFRESH = 1000 / 60
POP = 200  # Theme.popDuration, as every panel opens. In ms.
REST = 2  # Before something opens. In seconds, and enough for the graphics card to fall asleep.
STILL = 120  # Without a frame for so long, a movement has ended. In ms.
LOG = {"QT_LOGGING_RULES": "qt.scenegraph.time.renderloop.debug=true", "QT_MESSAGE_PATTERN": "%{time boot} %{category} %{message}",
       "QT_FORCE_STDERR_LOGGING": "1"}


def now():
    return time.monotonic() * 1000


def part(values, share):
    ordered = sorted(values)
    return ordered[min(len(ordered) - 1, int(len(ordered) * share))] if ordered else 0


class Frames:
    def __init__(self, width, height):
        self.size = width, height
        self.marks = []  # The name of each action, when it began, and when it ended.
        self.logs = {}
        self.folder = Path.cwd()
        self.services = SimulatedServices(system=("network", "bluetooth", "power", "accounts"))
        self.logs["orla-shell"] = open(self.folder / "orla-shell.log", "w+b")
        self.scene = ShellScene(options=("--virtual", "--width", width, "--height", height), services=self.services,
                                loaded=LOG, log=self.logs["orla-shell"], appearance={"Motion": True},
                                prepare=lambda session: file_samples.fill(session.home, session.config))
        self.keyboard = Keyboard(self.scene.session)
        self.pointer = Pointer(self.scene.session)
        self.pointer.move(width / 2, height / 2)
        time.sleep(2)

    def close(self):
        self.keyboard.close()
        self.pointer.close()
        self.scene.stop()
        self.services.close()

    def act(self, name, action, lasts=0.7, moves=None, rest=0):
        """"moves" is how long the design lets it move, in ms. What comes later, as a blinking cursor, does not count. With 0
        it shows at once, and only the answer counts."""
        time.sleep(rest)
        action()
        time.sleep(lasts)
        self.marks.append((name, self.pressed, now(), moves))

    def press(self, *names):
        """The action happens with the last key that goes down, except for one alone, which acts when it goes up."""
        for name in names[:-1]:
            self.keyboard.hold(name)
        self.pressed = now()
        self.keyboard.press(names[-1])
        for name in reversed(names[:-1]):
            self.keyboard.release(name)

    def switch(self):
        """The other window comes when Alt goes up, and not with Tab."""
        self.keyboard.hold("alt")
        self.keyboard.press("tab")
        self.pressed = now()
        self.keyboard.release("alt")

    def click(self, x, y):
        self.pointer.move(x, y)
        time.sleep(0.2)
        self.pointer.press()
        time.sleep(0.03)
        self.pressed = now()
        self.pointer.release()

    def path(self, points, seconds):
        """The pointer goes there as from a mouse of 250 Hz."""
        self.pressed = begin = now()
        while (share := (now() - begin) / 1000 / seconds) < 1:
            self.pointer.move(*points(share))
            time.sleep(0.004)

    def windows(self, name):
        return [window for window in self.scene.windows() if window["name"] == name]

    def start(self, name, *arguments, area=(300, 120, 1100, 760)):
        self.logs[name] = open(self.folder / f"{name}.log", "w+b")
        self.scene.session.start("env", f"HOME={self.scene.session.home}", *(f"{key}={value}" for key, value in LOG.items()),
                                 BUILD / "bin" / name, *arguments, private_home=True, stderr=self.logs[name])
        window = wait_for(lambda: self.windows(name), name, 20)[0]["id"]
        self.scene.place(window, *area)
        time.sleep(1.5)
        return window

    def scroll(self, x, y, steps=30):
        self.pointer.move(x, y)
        time.sleep(0.1)
        self.pressed = now()
        for turn in (-1, 1):
            for _ in range(steps):
                self.pointer.turn(turn)
        time.sleep(0.2)

    # --- What a person does ---

    def launcher(self):
        middle = self.size[0] / 2, self.size[1] / 2
        for _ in range(6):
            self.pointer.move(*middle)
            self.act("menu opens", lambda: self.press("meta", "k"), moves=0, rest=REST)
            self.act("menu closes", lambda: self.press("escape"))
        self.press("meta", "k")
        for _ in range(3):
            self.act("menu scrolls", lambda: self.scroll(*middle, 8), rest=REST)
            self.act("over the menu", lambda: self.path(
                lambda share: (middle[0] + 250 * math.sin(share * 9), middle[1] + 60), 1.2), 0, rest=REST)
        self.press("escape")

    def search(self):
        """The applications of the system, and the files of the test. With the pointer away from them, because what is under it
        moves later, when the list has changed."""
        self.pointer.move(60, self.size[1] / 2)
        self.press("meta", "k")
        time.sleep(1)
        for _ in range(3):
            for letter in "arq":
                self.act("a letter in the search", lambda letter=letter: self.press(letter), 0.35)
            for _ in "arq":
                self.act("a letter less", lambda: self.press("backspace"), 0.35)
        self.press("escape")
        time.sleep(0.5)

    def quick(self):
        x, y = self.size[0] - 60, 26
        for _ in range(6):
            self.act("quick panel opens", lambda: self.click(x, y), moves=POP, rest=REST)
            self.act("quick panel closes", lambda: self.press("escape"))

    def calendar(self):
        for _ in range(6):
            self.act("calendar opens", lambda: self.press("meta", "n"), moves=POP, rest=REST)
            self.act("calendar closes", lambda: self.press("escape"))

    def terminals(self, count):
        for _ in range(count):
            before = len(self.scene.applications())
            self.scene.session.start("alacritty", "-e", "sleep", "600", private_home=True)
            self.scene.wait_for_applications(before + 1)
        time.sleep(1)

    def overview(self):
        self.terminals(6 - len(self.scene.applications()))
        for _ in range(6):
            self.act("overview opens", lambda: self.press("meta", "q"), rest=REST)
            self.act("overview closes", lambda: self.press("meta", "q"))

    def windows_move(self):
        self.terminals(max(0, 3 - len(self.scene.applications())))
        window = self.scene.applications()[-1]["id"]
        for _ in range(4):
            self.act("window goes to the left", lambda: self.press("meta", "left"))
            self.act("window goes to the right", lambda: self.press("meta", "right"))
        self.scene.place(window, 700, 250, 800, 500)
        time.sleep(0.5)
        self.pointer.move(1000, 262)
        time.sleep(0.2)
        self.pointer.press()
        self.act("window is dragged", lambda: self.path(
            lambda share: (1000 + 300 * math.sin(share * 25), 412 - 150 * math.cos(share * 25)), 4), 0)
        self.pointer.release()
        for _ in range(4):
            self.act("next desktop", lambda: self.press("meta", "pagedown"))
            self.act("desktop before", lambda: self.press("meta", "pageup"))
        for _ in range(3):
            self.act("window minimizes", lambda: self.press("meta", "m"))
            self.act("window comes back", self.switch, 0.9)

    def pointer_over(self):
        width, height = self.size
        for _ in range(3):
            self.act("over the dock", lambda: self.path(
                lambda share: (width / 2 + 200 * math.sin(share * 12), height - 40), 2))
            self.act("over the bar", lambda: self.path(
                lambda share: (width / 2 + (width / 2 - 20) * math.sin(share * 6), 26), 2))

    def settings(self):
        self.start("orla-settings", "look")
        for _ in range(3):
            self.act("settings scroll", lambda: self.scroll(900, 600))
        for _ in range(3):
            for place in range(5):
                self.act("settings change the page", lambda place=place: self.click(420, 300 + 36 * place), 0.5)

    def files(self):
        many = self.scene.session.home / "Documentos/Muitos"
        many.mkdir(parents=True, exist_ok=True)
        for number in range(1500):
            (many / f"Arquivo {number}.txt").write_text("x")
        self.start("orla-files", many)
        for _ in range(3):
            self.act("files scroll", lambda: self.scroll(900, 600))

    def gallery(self):
        pictures = self.scene.session.home / "Imagens"
        some = sorted(pictures.glob("*.jpg"))
        for number in range(300):
            shutil.copy(some[number % len(some)], pictures / f"Foto {number:03}.jpg")
        self.start("orla-gallery")
        for _ in range(3):
            self.act("gallery scrolls", lambda: self.scroll(900, 600, 15))

    def theme(self):
        from nested_session import change_preference
        for theme in ("dark", "light", "dark", "light"):
            def change(theme=theme):
                change_preference(self.scene.session, "Appearance", "Theme", theme)
                self.pressed = now()
            self.act("theme changes", change, 1)

    # --- What came out ---

    def shown(self):
        """When the compositor showed each frame, and how long it took to draw it."""
        result = []
        for file in self.folder.glob("kwin perf statistics *.csv"):
            for line in file.read_text().splitlines()[1:]:
                _, shown, start, end, *_ = map(int, line.split(","))
                result.append((shown / 1e6, (end - start) / 1e6))
        return sorted(result)

    def busy(self):
        """When a program was ready with a frame, and how long its interface did nothing else."""
        result = []
        prepared = re.compile(rb"^\s*([\d.]+) \S+ \[window \S+\]\[gui thread\] Frame prepared, polish=(\d+) ms, lock=(\d+) ms, "
                              rb"blockedForSync=(\d+) ms, animations=(\d+) ms")
        for log in self.logs.values():
            log.seek(0)
            result += [(float(found[1]) * 1000, sum(map(int, found.groups()[1:])))
                       for line in log if (found := prepared.match(line))]
        return sorted(result)

    def report(self):
        shown, busy = self.shown(), self.busy()
        print(f"{'action':26} {'answers':>12} {'frames':>8} {'late':>5} {'longest':>8} {'KWin':>17} {'waits':>9}")
        for name in dict.fromkeys(name for name, *_ in self.marks):
            answers, moving, late, gaps, drawing, waits = [], 0, 0, [0], [], []
            for _, began, ended, moves in (mark for mark in self.marks if mark[0] == name):
                frames = [frame for frame in shown if began < frame[0] <= ended]
                if frames and moves is not None:
                    frames = [frame for frame in frames if frame[0] <= frames[0][0] + moves]
                if frames:
                    answers.append(frames[0][0] - began)
                steps = [after[0] - before[0] for before, after in zip(frames, frames[1:])]
                steps = [step for step in steps if step < STILL]
                moving += len(steps)
                late += sum(round(step / REFRESH) - 1 for step in steps if step > 1.5 * REFRESH)
                gaps += steps
                drawing += [frame[1] for frame in frames]
                waits += [one[1] for one in busy if began < one[0] <= ended]
            print(f"{name:26} {statistics.median(answers or [0]):5.0f} {max(answers or [0]):6.0f} {moving:8} {late:5} {max(gaps):8.0f} "
                  f"{part(drawing, .5):5.1f} {part(drawing, .95):5.1f} {part(drawing, 1):5.1f} {part(waits, .95):4} {part(waits, 1):4}")


def main():
    chosen = [argument for argument in sys.argv[1:] if argument not in ("dev", "release", "sanitize")]
    size = next((argument for argument in chosen if re.fullmatch(r"\d+x\d+", argument)), "1440x900")
    actions = [argument for argument in chosen if argument != size] or [
        "launcher", "search", "quick", "calendar", "pointer_over", "windows_move", "overview", "settings", "files", "gallery", "theme"]
    with tempfile.TemporaryDirectory(prefix="orla-frames-") as folder:
        os.chdir(folder)  # KWin writes there.
        os.environ["KWIN_LOG_PERFORMANCE_DATA"] = "1"
        frames = Frames(*map(int, size.split("x")))
        try:
            for action in actions:
                getattr(frames, action)()
        finally:
            frames.close()
        print(f"{BUILD.name}, {size}")
        frames.report()
        os.chdir("/")


if __name__ == "__main__":
    main()

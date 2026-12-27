"""The files of Orla in a real session, with a home that is only of the test (specs 0025 and 0026)."""

import json
from pathlib import Path
import subprocess

from placed_windows import PlacedWindows
from shell_scene import BUILD, ROOT, wait_for
import file_samples

PROGRAM = BUILD / "bin/orla-files"
NAME = "orla-files"
WHERE = json.loads((ROOT / "tests/visual/reference/files.json").read_text())
SIZE = (920, 580)
SIDE = WHERE["pictures"]["places"]
# The first ones of a grid: four in each line, wherever it is.
TILES = [(x + width / 2, y + 40) for x, y, width, _ in (item["place"] for item in WHERE["pictures"]["items"])]


class FilesScene(PlacedWindows):
    def prepare(self, session):
        file_samples.fill(session.home, session.config)
        self.home = session.home
        self.data = Path(session.environment["XDG_DATA_HOME"])
        session.environment["HOME"] = str(session.home)

    def open_files(self, **options):
        return self.open(prepare=self.prepare, appearance={"Motion": False}, desktop={"Clock": False, "Widgets": ""}, **options)

    def complaints(self):
        # KIO also looks for a trash at the root of the system, where nobody can make one, and has no better words for a
        # copy that a person stopped.
        known = ('Creating trash for "/" failed', "An error occurred during write. The worker terminates now.")
        return [line for line in super().complaints() if not any(one in line for one in known)]

    def start(self, *arguments):
        return self.session.start("env", "LANGUAGE=pt_BR", PROGRAM, *arguments, private_home=True, stderr=self.scene.log)

    def files(self):
        return [window for window in self.scene.windows() if window["name"] == NAME]

    def show(self, folder, place=(40, 60), more=False):
        """A window with this folder, at this place of the screen."""
        before = {window["id"] for window in self.files()}
        self.start(*(["--new-window"] if more else []), str(self.home / folder))
        title = Path(folder).name or "Arquivos"
        found = wait_for(lambda: [w for w in self.files() if w["title"] == title and (not more or w["id"] not in before)], title, 20)
        window = found[0]["id"]
        self.scene.place(window, *place, *SIZE)
        self.pause(0.5)
        return window

    def corner(self, window):
        return next(w["area"][:2] for w in self.files() if w["id"] == window)

    def tile(self, window, number):
        x, y = self.corner(window)
        return x + TILES[number][0], y + TILES[number][1]

    def side(self, window, name):
        x, y = self.corner(window)
        left, top, width, height = SIDE[name]
        return x + left + width / 2, y + top + height / 2

    def carry(self, start, *points, held=(), later=()):
        """With the button down, over all of these, and let go at the last one. Some keys are down since before, and others
        since the first point."""
        self.pointer.move(*start)
        self.pause(0.1)
        for name in held:
            self.keyboard.hold(name)
        self.pointer.press()
        here = start
        for point in points:
            for step in range(1, 16):
                self.pointer.move(*(a + (b - a) * step / 15 for a, b in zip(here, point)))
                self.pause(0.015)
            here = point
            self.pause(0.25)
            for name in later if point is points[0] else ():
                self.keyboard.hold(name)
        self.pointer.release()
        self.pause(0.1)
        for name in (*held, *later):
            self.keyboard.release(name)

    def wait_for_file(self, name, exists=True):
        wait_for(lambda: (self.home / name).exists() == exists, f"{name}, {'there' if exists else 'gone'}", 10)

    def wait_for_end(self, pid):
        def ended():
            state = subprocess.run(["ps", "-o", "stat=", "-p", str(pid)], capture_output=True, text=True).stdout
            # Nobody has asked for the result of the one that this test started.
            return not state.strip() or state.startswith("Z")
        wait_for(ended, "the end of the program", 15)

    def names(self, folder):
        return sorted(entry.name for entry in (self.home / folder).iterdir())

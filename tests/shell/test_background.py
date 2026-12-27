#!/usr/bin/env python3
"""Spec 0020, R10 to R12: programs without a window. Two of them are as real ones are, with Qt and with the library that
most programs of GTK use."""

import json
import subprocess
import sys
import unittest

from quick_panel import QuickPanel
from shell_scene import BUILD, ROOT, wait_for

INVENTED = ROOT / "tests/support/background_program.py"
QT = BUILD / "tests/shell/orla-tray-program"
GTK = ROOT / "tests/support/tray_program.py"
SOUND = 6  # In the panel, by Tab: its options. What comes after them is what this is about.


class BackgroundTest(QuickPanel):
    def open(self, *arguments, **options):
        return super().open(*arguments, appearance={"Motion": False}, **options)

    def run_program(self, *command):
        output = open(self.session.home / f"output-{len(self.session.processes)}", "w+")
        self.addCleanup(output.close)
        process = self.session.start(*command, private_home=True, stdin=subprocess.PIPE, stdout=output, stderr=output)
        return process, output.name

    def names(self):
        """Those that the list of the session has."""
        answer = subprocess.run(["busctl", f"--address={self.session.bus}", "--json=short", "get-property", "org.kde.StatusNotifierWatcher",
                                 "/StatusNotifierWatcher", "org.kde.StatusNotifierWatcher", "RegisteredStatusNotifierItems"],
                                capture_output=True, text=True, timeout=10, check=True)
        return json.loads(answer.stdout)["data"]

    def check_programs(self, count):
        wait_for(lambda: len(self.names()) == count, f"{count} programs", 15)
        self.pause(0.6)

    def check_written(self, file, text):
        wait_for(lambda: text in open(file).read(), f"{text} from the program: {open(file).read()}", 5)

    def open_page(self):
        self.open_panel()
        self.go(SOUND + 1)
        self.keyboard.press("enter")
        self.pause()

    def test_real_programs(self):
        """What they show, and their menus, by the keyboard and by the pointer (R10, R11)."""
        scene = self.open()
        _, qt = self.run_program(QT)
        self.check_programs(1)
        _, gtk = self.run_program(sys.executable, GTK)
        self.check_programs(2)
        self.open_panel()
        self.capture("background-panel")
        self.go(SOUND + 1)
        self.keyboard.press("enter")
        self.pause()
        self.capture("background-page")
        # The menu of the first one, and the one inside of it.
        with_panel = len(scene.surfaces())
        self.keyboard.press("tab")
        self.keyboard.press("tab")
        self.keyboard.press("enter")
        wait_for(lambda: len(scene.surfaces()) > with_panel, "the menu", 5)
        self.pause()
        self.capture("background-menu")
        # Its first line has the focus already, and the third one leads to another menu.
        self.keyboard.press("down")
        self.keyboard.press("enter")
        self.pause(0.6)
        self.capture("background-menu-inside")
        # The way back, north and south.
        self.keyboard.press("down")
        self.keyboard.press("down")
        self.keyboard.press("enter")
        self.check_written(qt, "chosen Sul")
        self.check_closed()
        # A click on the one of GTK, which only has a menu.
        self.open_page()
        for _ in range(3):
            self.keyboard.press("tab")
        with_panel = len(scene.surfaces())
        self.keyboard.press("enter")
        wait_for(lambda: len(scene.surfaces()) > with_panel, "the menu", 5)
        self.pause()
        self.capture("background-menu-gtk")
        self.keyboard.press("escape")
        wait_for(lambda: len(scene.surfaces()) == with_panel, "only the panel", 5)
        self.pause()
        self.keyboard.press("enter")
        wait_for(lambda: len(scene.surfaces()) > with_panel, "the menu again", 5)
        self.pause()
        self.keyboard.press("down")
        self.keyboard.press("enter")
        self.check_written(gtk, "chosen Recolher")
        self.check_closed()
        self.assertEqual(self.complaints(), [])

    def test_click(self):
        """With a token for its window, and the panel leaves the way (R10)."""
        self.open()
        _, written = self.run_program(sys.executable, INVENTED, "usual")
        self.check_programs(1)
        self.open_page()
        self.capture("background-picture")
        self.keyboard.press("tab")
        self.keyboard.press("enter")
        self.check_written(written, '["Activate"')
        self.check_closed()
        token = next(json.loads(line)[1] for line in open(written) if line.startswith('["ProvideXdgActivationToken"'))
        self.assertNotEqual(token, "")
        self.assertEqual(self.complaints(), [])

    def test_programs_come_back(self):
        """After the shell falls, they announce themselves again (R10, R12)."""
        scene = self.open()
        process, _ = self.run_program(QT)
        self.check_programs(1)
        scene.kill_shell()
        self.pause(0.5)
        scene.open()
        self.check_programs(1)
        process.terminate()
        process.wait(5)
        self.check_programs(0)
        # One that shows nothing that can be believed, and one that never leaves it alone.
        for kind in ("hostile", "endless"):
            self.run_program(sys.executable, INVENTED, kind)
        self.check_programs(2)
        self.closed = len(scene.surfaces())
        self.open_page()
        self.capture("background-hostile")
        self.keyboard.press("escape")
        self.check_closed()


if __name__ == "__main__":
    unittest.main(verbosity=2)

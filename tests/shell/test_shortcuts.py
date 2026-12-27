#!/usr/bin/env python3
"""Spec 0013, R10, R11 and R13: the global shortcuts and the switcher of windows."""

import os
import signal
import subprocess
import unittest

from placed_windows import LEFT, RIGHT, PlacedWindows
from shell_scene import SANITIZED, near, wait_for


class ShortcutsTest(PlacedWindows):
    def setUp(self):
        super().setUp()
        self.assigned = lambda: "[Shortcuts]" in self.scene.preferences.read_text()

    def open_windows(self, count, **options):
        """After the shell has given the keys, which it does once in a new profile."""
        windows = super().open_windows(count, **options)
        wait_for(self.assigned, "the keys of Orla")
        self.pause(0.5)
        return windows

    def state(self, window):
        return self.session.evaluate(f"workspace.windowList().filter(w => String(w.internalId) === '{window}').map(w => "
                                     "[w.minimized, w.maximizeMode, w.desktops.map(d => d.x11DesktopNumber)])")

    def desktop(self):
        return self.session.evaluate("workspace.currentDesktop.x11DesktopNumber")

    def check_desktop(self, number):
        wait_for(lambda: self.desktop() == number, f"desktop {number}", 5)

    def check_state(self, window, *expected):
        wait_for(lambda: self.state(window) == [list(expected)], f"{expected}, not {self.state(window)}", 5)

    def check_offer(self, wanted):
        """It is as large as the monitor, in the layer of the bar and the dock."""
        wait_for(lambda: any(w["layer"] == 3 and near(w["area"][2:], self.size) for w in self.scene.surfaces()) == wanted,
                 "the offer" if wanted else "no offer", 5)
        self.pause()

    def test_window_keys(self):
        other, window = self.open_windows(2)
        press = self.keyboard.press
        press("meta", "left")
        self.check_area(window, self.zone("ilhas", LEFT))
        # The offer of the other window has the keyboard now, but these keys are still for the one that was placed.
        self.check_offer(True)
        press("meta", "right")
        self.check_area(window, self.zone("ilhas", RIGHT))
        self.check_offer(True)
        press("meta", "down")
        wait_for(lambda: near(self.area(window)[2:], [500, 300]), "the size of before", 5)
        self.check_offer(False)
        self.check_active(window)
        press("meta", "left")
        self.check_offer(True)
        press("meta", "up")
        self.check_state(window, False, 3, [1])
        self.check_offer(False)
        self.check_active(window)
        press("meta", "down")
        self.check_state(window, False, 0, [1])
        wait_for(lambda: near(self.area(window)[2:], [500, 300]), "the size of before", 5)
        press("meta", "down")
        self.check_state(window, True, 0, [1])
        self.check_active(other)
        press("meta", "m")
        self.check_state(other, True, 0, [1])
        for one in (other, window):
            self.scene.in_window(one, "w.minimized = false; workspace.activeWindow = w")
        self.pause()
        press("meta", "g")
        self.check_area(other, self.zone("ilhas", LEFT))
        self.check_area(window, self.zone("ilhas", RIGHT))
        # A dark terminal, or the sand of the wallpaper.
        for shown in (False, True):
            press("meta", "d")
            wait_for(lambda: (sum(self.capture("shortcuts-desktop").mean(900, 400, 300, 200)) < 250) == shown, "the change", 5)
            # The bar stays, and its menus do not bring the windows back.
            self.assertGreater(sum(self.capture("shortcuts-desktop").mean(20, 20, 60, 10)), 300)
        self.scene.in_window(window, "workspace.activeWindow = w")
        # Another surface of the shell is not a reason to move the window behind it.
        area = self.area(window)
        press("meta")
        self.pause(0.6)
        press("meta", "up")
        self.pause(0.5)
        press("escape")
        self.pause()
        self.assertEqual(self.area(window), area)
        self.check_active(window)
        press("meta", "x")
        self.scene.wait_for_applications(1)
        self.check_active(other)
        press("alt", "f4")
        self.scene.wait_for_applications(0)
        self.assertEqual(self.complaints(), [])

    def test_desktop_keys(self):
        window, = self.open_windows(1)
        press = self.keyboard.press
        for keys, desktop in ((("pagedown",), 2), (("pagedown",), 2), (("pageup",), 1), (("pageup",), 1), (("2",), 2), (("1",), 1)):
            press("meta", *keys)
            self.pause(0.4)
            self.assertEqual(self.desktop(), desktop, keys)
        self.scene.in_window(window, "workspace.activeWindow = w")
        self.pause()
        for keys, desktop in ((("pagedown",), 2), (("pageup",), 1), (("2",), 2), (("1",), 1), (("5",), 1)):
            press("meta", "shift", *keys)
            self.pause(0.4)
            self.assertEqual(self.desktop(), desktop, keys)
            self.assertEqual(self.state(window), [[False, 0, [desktop]]])
            self.assertEqual(self.scene.active(), window)
        press("meta", "shift", "n")
        self.check_desktop(3)
        press("meta", "1")
        self.check_desktop(1)
        press("meta", "3")
        self.check_desktop(3)
        self.assertEqual(self.complaints(), [])

    def test_shell_keys(self):
        """The menu of applications and the terminal, with another window in use and with none."""
        def menu_is_open():
            return self.session.evaluate("workspace.windowList().filter(w => w.resourceClass === 'orla-shell' && w.active).length") == 1

        window, = self.open_windows(1)
        for keys in (("meta",), ("meta", "k")):
            with self.subTest(keys=keys):
                self.keyboard.press(*keys)
                wait_for(menu_is_open, "the menu of applications", 5)
                self.pause()
                self.keyboard.press(*keys)
                wait_for(lambda: not menu_is_open(), "no menu of applications", 5)
                self.pause()
        # Not with a click in between, nor together with another key.
        self.keyboard.hold("meta")
        self.pointer.click(600, 400)
        self.keyboard.release("meta")
        self.pause()
        self.assertFalse(menu_is_open())
        self.check_active(window)
        self.keyboard.press("meta", "t")
        windows = self.scene.wait_for_applications(2)
        new = next(w["id"] for w in windows if w["id"] != window)
        self.check_active(new)
        self.assertEqual(self.complaints(), [])

    def test_no_key_has_two_owners(self):
        self.open_windows(1)
        wait_for(lambda: self.registry().get("orla-shell: terminal") == ["Meta+T"], "the stored keys")
        registry = self.registry()
        owners = {}
        for action, keys in registry.items():
            for key in keys:
                owners.setdefault(key, []).append(action)
        self.assertEqual({key: actions for key, actions in owners.items() if len(actions) > 1}, {})
        # Ctrl with one more key belongs to the applications.
        self.assertEqual([key for key in owners if key.startswith("Ctrl+") and "+" not in key[5:]], [])
        for action, keys in {"kwin: view_zoom_in": {"Meta+Ctrl+=", "Meta+Ctrl++"}, "kwin: view_zoom_out": {"Meta+Ctrl+-"},
                             "kwin: view_actual_size": {"Meta+Ctrl+0"}, "kwin: Overview": set(), "kwin: Edit Tiles": set(),
                             "kwin: Window Quick Tile Left": set(), "kwin: Window Maximize": set()}.items():
            self.assertEqual(set(registry[action]), keys, action)
        self.assertEqual(owners["Meta+="], ["orla-shell: volUp"])
        self.assertEqual(self.complaints(), [])

    def test_ctrl_keys_reach_the_application(self):
        """Those that KWin would take by itself, which a terminal writes down."""
        self.open_windows(0)
        output = self.session.home / "keys"
        reader = self.session.home / "reader.py"
        reader.write_text("import os, sys, tty\ntty.setraw(0)\n"
                          f"with open({str(output)!r}, 'wb', 0) as file:\n"
                          "    while True:\n        file.write(os.read(0, 64))\n")
        self.start_application("alacritty", "-e", "python3", "-I", str(reader))
        self.pause(0.5)
        for number in (1, 2, 3, 4, 7, 9, 10):
            self.keyboard.press("ctrl", f"f{number}")
        expected = b"\x1b[1;5P\x1b[1;5Q\x1b[1;5R\x1b[1;5S\x1b[18;5~\x1b[20;5~\x1b[21;5~"
        wait_for(lambda: output.read_bytes() == expected, f"the keys, not {output.read_bytes()}", 5)
        self.assertEqual(self.desktop(), 1)

    def test_next_session(self):
        """Six desktops, because Shift with 6 is a dead key on the keyboard of Brazil."""
        self.open_windows(1, profile=f"test-{os.getpid()}")
        self.set_key("Window Minimize", ord("J"))
        for number in range(3, 7):
            self.keyboard.press("meta", "shift", "n")
            self.check_desktop(number)
        wait_for(lambda: self.registry().get("kwin: Window Minimize") == ["Meta+J"], "the stored keys")
        before = self.registry()
        self.open_again()
        window = self.start_application()
        self.pause(1)
        self.assertEqual(self.desktop(), 1)
        self.keyboard.press("meta", "shift", "6")
        self.check_desktop(6)
        self.check_state(window, False, 0, [6])
        self.keyboard.press("meta", "shift", "2")
        self.check_desktop(2)
        self.keyboard.press("meta", "m")
        self.keyboard.press("meta", "left")
        self.check_area(window, self.zone("ilhas", LEFT))
        self.keyboard.press("meta", "j")
        self.check_state(window, True, 0, [2])
        self.assertEqual(self.registry(), before)
        self.assertEqual(self.complaints(), [])

    def set_key(self, action, letter):
        """As the person does, with Meta."""
        subprocess.run(["busctl", f"--address={self.session.bus}", "call", "org.kde.kglobalaccel", "/kglobalaccel",
                        "org.kde.KGlobalAccel", "setForeignShortcut", "asai", "4", "kwin", action, "", "",
                        "1", str(0x10000000 + letter)], check=True, capture_output=True, timeout=10)

    def test_shell_that_comes_back(self):
        """Its keys do nothing while it is gone, and those of the windows go on. The person's own keys stay."""
        window, = self.open_windows(1, supervised=True)
        self.set_key("Window Minimize", ord("J"))
        os.kill(self.scene.process.pid, signal.SIGSTOP)
        try:
            self.scene.kill_shell()
            self.pause(0.5)
            self.keyboard.press("meta", "t")
            self.keyboard.press("meta", "left")
            self.check_area(window, [8, 8, 708, 884], "its place, without a bar", 60)
        finally:
            os.kill(self.scene.process.pid, signal.SIGCONT)
        self.scene.wait_for_surfaces()
        self.check_area(window, self.zone("ilhas", LEFT))
        self.pause(1)
        self.assertEqual(len(self.scene.applications()), 1)
        self.keyboard.press("meta", "m")
        self.pause(0.5)
        self.check_state(window, False, 0, [1])
        self.keyboard.press("meta", "j")
        self.check_state(window, True, 0, [1])
        self.keyboard.press("meta", "t")
        self.scene.wait_for_applications(2)

    @unittest.skipIf(SANITIZED, "KWin cannot load the modules of this build")
    def test_switcher(self):
        first, second, third = self.open_windows(3)
        keyboard = self.keyboard
        self.scene.in_window(first, "workspace.activeWindow = w")
        self.scene.in_window(second, "w.minimized = true")
        self.pause()
        before = self.capture("shortcuts-before")
        # The last used first: first, third, second.
        for keys, steps, back, expected in ((("meta", "w"), 1, 0, third), (("alt", "tab"), 1, 0, first),
                                            (("meta", "w"), 2, 0, second), (("meta", "w"), 2, 1, first), (("alt", "tab"), 0, 1, third)):
            with self.subTest(keys=keys, steps=steps, back=back):
                keyboard.hold(keys[0])
                for _ in range(steps):
                    keyboard.press(keys[1])
                    self.pause(0.2)
                if back:
                    keyboard.hold("shift")
                    for _ in range(back):
                        keyboard.press(keys[1])
                    keyboard.release("shift")
                self.pause(0.3)
                shown = self.capture("shortcuts-switcher")
                self.assertNotEqual(shown.pixel(620, 414), before.pixel(620, 414))
                keyboard.release(keys[0])
                self.check_active(expected)
                self.pause()
        # Escape changes nothing.
        keyboard.hold("meta")
        keyboard.press("w")
        self.pause()
        keyboard.press("escape")
        keyboard.release("meta")
        self.pause()
        self.check_active(third)
        self.assertEqual(self.complaints(), [])


if __name__ == "__main__":
    unittest.main()

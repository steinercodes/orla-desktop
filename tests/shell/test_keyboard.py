"""Spec 0012, R13: everything of the shell without a pointer, and where the keyboard goes after that."""

import re
import subprocess
import unittest

from shell_scene import BUILD, ShellTest, near, wait_for

# Those of the build under test, which can be older than the sources.
SECTIONS = BUILD / "qml/Orla/SettingsApp/Sections.qml"


class KeyboardTest(ShellTest):
    def press(self, *keys, times=1):
        for _ in range(times):
            self.keyboard.press(*keys)

    def call(self, command):
        self.scene.command(command)
        self.pause(0.4)

    def check_typing(self, window, text):
        """What is typed reaches the application again."""
        self.check_active(window)
        written = self.session.home / f"typed-{text}"
        self.keyboard.type(f"touch typed-{text}")
        self.press("enter")
        wait_for(written.exists, f"the text in the application, for {text}")

    def test_bar_and_menus(self):
        scene = self.open()
        window = self.start_application("alacritty", "-e", "sh")
        self.pause(0.5)
        self.call("FocusBar")
        self.press("escape")
        self.check_typing(window, "after-the-bar")
        # From the Orla button, past the application and the places, to "Window", and there the second line: "Maximize".
        self.call("FocusBar")
        self.press("right", times=3)
        self.press("enter")
        self.pause()
        self.press("down")
        self.press("enter")
        wait_for(lambda: near(scene.applications()[0]["area"], self.reference()["area"]), "the maximized window")
        self.check_typing(window, "after-a-menu")
        # Escape closes only the menu, and once more leaves the bar.
        self.call("FocusBar")
        self.press("enter")
        self.pause()
        self.press("escape")
        self.pause()
        self.press("escape")
        self.check_typing(window, "after-escape")
        # From the end: the session, the quick settings, the overview, and before it the other desktop.
        self.call("FocusBar")
        self.press("left", times=4)
        self.press("enter")
        wait_for(lambda: self.session.evaluate("workspace.desktops.indexOf(workspace.currentDesktop)") == 1,
                 "the second desktop")
        self.assertEqual(self.complaints(), [])

    def restart(self):
        scene = self.scene
        scene.process.terminate()
        scene.process.wait(5)
        wait_for(lambda: not scene.surfaces(), "the end of the shell")
        scene.open(wait=False)

    def test_windows_prepare_unnoticed(self):
        """Those that open on demand show once after the start, with nothing to see. Meanwhile the person goes on."""
        scene = self.open()
        window = self.start_application("alacritty", "-e", "sh")
        self.pause(0.5)
        self.restart()
        others, shown = set(), set()
        while not scene.is_prepared():
            for one in scene.windows():
                shown |= {one["id"]}
                others |= {one["name"]} if one["active"] and one["id"] != window else set()
        self.assertEqual(others, set())
        # The test has seen some of them.
        self.assertGreater(len(shown - {one["id"] for one in scene.windows()}), 0)
        self.check_typing(window, "after-the-start")
        self.assertEqual(self.complaints(), [])

    def test_menu_opens_while_windows_prepare(self):
        scene = self.open()
        window = self.start_application("alacritty", "-e", "sh")
        self.pause(0.5)
        closed = len(scene.surfaces())
        self.restart()

        def opened():
            try:
                scene.command("ToggleLauncher")
            except subprocess.CalledProcessError:
                return False
            return True
        wait_for(opened, "the shell")
        self.assertFalse(scene.is_prepared())
        scene.wait_for_surfaces()
        self.assertEqual(len(scene.surfaces()), closed + 1)
        wait_for(lambda: any(one["active"] and one["layer"] == 9 for one in scene.surfaces()), "the menu with the keyboard")
        self.press("escape")
        wait_for(lambda: len(scene.surfaces()) == closed, "no menu of applications")
        self.check_typing(window, "after-the-menu")
        self.assertEqual(self.complaints(), [])

    def test_dock(self):
        scene = self.open()
        self.call("FocusDock")
        self.press("right", times=2)
        self.press("enter")
        window = scene.wait_for_applications(1)[0]["id"]
        self.check_active(window)
        self.call("FocusDock")
        self.press("escape")
        self.check_active(window)
        # Its menu with the menu key. The third line is after the window and a line: "New window".
        self.call("FocusDock")
        self.press("right", times=2)
        self.press("menu")
        self.pause()
        self.press("down")
        self.press("enter")
        second = next(w["id"] for w in scene.wait_for_applications(2) if w["id"] != window)
        self.check_active(second)
        # The last line closes both.
        self.call("FocusDock")
        self.press("right", times=2)
        self.press("menu")
        self.pause()
        self.press("end")
        self.press("enter")
        scene.wait_for_applications(0)
        self.assertEqual(self.complaints(), [])

    def test_menu_of_applications(self):
        scene = self.open()
        window = self.start_application("alacritty", "-e", "sh")
        closed = len(scene.surfaces())
        self.call("ToggleLauncher")
        self.keyboard.type("no such thing")
        self.capture("nothing-found")
        self.press("enter")
        self.assertEqual(len(scene.surfaces()), closed + 1)
        self.press("escape")
        wait_for(lambda: len(scene.surfaces()) == closed, "no menu of applications")
        self.check_typing(window, "after-the-launcher")
        # The favorites are the first row: the browser and the terminal.
        self.call("ToggleLauncher")
        self.press("down")
        self.press("right")
        self.press("enter")
        scene.wait_for_applications(2)
        wait_for(lambda: len(scene.surfaces()) == closed, "no menu of applications")
        self.assertNotEqual(scene.active(), window)
        self.assertEqual(self.complaints(), [])

    def test_styles(self):
        """From the menu of the empty desktop to the cards of the settings, which are the first thing after the list."""
        def prepare(session):
            (session.home / "Desktop").mkdir()

        scene = self.open(prepare=prepare)
        self.press("menu")
        self.pause()
        self.press("up", times=3)  # After it, there are only the wallpaper and a new desktop.
        self.press("enter")
        wait_for(lambda: any(w["name"] == "orla-settings" and w["active"] for w in scene.windows()), "the settings")
        self.pause(0.6)
        self.keyboard.press("ctrl", "f")
        # The clear button of the search, and then every section.
        self.press("tab", times=1 + len(re.findall(r"property Section \w+:", SECTIONS.read_text())))
        for keys, style in ((["right"], "horizonte"), (["down"], "cais"), (["left"], "farol"), (["up"], "ilhas")):
            self.press(*keys)
            self.press("enter")
            wait_for(lambda: near(scene.work_area(), self.reference(style)["area"]), style)
        self.assertEqual(self.complaints(), [])


if __name__ == "__main__":
    unittest.main(verbosity=2)

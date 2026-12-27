"""Spec 0012, R9 to R11: a shell that is killed, damaged preferences, and glass that goes away."""

import configparser
import os
from pathlib import Path
import random
import signal
import time
import unittest

from shell_scene import BUILD, RIGHT_BUTTON, STYLES, SUPERVISOR, ShellTest, near, preferences, style_values, text, wait_for

FRAME = (230, 238, 238)  # --frame of the light theme.
ISLAND = (690, 10, 60, 4)  # Of the bar of Ilhas, above its text.


def stored(path):
    parser = configparser.ConfigParser(interpolation=None)
    parser.optionxform = str
    parser.read_string(path.read_text())
    return parser


class FailuresTest(ShellTest):
    def test_killed_shell(self):
        """The applications stay, and it returns with the same style and the same windows."""
        scene = self.open(style="estibordo", supervised=True)
        first, second = self.start_application(), self.start_application()
        applications = {window["id"]: window["pid"] for window in scene.applications()}
        expected = self.reference("estibordo")["area"]
        wait_for(lambda: near(scene.work_area(), expected), "the work area")
        before = scene.kill_shell()
        wait_for(lambda: scene.shell_pid() not in (None, before), "another shell")
        scene.wait_for_surfaces()
        wait_for(lambda: near(scene.work_area(), expected), "the same work area")
        self.assertEqual({window["id"]: window["pid"] for window in scene.applications()}, applications)
        self.pause(0.5)
        # The dock knows both windows: a click goes from one to the other.
        self.check_active(second)
        self.click_dock(2, style="estibordo")
        self.check_active(first)
        self.assertNotIn("--safe", Path(f"/proc/{scene.shell_pid()}/cmdline").read_text())

    def test_closed_window_of_the_session(self):
        """Without the compositor there is nowhere to open the shell again: everything ends, and nothing fails on the way."""
        # Otherwise the journal has the text, and not the file.
        scene = self.open(supervised=True, loaded={"QT_FORCE_STDERR_LOGGING": "1"})
        os.kill(scene.session.kwin, signal.SIGTERM)  # As the button that closes its window.
        self.assertEqual(scene.process.wait(10), 0)
        said = self.log_path.read_text(errors="replace")
        self.assertIn("The compositor is gone", said)
        self.assertNotIn("Opening it again", said)
        self.assertNotIn("Could not load the Qt platform plugin", said)

    def test_repeated_failures(self):
        """The third failure in a row opens the safe mode: default preferences, without glass, and nothing is stored."""
        scene = self.open(style="estibordo", supervised=True)
        window = self.start_application()
        written = scene.preferences.read_bytes()
        for _ in range(3):
            before = scene.kill_shell()
            wait_for(lambda: scene.shell_pid() not in (None, before), "another shell")
            scene.wait_for_surfaces()
        self.assertIn("--safe", Path(f"/proc/{scene.shell_pid()}/cmdline").read_text().split("\0"))
        wait_for(lambda: near(scene.work_area(), self.reference("ilhas")["area"]), "the default style")
        self.assertEqual(self.capture("safe-mode").crop(*ISLAND).pixel(0, 0), FRAME)
        # A change is possible, but only for now. The second line of the menu of the bar puts it at the bottom.
        self.pointer.click(12, 10, button=RIGHT_BUTTON)
        self.pause()
        self.keyboard.press("down")
        self.keyboard.press("down")
        self.keyboard.press("enter")
        wait_for(lambda: scene.work_area()[1] == 8, "the bar at the bottom")
        self.assertEqual(scene.preferences.read_bytes(), written)
        # The menu of Orla goes back to the normal mode: the line above the last one.
        scene.command("FocusBar")
        self.pause()
        self.keyboard.press("space")
        self.pause()
        self.keyboard.press("end")
        self.keyboard.press("up")
        before = scene.shell_pid()
        self.keyboard.press("enter")
        wait_for(lambda: scene.shell_pid() not in (None, before), "the normal mode")
        wait_for(lambda: near(scene.work_area(), self.reference("estibordo")["area"]), "the chosen style")
        self.assertEqual([w["id"] for w in scene.applications()], [window])
        self.assertEqual(scene.preferences.read_bytes(), written)

    def test_shell_that_does_not_open(self):
        """After six failures the person is asked, over the applications, which stay open (spec 0035)."""
        scene = self.open(style="estibordo", supervised=True)
        window = self.start_application()
        for number in range(6):
            before = scene.kill_shell()
            if number < 5:
                wait_for(lambda: scene.shell_pid() not in (None, before), "another shell")
        question = wait_for(lambda: next((w for w in scene.applications() if w["title"] == "O Orla não abriu"), None),
                            "the question")
        self.check_active(question["id"])
        self.pause(0.6)
        self.assertIsNone(scene.shell_pid())
        self.capture("recovery")
        self.keyboard.press("enter")
        wait_for(scene.shell_pid, "the shell")
        scene.wait_for_surfaces()
        self.assertNotIn("--safe", Path(f"/proc/{scene.shell_pid()}/cmdline").read_text())
        self.assertEqual([w["id"] for w in scene.applications()], [window])

    def test_missing_library(self):
        """The same question, with the reason and by the keyboard."""
        scene = self.open()
        recovery = scene.session.start(SUPERVISOR.parent / "orla-recovery", "libical.so.4.0", "libicuuc.so.78", private_home=True)
        question = wait_for(lambda: next((w for w in scene.applications() if w["title"] == "O Orla não abriu"), None),
                            "the question")
        self.check_active(question["id"])
        self.pause(0.6)
        self.capture("recovery-library")
        self.keyboard.press("tab")
        self.keyboard.press("tab")
        self.capture("recovery-focus")
        self.assertIsNone(recovery.poll())

    def test_killed_while_storing(self):
        """The settings are killed. The file has the old or the new preferences, never a part of them, and they can be
        changed again after that."""
        scene = self.open(appearance={"Motion": False})
        random.seed(12)
        names = list(STYLES)
        style, survived = "ilhas", 0
        for _ in range(8):
            settings = self.session.start(BUILD / "bin/orla-settings", "style", private_home=True, stderr=scene.log)
            wait_for(lambda: any(w["active"] for w in scene.windows() if w["name"] == "orla-settings"), "the settings")
            self.pause(0.5)
            chosen = random.choice([name for name in names if name != style])
            # After the list of sections, the first card.
            self.keyboard.press("ctrl", "f")
            for key in ["tab"] * 14 + ["right"] * names.index(chosen):
                self.keyboard.press(key)
            self.keyboard._send(10, b"\x1c\0\0\0\x01\0\0\0")  # Presses Enter, without the pause after it.
            self.keyboard._send(10, b"\x1c\0\0\0\0\0\0\0")
            time.sleep(random.uniform(0, 0.012))
            settings.kill()
            settings.wait(5)
            found = {key: stored(scene.preferences)["Desktop"][key] for key in style_values(style)}
            possible = {name: {key: text(value) for key, value in style_values(name).items()} for name in (style, chosen)}
            self.assertIn(found, possible.values())
            survived += found == possible[style]
            style = style if found == possible[style] else chosen
            leftover = [path.name for path in scene.preferences.parent.glob("orlarc*") if path.name != "orlarc"]
        # What is in the file is a whole style, for the next session too.
        scene.process.kill()
        scene.process.wait(5)
        scene.open()
        wait_for(lambda: near(scene.work_area(), self.reference(style)["area"]), f"the style {style}")
        print(f"killed before the change: {survived} of 8; left in the last one: {leftover}", flush=True)
        self.assertEqual(self.complaints(), [])

    def test_damaged_preferences(self):
        """Each wrong value becomes the default one, and the others stay."""
        scene = self.open(written=b"[Desktop\nBarPosition=left\n[Desktop]\nWelcomed=true\nDockPosition=left\nDockSize=9999\nGap=\xff\xfe\n"
                                  b"DockStyle=\nDockAlignment=edge\n\0\0\0[Appearance]\nScheme=neither\nGlass=-3\n")
        x, y, width, height = scene.work_area()
        # The default style with its dock on the left.
        self.assertTrue(near((y, x + width, y + height), (51, 1432, 892)), scene.work_area())
        self.assertGreater(x, 60)

    def test_glass_goes_away(self):
        """Without the blur of KWin everything becomes solid at once, and the glass returns with it."""
        scene = self.open()
        glass = self.capture("glass").crop(*ISLAND).data
        solid = bytes(FRAME) * (ISLAND[2] * ISLAND[3])
        self.assertNotEqual(glass, solid)
        effects = ("/Effects", "org.kde.kwin.Effects")
        self.session.call(*effects, "unloadEffect", "s", "blur")
        wait_for(lambda: self.capture("no-glass").crop(*ISLAND).data == solid, "a solid bar")
        self.session.call(*effects, "loadEffect", "s", "blur")
        wait_for(lambda: self.capture("glass-again").crop(*ISLAND).data == glass, "the same glass as before")
        for name, wanted, usual in (("HighContrast", True, False), ("Glass", 0, 62)):
            with self.subTest(name=name):
                scene.change("Appearance", **{name: wanted})
                wait_for(lambda: self.capture(name).crop(*ISLAND).data != glass, "a change")
                picture = self.capture(name).crop(*ISLAND)
                self.assertEqual(len({picture.pixel(x, y) for x in range(ISLAND[2]) for y in range(ISLAND[3])}), 1)
                scene.change("Appearance", **{name: usual})
                wait_for(lambda: self.capture("glass-again").crop(*ISLAND).data == glass, "the same glass as before")
        self.assertEqual(self.complaints(), [])


if __name__ == "__main__":
    unittest.main(verbosity=2)

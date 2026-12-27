"""Spec 0040: the welcome, which guides a person through the first choices, and that only comes back when they ask."""

import unittest

from quick_panel import OVERLAY, QuickPanel
from shell_scene import RIGHT_BUTTON, wait_for
import kscreen
from listener import Listener

FIRST = {"Welcomed": False}
STILL = {"Motion": False}
# At 1440x900: the dark theme, the color "Coral", the style "Horizonte" and the wallpaper "Dunas".
DARK, CORAL, HORIZON, DUNES = (720, 420), (906, 566), (720, 320), (560, 590)


class WelcomeTest(QuickPanel):
    def open(self, *arguments, **options):
        # In Portuguese, which is what a person sees.
        return super().open(*arguments, **{"loaded": {"LANGUAGE": "pt_BR"}, "services": False} | options)

    def places(self):
        """The monitors with something of the shell over everything."""
        return [one["output"] for one in self.scene.surfaces() if one["layer"] == OVERLAY and one["area"][2:] == list(self.size)]

    def is_there(self):
        return bool(self.places())

    def check_there(self, there=True):
        wait_for(lambda: self.is_there() == there, "the welcome" if there else "its end", 10)

    def preference(self, name):
        found = [line.split("=", 1)[1] for line in self.scene.preferences.read_text().splitlines() if line.startswith(f"{name}=")]
        return found[0] if found else ""

    def check_preference(self, name, value):
        wait_for(lambda: self.preference(name) == value, f"{name} as {value}, not {self.preference(name)}", 5)

    def go_on(self):
        self.keyboard.press("enter")
        self.pause()

    def go_on_from(self, line):
        """What was clicked has the keyboard now."""
        self.pointer.click(1073, line)
        self.pointer.move(5, 895)
        self.pause()

    def test_first_session(self):
        """Each choice is used at once, and the next session does not ask again (R1, R3, R4)."""
        self.open(profile="test-welcome", desktop=FIRST, appearance=STILL)
        self.check_there()
        self.pause(1)
        self.capture("welcome-hello")
        self.go_on()
        self.capture("welcome-face")
        self.go_on()
        self.pointer.click(*DARK)
        self.check_preference("Theme", "dark")
        self.pointer.click(*CORAL)
        self.check_preference("Accent", "coral")
        self.capture("welcome-colors")
        self.go_on_from(638)
        self.pointer.click(*HORIZON)
        self.check_preference("BarStyle", "full")
        self.capture("welcome-styles")
        self.go_on_from(723)
        self.pointer.click(*DUNES)
        self.check_preference("Wallpaper", "dunas")
        self.capture("welcome-wallpapers")
        self.go_on_from(704)
        self.capture("welcome-comfort")
        self.go_on()
        self.capture("welcome-moves")
        self.assertNotEqual(self.preference("Welcomed"), "true")
        self.go_on()
        self.capture("welcome-ready")
        self.go_on()
        self.check_there(False)
        self.check_preference("Welcomed", "true")
        self.capture("welcome-gone")
        self.assertEqual(self.complaints(), [])

        self.open_again()
        self.pause(1.5)
        self.assertFalse(self.is_there())
        self.assertEqual(self.preference("Theme"), "dark")
        self.assertEqual(self.complaints(), [])

    def test_moves_are_tried(self):
        """The keys of the session mark what they do, and open nothing over the welcome (R5)."""
        self.open(desktop=FIRST, appearance=STILL)
        self.check_there()
        for _ in range(6):
            self.go_on()
        count = len(self.scene.surfaces())
        # Of each one, the corner that has the mark after it.
        for number, act in enumerate((lambda: self.keyboard.press("meta"),
                                      lambda: self.pointer.drag((600, 420), (705, 425)),
                                      lambda: self.keyboard.press("meta", "q"),
                                      lambda: self.pointer.click(1000, 420, button=RIGHT_BUTTON))):
            corner = (324 + 202 * number + 150, 340, 40, 30)
            before = self.capture("welcome-moves-before")
            act()
            self.pointer.move(5, 895)
            self.pause()
            after = self.capture("welcome-moves-after")
            self.assertFalse(after.crop(*corner).same_as(before.crop(*corner)), f"move {number}")
        self.assertEqual(len(self.scene.surfaces()), count)
        self.go_on()
        self.go_on()
        self.check_there(False)
        # And now they do it.
        count = len(self.scene.surfaces())
        self.keyboard.press("meta")
        wait_for(lambda: len(self.scene.surfaces()) > count, "the menu of applications", 5)
        self.assertEqual(self.complaints(), [])

    def test_refused_and_asked_for(self):
        """"Agora não" is an answer too, and the desktop can be used before the tide is out (R2, R6)."""
        self.open(desktop=FIRST)
        self.check_there()
        self.pause(1)
        self.keyboard.press("escape")
        self.pause()
        self.assertTrue(self.is_there())
        self.keyboard.press("tab")
        self.keyboard.press("enter")
        self.check_preference("Welcomed", "true")
        self.check_there(False)
        window = self.start_application()
        # It covers the desktop that is in use, and gives it back.
        self.scene.command("ShowWelcome")
        self.check_there()
        self.pause(3)
        self.keyboard.press("enter")
        self.pause(1)
        self.pointer.click(1374, 48)
        self.check_there(False)
        self.check_active(window)
        self.assertEqual(self.complaints(), [])

    def test_safe_mode(self):
        """It keeps nothing, so it asks nothing."""
        self.open(desktop=FIRST, arguments=("--safe",))
        self.pause(1.5)
        self.assertFalse(self.is_there())

    def test_monitor_that_goes_away(self):
        """It goes on in the other one, in the same step."""
        self.open(outputs=2, desktop=FIRST, appearance=STILL)
        self.check_there()
        self.go_on()
        [place] = self.places()
        kscreen.configure(self.session, f"output.{place}.disable")
        wait_for(lambda: self.places() not in ([], [place]), "the other monitor", 10)
        self.pause(1)
        self.keyboard.press("escape")
        self.pause()
        self.capture("welcome-other-monitor")
        self.keyboard.press("tab")
        self.keyboard.press("enter")
        self.check_there(False)
        self.assertEqual(self.complaints(), [])

    def heard(self, act):
        listener = Listener(self.session.environment)
        self.pause(0.5)
        act()
        self.pause(2)
        return listener.stop()

    def test_sounds(self):
        """Spec 0046: each one can be heard there, and all of them can be turned off."""
        self.open(desktop=FIRST, appearance=STILL, services=True)
        self.check_there()
        for _ in range(6):
            self.go_on()
        self.pause(1)
        self.capture("welcome-sounds")
        notice, enter, connects = (400, 480), (780, 480), (840, 524)
        self.assertEqual(self.heard(lambda: self.pointer.click(*notice)), ["notice"])
        self.assertEqual(self.heard(lambda: self.pointer.click(*enter)), ["enter"])
        self.assertEqual(self.heard(lambda: self.pointer.click(*connects)), ["link", "unlink"])
        self.pointer.click(1079, 363)
        self.check_preference("Effects", "false")
        # What is chosen is for the desktop. Here they can still be heard.
        self.assertEqual(self.heard(lambda: self.pointer.click(*notice)), ["notice"])
        self.assertEqual(self.heard(lambda: self.keyboard.press("volumeup")), [])
        self.assertEqual(self.complaints(), [])

    def test_network(self):
        """Without a cable there is one step more, and its question is over the welcome (R7)."""
        self.open(desktop=FIRST, appearance=STILL, services=True, system=("network",))
        self.check_there()
        for _ in range(7):
            self.go_on()
        self.pause(1)
        self.capture("welcome-network")
        self.assertEqual(self.complaints(), [])


if __name__ == "__main__":
    unittest.main()

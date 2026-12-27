#!/usr/bin/env python3
"""Spec 0016, R2, R3, R5, R6, R8, R9, R11 and R12: the quick panel, the meter and the keys, with a sound server and a
system bus that only exist for the test."""

import os
import subprocess
import sys
import time
import unittest

from quick_panel import QuickPanel
from shell_scene import REFERENCE, ROOT, STYLES, near, wait_for
from listener import Listener
import kscreen

FAKE_PLAYER = ROOT / "tests/support/fake_player.py"
# In the panel, by Tab. Without a monitor that can change its brightness.
DARK, QUIET, NIGHT, STYLE, MUTE, VOLUME, SOUND = range(7)
STEP = 5


class QuickTest(QuickPanel):
    WARM = 4475  # With the warmth that Orla has at first.

    def night(self):
        """What KWin does with the colors of the monitors. It takes a few seconds from one to the other."""
        return int(subprocess.run(["busctl", f"--address={self.session.bus}", "get-property", "org.kde.KWin",
                                   "/org/kde/KWin/NightLight", "org.kde.KWin.NightLight", "currentTemperature"],
                                  capture_output=True, text=True, check=True, timeout=10).stdout.split()[1])

    def check_night(self, expected):
        wait_for(lambda: self.night() == expected, f"{expected} K", 15)

    def test_panel_opens_and_closes(self):
        self.open()
        window = self.start_application()
        self.open_panel()
        self.capture("quick-panel")
        self.assertIsNone(self.scene.active())
        # The same button, Escape and a press anywhere else close it, and the window gets the keyboard back.
        self.pointer.click(*self.button())
        self.check_closed()
        self.check_active(window)
        self.open_panel()
        self.keyboard.press("escape")
        self.check_closed()
        self.check_active(window)
        self.open_panel()
        self.pointer.click(300, 700)
        self.check_closed()
        # A press between two controls does not.
        self.open_panel()
        x, y, width, _ = REFERENCE["quick"]["panel"][0]
        self.pointer.click(x + width / 2, y + 5)
        self.pause(0.5)
        self.assertTrue(self.is_open())
        # The overview takes its place.
        self.scene.command("ToggleOverview")
        self.pause(1)
        self.scene.command("ToggleOverview")
        self.pause(1)
        self.check_closed()
        self.assertEqual(self.complaints(), [])

    def test_panel_in_each_style(self):
        """Open on its button, it covers what was there."""
        self.open()
        for style in STYLES:
            with self.subTest(style=style):
                self.scene.set_style(style)
                wait_for(lambda: near(self.scene.work_area(), self.reference(style)["area"]), "the work area of the style")
                self.pause(0.5)
                self.closed = len(self.scene.surfaces())
                self.open_panel(style)
                self.capture(f"quick-{style}")
                self.keyboard.press("escape")
                self.check_closed()
        self.assertEqual(self.complaints(), [])

    def test_volume_by_keyboard(self):
        self.open()
        self.open_panel()
        self.go(VOLUME)
        self.keyboard.press("right")
        wait_for(lambda: self.volume() > 50, "a higher volume", 5)
        higher = self.volume()
        self.keyboard.press("left")
        self.check_volume(50)
        self.assertLessEqual(higher, 55)
        # Before it, the button for no sound at all.
        self.keyboard.hold("shift")
        self.keyboard.press("tab")
        self.keyboard.release("shift")
        self.keyboard.press("space")
        wait_for(self.muted, "no sound", 5)
        self.assertEqual(self.volume(), 50)
        self.keyboard.press("space")
        wait_for(lambda: not self.muted(), "the sound again", 5)
        self.assertEqual(self.complaints(), [])

    def test_page_of_the_sound(self):
        """Another output, that comes while the page is open and goes away while it is in use."""
        self.open()
        self.open_panel()
        self.go(SOUND)
        self.keyboard.press("enter")
        self.pause(0.5)
        self.capture("quick-sound")
        self.services.add_output("orla.headset", "Fone")
        wait_for(lambda: "orla.headset" in self.services.pactl("list", "short", "sinks"), "the headset", 5)
        self.pause(0.5)
        self.capture("quick-sound-headset")
        # The button to go back has the focus, and then come the outputs, by their names.
        outputs = [line.split("\t")[1] for line in self.services.pactl("list", "short", "sinks").splitlines()]
        used = lambda: self.services.pactl("get-default-sink").strip()  # noqa: E731
        chosen = set()
        for _ in outputs:
            self.keyboard.press("tab")
            self.keyboard.press("space")
            self.pause(0.5)
            chosen.add(used())
        self.assertEqual(chosen, set(outputs))
        self.services.pactl("set-default-sink", "orla.headset")
        self.pause()
        self.services.remove_output("orla.headset")
        wait_for(lambda: used() in set(outputs) - {"orla.headset"}, "one of the other outputs", 5)
        # Escape goes out of all of it.
        self.keyboard.press("escape")
        self.check_closed()
        before = self.volume(used())
        self.keyboard.press("volumeup")
        wait_for(lambda: self.volume(used()) == min(100, before + STEP), "more volume in the output in use", 5)
        self.assertEqual(self.complaints(), [])

    def test_keys(self):
        """Those of a keyboard with media keys, and those of any keyboard."""
        self.open()
        wait_for(lambda: "[Shortcuts]" in self.scene.preferences.read_text(), "the keys of Orla")
        self.pause(0.5)
        before = self.capture("quick-meter-before")
        self.keyboard.press("volumeup")
        self.check_volume(50 + STEP)
        wait_for(self.is_open, "the meter", 3)
        shown = self.capture("quick-meter")
        x, y, width, height = REFERENCE["meter"]["meter"][0]
        inside = int(x + width / 2), int(y + height - 8)
        self.assertNotEqual(shown.pixel(*inside), before.pixel(*inside))
        self.check_closed()  # It leaves by itself.
        self.keyboard.press("volumedown")
        self.check_volume(50)
        self.keyboard.press("meta", "=")
        self.check_volume(50 + STEP)
        self.keyboard.press("meta", "-")
        self.check_volume(50)
        for keys in (("mute",), ("meta", "0")):
            self.keyboard.press(*keys)
            wait_for(self.muted, "no sound", 5)
            self.keyboard.press(*keys)
            wait_for(lambda: not self.muted(), "the sound again", 5)
        without = lambda: "yes" in self.services.pactl("get-source-mute", "@DEFAULT_SOURCE@")  # noqa: E731
        for keys in (("micmute",), ("meta", "shift", "m")):
            self.keyboard.press(*keys)
            wait_for(without, "no microphone", 5)
            self.capture("quick-meter-microphone")
            self.keyboard.press(*keys)
            wait_for(lambda: not without(), "the microphone again", 5)
        # No monitor of a session without hardware has a brightness, and the meter says so.
        self.check_closed()
        for keys in (("brightnessup",), ("brightnessdown",), ("meta", "shift", "="), ("meta", "shift", "-")):
            self.keyboard.press(*keys)
            wait_for(self.is_open, f"the meter with {keys}", 3)
            self.capture("quick-meter-brightness")
            self.check_closed()
        # Without a step above the limits.
        self.services.pactl("set-sink-volume", "orla.speakers", "98%")
        self.pause()
        self.keyboard.press("volumeup")
        self.check_volume(100)
        self.keyboard.press("volumeup")
        self.pause(0.5)
        self.assertEqual(self.volume(), 100)
        self.assertEqual(self.complaints(), [])

    def test_volume_above_the_usual(self):
        """Spec 0044: the keys and the wheel stop at 100% once, and go on up to 150% when the person wants it."""
        self.open()
        self.check_closed()
        subprocess.run(["kwriteconfig6", "--notify", "--file", "orlarc", "--group", "Sound", "--key", "Amplified", "true"],
                       env=self.session.environment, check=True, timeout=10)
        self.services.pactl("set-sink-volume", "orla.speakers", "98%")
        self.pause(0.5)
        for expected in (100, 100 + STEP):
            self.keyboard.press("volumeup")
            self.check_volume(expected)
            self.capture(f"quick-meter-volume-{expected}")
        for _ in range(12):
            self.keyboard.press("volumeup")
        self.check_volume(150)
        self.pause(0.3)
        self.capture("quick-meter-volume-150")
        self.services.pactl("set-sink-volume", "orla.speakers", "103%")
        self.pause(0.3)
        self.keyboard.press("volumedown")
        self.check_volume(100)
        self.keyboard.press("volumedown")
        self.check_volume(100 - STEP)
        self.assertEqual(self.complaints(), [])

    def test_sound_of_a_window_that_opens(self):
        """Spec 0045: once for each window, not for what happens to it afterwards, nor when the person wants no sounds."""
        self.open()
        self.pause(3)  # What is there from the start has none.
        listener = Listener(self.session.environment)
        self.pause(0.5)
        first = self.start_application()
        self.pause(1)
        self.start_application()
        self.pause(1)
        self.scene.in_window(first, "workspace.activeWindow = w")
        self.pause(1)
        self.assertEqual(listener.stop(), ["open", "open"])
        subprocess.run(["kwriteconfig6", "--notify", "--file", "orlarc", "--group", "Sound", "--key", "Effects", "false"],
                       env=self.session.environment, check=True, timeout=10)
        self.pause(0.5)
        listener = Listener(self.session.environment)
        self.pause(0.5)
        self.start_application()
        self.pause(1)
        self.assertEqual(listener.stop(), [])
        self.assertEqual(self.complaints(), [])

    def test_key_that_is_held(self):
        self.open()
        self.pause(0.5)
        self.services.pactl("set-sink-volume", "orla.speakers", "0%")
        self.pause()
        for _ in range(12):
            self.keyboard.press("volumeup")
        self.check_volume(12 * STEP)
        self.assertEqual(self.complaints(), [])

    def test_meter_over_a_full_screen(self):
        self.open()
        window = self.start_application()
        self.scene.in_window(window, "w.fullScreen = true")
        wait_for(lambda: near(self.area(window), (0, 0, *self.size)), "the full screen", 5)
        self.pause(0.5)
        before = self.capture("quick-full-before")
        self.closed = len(self.scene.surfaces())
        self.keyboard.press("volumeup")
        wait_for(self.is_open, "the meter", 3)
        shown = self.capture("quick-full")
        x, y, width, height = REFERENCE["meter"]["meter"][0]
        inside = int(x + width / 2), int(y + height - 8)
        self.assertNotEqual(shown.pixel(*inside), before.pixel(*inside))
        self.check_active(window)
        self.assertEqual(self.complaints(), [])

    def test_wheel(self):
        """Over the button. With the panel open it changes nothing, because there is a slider to see."""
        self.open()
        self.pointer.move(*self.button())
        self.pause()
        self.pointer.turn(1)
        self.check_volume(54)
        self.pointer.turn(-1)
        self.pointer.turn(-1)
        self.check_volume(46)
        self.check_closed()
        self.open_panel()
        self.pointer.turn(1)
        self.pause(0.5)
        self.assertEqual(self.volume(), 46)
        self.assertEqual(self.complaints(), [])

    def answers(self, seconds=1.0):
        """The shell answers a call at once."""
        begin = time.monotonic()
        subprocess.run(["busctl", f"--address={self.session.bus}", "call", "org.orla.Shell", "/org/orla/Shell",
                        "org.freedesktop.DBus.Peer", "Ping"], check=True, capture_output=True, timeout=5)
        return time.monotonic() - begin < seconds

    def test_sound_server_that_falls_and_returns(self):
        self.open()
        self.open_panel()
        self.services.stop_sound()
        self.pause(0.5)
        self.assertTrue(self.answers())
        self.capture("quick-without-sound")
        self.keyboard.press("escape")
        self.check_closed()
        self.keyboard.press("volumeup")
        wait_for(self.is_open, "the meter, which says that there is no sound", 3)
        self.capture("quick-meter-without-sound")
        self.services.start_sound()
        self.services.pactl("set-sink-volume", "orla.speakers", "50%")

        def acts():
            self.keyboard.press("volumeup")
            self.pause(0.3)
            return self.volume() > 50
        wait_for(acts, "the keys with the new server", 15)
        self.assertEqual(self.complaints(), [])

    def test_sound_server_that_does_not_answer(self):
        self.open()
        self.services.pause_sound()
        try:
            for _ in range(5):
                self.keyboard.press("volumeup")
            self.assertTrue(self.answers())
            self.open_panel()
            self.assertTrue(self.answers())
            self.keyboard.press("escape")
            self.check_closed()
        finally:
            self.services.resume_sound()
        self.check_volume(50 + 5 * STEP)
        self.assertEqual(self.complaints(), [])

    def test_without_a_sound_server(self):
        """The services of the computer are out of reach (R11), and the panel says that there is no sound."""
        self.open(services=False)
        self.assertNotEqual(self.session.start("pactl", "info").wait(10), 0)
        self.assertNotEqual(self.session.start("busctl", "--system", "list").wait(10), 0)
        environment = dict(entry.split("=", 1) for entry in
                           open(f"/proc/{self.scene.shell_pid()}/environ", encoding="utf-8").read().split("\0") if "=" in entry)
        for name in ("PULSE_SERVER", "PULSE_RUNTIME_PATH", "PIPEWIRE_REMOTE", "PIPEWIRE_RUNTIME_DIR", "DBUS_SYSTEM_BUS_ADDRESS"):
            self.assertIn(str(self.session.directory()), environment[name], name)
        self.open_panel()
        self.capture("quick-no-server")
        self.keyboard.press("escape")
        self.check_closed()
        self.keyboard.press("volumeup")
        wait_for(self.is_open, "the meter", 3)
        self.assertEqual(self.complaints(), [])

    def test_media(self):
        self.open()
        player = self.session.start(sys.executable, FAKE_PLAYER, "orla", "Player", stdin=subprocess.PIPE,
                                    stdout=subprocess.PIPE, text=True)

        def say(line):
            player.stdin.write(line + "\n")
            player.stdin.flush()
        self.assertEqual(player.stdout.readline().strip(), "ready")
        say("title Aria")
        say("artist Bach")
        say('set PlaybackStatus "Playing"')
        self.pause(0.7)
        self.open_panel()
        self.capture("quick-media")
        self.go(SOUND + 1)  # What is playing, and then its three buttons.
        for command in ("Previous", "PlayPause", "Next"):
            self.keyboard.press("tab")
            self.keyboard.press("space")
            self.assertEqual(player.stdout.readline().strip(), command)
        # The program goes away while its tile has the focus.
        say("leave")
        player.wait(5)
        self.pause(0.5)
        self.capture("quick-media-gone")
        self.keyboard.press("escape")
        self.check_closed()
        self.assertEqual(self.complaints(), [])

    def test_night_light(self):
        """KWin gets the temperature at once, and the preference stays for the next session."""
        self.open(profile="test-night")
        neutral = self.night()
        self.open_panel()
        self.go(NIGHT)
        self.keyboard.press("space")
        self.check_night(self.WARM)
        self.capture("quick-night")
        self.keyboard.press("space")
        self.check_night(neutral)
        self.keyboard.press("space")
        self.check_night(self.WARM)
        self.assertEqual(self.complaints(), [])

    def test_two_monitors(self):
        """The panel opens where its button is, and the meter on the first monitor."""
        self.open(outputs=2)
        self.closed = len(self.scene.surfaces())
        x, y = self.button()
        self.pointer.click(self.size[0] + x, y)
        wait_for(self.is_open, "the panel", 5)
        self.pause()
        names = self.session.evaluate("workspace.screens.map(s => s.name)")
        self.capture("quick-second-monitor", names[1])
        # A press on the other monitor closes it, as with the menus, and then its button opens it there.
        self.pointer.click(x, y)
        self.check_closed()
        self.open_panel()
        self.pointer.click(self.size[0] + x, y)
        self.check_closed()
        # The monitor that has it goes away.
        self.pointer.click(self.size[0] + x, y)
        wait_for(self.is_open, "the panel", 5)
        kscreen.configure(self.session, f"output.{names[1]}.disable")
        wait_for(lambda: len(self.session.evaluate("workspace.screens.map(s => s.name)")) == 1, "one monitor", 10)
        self.pause(1)
        self.closed = len(self.scene.surfaces())
        self.open_panel()
        self.keyboard.press("escape")
        self.check_closed()
        self.assertEqual(self.complaints(), [])

    def test_equalizer(self):
        """Its own program only lives while there is something to change, and never longer than the shell."""
        self.open()

        def filters():
            return subprocess.run(["pgrep", "--parent", str(self.scene.shell_pid()), "--full", "sound-filter"],
                                  capture_output=True, text=True).stdout.split()
        self.assertEqual(filters(), [])
        self.scene.change("Sound", Mono=True)
        [filtering] = wait_for(filters, "the filter", 5)
        self.scene.change("Sound", Mono=False)
        wait_for(lambda: not filters(), "no filter", 5)
        self.scene.change("Sound", Mono=True)
        [filtering] = wait_for(filters, "the filter", 5)
        self.scene.kill_shell()
        wait_for(lambda: not os.path.exists(f"/proc/{filtering}"), "the end of the filter", 5)

    def test_from_the_panel_to_the_settings(self):
        self.open()
        self.open_panel()
        self.go(STYLE)
        self.keyboard.press("enter")
        self.check_closed()
        window = wait_for(lambda: [w for w in self.scene.applications() if w["name"] == "orla-settings"], "the settings", 15)[0]
        self.check_active(window["id"])
        self.assertEqual(self.complaints(), [])


if __name__ == "__main__":
    unittest.main()

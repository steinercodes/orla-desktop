#!/usr/bin/env python3
"""Spec 0034: the media in a real session, with a sound server that only exists for the test: opened from the files, and
heard, shown and commanded by the rest of Orla. The home is only of the test."""

import json
from pathlib import Path
import re
import subprocess
import unittest

from quick_panel import QuickPanel
from shell_scene import BUILD, OUTPUT, REFERENCE, ROOT, SANITIZED, near, wait_for
from test_lock import Lock
import media_samples
import screen

NAME, ENTRY = "orla-player", "org.orla.Player.desktop"
FILES = "orla-files"
WHERE = json.loads((ROOT / "tests/visual/reference/player.json").read_text())
TILES = [item["place"] for item in json.loads((ROOT / "tests/visual/reference/files.json").read_text())["pictures"]["items"]]
PLACE, SIZE = (120, 160), (860, 580)
# In the column at the right, from the corner of the first widget (tests/visual/make_shell_reference.py).
CORNER = REFERENCE["ilhas 1440x900"]["widget"][0][:2]
WIDGET = (236, 59.72)
SONGS = [title for title, *_ in media_samples.SONGS]
FILMS = [title for title, *_ in media_samples.FILMS]


class PlayerTest(QuickPanel):
    def prepare(self, session):
        media_samples.like_the_prototype(session.home, session.config)
        self.home = session.home
        session.environment["HOME"] = str(session.home)

    def open_session(self, desktop=None, **options):
        return self.open(prepare=self.prepare, appearance={"Motion": False},
                         desktop={"Clock": False, "Agenda": False} | (desktop or {}), **options)

    def start_player(self, *files):
        self.session.start("env", "LANGUAGE=pt_BR", BUILD / "bin/orla-player", *files, private_home=True, stderr=self.scene.log)

    def player(self):
        return [window for window in self.scene.windows() if window["name"] == NAME]

    def window(self, place=PLACE):
        window = wait_for(lambda: next(iter(self.player()), None), "the window of the media", 20)["id"]
        self.scene.place(window, *place, *SIZE)
        self.check_active(window)
        self.pause(0.6)
        return window

    def complaints(self):
        # Qt tells what it plays with, and tries an output that left once more before it knows about it.
        known = ("Using Qt multimedia with FFmpeg", 'pw_stream_connect failed "Dispositivo inexistente"')
        if SANITIZED:
            known += ("No HW decoder found",)  # The processor decodes there: see CMakeLists.txt.
        return [line for line in super().complaints() if not any(one in line for one in known)]

    def ask(self, name, interface="org.mpris.MediaPlayer2.Player"):
        """As any other program sees it. Nothing when it is not there."""
        done = subprocess.run(["busctl", f"--address={self.session.bus}", "--json=short", "get-property",
                               "org.mpris.MediaPlayer2.org.orla.Player", "/org/mpris/MediaPlayer2", interface, name],
                              capture_output=True, text=True, timeout=10)
        return json.loads(done.stdout)["data"] if done.returncode == 0 else None

    def check_state(self, state, title=None):
        """"Playing", "Paused", "Stopped", or nothing for a program that is not there."""
        wait_for(lambda: self.ask("PlaybackStatus") == state, f"{state}, not {self.ask('PlaybackStatus')}", 10)
        if title is not None:
            wait_for(lambda: self.ask("Metadata")["xesam:title"]["data"] == title, title, 10)

    def track(self, title):
        x, y, width, height = next(one["place"] for one in WHERE["idle"]["tracks"] if one["name"][0] == title)
        return PLACE[0] + x + width / 2, PLACE[1] + y + height / 2

    def stage(self):
        x, y, width, height = WHERE["idle"]["stage"]
        return PLACE[0] + x + width / 2, PLACE[1] + y + height / 2

    def widgets(self):
        """The surface of the desktop in the corner, which is only there with something in it."""
        found = [one["area"] for one in self.scene.surfaces() if one["layer"] == 1 and self.is_in_the_corner(*one["area"])]
        return found[0] if found else None

    def is_in_the_corner(self, x, y, width, _height):
        return x + width == self.size[0] and y == 0 and WIDGET[0] < width < 400

    def on_widget(self, name):
        """Its text, or the middle of one of its buttons."""
        return {"text": (CORNER[0] + 60, CORNER[1] + 30), "play": (CORNER[0] + 163, CORNER[1] + 30),
                "next": (CORNER[0] + 207, CORNER[1] + 30)}[name]

    def check_widget(self, there=True):
        wait_for(lambda: bool(self.widgets()) == there, "the widget" if there else "no widget", 5)

    def test_from_the_files(self):
        """What a person opens plays at once, and it is one window, also for the next one (R9)."""
        self.open_session(size=(1920, 1080))
        self.session.start("env", "LANGUAGE=pt_BR", BUILD / "bin/orla-files", str(self.home / "Músicas"), private_home=True,
                           stderr=self.scene.log)
        files = wait_for(lambda: next((w for w in self.scene.windows() if w["name"] == FILES and w["title"] == "Música"), None),
                         "the files", 20)["id"]
        self.scene.place(files, 980, 60, 920, 580)
        self.pause(0.6)

        def open_file(number):
            x, y, width, _ = TILES[number]
            self.pointer.click(980 + x + width / 2, 60 + y + 40, times=2)
        open_file(1)
        window = self.window()
        self.check_state("Playing", SONGS[1])
        self.scene.in_window(files, "workspace.activeWindow = w")
        self.check_active(files)
        open_file(2)
        self.check_state("Playing", SONGS[2])
        self.check_active(window)
        self.assertEqual(len(self.player()), 1)
        # What cannot be played says so, and does not take the window down.
        self.start_player(self.home / "Downloads/Estragada.mp3")
        self.check_state("Paused")
        self.start_player(self.home / "Vídeos" / f"{FILMS[0]}.webm")
        self.check_state("Playing", FILMS[0])
        self.assertEqual(self.complaints(), [])

    def test_without_its_window(self):
        """The music goes on, and everything that shows it commands it and brings the window back (R6, R7)."""
        self.open_session()
        self.start_player()
        window = self.window()
        # As in the reference picture, the widget is there with the song that waits.
        self.check_state("Paused", SONGS[0])
        self.check_widget()
        # But not the library that plays: it would hold the window for a second.
        maps = Path(f"/proc/{self.player()[0]['pid']}/maps").read_text()
        self.assertNotIn("libavcodec", maps)
        self.keyboard.press("playpause")
        self.check_state("Playing", SONGS[0])
        self.check_widget()
        self.scene.in_window(window, "w.closeWindow()")
        wait_for(lambda: not self.player(), "no window")
        self.pause(1)
        self.check_state("Playing", SONGS[0])

        # The widget, in the place of the prototype.
        self.pointer.click(*self.on_widget("play"))
        self.check_state("Paused", SONGS[0])
        self.pointer.move(700, 500)
        self.capture("media-widget")
        # As in the prototype, the next one plays also after a pause.
        self.pointer.click(*self.on_widget("next"))
        self.check_state("Playing", SONGS[1])
        self.pointer.click(*self.on_widget("text"))
        window = self.window()
        self.check_state("Playing", SONGS[1])
        # With the window behind another one, it comes to the front.
        other = self.start_application()
        self.scene.place(other, 100, 140, 900, 620)
        self.pointer.click(*self.on_widget("text"))
        self.check_active(window)
        self.assertEqual(len(self.player()), 1)

        # The quick panel.
        self.scene.in_window(window, "w.closeWindow()")
        wait_for(lambda: not self.player(), "no window")
        self.closed = len(self.scene.surfaces())
        self.open_panel()
        self.go(7)
        self.keyboard.press("enter")
        window = self.window()
        self.check_closed()
        self.keyboard.press("space")
        self.check_state("Paused")
        # Nobody waits for a song in a pause: the program ends with its window.
        self.scene.in_window(window, "w.closeWindow()")
        self.check_state(None)
        self.check_widget(False)
        self.assertEqual(self.complaints(), [])

    def test_keys(self):
        """Those that a keyboard has for it, with any window in front (R3)."""
        self.open_session()
        self.start_player(self.home / "Músicas" / f"{SONGS[0]}.ogg")
        self.window()
        self.check_state("Playing", SONGS[0])
        self.start_application()
        for key, state, title in (("playpause", "Paused", SONGS[0]), ("playpause", "Playing", SONGS[0]),
                                  ("next", "Playing", SONGS[1]), ("next", "Playing", SONGS[2]),
                                  ("previous", "Playing", SONGS[1]), ("pause", "Paused", SONGS[1]),
                                  # This one never begins.
                                  ("pause", "Paused", SONGS[1]), ("playpause", "Playing", SONGS[1]),
                                  ("stop", "Stopped", SONGS[1])):
            with self.subTest(key=key, state=state, title=title):
                self.keyboard.press(key)
                self.check_state(state, title)
                self.pause(0.3)
        self.check_widget(False)
        self.assertEqual(self.complaints(), [])

    def test_widget_is_a_choice(self):
        """It is there with a song, and whoever does not want it does not have it (R7)."""
        self.open_session(desktop={"Media": False})
        self.start_player(self.home / "Músicas" / f"{SONGS[0]}.ogg")
        self.window()
        self.check_state("Playing")
        self.pause(1)
        self.assertIsNone(self.widgets())
        self.scene.change("Desktop", Media=True)
        self.check_widget()
        self.scene.change("Desktop", Media=False)
        self.check_widget(False)
        self.assertEqual(self.complaints(), [])

    def outputs(self):
        """Where it is heard."""
        names = dict(re.findall(r"^(\d+)\t(\S+)", self.services.pactl("list", "short", "sinks"), re.M))
        return [names.get(sink) for sink in re.findall(r"^\tSink: (\d+)$", self.services.pactl("list", "sink-inputs"), re.M)]

    def check_output(self, name):
        wait_for(lambda: self.outputs() == [f"orla.{name}"], f"the media at {name}, not {self.outputs()}")
        self.pause(0.5)
        self.check_state("Playing")

    def test_outputs(self):
        """The sound goes where Orla sends it. When the phones in use leave, nobody else hears it (R10)."""
        self.open_session()
        self.start_player(self.home / "Músicas" / f"{SONGS[0]}.ogg")
        self.window()
        self.check_output("speakers")
        self.services.pactl("set-default-sink", "orla.monitor")
        self.check_output("monitor")
        self.services.add_output("orla.headset", "Fone")
        self.services.pactl("set-default-sink", "orla.headset")
        self.check_output("headset")
        self.services.remove_output("orla.headset")
        self.check_state("Paused")
        # It goes on at the other output, when the person wants it.
        self.keyboard.press("playpause")
        self.check_state("Playing")
        wait_for(lambda: self.outputs() in (["orla.speakers"], ["orla.monitor"]), "another output")
        self.pause(0.5)
        self.check_state("Playing")
        # In a pause the sound card can sleep, and then the song goes on where it was.
        self.keyboard.press("playpause")
        self.check_state("Paused")
        was = self.ask("Position")
        wait_for(lambda: self.outputs() == [], f"no sound, not {self.outputs()}", 12)
        self.assertEqual(self.ask("Position"), was)
        self.keyboard.press("playpause")
        self.check_state("Playing")
        wait_for(lambda: self.outputs() in (["orla.speakers"], ["orla.monitor"]), "the sound again")
        self.pause(1)
        self.assertTrue(was < self.ask("Position") < was + 5_000_000, f"{self.ask('Position')} after {was}")
        # In the page of the sound it has the name of the application.
        self.closed = len(self.scene.surfaces())
        self.open_panel()
        self.go(6)
        self.keyboard.press("enter")
        self.pause(0.8)
        screen.capture(self.session).save(OUTPUT / "media-in-the-sound.png")  # The time goes on in the window.
        self.keyboard.press("escape")
        self.keyboard.press("escape")
        self.check_closed()
        # Qt says this when it looks for the phones in the moment that they leave.
        self.assertEqual([line for line in self.complaints() if line != 'Cannot find device:  "orla.headset"'], [])

    def test_video(self):
        """In the whole screen, without the shell in front of it. The monitor stays on only while it plays (R5)."""
        self.open_session()
        lock = Lock(self.session)
        self.start_player(self.home / "Vídeos" / f"{FILMS[0]}.webm")
        window = self.window()
        self.check_state("Playing", FILMS[0])
        lock.wait("inhibit")
        self.pointer.click(*self.stage(), times=2)
        self.pause(0.8)
        self.check_state("Paused")
        lock.wait("release")
        self.keyboard.press("f")
        wait_for(lambda: self.area(window) == [0, 0, *self.size], f"the whole screen, not {self.area(window)}", 5)
        self.pointer.move(self.size[0] / 2, 300)
        self.pause(0.5)
        picture = self.capture("media-full-screen")
        # The bar of the shell is not there: the film has its colors up to the edge.
        self.assertNotEqual(picture.pixel(720, 20), (0, 0, 0))
        self.keyboard.press("space")
        self.check_state("Playing")
        lock.wait("inhibit")
        self.keyboard.press("escape")
        wait_for(lambda: near(self.area(window), [*PLACE, *SIZE]), f"its place, not {self.area(window)}", 5)
        # A song does not need the monitor.
        self.pause(0.5)
        self.pointer.click(*self.track(SONGS[0]))
        self.check_state("Playing", SONGS[0])
        lock.wait("release")
        # A video ends with its window.
        self.pointer.click(*self.track(FILMS[1]))
        self.check_state("Playing", FILMS[1])
        lock.wait("inhibit")
        self.scene.in_window(window, "w.closeWindow()")
        self.check_state(None)
        lock.wait("release")
        self.check_widget(False)
        self.assertEqual(self.complaints(), [])


if __name__ == "__main__":
    unittest.main()

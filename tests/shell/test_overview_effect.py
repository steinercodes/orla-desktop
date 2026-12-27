"""Spec 0015, R2, R11 and the picture of small windows: the effect alone, called by the test instead of by the shell."""

import json
import subprocess
import sys
import threading
import time
import unittest

import gi

gi.require_version("Gio", "2.0")
from gi.repository import Gio, GLib  # noqa: E402

from shell_scene import BUILD, OUTPUT, ROOT, NestedSession, Pointer, near, screen, wait_for  # noqa: E402

BLACK, RED, BLUE = (0, 0, 0), (200, 0, 0), (0, 0, 200)


class Caller:
    """A connection to the bus of the session, with or without the name of the shell."""

    def __init__(self, session, name=None):
        flags = Gio.DBusConnectionFlags
        self.bus = Gio.DBusConnection.new_for_address_sync(
            session.bus, flags.AUTHENTICATION_CLIENT | flags.MESSAGE_BUS_CONNECTION, None, None)
        self.bus.set_exit_on_close(False)
        if name:
            self.bus.call_sync("org.freedesktop.DBus", "/org/freedesktop/DBus", "org.freedesktop.DBus", "RequestName",
                               GLib.Variant("(su)", (name, 4)), None, Gio.DBusCallFlags.NONE, 5000, None)

    def call(self, method, signature, *values):
        self.bus.call_sync("org.kde.KWin", "/org/orla/Overview", "org.orla.Overview", method,
                           GLib.Variant(signature, values), None, Gio.DBusCallFlags.NONE, 5000, None)

    def show(self, places, duration=0):
        self.call("Show", "(s)", json.dumps({"duration": duration, "windows": places}))

    def close(self):
        if not self.bus.is_closed():
            self.bus.close_sync(None)


class OverviewEffectTest(unittest.TestCase):
    def setUp(self):
        OUTPUT.mkdir(parents=True, exist_ok=True)
        self.session = NestedSession(options=("--virtual", "--width", 1280, "--height", 800, "--defaults",
                                              ROOT / "resources/session", "--plugin-path", BUILD / "plugins"))
        self.addCleanup(self.session.stop)
        self.pointer = Pointer(self.session)
        self.addCleanup(self.pointer.close)

    def shell(self):
        caller = Caller(self.session, "org.orla.Shell")
        self.addCleanup(caller.close)
        # The effect learns of the owner of the name a moment later.
        wait_for(lambda: self.accepts(lambda: caller.call("Hide", "(i)", 0)), "the effect")
        return caller

    @staticmethod
    def accepts(call):
        try:
            call()
        except GLib.Error:
            return False
        return True

    def windows(self):
        return self.session.evaluate(
            "workspace.windowList().map(w => ({id: String(w.internalId), area: [w.frameGeometry.x, w.frameGeometry.y, "
            "w.frameGeometry.width, w.frameGeometry.height], active: w.active}))")

    def open(self, color, *area, command="sleep 600"):
        before = {w["id"] for w in self.windows()}
        self.session.start("alacritty", "-o", f"colors.primary.background='#{bytes(color).hex()}'",
                           "-e", "sh", "-c", command, private_home=True)
        window = wait_for(lambda: [w["id"] for w in self.windows() if w["id"] not in before], "a window", 20)[0]

        def placed():
            self.session.evaluate(f"workspace.windowList().filter(w => String(w.internalId) === '{window}').map(w => "
                                  "{ w.frameGeometry = {x: %d, y: %d, width: %d, height: %d}; return 1; })" % area)
            time.sleep(0.2)
            return near(next(w["area"] for w in self.windows() if w["id"] == window), area)
        wait_for(placed, "the window at its place")
        return window

    def color(self, x, y):
        return screen.capture(self.session).pixel(x, y)

    def test_places(self):
        """Windows go to the asked places and back, the others are not drawn, and none of them really moves."""
        red = self.open(RED, 100, 100, 600, 400)
        blue = self.open(BLUE, 500, 300, 600, 400)
        shell = self.shell()
        areas = {w["id"]: w["area"] for w in self.windows()}
        shell.show({red: [320, 400, 0.5], blue: [960, 400, 0.25]})
        picture = screen.settled_capture(self.session)
        picture.save(OUTPUT / "overview-effect.png")
        self.assertEqual(picture.pixel(320, 440), RED)
        self.assertEqual(picture.pixel(960, 430), BLUE)
        # Half of 600 and a quarter of 600, and nothing where they were.
        self.assertEqual([picture.pixel(x, 440) == RED for x in (165, 175, 465, 475)], [False, True, True, False])
        self.assertEqual([picture.pixel(x, 430) == BLUE for x in (880, 890, 1030, 1040)], [False, True, True, False])
        self.assertEqual({w["id"]: w["area"] for w in self.windows()}, areas)
        # A window that is not named is not drawn.
        shell.show({red: [320, 400, 0.5]})
        self.assertNotEqual(screen.settled_capture(self.session).pixel(960, 430), BLUE)
        shell.call("Hide", "(i)", 0)
        picture = screen.settled_capture(self.session)
        self.assertEqual((picture.pixel(130, 400), picture.pixel(1000, 600)), (RED, BLUE))

    def test_movement(self):
        """The way there and back is animated, and a new place starts from where the window is."""
        red = self.open(RED, 0, 200, 400, 400)
        shell = self.shell()
        shell.show({red: [1000, 400, 1]}, duration=1500)
        time.sleep(0.2)
        middle = self.color(600, 450)
        self.assertEqual(screen.settled_capture(self.session).pixel(1000, 450), RED)
        self.assertNotEqual(self.color(200, 450), RED)
        # In one of the pictures of the way, it is between both places.
        shell.call("Hide", "(i)", 1500)
        seen = {self.color(600, 450) for _ in range(12)} | {middle}
        self.assertIn(RED, seen)
        self.assertEqual(screen.settled_capture(self.session).pixel(200, 450), RED)

    def test_dragged(self):
        """The window follows the pointer, transparent, and is whole again at its next place."""
        red = self.open(RED, 100, 100, 600, 400)
        shell = self.shell()
        shell.show({red: [320, 400, 0.5]})
        shell.call("Drag", "(sdd)", red, 900.0, 300.0)
        time.sleep(0.5)
        picture = screen.settled_capture(self.session)
        level = picture.pixel(900, 340)[0] / RED[0]
        self.assertAlmostEqual(level, 0.35, delta=0.03)
        self.assertEqual(picture.pixel(320, 440)[0], 0)
        shell.show({red: [320, 400, 0.5]})
        time.sleep(0.5)
        self.assertEqual(screen.settled_capture(self.session).pixel(320, 440), RED)

    def test_other_desktop(self):
        """KWin slides the windows to another desktop, but not those that have their places in the overview."""
        red = self.open(RED, 100, 200, 400, 400)
        blue = self.open(BLUE, 700, 200, 400, 400)
        shell = self.shell()

        def go_to(number):
            # Together with it, because on a busy computer everything would be over before the first picture.
            change = threading.Thread(target=self.session.evaluate,
                                      args=(f"(workspace.currentDesktop = workspace.desktops[{number}], 1)",))
            change.start()
            pictures = []
            while change.is_alive() or len(pictures) < 8:
                pictures.append(screen.capture(self.session))
            change.join()
            return pictures

        def columns(picture, color):
            """From where to where there is this color, a little under the middle."""
            found = [x for x in range(0, picture.width, 5) if picture.pixel(x, 500) == color]
            return (min(found), max(found)) if found else None

        self.session.evaluate(f"workspace.windowList().filter(w => String(w.internalId) === '{blue}').map(w => "
                              "{ w.desktops = [workspace.desktops[1]]; return 1; })")
        # This is how it would be.
        seen = {columns(picture, RED) for picture in go_to(1)}
        self.assertTrue(any(place and not near(place, (100, 495), 10) for place in seen), seen)
        go_to(0)
        shell.show({red: [640, 420, 0.5]})
        screen.settled_capture(self.session)
        # The window of the other desktop is not in its place until the shell says so.
        seen = {columns(picture, color) for picture in go_to(1) for color in (RED, BLUE)}
        self.assertLessEqual(seen, {None, (545, 735), (540, 735), (545, 740), (540, 740)})
        shell.show({blue: [640, 420, 0.5]})
        picture = screen.settled_capture(self.session)
        self.assertTrue(near(columns(picture, BLUE), (540, 735), 5), columns(picture, BLUE))
        self.assertIsNone(columns(picture, RED))
        shell.call("Hide", "(i)", 0)
        # And afterwards it slides again.
        screen.settled_capture(self.session)
        seen = {columns(picture, BLUE) for picture in go_to(0)}
        self.assertTrue(any(place and not near(place, (700, 1095), 10) for place in seen), seen)

    def test_live(self):
        """What a window shows goes on changing while it is small."""
        change = r"while :; do printf '\033]11;#c80000\007'; sleep .4; printf '\033]11;#0000c8\007'; sleep .4; done"
        window = self.open(RED, 100, 100, 600, 400, command=change)
        self.shell().show({window: [640, 400, 0.4]})
        seen = set()
        wait_for(lambda: seen.add(self.color(640, 440)) or {RED, BLUE} <= seen, "both colors", 10)

    def test_shell_ends(self):
        """Without its shell nothing stays out of place, and the windows get the pointer again."""
        red = self.open(RED, 100, 100, 600, 400)
        blue = self.open(BLUE, 700, 400, 500, 300)
        shell = self.shell()
        shell.show({red: [900, 200, 0.2]})
        self.assertNotEqual(screen.settled_capture(self.session).pixel(130, 400), RED)
        start = time.monotonic()
        shell.close()
        wait_for(lambda: (self.color(130, 480), self.color(1100, 600)) == (RED, BLUE), "the windows at their places", 5, 0.02)
        self.assertLess(time.monotonic() - start, 1)
        for window, point in ((red, (300, 350)), (blue, (1000, 600))):
            self.pointer.click(*point)
            wait_for(lambda: next(w["active"] for w in self.windows() if w["id"] == window), "the clicked window")

    def test_refuses(self):
        """Other programs, and values that make no sense."""
        red = self.open(RED, 100, 100, 600, 400)
        shell = self.shell()
        stranger = Caller(self.session)
        self.addCleanup(stranger.close)
        good = {red: [320, 400, 0.5]}
        for call in (lambda: stranger.show(good), lambda: stranger.call("Hide", "(i)", 0),
                     lambda: stranger.call("Drag", "(sdd)", red, 1.0, 1.0),
                     lambda: shell.show({red: [320, 400, 0]}), lambda: shell.show({red: [320, 400, float("1e30")]}),
                     lambda: shell.show({red: ["320", 400, 1]}), lambda: shell.show({"red": [320, 400, 1]}),
                     lambda: shell.show(good, duration=-1), lambda: shell.show(good, duration=10**8),
                     lambda: shell.call("Show", "(s)", "{"), lambda: shell.call("Show", "(s)", "[]"),
                     lambda: shell.call("Drag", "(sdd)", red, 1.0, 1.0)):
            self.assertFalse(self.accepts(call))
        wait_for(lambda: self.color(130, 400) == RED, "the window where it was, once it is open")
        # An unknown window is not a mistake: it may have just closed.
        shell.show(good | {"{00000000-0000-0000-0000-000000000001}": [1, 1, 1]})
        wait_for(lambda: self.color(330, 440) == RED, "the known window at its place")

    def test_closed_window(self):
        """Windows that close, open and are minimized meanwhile leave nothing behind."""
        red = self.open(RED, 100, 100, 600, 400)
        blue = self.open(BLUE, 500, 300, 600, 400)
        shell = self.shell()
        shell.show({red: [320, 400, 0.5], blue: [960, 400, 0.5]})
        self.session.evaluate(f"workspace.windowList().filter(w => String(w.internalId) === '{red}').map(w => w.closeWindow())")
        wait_for(lambda: len(self.windows()) == 1, "one window")
        wait_for(lambda: self.color(320, 440) != RED, "the closed window to leave")
        new = self.open(RED, 100, 100, 600, 400)
        self.assertNotEqual(screen.settled_capture(self.session).pixel(200, 440), RED)
        shell.show({new: [320, 400, 0.5], blue: [960, 400, 0.5]}, duration=300)
        self.assertEqual(screen.settled_capture(self.session).pixel(320, 440), RED)
        shell.call("Hide", "(i)", 200)
        self.assertEqual(screen.settled_capture(self.session).pixel(130, 400), RED)

    def test_small_text(self):
        """A small window is the average of the big one, so that no line of its letters gets lost."""
        window = self.open((20, 60, 70), 0, 0, 1280, 800, command="ls -la /usr/bin | head -60; printf '\\033[?25l'; sleep 600")
        time.sleep(0.5)
        big = screen.settled_capture(self.session)
        self.shell().show({window: [640, 400, 0.2]})
        small = screen.settled_capture(self.session)
        small.save(OUTPUT / "overview-small-text.png")
        # Far from the edges, which the shadow and the round corners change.
        differences = [abs(small.pixel(512 + x, 320 + y)[1] - big.mean(5 * x, 5 * y, 5, 5)[1])
                       for x in range(10, 120, 3) for y in range(20, 140, 3)]
        self.assertLess(sum(differences) / len(differences), 3)
        self.assertLess(max(differences), 24)


if __name__ == "__main__":
    unittest.main(argv=sys.argv, verbosity=2)

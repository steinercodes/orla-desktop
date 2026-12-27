"""Integration proof for spec 0005: real compositor blur behind the islands, the dock and a panel.

Opens visible nested KWin windows for under a minute. Do not use them while it runs.
Run from a terminal in the Wayland desktop, after building tests/glass:
    python3 tests/glass/integration/test_glass.py
Add --open to try the states by hand in the panel until the KWin window is closed.
"""

import os
from pathlib import Path
import sys
import time
import unittest

from calibrate import differences
from glass_scene import DOCK, GlassScene, ISLANDS, PROGRAM, REFERENCE, ROOT, screen, wait_for

QT_CLIENT = ROOT / "tests/nested-client/build/dev/orla-nested-client"
PANEL = (1440 - 8 - 376, 59, 376, 192, 20)
SOLID = {"light": (0xE6, 0xEE, 0xEE), "contrast": (0xE8, 0xF0, 0xF0)}
# The calibrated scene measured 0.9 on average and 2.1 at worst, out of 255.
MEAN_LIMIT, WORST_LIMIT = 1.5, 3.5


def inside(shape, x, y):
    left, top, width, height, radius = shape
    cx, cy = x + 0.5, y + 0.5
    if not (left < cx < left + width and top < cy < top + height):
        return False
    dx = max(left + radius - cx, cx - (left + width - radius), 0)
    dy = max(top + radius - cy, cy - (top + height - radius), 0)
    return dx * dx + dy * dy <= radius * radius


def changed_pixels(before, after):
    changed = set()
    for y in range(before.height):
        old, new = before.row(0, y, before.width), after.row(0, y, before.width)
        if old != new:
            changed.update((x, y) for x in range(before.width) if old[x * 3:x * 3 + 3] != new[x * 3:x * 3 + 3])
    return changed


def expected_pixels(shapes):
    return {(x, y) for shape in shapes
            for y in range(shape[1], shape[1] + shape[3])
            for x in range(shape[0], shape[0] + shape[2]) if inside(shape, x, y)}


def processor_seconds(pid):
    fields = Path(f"/proc/{pid}/stat").read_text().rsplit(")", 1)[1].split()
    return (int(fields[11]) + int(fields[12])) / os.sysconf("SC_CLK_TCK")


class GlassTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        if not PROGRAM.exists():
            raise unittest.SkipTest(f"Build first: {PROGRAM}")
        cls.scene = GlassScene()
        cls.addClassCleanup(cls.scene.stop)
        wait_for(lambda: cls.scene.get("glass"), "glass")
        cls.wallpaper = cls.scene.get("background")
        # Every pixel of a one-pixel checkerboard changes when it is blurred.
        tile = cls.scene.session.home / "checkerboard.png"
        screen.Image(2, 2, bytes((0,) * 3 + (255,) * 6 + (0,) * 3)).save(tile)
        cls.checkerboard = tile.as_uri()

    def setUp(self):
        self.scene.set(glassAmount=62, powerSaving=False, highContrast=False, dark=False, fillVisible=True,
                       panelExists=False, panelShown=True, tiledBackground=False, background=self.wallpaper)

    def show_only_blur(self):
        self.scene.set(background=self.checkerboard, tiledBackground=True, fillVisible=False, glassAmount=0)
        return self.scene.settled_capture()

    def assert_solid(self, image, color):
        for x, y, width, height, radius in (*ISLANDS, DOCK):
            for line in range(y + 1, y + height - 1):
                row = image.row(x + radius, line, width - 2 * radius)
                self.assertEqual(row, bytes(color) * (width - 2 * radius), f"row {line}")

    def test_1_glass_follows_the_approved_capture(self):
        self.assertTrue(self.scene.get("blurAvailable"))
        values = differences(self.scene.settled_capture(), screen.Image.load(REFERENCE))
        print(f"\n  difference to the capture: mean {sum(values) / len(values):.2f}, worst {max(values):.2f} of 255")
        self.assertLess(sum(values) / len(values), MEAN_LIMIT)
        self.assertLess(max(values), WORST_LIMIT)

    def test_2_blur_covers_exactly_the_rounded_shapes(self):
        plain = self.show_only_blur()
        self.scene.set(glassAmount=62, panelExists=True)
        changed = changed_pixels(plain, self.scene.settled_capture())
        expected = expected_pixels((*ISLANDS, DOCK, PANEL))
        self.assertEqual(sorted(changed - expected)[:5], [], "blur outside the shapes")
        self.assertEqual(sorted(expected - changed)[:5], [], "missing blur inside the shapes")

    def test_3_solid_states_do_not_blur(self):
        plain = self.show_only_blur()
        for name, settings, color in (("glass 0", {"glassAmount": 0}, SOLID["light"]),
                                      ("power saving", {"powerSaving": True}, SOLID["light"]),
                                      ("high contrast", {"highContrast": True}, SOLID["contrast"])):
            with self.subTest(name):
                self.scene.set(**{"glassAmount": 62, "powerSaving": False, "highContrast": False,
                                  "fillVisible": False, **settings})
                self.assertFalse(self.scene.get("glass"))
                self.assertEqual(self.scene.settled_capture().data, plain.data, "blur was still requested")
                self.scene.set(fillVisible=True)
                self.assert_solid(self.scene.settled_capture(), color)

    def test_4_follows_the_effect_while_running(self):
        glass = self.scene.settled_capture()
        start = time.monotonic()
        self.scene.unload_blur()
        wait_for(lambda: not self.scene.get("glass"), "solid fallback", interval=0.002)
        lost = time.monotonic() - start
        self.assert_solid(self.scene.settled_capture(), SOLID["light"])
        start = time.monotonic()
        self.scene.load_blur()
        wait_for(lambda: self.scene.get("glass"), "glass after reload", interval=0.002)
        returned = time.monotonic() - start
        print(f"\n  solid after {lost * 1000:.0f} ms, glass again after {returned * 1000:.0f} ms")
        self.assertLess(lost, 1)
        self.assertEqual(self.scene.settled_capture().data, glass.data)

    def test_5_survives_repeated_panel_surfaces(self):
        plain = self.show_only_blur()
        self.scene.set(glassAmount=62)

        def shown_after(**change):
            frames = self.scene.get("panelFrames")
            self.scene.set(**change)
            wait_for(lambda: self.scene.get("panelFrames") > frames, "panel frame", interval=0.002)

        for _ in range(50):
            shown_after(panelExists=True)
            self.scene.set(panelExists=False)
        shown_after(panelExists=True)
        for _ in range(50):
            self.scene.set(panelShown=False)
            shown_after(panelShown=True)
        self.assertIsNone(self.scene.program.poll(), "the program stopped")
        changed = changed_pixels(plain, self.scene.settled_capture())
        self.assertEqual(changed, expected_pixels((*ISLANDS, DOCK, PANEL)))

    def test_6_records_idle_processor_use(self):
        for name, amount in (("glass", 62), ("solid", 0)):
            self.scene.set(glassAmount=amount)
            self.scene.settled_capture()
            pids = {"kwin": self.scene.session.kwin, "program": self.scene.program.pid}
            before = {process: processor_seconds(pid) for process, pid in pids.items()}
            time.sleep(5)
            used = {process: (processor_seconds(pid) - before[process]) / 5 * 100 for process, pid in pids.items()}
            print(f"\n  idle, {name}: " + ", ".join(f"{process} {value:.1f}%" for process, value in used.items()))


class GlassWithoutBlurTest(unittest.TestCase):
    def test_starts_solid_when_the_compositor_cannot_blur(self):
        if not PROGRAM.exists():
            self.skipTest(f"Build first: {PROGRAM}")
        scene = GlassScene(before_start=GlassScene.unload_blur)
        self.addCleanup(scene.stop)
        scene.settled_capture()
        self.assertFalse(scene.get("blurAvailable"))
        self.assertFalse(scene.get("glass"))
        self.assertEqual(scene.settled_capture().pixel(720, 857), SOLID["light"])


def open_for_manual_use():
    scene = GlassScene()
    try:
        scene.session.start(QT_CLIENT)
        scene.set(panelExists=True)
        scene.session.launcher.wait()
    finally:
        scene.stop()


if __name__ == "__main__":
    if sys.argv[1:] == ["--open"]:
        open_for_manual_use()
    else:
        unittest.main(verbosity=2)

#!/usr/bin/env python3
"""Integration proof for spec 0008, R6 to R8: scales and resolutions in an unmodified KWin.

Draws in memory only, without any window on the desktop. The simulated monitors are the only ones changed.
Run after building tests/monitors-scale, tests/window-effect, tests/window-decoration and tests/nested-client:
    python3 tests/monitors-scale/integration/test_scale.py
"""

import math
import unittest

from monitors_scene import (BAR_HEIGHT, DOCK_HEIGHT, DOCK_MARGIN, DOCK_WIDTH, MonitorsScene, PROGRAM, buffer_sizes,
                            traced)
from decoration_scene import QT_CLIENT, wait_for
from effect_scene import PLUGINS
import screen

SCALES = (1, 1.25, 1.5, 2)
FRAME = {"x": 100, "y": 100, "width": 740, "height": 460}
CLIENT = {"x": 106, "y": 142, "width": 728, "height": 412}
CONTENT_RADIUS, DOCK_RADIUS, ISLAND_RADIUS = 11, 22, 13
ISLANDS = ((272, "left"), (160, "middle"), (284, "right"))
# Between the dark content and the light frame.
CONTENT_LIMIT = 110
BLACK, WHITE, RED = bytes(3), bytes((255,) * 3), bytes((255, 0, 0))
RESOLUTIONS = ((1280, 800), (1920, 1080), (2560, 1080), (2560, 1440), (3840, 2160))


def device_pixels(length, scale):
    """Rounded like KWin and Qt, unlike round() in Python."""
    return math.floor(length * scale + 0.5)


def content_edges(scale):
    """First and last device pixels of the content. KWin rounds the window first, and then the client inside it."""
    left, top = (device_pixels(FRAME[key], scale) + device_pixels(CLIENT[key] - FRAME[key], scale)
                 for key in ("x", "y"))
    return (left, top, left + device_pixels(CLIENT["width"], scale) - 1,
            top + device_pixels(CLIENT["height"], scale) - 1)


def is_red(color):
    return color[0] > 127 and color[1] < 64


def islands(width):
    """Logical rectangles of the three islands of the bar."""
    lefts = {"left": 8, "middle": (width - 160) / 2, "right": width - 8 - 284}
    return [(lefts[side], 7, size, BAR_HEIGHT - 7) for size, side in ISLANDS]


def dock(monitor):
    width, height = monitor["geometry"]["width"], monitor["geometry"]["height"]
    return (width - DOCK_WIDTH) / 2, height - DOCK_MARGIN - DOCK_HEIGHT, DOCK_WIDTH, DOCK_HEIGHT


def sharpness(image, x, y, width, height):
    """Mean difference between neighbor pixels; close to 0 where a checkerboard is blurred."""
    total = count = 0
    for line in range(round(y), round(y + height)):
        row = image.row(round(x), line, round(width))[1::3]
        total += sum(abs(a - b) for a, b in zip(row, row[1:]))
        count += len(row) - 1
    return total / count


def leaked_blur(image, shape, radius, scale):
    """Device pixels blurred outside the corners of a glass shape. The checkerboard is only black and white."""
    left, top, width, height = (length * scale for length in shape)
    radius, leaks = radius * scale, []
    # The drawn edge itself is antialiased. KWin rounds the region to device pixels at fractional scales.
    limit = radius + (1 if scale == int(scale) else 1.5)
    for center_x, x_range in ((left + radius, range(round(left) - 2, round(left + radius))),
                              (left + width - radius, range(round(left + width - radius), round(left + width) + 2))):
        for center_y, y_range in ((top + radius, range(round(top) - 2, round(top + radius))),
                                  (top + height - radius,
                                   range(round(top + height - radius), round(top + height) + 2))):
            for y in y_range:
                for x in x_range:
                    if (math.hypot(x + 0.5 - center_x, y + 0.5 - center_y) > limit
                            and image.row(x, y, 1) not in (BLACK, WHITE)):
                        leaks.append((x, y))
    return leaks


class ScaleTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        for path in (PROGRAM, PLUGINS, QT_CLIENT):
            if not path.exists():
                raise unittest.SkipTest(f"Build first: {path}")

    def start(self, **options):
        self.scene = MonitorsScene(**options)
        self.addCleanup(self.scene.stop)
        return self.scene.names

    def set_background(self, image, tiled):
        path = self.scene.session.home / f"background-{image.width}.png"
        image.save(path)
        self.scene.set_wallpaper(tiledBackground=tiled, background=path.as_uri())

    def set_checkerboard(self, name):
        self.set_background(screen.Image(2, 2, BLACK + WHITE + WHITE + BLACK), tiled=True)
        wait_for(lambda: sharpness(self.scene.capture(name), 20, 400, 40, 20) > 60, "checkerboard")

    def test_mixed_scales_keep_the_layout_and_draw_in_real_pixels(self):
        first, second = self.start(width=2400, height=1600)
        log = self.scene.session.home / "client.log"
        process = self.scene.open(*traced(log, QT_CLIENT))
        for one, other in zip(SCALES, SCALES[1:] + SCALES[:1]):
            with self.subTest(f"{one} and {other}"):
                self.scene.set_scale(first, one)
                self.scene.set_scale(second, other)
                # Logical positions and sizes do not depend on the scale.
                self.scene.wait_for_shell()
                for name, scale in ((first, one), (second, other)):
                    left = self.scene.monitors()[name]["geometry"]["x"]
                    self.scene.place(process.pid, {**FRAME, "x": left + FRAME["x"]})
                    expected = tuple(device_pixels(CLIENT[key], scale) for key in ("width", "height"))
                    wait_for(lambda: buffer_sizes(log)[-1] == expected, f"image of {expected} at {scale}")
                    bar = (2400, device_pixels(BAR_HEIGHT, scale))
                    wait_for(lambda: bar in buffer_sizes(self.scene.shell_log), f"bar image of {bar}")
                    capture = self.scene.capture(name)
                    self.assertEqual((capture.width, capture.height), (2400, 1600))

    def test_frame_and_glass_at_every_scale(self):
        name, = self.start(monitors=1, width=2400, height=1600)
        self.set_checkerboard(name)
        process = self.scene.open()
        for scale in SCALES:
            with self.subTest(scale=scale):
                self.scene.set_scale(name, scale)
                self.scene.wait_for_shell()
                self.scene.place(process.pid, FRAME)
                image = self.scene.capture(name)
                self.check_content_corners(image, scale)
                self.check_frame_sides(image, scale)
                # The shadow of the window would reach the bar.
                self.scene.change(process.pid, "w.minimized = true")
                wait_for(lambda: self.scene.window(process.pid)["minimized"], "minimized window")
                image, monitor = self.scene.capture(name), self.scene.monitors()[name]
                self.scene.change(process.pid, "w.minimized = false")
                shapes = [(shape, ISLAND_RADIUS) for shape in islands(monitor["geometry"]["width"])]
                for shape, radius in (*shapes, (dock(monitor), DOCK_RADIUS)):
                    x, y, width, height = (length * scale for length in shape)
                    self.assertLess(sharpness(image, x + radius * scale, y + 3 * scale, width - 2 * radius * scale,
                                              height - 6 * scale), 1, shape)
                    self.assertEqual(leaked_blur(image, shape, radius, scale), [], shape)

    def check_content_corners(self, image, scale):
        """The dark content must follow the same circle in the four corners."""
        left, top, right, bottom = content_edges(scale)
        radius = CONTENT_RADIUS * scale
        for x, step in ((left, 1), (right, -1)):
            for y, direction in ((top, 1), (bottom, -1)):
                for row in range(math.floor(radius)):
                    inset = next((n for n in range(math.ceil(radius))
                                  if image.pixel(x + n * step, y + row * direction)[1] < CONTENT_LIMIT), radius)
                    distance = math.hypot(radius - inset, radius - row - 0.5)
                    self.assertAlmostEqual(distance, radius, delta=0.9, msg=(scale, x, y, row, inset))

    def test_line_around_the_content_follows_the_corners(self):
        name, = self.start(monitors=1, width=2400, height=1600)
        self.scene.set_wallpaper(background="")
        process = self.scene.open()
        for scale in SCALES:
            with self.subTest(scale=scale):
                self.scene.set_scale(name, scale)
                self.scene.wait_for_shell()
                self.scene.place(process.pid, FRAME)
                image = self.scene.capture(name)
                left, top, right, bottom = content_edges(scale)
                # Up to two pixels outwards from each square corner, in line with its first two pixels.
                around = [(a, b) for a in range(-2, 2) for b in range(2)] + [(a, b) for a in range(2) for b in (-2, -1)]
                for x, step in ((left, 1), (right, -1)):
                    for y, direction in ((top, 1), (bottom, -1)):
                        tones = [image.pixel(x + a * step, y + b * direction)[1] for a, b in around]
                        # The line is darker than the frame. Its light outer edge passes close to the lower corners.
                        self.assertGreater(min(tones), image.pixel(x, y)[1] - 5, (x, y, tones))

    def check_frame_sides(self, image, scale):
        """Blurred glass, and no background between the content and the frame."""
        middle = round((CLIENT["y"] + CLIENT["height"] / 2) * scale)
        for edge, outwards in ((CLIENT["x"], -1), (CLIENT["x"] + CLIENT["width"], 1)):
            start = round(edge * scale)
            columns = range(start - round(4 * scale), start + round(4 * scale) + 1)
            for y in range(middle, middle + 6):
                values = [image.pixel(x, y)[1] for x in columns][::outwards]
                # Dark content, the darker line around it, and the light frame.
                self.assertTrue(all(a <= b + 2 for a, b in zip(values, values[1:])), (scale, edge, values))
        for x, y, width, height in ((FRAME["x"] + 1.5, 250, 3, 200), (FRAME["x"] + 736, 250, 2.5, 200),
                                    (FRAME["x"] + 40, FRAME["y"] + 455, 600, 3), (400, FRAME["y"] + 4, 200, 30)):
            self.assertLess(sharpness(image, x * scale, y * scale, max(3, width * scale), height * scale), 1, (x, y))

    def test_resolutions(self):
        name, = self.start(monitors=1)
        square = screen.Image(1440, 900, b"".join(
            BLACK * 620 + (RED if 350 <= y < 550 else BLACK) * 200 + BLACK * 620 for y in range(900)))
        for width, height in RESOLUTIONS:
            with self.subTest(f"{width}x{height}"):
                self.scene.set_resolution(name, width, height)
                self.scene.wait_for_shell()
                self.check_islands_and_dock(name)
                self.set_background(square, tiled=False)
                wait_for(lambda: self.scene.capture(name).row(width // 2, height // 2, 1) == RED, "red square")
                image = self.scene.capture(name)
                reds = [x for x in range(width) if is_red(image.pixel(x, height // 2))]
                lines = [y for y in range(height) if is_red(image.pixel(width // 2, y))]
                side = 200 * max(width / 1440, height / 900)
                self.assertAlmostEqual(len(reds), side, delta=2)
                self.assertAlmostEqual(len(lines), side, delta=2)
                self.assertAlmostEqual(reds[0] + reds[-1], width, delta=3)

    def check_islands_and_dock(self, name):
        """The glass shapes found on the screen, compared with the approved sizes."""
        self.set_checkerboard(name)
        image, monitor = self.scene.capture(name), self.scene.monitors()[name]
        expected = [(round(x), round(x + size)) for x, _, size, _ in islands(image.width)]
        self.assertEqual(glass_segments(image, 25), expected)
        x, y, width, height = dock(monitor)
        self.assertEqual(glass_segments(image, round(y + height / 2)), [(round(x), round(x + width))])


def glass_segments(image, y):
    """Start and end of each part of a row that does not show the black and white checkerboard."""
    segments = []
    for x in range(image.width):
        if image.row(x, y, 1) not in (BLACK, WHITE):
            if segments and segments[-1][1] == x:
                segments[-1][1] = x + 1
            else:
                segments.append([x, x + 1])
    return [tuple(segment) for segment in segments]


if __name__ == "__main__":
    unittest.main(verbosity=2)

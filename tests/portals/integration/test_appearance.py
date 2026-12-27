#!/usr/bin/env python3
"""Measures of our own screens on real pixels. The expected values come from .dlg in design/orla-kit.css."""

import unittest

from portal_client import ACCEPTED
from portal_scene import ACCENT as LIGHT_ACCENT, PortalScene
from portal_services import CONSENT

LIGHT, DARK = (255, 255, 255), (28, 43, 49)
ACCENT = {LIGHT: LIGHT_ACCENT, DARK: (92, 198, 207)}


class AppearanceTest(unittest.TestCase):
    def scene(self, **options):
        scene = PortalScene(CONSENT, **options)
        self.addCleanup(scene.close)
        return scene

    def panel(self, scene, color):
        """The dialog's rectangle in physical pixels, as x, y, width and height."""
        picture = scene.capture()
        middle = picture.height // 2
        columns = [x for x in range(picture.width) if picture.pixel(x, middle) == color]
        left, right = columns[0], columns[-1] + 1
        inside = left + 22
        rows = [y for y in range(picture.height) if picture.pixel(inside, y) == color]
        return picture, (left, rows[0], right - left, rows[-1] + 1 - rows[0])

    def assert_centered(self, picture, panel, scale=1):
        """Within the logical pixel that an odd size leaves over."""
        x, y, width, height = panel
        self.assertLessEqual(abs(2 * x + width - picture.width), 2 * scale)
        self.assertLessEqual(abs(2 * y + height - picture.height), 2 * scale)

    def test_measures_and_colors_in_both_themes(self):
        scene = self.scene()
        for color in (LIGHT, DARK):
            with self.subTest(color=color):
                scene.services.set_appearance(Theme="dark" if color == DARK else "light")
                request = scene.client.screenshot()
                scene.dialog()
                picture, panel = self.panel(scene, color)
                self.assertEqual(panel[2], 410)
                self.assert_centered(picture, panel)
                x, y, width, height = panel
                # Rounded by 20 px: the corner itself belongs to what is behind.
                self.assertNotEqual(picture.pixel(x + 3, y + 3), color)
                self.assertEqual(picture.pixel(x + 21, y + 2), color)
                # The main button ends 20 px from both edges.
                self.assertEqual(picture.pixel(x + width - 30, y + height - 22), ACCENT[color])
                self.assertEqual(picture.pixel(x + width - 30, y + height - 19), color)
                scene.keyboard.press("escape")
                request.wait()

    def test_fits_and_works_on_other_screens(self):
        for size, scale in (((1280, 800), 1), ((1920, 1080), 1), ((2560, 1080), 1), ((2880, 1800), 2),
                            ((2160, 1350), 1.5)):
            with self.subTest(size=size, scale=scale):
                scene = self.scene(size=size)
                if scale != 1:
                    scene.set_scale(scale)
                for _ in range(3):
                    scene.open_window()
                session = scene.client.create_share()
                request = scene.client.start_share(session)
                scene.dialog()
                picture, panel = self.panel(scene, LIGHT)
                self.assertAlmostEqual(panel[2], 410 * scale, delta=1)
                self.assert_centered(picture, panel, scale)
                self.assertGreaterEqual(panel[1], 16 * scale)
                scene.choose(3)
                self.assertEqual(request.wait()[0], ACCEPTED)
                scene.until(lambda: scene.marks(scale) == 1, "the notice")
                corner = scene.capture()
                self.assertEqual(corner.pixel(round(28 * scale), corner.height - round(41 * scale)), ACCENT[LIGHT])
                scene.close()

    def test_large_text_and_high_contrast_stay_on_the_screen(self):
        scene = self.scene()
        for _ in range(12):
            scene.open_window()
        scene.services.set_appearance(TextScale=135, HighContrast=True, Motion=False)
        session = scene.client.create_share()
        request = scene.client.start_share(session)
        scene.dialog()
        picture, panel = self.panel(scene, LIGHT)
        self.assert_centered(picture, panel)
        self.assertLessEqual(panel[3], picture.height - 32)
        # The last window of a list that scrolls, by keyboard only.
        scene.choose(13)
        self.assertEqual(request.wait()[0], ACCEPTED)


if __name__ == "__main__":
    unittest.main()

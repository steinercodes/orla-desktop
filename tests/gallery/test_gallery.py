"""Integration proof for spec 0011: the gallery in an unmodified nested KWin, in the three sizes of screen.

Runs without a window, in the build directory given by ORLA_BUILD_DIR (build/dev by default):
    python3 tests/gallery/test_gallery.py
Add --open [--size WIDTHxHEIGHT] to try the gallery by hand in a visible nested window, until that window is closed.
"""

import os
from pathlib import Path
import subprocess
import sys
import time
import unittest

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tests/support"))
from nested_session import NestedSession, wait_for  # noqa: E402
from pointer import Keyboard, Pointer  # noqa: E402
import screen  # noqa: E402

BUILD = Path(os.environ.get("ORLA_BUILD_DIR", ROOT / "build/dev"))
GALLERY = BUILD / "examples/gallery/orla_gallery"
OUTPUT = BUILD / "tests/gallery/output"
PAGES = ("appearance", "buttons", "fields", "choices", "icons", "text")
WINDOWS = "workspace.windowList().filter(w => w.resourceClass == 'orla-gallery')"
LIGHT_SHEET, DARK_SHEET = (0xFC, 0xFD, 0xFD), (0x11, 0x1B, 0x20)
# There is no portal in the private session.
EXPECTED_MESSAGE = "Failed to register with host portal"


class GalleryScene:
    def __init__(self, width, height, preferences=""):
        self.session = NestedSession(options=("--virtual", "--width", width, "--height", height))
        self.width, self.height = width, height
        self.programs = []
        self.preferences = self.session.config / "orlarc"
        if preferences:
            self.preferences.write_text(preferences, encoding="utf-8")

    def close(self):
        for program, messages in self.programs:
            if program.poll() is None:
                program.terminate()
                program.wait(5)
            messages.close()
        self.session.stop()

    def open(self, page=0):
        """Returns the KWin id of the new window."""
        before = self._ids()
        messages = open(self.session.home / f"messages-{len(self.programs)}", "w+b")
        environment = {**self.session.environment, "QT_FORCE_STDERR_LOGGING": "1"}
        self.programs.append((subprocess.Popen([GALLERY, "--page", str(page)], env=environment, stderr=messages), messages))
        window = wait_for(lambda: self._ids() - before, "gallery window").pop()
        # KWin lists a window before it gives it a place.
        wait_for(lambda: self.session.evaluate("String(workspace.activeWindow?.internalId)") == window, "active window")
        return window

    def close_all(self):
        """Closes the programs, and returns what they complained about."""
        complaints = []
        for program, messages in self.programs:
            program.terminate()
            program.wait(5)
            messages.seek(0)
            complaints += [line for line in messages.read().decode().splitlines() if EXPECTED_MESSAGE not in line]
            messages.close()
        self.programs.clear()
        wait_for(lambda: not self._ids(), "closed windows")
        return complaints

    def _ids(self):
        return set(self.session.evaluate(f"{WINDOWS}.map(w => String(w.internalId))"))

    def content(self, window):
        """The area of the program, without the decoration, once it is drawn."""
        area = self.session.evaluate(f"{WINDOWS}.find(w => String(w.internalId) == '{window}').clientGeometry")
        return tuple(round(area[key]) for key in ("x", "y", "width", "height"))

    def move(self, window, x, y):
        """A new window may still confirm its first size, and KWin then puts it back. So look again after each request."""
        def moved():
            self.session.evaluate(f"""(() => {{
                const window = {WINDOWS}.find(w => String(w.internalId) == '{window}');
                const {{width, height}} = window.frameGeometry;
                window.frameGeometry = {{x: {x}, y: {y}, width: Math.round(width), height: Math.round(height)}};
                return true;
            }})()""")
            time.sleep(0.3)
            return self.content(window)[0] == x

        wait_for(moved, f"window at {x}, {y}")

    def sheet_color(self, window):
        """An empty point of the content, near its bottom right corner."""
        x, y, width, height = self.content(window)
        self.last = screen.capture(self.session)
        return self.last.pixel(x + width - 40, y + height - 40)

    def wait_for_sheet(self, window, color):
        wait_for(lambda: self.sheet_color(window) == color, f"content with the color {color}")


class GalleryTest(unittest.TestCase):
    def scene(self, *arguments, **options):
        scene = GalleryScene(*arguments, **options)
        self.addCleanup(scene.close)
        return scene

    def check_every_page(self, width, height):
        OUTPUT.mkdir(parents=True, exist_ok=True)
        scene = self.scene(width, height)
        for number, page in enumerate(PAGES):
            with self.subTest(page=page):
                window = scene.open(number)
                x, y, content_width, content_height = scene.content(window)
                self.assertEqual((content_width, content_height), (1000, 680))
                self.assertTrue(x >= 0 and y >= 0 and x + content_width <= width and y + content_height <= height)
                scene.wait_for_sheet(window, LIGHT_SHEET)
                screen.settled_capture(scene.session).save(OUTPUT / f"{page}-{width}x{height}.png")
                self.assertEqual(scene.close_all(), [])

    def test_every_page_in_1280x800(self):
        self.check_every_page(1280, 800)

    def test_every_page_in_1440x900(self):
        self.check_every_page(1440, 900)

    def test_every_page_in_2560x1080(self):
        self.check_every_page(2560, 1080)

    def test_high_contrast_and_large_text(self):
        OUTPUT.mkdir(parents=True, exist_ok=True)
        scene = self.scene(1280, 800, preferences="[Appearance]\nTheme=dark\nHighContrast=true\nTextScale=135\n")
        for number, page in enumerate(PAGES):
            with self.subTest(page=page):
                window = scene.open(number)
                scene.wait_for_sheet(window, (0x06, 0x0C, 0x0E))
                screen.settled_capture(scene.session).save(OUTPUT / f"{page}-accessible.png")
                self.assertEqual(scene.close_all(), [])

    def test_change_reaches_another_open_program(self):
        scene = self.scene(2560, 1080)
        # Before the programs, that lose what it does until they know that there is one.
        pointer = Pointer(scene.session)
        self.addCleanup(pointer.close)
        first, second = scene.open(), scene.open(1)
        scene.move(first, 100, 100)
        scene.move(second, 1300, 100)
        for window in (first, second):
            scene.wait_for_sheet(window, LIGHT_SHEET)
        x, y, *_ = scene.content(first)
        pointer.click(x + 910, y + 132)  # "Escuro".
        for window in (first, second):
            scene.wait_for_sheet(window, DARK_SHEET)
        OUTPUT.mkdir(parents=True, exist_ok=True)
        screen.settled_capture(scene.session).save(OUTPUT / "two-programs.png")
        self.assertIn("Theme=dark", scene.preferences.read_text(encoding="utf-8"))
        self.assertEqual(scene.close_all(), [])
        # And it is still there for the next one.
        scene.wait_for_sheet(scene.open(), DARK_SHEET)

    def test_only_with_the_keyboard(self):
        scene = self.scene(1280, 800)
        keyboard = Keyboard(scene.session)
        self.addCleanup(keyboard.close)
        window = scene.open()
        scene.wait_for_sheet(window, LIGHT_SHEET)
        for _ in range(len(PAGES) + 1):
            keyboard.press("tab")
        keyboard.press("right")
        scene.wait_for_sheet(window, DARK_SHEET)
        self.assertEqual(scene.close_all(), [])


def open_by_hand():
    size = sys.argv[sys.argv.index("--size") + 1] if "--size" in sys.argv else "1440x900"
    width, height = size.split("x")
    # Two programs, to see a change in one reach the other. The session ends with its KWin window.
    session = NestedSession(options=("--width", width, "--height", height))
    try:
        programs = [session.start(GALLERY, "--page", str(page)) for page in (0, 1)]
        print("Galeria aberta. Feche a janela do KWin aninhado para terminar.", flush=True)
        while session.launcher.poll() is None and any(program.poll() is None for program in programs):
            time.sleep(0.5)
    finally:
        session.stop()


if __name__ == "__main__":
    if "--open" in sys.argv:
        open_by_hand()
    else:
        unittest.main(verbosity=2)

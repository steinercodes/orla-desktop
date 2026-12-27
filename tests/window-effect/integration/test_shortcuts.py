#!/usr/bin/env python3
"""Integration proof for spec 0007, R7 to R9: global shortcuts in an unmodified KWin.

Opens visible nested KWin windows for about 15 seconds. Run from a terminal in the Wayland desktop,
after building tests/window-effect, tests/window-decoration and tests/nested-client:
    python3 tests/window-effect/integration/test_shortcuts.py
"""

import json
from pathlib import Path
import queue
import subprocess
import sys
import threading
import time
import unittest

ROOT = Path(__file__).resolve().parents[3]
sys.path[:0] = [str(ROOT / "tests/window-decoration/integration"), str(ROOT / "tests/support")]
from decoration_scene import DecorationScene, wait_for  # noqa: E402
from pointer import Keyboard  # noqa: E402

PROGRAM = ROOT / "tests/window-effect/build/dev/orla-shortcut"
APPROVED_SHORTCUTS = ROOT / "dados/atalhos.json"
CTRL_K = b"\x0b"
# Without a Wayland display or its directory, the program can only reach the nested X server.
FRAMELESS_X11_TERMINAL = ("env", "-u", "WAYLAND_DISPLAY", "XDG_RUNTIME_DIR=/nonexistent",
                          "alacritty", "-o", "window.decorations='None'")
# Approved shortcuts that KWin 6.8.4 already uses. Who keeps each one is decided in Etapa 4.
CONFLICTS = {
    "Alt+F4": "Window Close",
    "Alt+Tab": "Walk Through Windows",
    "Meta+-": "view_zoom_out",
    "Meta+0": "view_actual_size",
    "Meta+=": "view_zoom_in",
    "Meta+D": "Show Desktop",
    "Meta+Down": "Window Quick Tile Bottom",
    "Meta+G": "Grid View",
    "Meta+Left": "Window Quick Tile Left",
    "Meta+PgDown": "Window Minimize",
    "Meta+PgUp": "Window Maximize",
    "Meta+Right": "Window Quick Tile Right",
    "Meta+T": "Edit Tiles",
    "Meta+Up": "Window Quick Tile Top",
    "Meta+W": "Overview",
}
QUIET_SECONDS = 1


class ShortcutProgram:
    def __init__(self, session, *arguments):
        self.process = session.start(PROGRAM, *arguments, stdin=subprocess.PIPE, stdout=subprocess.PIPE, text=True)
        self.events = queue.Queue()
        threading.Thread(target=self._read, daemon=True).start()

    def _read(self):
        for line in self.process.stdout:
            self.events.put(json.loads(line))

    def next(self, timeout=5):
        try:
            return self.events.get(timeout=timeout)
        except queue.Empty:
            return None

    def quit(self):
        self.process.stdin.close()
        return self.process.wait(5)


class ShortcutTest(unittest.TestCase):
    def setUp(self):
        self.scene = DecorationScene(wallpaper=False, options=("--global-shortcuts",))
        self.addCleanup(self.scene.stop)
        self.session = self.scene.session
        self.keyboard = Keyboard(self.session)
        self.addCleanup(self.keyboard.close)

    def program(self, *arguments):
        return ShortcutProgram(self.session, *arguments)

    def owners(self, *shortcuts):
        program = self.program("--owners", *shortcuts)
        lines = [program.next() for _ in shortcuts]
        self.assertEqual(program.process.wait(5), 0)
        return {line["shortcut"]: line.get("owners") for line in lines}

    def open_key_recorder(self):
        """A terminal that writes the bytes it receives to a file."""
        record = self.session.home / "keys"
        record.touch()
        window = self.scene.open(
            "alacritty", "-e", "sh", "-c", f"stty raw -echo; exec cat > '{record}'", private_home=True)
        wait_for(lambda: self.scene.window(window.pid)["active"], "focused terminal")
        # The terminal shows its window before the program inside it starts reading.
        def reads():
            self.keyboard.press("t")
            return b"t" in record.read_bytes()
        wait_for(reads, "terminal reading the keyboard", interval=0.3)
        return lambda: record.read_bytes().replace(b"t", b"")

    def test_shortcut_arrives_while_another_window_has_focus(self):
        received = self.open_key_recorder()
        program = self.program("Meta+K")
        self.assertEqual(program.next(), {"status": "registered", "owners": []})

        self.keyboard.press("meta", "k")
        self.assertEqual(program.next(), {"status": "triggered"})
        self.assertEqual(received(), b"")

        self.keyboard.press("ctrl", "k")
        wait_for(lambda: received() == CTRL_K, "Ctrl+K in the terminal")
        self.assertIsNone(program.next(QUIET_SECONDS))

    def test_key_returns_to_the_application_when_the_program_quits(self):
        received = self.open_key_recorder()
        program = self.program("Meta+K")
        self.assertEqual(program.next()["status"], "registered")
        self.assertEqual(program.quit(), 0)
        self.keyboard.press("meta", "k")
        wait_for(lambda: received() == b"k", "Meta+K in the terminal")
        self.assertIsNone(program.next(QUIET_SECONDS))

    def test_key_stays_reserved_after_a_crash_until_the_program_returns(self):
        """KWin 6.8.4 does not notice that the program is gone, so the shell must be restarted."""
        received = self.open_key_recorder()
        program = self.program("Meta+K")
        self.assertEqual(program.next()["status"], "registered")
        program.process.kill()
        program.process.wait(5)
        self.keyboard.press("meta", "k")
        time.sleep(QUIET_SECONDS)
        self.assertEqual(received(), b"")

        restarted = self.program("Meta+K")
        self.assertEqual(restarted.next(), {"status": "registered", "owners": []})
        self.keyboard.press("meta", "k")
        self.assertEqual(restarted.next(), {"status": "triggered"})

    def test_meta_alone_does_not_answer_inside_a_combination(self):
        program = self.program("Meta")
        self.assertEqual(program.next(), {"status": "registered", "owners": []})
        self.keyboard.press("meta")
        self.assertEqual(program.next(), {"status": "triggered"})
        self.keyboard.press("meta", "k")
        self.assertIsNone(program.next(QUIET_SECONDS))

    def test_shortcut_in_use_is_reported_and_left_alone(self):
        before = self.owners("Meta+T")
        self.assertEqual(before, {"Meta+T": ["kwin: Edit Tiles"]})
        program = self.program("Meta+T")
        self.assertEqual(program.next(), {"status": "taken", "owners": before["Meta+T"]})
        self.assertEqual(program.process.wait(5), 4)
        self.assertEqual(self.owners("Meta+T"), before)

    def test_known_conflicts_with_kwin(self):
        approved = [keys for entry in json.loads(APPROVED_SHORTCUTS.read_text()) for keys in entry["teclas"]]
        found = self.owners(*approved)
        self.assertNotIn(None, found.values())
        self.assertEqual({keys: names for keys, names in found.items() if names},
                         {keys: [f"kwin: {name}"] for keys, name in CONFLICTS.items()})

    def test_alt_f4_closes_an_x11_window_without_a_frame(self):
        window = self.scene.open(*FRAMELESS_X11_TERMINAL, private_home=True)
        state = self.scene.window(window.pid)
        self.assertEqual(state["frame"], state["client"])
        wait_for(lambda: self.scene.window(window.pid)["active"], "focused window")
        self.keyboard.press("alt", "f4")
        self.assertEqual(window.wait(10), 0)


if __name__ == "__main__":
    unittest.main(verbosity=2)

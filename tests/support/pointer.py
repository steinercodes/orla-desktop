"""Synthetic pointer and keyboard for a nested KWin session, through KWin's own fake input protocol."""

import struct
import time

import wayland_wire

INTERFACE = "org_kde_kwin_fake_input"
AUTHENTICATE, BUTTON, AXIS, MOVE_TO, KEY = 0, 2, 3, 9, 10
LEFT_BUTTON, RIGHT_BUTTON, MIDDLE_BUTTON = 0x110, 0x111, 0x112
# Linux key codes.
KEYS = {"ctrl": 29, "shift": 42, "alt": 56, "meta": 125, "escape": 1, "tab": 15, "enter": 28, "space": 57, " ": 57,
        "up": 103, "down": 108, "left": 105, "right": 106, "home": 102, "end": 107, "menu": 127, "backspace": 14, "delete": 111, "capslock": 58, ".": 52, ",": 51, "-": 12, "+": 78, "*": 55}
KEYS |= {letter: code for first, row in ((16, "qwertyuiop"), (30, "asdfghjkl"), (44, "zxcvbnm"))
         for code, letter in enumerate(row, first)}
KEYS |= {digit: code for code, digit in enumerate("1234567890", 2)}
KEYS |= {"volumeup": 115, "volumedown": 114, "mute": 113, "micmute": 248, "brightnessup": 225, "brightnessdown": 224, "power": 116}
KEYS |= {"playpause": 164, "pause": 201, "stop": 166, "next": 163, "previous": 165}
KEYS |= {"pageup": 104, "pagedown": 109, "=": 13} | {f"f{number}": 58 + number for number in range(1, 11)}


class FakeInput:
    def __init__(self, session):
        # By its name, or by the runtime directory of its own that an installed session of the tests has.
        if not (session.socket.name.startswith("orla-dev-") or session.socket.parents[1].name.startswith("orla-runtime-")):
            raise AssertionError("Refusing to send input outside a nested session")
        self.session = session
        self.connection = wayland_wire.Connection(session.socket)
        self.device = self.connection.bind(INTERFACE, 4)
        self._send(AUTHENTICATE, wayland_wire.string("orla-proof") + wayland_wire.string("integration test"))

    def _send(self, opcode, body):
        self.connection.request(self.device, opcode, body)
        self.connection.roundtrip()

    def close(self):
        self.connection.close()


class Keyboard(FakeInput):
    def hold(self, name):
        self._send(KEY, struct.pack("<II", KEYS[name], 1))
        time.sleep(0.05)

    def release(self, name):
        self._send(KEY, struct.pack("<II", KEYS[name], 0))
        time.sleep(0.05)

    def press(self, *names):
        """Press keys together and release them in the opposite order."""
        for name in names:
            self._send(KEY, struct.pack("<II", KEYS[name], 1))
            time.sleep(0.03)
        for name in reversed(names):
            self._send(KEY, struct.pack("<II", KEYS[name], 0))
            time.sleep(0.03)

    def type(self, text):
        """Only characters with the same key on every QWERTY layout, because the session uses the system's layout."""
        for character in text:
            self.press(*(("shift", character.lower()) if character.isupper() else (character,)))


class Pointer(FakeInput):
    def move(self, x, y):
        self._send(MOVE_TO, struct.pack("<ii", round(x * 256), round(y * 256)))

    def press(self, button=LEFT_BUTTON):
        self._send(BUTTON, struct.pack("<II", button, 1))

    def release(self, button=LEFT_BUTTON):
        self._send(BUTTON, struct.pack("<II", button, 0))

    def turn(self, steps):
        """The wheel, up with a positive number."""
        for _ in range(abs(steps)):
            self._send(AXIS, struct.pack("<Ii", 0, (-10 if steps > 0 else 10) * 256))
            time.sleep(0.05)

    def check_position(self, x, y):
        """The real mouse also moves this pointer whenever it crosses the nested window."""
        position = self.session.evaluate("workspace.cursorPos")
        if abs(position["x"] - x) > 1 or abs(position["y"] - y) > 1:
            raise AssertionError(f"The real mouse moved over the nested window: {position}. Run the test again.")

    def click(self, x, y, times=1, button=LEFT_BUTTON):
        self.move(x, y)
        for _ in range(times):
            self.press(button)
            time.sleep(0.03)
            self.release(button)
            time.sleep(0.03)
        self.check_position(x, y)

    def drag(self, start, end, steps=10):
        self.move(*start)
        self.press()
        for step in range(1, steps + 1):
            self.move(*(a + (b - a) * step / steps for a, b in zip(start, end)))
            time.sleep(0.02)
        self.release()
        self.check_position(*end)

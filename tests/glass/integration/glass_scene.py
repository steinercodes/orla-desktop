"""Drives the glass proof program inside a nested KWin session."""

import json
from pathlib import Path
import subprocess
import sys

ROOT = Path(__file__).resolve().parents[3]
sys.path.insert(0, str(ROOT / "tests/support"))
from nested_session import NestedSession, wait_for  # noqa: E402
import screen  # noqa: E402

PROGRAM = ROOT / "tests/glass/build/dev/orla-glass"
REFERENCE = ROOT / "referencias/18-estilo-ilhas.jpg"
# Shapes at 1440 x 900: x, y, width, height, radius.
ISLANDS = ((8, 7, 272, 36, 13), (640, 7, 160, 36, 13), (1148, 7, 284, 36, 13))
DOCK = (428, 824, 584, 66, 22)
# KWin's 1 to 15 scale; chosen with calibrate.py.
BLUR_STRENGTH = 8
# The prototype has no noise, and KWin's is random at every start.
NOISE_STRENGTH = 0


class GlassScene:
    def __init__(self, before_start=None):
        self.session = NestedSession()
        try:
            self.set_blur_strength(BLUR_STRENGTH)
            if before_start:
                before_start(self)
            self.program = self.session.start(PROGRAM, "--commands", stdin=subprocess.PIPE,
                                              stdout=subprocess.PIPE, text=True, bufsize=1)
            self.get("blurAvailable")
        except BaseException:
            self.session.stop()
            raise

    def _command(self, *words):
        self.program.stdin.write(" ".join(words) + "\n")
        reply = json.loads(self.program.stdout.readline())
        if len(reply) != 1:
            raise AssertionError(f"Rejected command: {words}")
        return reply[0]

    def get(self, name):
        return self._command("get", name)

    def set(self, **properties):
        for name, value in properties.items():
            self._command("set", name, json.dumps(value))

    def set_blur_strength(self, strength):
        (self.session.config / "kwinrc").write_text(
            f"[Effect-blur]\nBlurStrength={strength}\nNoiseStrength={NOISE_STRENGTH}\n")
        self._effects("reconfigureEffect")

    def load_blur(self):
        self._effects("loadEffect")

    def unload_blur(self):
        self._effects("unloadEffect")

    def _effects(self, method):
        self.session.call("/Effects", "org.kde.kwin.Effects", method, "s", "blur")

    def settled_capture(self):
        return screen.settled_capture(self.session)

    def stop(self):
        self.session.stop()

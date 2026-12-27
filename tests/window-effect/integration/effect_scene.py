"""Nested KWin session with the Orla frame and the corners effect of spec 0007."""

import json
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[3]
sys.path[:0] = [str(ROOT / "tests/window-decoration/integration"), str(ROOT / "tests/support")]
from decoration_scene import DecorationScene  # noqa: E402

PLUGINS = ROOT / "tests/window-effect/build/dev/plugins"
EFFECT, BROKEN, FOREIGN = "orla-proof-corners", "orla-proof-corners-broken", "orla-proof-corners-foreign"


class EffectScene(DecorationScene):
    def __init__(self, **options):
        super().__init__(plugins=PLUGINS, **options)

    def effect(self, method, name=EFFECT):
        reply = self.session.call("/Effects", "org.kde.kwin.Effects", method, "s", name)
        return reply[0] if reply else None

    def set_wallpaper(self, **properties):
        for name, value in properties.items():
            self.wallpaper.stdin.write(f"set {name} {json.dumps(value)}\n")
            self.wallpaper.stdout.readline()

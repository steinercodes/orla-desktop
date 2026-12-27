"""Nested KWin session with simulated monitors, the shell surfaces of spec 0008, and the Orla frame and corners."""

from pathlib import Path
import re
import subprocess
import sys

ROOT = Path(__file__).resolve().parents[3]
sys.path[:0] = [str(ROOT / part) for part in (
    "tests/window-effect/integration", "tests/window-decoration/integration", "tests/support")]
from decoration_scene import GEOMETRY, wait_for  # noqa: E402
from effect_scene import EffectScene  # noqa: E402
import kscreen  # noqa: E402
import screen  # noqa: E402

PROGRAM = ROOT / "tests/monitors-scale/build/dev/orla-monitors"
WINDOWED, WINDOWLESS = (), ("--virtual",)
# Logical sizes of the Ilhas style, from design/orla-janelas.js and spec 0003.
BAR_HEIGHT, TOP, BOTTOM = 43, 51, 86
DOCK_WIDTH, DOCK_HEIGHT, DOCK_MARGIN = 584, 66, 10


def near(values, expected):
    """KWin rounds sizes to device pixels, which are smaller than one logical pixel."""
    return all(abs(a - b) < 1 for a, b in zip(values, expected, strict=True))


def traced(log, *command):
    """Command that writes its Wayland messages to a file."""
    return ("env", "WAYLAND_DEBUG=1", "sh", "-c", 'log=$0; exec "$@" 2> "$log"', log, *command)


def buffer_sizes(log):
    """Sizes in device pixels of the images that a traced program made for KWin, oldest first."""
    pattern = r"zwp_linux_buffer_params_v1#\d+\.create(?:_immed\(new id wl_buffer#\d+, |\()(\d+), (\d+),"
    return [(int(width), int(height)) for width, height in re.findall(pattern, log.read_text(errors="replace"))]


class MonitorsScene(EffectScene):
    def __init__(self, mode=WINDOWLESS, monitors=2, width=1440, height=900):
        super().__init__(wallpaper=False,
                         options=(*mode, "--outputs", monitors, "--width", width, "--height", height))
        try:
            if not self.effect("loadEffect"):
                raise AssertionError("The corners effect did not load")
            self.start_shell()
            self.names = self.order()
            # A new KWin numbers its monitors from 0, which libkscreen cannot change reliably.
            self.kscreen(*(f"output.{name}.priority.{number}" for number, name in enumerate(self.names, 1)))
            self.wait_for_shell()
        except BaseException:
            self.session.stop()
            raise

    def start_shell(self):
        self.shell_log = self.session.home / "shell.log"
        self.wallpaper = self.session.start(*traced(self.shell_log, PROGRAM, "--commands"), stdin=subprocess.PIPE,
                                            stdout=subprocess.PIPE, text=True, bufsize=1)

    def kscreen(self, *settings):
        kscreen.configure(self.session, *settings)

    def monitors(self):
        """Logical geometry, scale and work area of each monitor, by name."""
        return {monitor.pop("name"): monitor for monitor in self.session.evaluate(
            "workspace.screens.map(s => ({name: s.name, scale: s.devicePixelRatio, geometry: s.geometry,"
            "work: workspace.clientArea(KWin.MaximizeArea, s, workspace.currentDesktop)}))")}

    def order(self):
        """The first one is the primary."""
        return self.session.evaluate("workspace.screenOrder.map(s => s.name)")

    def set_primary(self, name):
        others = [other for other in self.order() if other != name]
        self.kscreen(*(f"output.{each}.priority.{number}" for number, each in enumerate([name, *others], 1)))
        wait_for(lambda: self.order()[0] == name, f"{name} as primary")

    def set_scale(self, name, scale):
        self.kscreen(f"output.{name}.scale.{scale}")
        wait_for(lambda: self.monitors()[name]["scale"] == scale, f"{name} at {scale}")

    def set_resolution(self, name, width, height):
        self.kscreen(f"output.{name}.addCustomMode.{width}.{height}.60000.full")
        self.kscreen(f"output.{name}.mode.{width}x{height}@60")
        scale = self.monitors()[name]["scale"]
        wait_for(lambda: self.monitors()[name]["geometry"]["width"] == width / scale, f"{name} at {width}x{height}")

    def disconnect(self, name):
        self.kscreen(f"output.{name}.disable")
        wait_for(lambda: name not in self.monitors(), f"{name} gone")

    def reconnect(self, name):
        self.kscreen(f"output.{name}.enable")
        wait_for(lambda: name in self.monitors(), f"{name} back")

    def surfaces(self):
        """Shell surfaces as KWin placed them, relative to their monitor.

        KWin keeps closed windows of a lost monitor for a closing animation that only ends when a monitor returns.
        """
        rows = self.session.evaluate(
            f"workspace.stackingOrder.filter(w => w.pid === {self.wallpaper.pid} && !w.deleted)"
            ".map(w => [w.output.name, w.layer,"
            "w.frameGeometry.x - w.output.geometry.x, w.frameGeometry.y - w.output.geometry.y,"
            "w.frameGeometry.width, w.frameGeometry.height, w.output.geometry.width])")
        # KWin does not tell scripts the name of a surface, only its layer.
        return sorted((name, "wallpaper" if layer == 0 else "bar" if width == screen else "dock",
                       x, y, width, height) for name, layer, x, y, width, height, screen in rows)

    def expected_surfaces(self):
        """Wallpaper and bar on every monitor, and one dock on the primary."""
        rows, primary = [], self.order()[0]
        for name, monitor in self.monitors().items():
            width, height = monitor["geometry"]["width"], monitor["geometry"]["height"]
            rows += [(name, "wallpaper", 0, 0, width, height), (name, "bar", 0, 0, width, BAR_HEIGHT)]
            if name == primary:
                rows.append((name, "dock", (width - DOCK_WIDTH) / 2, height - DOCK_MARGIN - DOCK_HEIGHT,
                             DOCK_WIDTH, DOCK_HEIGHT))
        return sorted(rows)

    def expected_work_area(self, name):
        geometry = self.monitors()[name]["geometry"]
        bottom = BOTTOM if name == self.order()[0] else 0
        return {"x": geometry["x"], "y": geometry["y"] + TOP, "width": geometry["width"],
                "height": geometry["height"] - TOP - bottom}

    def has_expected_shell(self):
        found, expected = self.surfaces(), self.expected_surfaces()
        return ([row[:2] for row in found] == [row[:2] for row in expected]
                and all(near(a[2:], b[2:]) for a, b in zip(found, expected))
                and all(near([monitor["work"][key] for key in GEOMETRY], self.expected_work_area(name).values())
                        for name, monitor in self.monitors().items()))

    def wait_for_shell(self):
        try:
            wait_for(self.has_expected_shell, "shell surfaces")
        except AssertionError as error:
            error.add_note(f"Found: {self.surfaces()}\nExpected: {self.expected_surfaces()}\n{self.monitors()}")
            raise

    def capture(self, name):
        return screen.settled_capture(self.session, name)

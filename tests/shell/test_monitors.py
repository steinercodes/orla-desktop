"""Spec 0012, R12: one to three monitors that come, go and change their scale."""

import math
import re
import unittest

from shell_scene import REFERENCE, ShellTest, near, wait_for
import kscreen

WITH_DOCK = REFERENCE["ilhas 1440x900"]["area"]
ONLY_BAR = [8, 51, 1424, 841]  # The gap of 8 also at the bottom.


class MonitorsTest(ShellTest):
    def monitors(self):
        """Position, size and scale by name."""
        return {monitor["name"]: monitor for monitor in self.session.evaluate(
            "workspace.screens.map(s => ({name: s.name, scale: s.devicePixelRatio, x: s.geometry.x, y: s.geometry.y,"
            "width: s.geometry.width, height: s.geometry.height}))")}

    def order(self):
        return self.session.evaluate("workspace.screenOrder.map(s => s.name)")

    def set_order(self, *names):
        kscreen.configure(self.session, *(f"output.{name}.priority.{number}" for number, name in enumerate(names, 1)))
        wait_for(lambda: self.order()[:len(names)] == list(names), f"{names[0]} as the primary")

    def check_areas(self, primary, names):
        """The work area of each monitor tells which one has the dock. No other surface may be left."""
        def right():
            places = self.monitors()
            if sorted(places) != sorted(names):
                return False
            for name in names:
                x, y, width, height = self.scene.work_area(name)
                if not near((x - places[name]["x"], y - places[name]["y"], width, height),
                            WITH_DOCK if name == primary else ONLY_BAR):
                    return False
            # On each one the background, the bar, the clock and two reservations of the four that have a size.
            by_output = {name: sum(w["output"] == name for w in self.scene.surfaces()) for name in names}
            return by_output[primary] == max(by_output.values()) and len(set(by_output.values())) <= 2
        wait_for(right, f"the dock only on {primary} of {names}")

    def test_monitors_come_and_go(self):
        scene = self.open(outputs=3)
        names = sorted(self.monitors())
        self.set_order(*names)
        self.check_areas(names[0], names)
        window = self.start_application()
        for name in names:
            self.capture(f"monitor-{names.index(name) + 1}", name)
        self.set_order(names[1], names[0], names[2])
        self.check_areas(names[1], names)
        # The primary one goes away, and then another.
        kscreen.configure(self.session, f"output.{names[1]}.disable")
        wait_for(lambda: names[1] not in self.monitors(), "one monitor less")
        self.check_areas(self.order()[0], [names[0], names[2]])
        kscreen.configure(self.session, f"output.{names[2]}.disable")
        self.check_areas(names[0], names[:1])
        kscreen.configure(self.session, *(f"output.{name}.enable" for name in names[1:]))
        wait_for(lambda: len(self.monitors()) == 3, "three monitors again")
        self.check_areas(self.order()[0], names)
        self.assertEqual([w["id"] for w in scene.applications()], [window])
        self.assertIsNone(scene.process.poll())
        self.assertEqual(self.complaints(), [])

    def test_menu_closes_from_another_monitor(self):
        scene = self.open(outputs=2)
        names = sorted(self.monitors())
        self.set_order(*names)
        self.check_areas(names[0], names)
        first, second = (self.monitors()[name] for name in names)
        wait_for(lambda: len(scene.surfaces()) == 15, "seven surfaces for each monitor, and the dock")
        self.pause()

        def over_everything():
            return sum(window["layer"] == 9 for window in scene.surfaces())

        # The menu itself, and on the other monitor what notices the click.
        for here, there in ((first, second), (second, first)):
            self.pointer.click(here["x"] + 25, here["y"] + 25)
            wait_for(lambda: over_everything() == 2, "the menu of Orla")
            self.pointer.click(there["x"] + 500, there["y"] + 500)
            wait_for(lambda: over_everything() == 0, "no menu")
        scene.command("ToggleLauncher")
        wait_for(lambda: over_everything() == 2, "the menu of applications")
        self.pointer.click(second["x"] + 500, second["y"] + 500)
        wait_for(lambda: over_everything() == 0, "no menu of applications")
        self.assertEqual(self.complaints(), [])

    def drawn_sizes(self, start):
        """Of the pictures that the shell gave to KWin after this place of the log."""
        with open(self.log_path, "rb") as log:
            log.seek(start)
            messages = log.read().decode(errors="replace")
        return {tuple(map(int, size)) for size in re.findall(
            r"zwp_linux_buffer_params_v1#\d+\.create(?:_immed\(new id wl_buffer#\d+, |\()(\d+), (\d+),", messages)}

    def check_scales(self, width, height, scales):
        """The shell draws in the real resolution of the monitor: nothing is stretched by the compositor."""
        scene = self.open((width, height), environment={"WAYLAND_DEBUG": "1"})
        [name] = self.monitors()
        for scale in scales:
            with self.subTest(scale=scale):
                before = self.log_path.stat().st_size
                kscreen.configure(self.session, f"output.{name}.scale.{scale}")
                wait_for(lambda: self.monitors()[name]["scale"] == scale, f"the scale {scale}")
                bottom = WITH_DOCK[1] + WITH_DOCK[3] - 900
                wait_for(lambda: near(scene.work_area(), (8, 51, width / scale - 16, height / scale + bottom - 51)),
                         "the work area")
                self.capture(f"scale-{width}x{height}-{scale}")
                if scale > 1:
                    # The bar with its shadow, from side to side, and the wallpaper. 2560 / 1.5 is not a whole number, and
                    # Wayland only has whole ones: the last pixel is outside of the monitor.
                    side = math.floor(round(width / scale) * scale + 0.5)
                    wanted = {(side, round(95 * scale + 0.01)), (side, height)}
                    wait_for(lambda: wanted <= self.drawn_sizes(before), f"{wanted}, not only {self.drawn_sizes(before)}")
        self.assertIsNone(scene.process.poll())

    def test_scales(self):
        self.check_scales(2880, 1800, (1, 1.25, 1.5, 2))

    def test_scales_2560x1440(self):
        self.check_scales(2560, 1440, (1, 1.25, 1.5))

    def test_scales_3840x2160(self):
        self.check_scales(3840, 2160, (1, 1.25, 1.5, 2))


if __name__ == "__main__":
    unittest.main(verbosity=2)

"""Windows that take a part of the screen, for the tests that need them (spec 0013)."""

from shell_scene import STYLES, ShellTest, near, wait_for

HALF, WHOLE = 0.5, 1
LEFT, RIGHT = (0, 0, HALF, WHOLE), (HALF, 0, HALF, WHOLE)
TOP_RIGHT, BOTTOM_LEFT = (HALF, 0, HALF, HALF), (0, HALF, HALF, HALF)


class PlacedWindows(ShellTest):
    def zone(self, style, place):
        """wm.zone() of design/orla-janelas.js."""
        x, y, width, height = self.reference(style)["area"]
        gap = STYLES[style]["gap"]
        return [x + place[0] * (width + gap), y + place[1] * (height + gap),
                place[2] * (width + gap) - gap, place[3] * (height + gap) - gap]

    def area(self, window):
        return next(w["area"] for w in self.scene.applications() if w["id"] == window)

    def check_area(self, window, expected, description="its place", distance=1):
        wait_for(lambda: near(self.area(window), expected, distance), f"{description}: {expected}, not {self.area(window)}", 5)

    def grab(self, window, *point, part=1 / 3):
        """Drags it by this part of the title to this point, and holds it there."""
        self.scene.in_window(window, "workspace.activeWindow = w; workspace.raiseWindow(w)")
        x, y, width, _ = self.area(window)
        start = x + width * part, y + 12
        self.pointer.move(*start)
        self.pause(0.1)
        self.pointer.press()
        self.pause(0.05)
        for step in range(1, 13):
            self.pointer.move(*(a + (b - a) * step / 12 for a, b in zip(start, point)))
            self.pause(0.01)
        self.pause(0.2)

    def drop(self, window, *point):
        self.grab(window, *point)
        self.pointer.release()

    def open_windows(self, count, **options):
        """Over the empty desktop, each at its own place."""
        scene = self.open(**options)
        windows = [self.start_application() for _ in range(count)]
        for i, window in enumerate(windows):
            scene.place(window, 200 + 90 * i, 150 + 60 * i, 500, 300)
        return windows

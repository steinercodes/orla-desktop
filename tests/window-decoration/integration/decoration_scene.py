"""Nested KWin session that decorates windows with the plugin of this proof."""

from pathlib import Path
import subprocess
import sys

ROOT = Path(__file__).resolve().parents[3]
sys.path[:0] = [str(ROOT / "tests/support"), str(ROOT / "tests/glass/integration")]
from glass_scene import BLUR_STRENGTH, NOISE_STRENGTH, PROGRAM as WALLPAPER_PROGRAM  # noqa: E402
from nested_session import NestedSession, wait_for  # noqa: E402

PLUGINS = ROOT / "tests/window-decoration/build/dev/plugins"
QT_CLIENT = ROOT / "tests/nested-client/build/dev/orla-nested-client"
ORLA, REFUSING, BREEZE = "org.orla.proof.decoration", "org.orla.proof.refusing", "org.kde.breeze"
# Outer frame of the window in referencias/32-app-terminal.jpg.
REFERENCE_FRAME = {"x": 290, "y": 163, "width": 740, "height": 460}
GEOMETRY = ("x", "y", "width", "height")


class DecorationScene:
    def __init__(self, wallpaper=True, plugins=PLUGINS, options=()):
        self.session = NestedSession(options=("--plugin-path", plugins, "--xwayland", *options))
        try:
            self.configure()
            self.session.call("/Effects", "org.kde.kwin.Effects", "reconfigureEffect", "s", "blur")
            self.wait_for_plugin(ORLA)
            if wallpaper:
                self.wallpaper = self.session.start(WALLPAPER_PROGRAM, "--commands", stdin=subprocess.PIPE,
                                                    stdout=subprocess.PIPE, text=True, bufsize=1)
        except BaseException:
            self.session.stop()
            raise

    def configure(self, library=ORLA, glass=62, disabled=False):
        (self.session.config / "kwinrc").write_text(
            f"[Effect-blur]\nBlurStrength={BLUR_STRENGTH}\nNoiseStrength={NOISE_STRENGTH}\n"
            f"[org.kde.kdecoration2]\nlibrary={library}\nNoPlugin={str(disabled).lower()}\n"
            f"[OrlaDecorationProof]\nGlass={glass}\n")
        self.session.call("/KWin", "org.kde.KWin", "reconfigure")

    def loaded_plugin(self):
        """KWin only reports a plugin after loading it."""
        lines = self.session.call("/KWin", "org.kde.KWin", "supportInformation")[0].splitlines()
        return next((line.split(":", 1)[1].strip() for line in lines if line.startswith("Plugin:")), "")

    def wait_for_plugin(self, library):
        # KWin applies a new configuration 200 ms later; a window opening right then can keep the old frame.
        wait_for(lambda: self.loaded_plugin() == library, f"plugin {library}")

    def windows(self, pid):
        """State of the windows of one process, as KWin sees them."""
        return self.session.evaluate(
            f"workspace.stackingOrder.filter(w => w.pid === {pid} && w.normalWindow).map(w => ({{"
            "id: String(w.internalId), active: w.active, minimized: w.minimized, maximized: w.maximizeMode,"
            "frame: w.frameGeometry, client: w.clientGeometry}))")

    def window(self, pid):
        windows = self.windows(pid)
        return windows[0] if len(windows) == 1 else None

    def open(self, *command, **options):
        process = self.session.start(*(command or (QT_CLIENT,)), **options)
        wait_for(lambda: self.window(process.pid), f"window of {command or QT_CLIENT.name}", timeout=20)
        return process

    def change(self, pid, statement):
        self.session.evaluate(
            f"workspace.stackingOrder.filter(w => w.pid === {pid} && w.normalWindow)"
            f".map(w => {{ {statement}; return true; }})")

    def place(self, pid, frame):
        """Repeats the request: an answer of the client to an older one, as after a new scale, brings that one back."""
        statement = "w.frameGeometry = {{x: {x}, y: {y}, width: {width}, height: {height}}}".format(**frame)

        def placed():
            if self.has_frame(pid, frame):
                return True
            self.change(pid, statement)
            return False

        try:
            wait_for(placed, f"window {pid} at {frame}")
        except AssertionError as error:
            error.add_note(f"Found: {self.window(pid)}")
            raise

    def has_frame(self, pid, frame):
        return all(self.window(pid)["frame"][key] == frame[key] for key in GEOMETRY)

    def title_height(self, pid):
        window = self.window(pid)
        return round(window["client"]["y"] - window["frame"]["y"])

    def close_window(self, process):
        self.change(process.pid, "w.closeWindow()")
        process.wait(10)

    def stop(self):
        self.session.stop()

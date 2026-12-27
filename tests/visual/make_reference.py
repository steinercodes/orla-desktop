#!/usr/bin/env python3
"""Draw the reference images and measures of the common controls with the installed Firefox.

The pages use the frozen style sheet of design/, so the result shows the prototype itself. Firefox runs without a
window, with a disposable profile and home, and only talks to a server on 127.0.0.1. Run it only when the pages or
the list of cells change; the tests use the files it leaves in tests/visual/reference.
"""

from http.server import SimpleHTTPRequestHandler, ThreadingHTTPServer
import json
import os
from pathlib import Path
import re
import subprocess
import sys
import tempfile
import threading
import time

ROOT = Path(__file__).resolve().parents[2]
REFERENCE = ROOT / "tests/visual/reference"
SIZE = (1440, 1920)
ICON_SHEET = (800, 512)
SCALES = {"100": 1, "125": 1.25, "150": 1.5, "200": 2}
TIMEOUT = 60


def icon_paths():
    text = (ROOT / "qml/Orla/IconPaths.qml").read_text(encoding="utf-8")
    return dict(re.findall(r'"(\w+)": "([^"]+)"', text))


def icon_names():
    return sorted(path.stem for path in (ROOT / "qml/Orla/icons").glob("*.svg"))


class Handler(SimpleHTTPRequestHandler):
    result = None
    received = threading.Event()

    def __init__(self, *arguments, **options):
        super().__init__(*arguments, directory=str(ROOT), **options)

    def do_GET(self):
        if self.path in ("/icon-paths", "/icon-names"):
            body = json.dumps(icon_paths() if self.path == "/icon-paths" else icon_names()).encode()
            self.send_response(200)
            self.send_header("Content-Type", "application/json")
            self.send_header("Content-Length", str(len(body)))
            self.end_headers()
            self.wfile.write(body)
        elif self.path == "/hold":
            # An image in the page. Firefox takes the picture when everything has loaded, so this delays it.
            Handler.received.wait(TIMEOUT / 2)
            time.sleep(0.3)
            self.send_error(404)
        elif self.path.startswith(("/design/", "/tests/visual/")):
            super().do_GET()
        else:
            self.send_error(404)

    def do_POST(self):
        Handler.result = json.loads(self.rfile.read(int(self.headers["Content-Length"])))
        self.send_response(204)
        self.end_headers()
        Handler.received.set()

    def log_message(self, *_):
        pass


def render(address, image, size=SIZE):
    """Open one page without a window. Returns what the page measured."""
    Handler.received.clear()
    with tempfile.TemporaryDirectory(prefix="orla-reference-") as home:
        environment = {"HOME": home, "PATH": os.environ["PATH"], "XDG_RUNTIME_DIR": home, "MOZ_HEADLESS": "1",
                       "LANG": "C.UTF-8"}
        profile = Path(home) / "profile"
        profile.mkdir()
        subprocess.run(
            ["firefox", "--headless", "--no-remote", "--profile", str(profile),
             f"--window-size={size[0]},{size[1]}", "--screenshot", str(image), address],
            env=environment, check=True, timeout=TIMEOUT, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    if not Handler.received.wait(5):
        sys.exit(f"FAIL: {address} measured nothing")
    if isinstance(Handler.result, dict) and "error" in Handler.result:
        sys.exit(f"FAIL: {Handler.result['error']}")
    return Handler.result


def write_json(name, value):
    (REFERENCE / name).write_text(json.dumps(value, indent=1, ensure_ascii=False) + "\n", encoding="utf-8")


def main():
    REFERENCE.mkdir(exist_ok=True)
    server = ThreadingHTTPServer(("127.0.0.1", 0), Handler)
    threading.Thread(target=server.serve_forever, daemon=True).start()
    base = f"http://127.0.0.1:{server.server_port}/tests/visual"
    try:
        for theme in ("light", "dark"):
            measures = render(f"{base}/controls.html?theme={theme}", REFERENCE / f"controls-{theme}.png")
        write_json("controls.json", measures)
        for name, scale in SCALES.items():
            # The zoom of the page: the picture of Firefox ignores its scale of the screen.
            size = [int(length * scale) for length in ICON_SHEET]
            cells = render(f"{base}/icons.html?scale={scale}", REFERENCE / f"icons-{name}.png", size)
        write_json("icons.json", cells)
        with tempfile.TemporaryDirectory() as unused:
            write_json("text.json", render(f"{base}/text.html", Path(unused) / "text.png"))
    finally:
        server.shutdown()
    print(f"PASS: reference written to {REFERENCE.relative_to(ROOT)}")


if __name__ == "__main__":
    main()

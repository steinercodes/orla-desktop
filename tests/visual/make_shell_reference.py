#!/usr/bin/env python3
"""Measure and draw the bar, the dock and the clock of the prototype, in its six styles, with the installed Firefox.

This is the frozen page of design/ itself, with two pinned applications and without the parts that Orla does not have.
As when it is opened by hand, it loads React from its public address. The pictures have a plain background, to
compare without the blur, which the compositor makes. Run it only when shell.js changes; the tests use the files it
leaves in tests/visual/reference.
"""

from pathlib import Path
import sys
import tempfile
import threading
from http.server import ThreadingHTTPServer

from make_reference import REFERENCE, ROOT, Handler, render, write_json

STYLES = ("ilhas", "horizonte", "leme", "farol", "cais", "estibordo")
SIZES = ((1280, 800), (1440, 900), (1920, 1080), (2560, 1080))
PICTURE_SIZE = (1440, 900)
# What shell.js opens about windows.
PARTS = ("layouts", "menu", "offer", "switcher", "overview", "empty", "quick", "sound", "wifi", "bt", "meter", "power", "cal",
         "cards")


class ShellHandler(Handler):
    def do_GET(self):
        if self.path.startswith("/design/Main.dc.html"):
            page = (ROOT / "design/Main.dc.html").read_text(encoding="utf-8")
            script = (ROOT / "tests/visual/shell.js").read_text(encoding="utf-8")
            page = page.replace("<head>", f"<head><script>{script}</script>", 1)
            page = page.replace("</body>", '<img src="/hold" style="display:none"></body>', 1)
            body = page.encode()
            self.send_response(200)
            self.send_header("Content-Type", "text/html; charset=utf-8")
            self.send_header("Content-Length", str(len(body)))
            self.end_headers()
            self.wfile.write(body)
        elif self.path == "/dados/estilos.json":
            super(Handler, self).do_GET()
        else:
            super().do_GET()


def main():
    server = ThreadingHTTPServer(("127.0.0.1", 0), ShellHandler)
    threading.Thread(target=server.serve_forever, daemon=True).start()
    base = f"http://127.0.0.1:{server.server_port}/design/Main.dc.html"
    measures = {}
    try:
        with tempfile.TemporaryDirectory() as unused:
            for style in STYLES:
                for size in SIZES:
                    picture = Path(unused) / "shell.png"
                    if size == PICTURE_SIZE:
                        picture = REFERENCE / f"shell-{style}.png"
                    measures[f"{style} {size[0]}x{size[1]}"] = render(f"{base}?style={style}&theme=light", picture, size)
            render(f"{base}?style=ilhas&theme=dark", REFERENCE / "shell-dark.png", PICTURE_SIZE)
            measures["launcher"] = render(f"{base}?style=ilhas&theme=light&launcher=1", REFERENCE / "shell-launcher.png",
                                          PICTURE_SIZE)
            measures["found"] = render(f"{base}?style=ilhas&theme=light&launcher=1&find=a", REFERENCE / "shell-found.png",
                                       PICTURE_SIZE)
            for style in STYLES:
                for size in SIZES:
                    measures[f"icons {style} {size[0]}x{size[1]}"] = render(
                        f"{base}?style={style}&theme=light&open=icons",
                        REFERENCE / "shell-icons.png" if (style, size) == ("ilhas", PICTURE_SIZE) else Path(unused) / "shell.png", size)
            for size in ("s", "l"):
                measures[f"icons {size}"] = render(f"{base}?style=ilhas&theme=light&open=icons&size={size}",
                                                   REFERENCE / f"shell-icons-{size}.png", PICTURE_SIZE)
            for part in PARTS:
                measures[part] = render(f"{base}?style=ilhas&theme=light&open={part}", REFERENCE / f"shell-{part}.png", PICTURE_SIZE)
            for style in STYLES:
                for part in ("quick", "cal", "cards"):
                    measures[f"{part} {style}"] = render(f"{base}?style={style}&theme=light&open={part}",
                                                         Path(unused) / "shell.png", PICTURE_SIZE)
    finally:
        server.shutdown()
    write_json("shell.json", measures)
    print(f"PASS: reference written to {REFERENCE.relative_to(ROOT)}")


if __name__ == "__main__":
    sys.exit(main())

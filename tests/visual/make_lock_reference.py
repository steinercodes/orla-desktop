#!/usr/bin/env python3
"""Measure the lock screen of the prototype, with its four clocks and in several sizes, with the installed Firefox.

This is the frozen page of design/ itself, as in make_shell_reference.py. Run it only when lock.js changes; the test of the
lock scene uses the file it leaves in tests/visual/reference.

Usage: make_lock_reference.py [FOLDER]    FOLDER gets the pictures, to compare by eye
"""

from http.server import ThreadingHTTPServer
from pathlib import Path
import sys
import tempfile
import threading

from make_reference import REFERENCE, ROOT, Handler, render, write_json

# Of Orla, and of the prototype.
CLOCKS = {"center": "centro", "stacked": "pilha", "corner": "canto", "hands": "ponteiros"}
SIZES = ((1440, 900), (1280, 800), (1920, 1080), (2560, 1080), (1024, 680))
STATES = {"nothing": "", "notice": "&notices=1", "full": "&notices=5&next&media", "menu": "&notices=1&menu", "auth": "&auth",
          "people": "&auth&people"}


class LockHandler(Handler):
    def do_GET(self):
        if self.path.startswith("/design/Bloqueio.dc.html"):
            page = (ROOT / "design/Bloqueio.dc.html").read_text(encoding="utf-8")
            script = (ROOT / "tests/visual/lock.js").read_text(encoding="utf-8")
            page = page.replace("<head>", f"<head><script>{script}</script>", 1)
            page = page.replace("</body>", '<img src="/hold" style="display:none"></body>', 1)
            body = page.encode()
            self.send_response(200)
            self.send_header("Content-Type", "text/html; charset=utf-8")
            self.send_header("Content-Length", str(len(body)))
            self.end_headers()
            self.wfile.write(body)
        else:
            super().do_GET()


def main():
    server = ThreadingHTTPServer(("127.0.0.1", 0), LockHandler)
    threading.Thread(target=server.serve_forever, daemon=True).start()
    base = f"http://127.0.0.1:{server.server_port}/design/Bloqueio.dc.html"
    measures = {}
    try:
        with tempfile.TemporaryDirectory() as unused:
            pictures = Path(sys.argv[1]) if len(sys.argv) > 1 else Path(unused)
            for size in SIZES:
                for clock, name in CLOCKS.items():
                    # What does not depend on the clock is only measured with the first one.
                    for state in STATES if clock == "center" else ("nothing", "full"):
                        key = f"{clock} {state} {size[0]}x{size[1]}"
                        measures[key] = render(f"{base}?clock={name}{STATES[state]}", pictures / f"{key.replace(' ', '-')}.png", size)
    finally:
        server.shutdown()
    write_json("lock.json", measures)
    print(f"PASS: reference written to {REFERENCE.relative_to(ROOT)}")


if __name__ == "__main__":
    main()

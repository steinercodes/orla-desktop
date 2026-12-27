#!/usr/bin/env python3
"""Measure the settings of the prototype, section by section, with the installed Firefox.

This is the frozen page of design/ itself, as in make_shell_reference.py. Run it only when shell.js changes; the test
of the settings uses the file it leaves in tests/visual/reference.

Usage: make_settings_reference.py [FOLDER]    FOLDER gets the pictures, to compare by eye
"""

from http.server import ThreadingHTTPServer
from pathlib import Path
import sys
import tempfile
import threading

from make_reference import REFERENCE, ROOT, render, write_json
from make_shell_reference import PICTURE_SIZE, ShellHandler

SECTIONS = ("home", "style", "look", "wall", "bar", "dock", "desks", "windows", "keys", "apps", "screen", "sound", "net", "bt",
            "power", "store", "notif", "user", "lock", "time", "priv", "access", "backup", "about")
# Those that have a page of their own.
THINGS = {"net": "Orla-Casa", "bt": "fone"}


def main():
    server = ThreadingHTTPServer(("127.0.0.1", 0), ShellHandler)
    threading.Thread(target=server.serve_forever, daemon=True).start()
    base = f"http://127.0.0.1:{server.server_port}/design/Main.dc.html?style=ilhas"
    try:
        with tempfile.TemporaryDirectory() as unused:
            pictures = Path(sys.argv[1]) if len(sys.argv) > 1 else Path(unused)
            measures = {section: render(f"{base}&theme=light&settings={section}", pictures / f"{section}.png", PICTURE_SIZE)
                        for section in SECTIONS}
            for section, thing in THINGS.items():
                measures[f"{section} {thing}"] = render(f"{base}&theme=light&settings={section}&thing={thing}",
                                                        pictures / f"{section}-one.png", PICTURE_SIZE)
            for section in ("style", "look") if len(sys.argv) > 1 else ():
                render(f"{base}&theme=dark&settings={section}", pictures / f"{section}-dark.png", PICTURE_SIZE)
    finally:
        server.shutdown()
    write_json("settings.json", measures)
    print(f"PASS: reference written to {REFERENCE.relative_to(ROOT)}")


if __name__ == "__main__":
    main()

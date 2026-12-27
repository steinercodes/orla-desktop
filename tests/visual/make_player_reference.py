#!/usr/bin/env python3
"""Measure the media in the prototype, with the installed Firefox.

This is the frozen page of design/ itself, as in make_shell_reference.py. Run it only when shell.js changes; the test
of the media uses the file it leaves in tests/visual/reference.

Usage: make_player_reference.py [FOLDER]    FOLDER gets the pictures, to compare by eye
"""

from http.server import ThreadingHTTPServer
from pathlib import Path
import sys
import tempfile
import threading

from make_reference import REFERENCE, ROOT, render, write_json
from make_shell_reference import PICTURE_SIZE, ShellHandler


def main():
    server = ThreadingHTTPServer(("127.0.0.1", 0), ShellHandler)
    threading.Thread(target=server.serve_forever, daemon=True).start()
    base = f"http://127.0.0.1:{server.server_port}/design/Main.dc.html?style=ilhas"
    try:
        with tempfile.TemporaryDirectory() as unused:
            pictures = Path(sys.argv[1]) if len(sys.argv) > 1 else Path(unused)
            measures = {state: render(f"{base}&theme=light&player={state}", pictures / f"player-{state}.png", PICTURE_SIZE)
                        for state in ("idle", "playing", "loading", "none", "film", "filmPlaying", "pressed", "middle", "small", "wide",
                                      "long")}
    finally:
        server.shutdown()
    write_json("player.json", measures)
    print(f"PASS: reference written to {REFERENCE.relative_to(ROOT)}")


if __name__ == "__main__":
    main()

#!/usr/bin/env python3
"""Measure the files of the prototype, folder by folder, with the installed Firefox.

This is the frozen page of design/ itself, as in make_shell_reference.py. Run it only when shell.js changes; the test
of the files uses the file it leaves in tests/visual/reference.

Usage: make_files_reference.py [FOLDER]    FOLDER gets the pictures, to compare by eye
"""

from http.server import ThreadingHTTPServer
from pathlib import Path
import sys
import tempfile
import threading

from make_reference import REFERENCE, ROOT, render, write_json
from make_shell_reference import PICTURE_SIZE, ShellHandler

STATES = {
    "home": "files=home", "pictures": "files=pictures", "picture": "files=pictures&select=1", "pictures list": "files=pictures&view=list",
    "documents": "files=documents", "documents list": "files=documents&view=list", "folder": "files=doc-viagem",
    "trash": "files=trash", "nothing": "files=p-ref", "search": "files=home&search=de&view=list",
}


def main():
    server = ThreadingHTTPServer(("127.0.0.1", 0), ShellHandler)
    threading.Thread(target=server.serve_forever, daemon=True).start()
    base = f"http://127.0.0.1:{server.server_port}/design/Main.dc.html?style=ilhas"
    try:
        with tempfile.TemporaryDirectory() as unused:
            pictures = Path(sys.argv[1]) if len(sys.argv) > 1 else Path(unused)
            measures = {name: render(f"{base}&theme=light&{state}", pictures / f"files-{name.replace(' ', '-')}.png", PICTURE_SIZE)
                        for name, state in STATES.items()}
            if len(sys.argv) > 1:
                render(f"{base}&theme=dark&{STATES['pictures']}", pictures / "files-pictures-dark.png", PICTURE_SIZE)
    finally:
        server.shutdown()
    write_json("files.json", measures)
    print(f"PASS: reference written to {REFERENCE.relative_to(ROOT)}")


if __name__ == "__main__":
    main()

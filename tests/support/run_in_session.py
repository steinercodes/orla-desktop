#!/usr/bin/env python3
"""Run one test program inside a nested KWin without a window, and pass on its output and its exit code.

Usage: run_in_session.py [--width N] [--height N] [--scale N] [--import-path DIR] PROGRAM [ARGUMENTS...]

Only for programs that need a real renderer: the "offscreen" platform of Qt has no shaders.
"""

import argparse
import os
from pathlib import Path
import re
import shlex
import shutil
import subprocess
import sys
import tempfile

ROOT = Path(__file__).resolve().parents[2]
TIMEOUT = 280


def remove_session_files(launcher_output):
    """The launcher keeps the settings and caches of each session, about 6 MB."""
    match = re.search(r"^Session files: (.+)$", launcher_output, re.MULTILINE)
    directory = Path(match[1]) if match else None
    if directory and directory.parent == ROOT / ".orla-dev" and directory.name.startswith("session."):
        shutil.rmtree(directory, ignore_errors=True)


def main():
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("--width", default="1440")
    parser.add_argument("--height", default="1440")
    parser.add_argument("--scale")
    parser.add_argument("--import-path", type=Path)
    parser.add_argument("program", type=Path)
    parser.add_argument("arguments", nargs=argparse.REMAINDER)
    options = parser.parse_args()

    # Not in /tmp: the launcher only accepts paths without unusual characters, and this one is checked by it.
    with tempfile.TemporaryDirectory(prefix="run-", dir=options.program.resolve().parent) as directory:
        output, code = Path(directory, "output"), Path(directory, "code")
        client = Path(directory, "client.sh")
        exports = {"QT_QPA_PLATFORM": "wayland", "QT_FORCE_STDERR_LOGGING": "1"}
        if options.import_path:
            exports["QML_IMPORT_PATH"] = options.import_path.resolve()
        command = [options.program.resolve(), *options.arguments]
        scale = []
        if options.scale:
            # The --scale of KWin only gives the simulated screen more pixels. The guard keeps the real screen out.
            scale = ['[[ $WAYLAND_DISPLAY == orla-dev-* ]] || exit 1',
                     f"KSCREEN_BACKEND_INPROCESS=1 kscreen-doctor output.1.scale.{float(options.scale)} > /dev/null"]
        client.write_text("\n".join([
            "#!/bin/bash",
            *(f"export {name}={shlex.quote(str(value))}" for name, value in exports.items()),
            *scale,
            f"{shlex.join(map(str, command))} > {shlex.quote(str(output))} 2>&1",
            f"echo $? > {shlex.quote(str(code))}", ""]), encoding="utf-8")
        client.chmod(0o700)

        launcher = ["bash", str(ROOT / "tools/run-nested.sh"), "--virtual", "--width", options.width,
                    "--height", options.height, "--client", str(client)]
        session = subprocess.run(launcher, capture_output=True, text=True, timeout=TIMEOUT, env=os.environ)
        remove_session_files(session.stdout)
        if output.exists():
            sys.stdout.write(output.read_text(encoding="utf-8", errors="replace"))
        if not code.exists():
            sys.exit(f"FAIL: the program did not finish.\n{session.stdout}{session.stderr}")
        sys.exit(int(code.read_text()))


if __name__ == "__main__":
    main()

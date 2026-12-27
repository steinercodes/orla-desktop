#!/usr/bin/env python3
"""Spec 0012, R15: how long the shell takes to appear, and what it uses while nobody touches it.

Not a test, because the numbers depend on the computer. In a nested session without a window, for about half a minute:
    python3 tests/shell/measure.py [release]
"""

import os
from pathlib import Path
import sys
import time

if len(sys.argv) > 1:
    os.environ["ORLA_BUILD_DIR"] = str(Path(__file__).resolve().parents[2] / "build" / sys.argv[1])
from shell_scene import BUILD, ShellScene  # noqa: E402

TICKS = os.sysconf("SC_CLK_TCK")
REST = 8


def memory(pid):
    """In MiB: what only this program uses, and with its part of what several programs share."""
    rows = dict(line.split(":", 1) for line in Path(f"/proc/{pid}/smaps_rollup").read_text().splitlines()[1:])
    number = {name: int(value.split()[0]) / 1024 for name, value in rows.items()}
    return number["Private_Clean"] + number["Private_Dirty"], number["Pss"]


def processor(pids):
    total = 0
    for pid in pids:
        fields = Path(f"/proc/{pid}/stat").read_text().rsplit(")", 1)[1].split()
        total += int(fields[11]) + int(fields[12])
    return total / TICKS


def main():
    print(f"{BUILD.name}: 1440x900, one monitor, style Ilhas")
    for name, glass in (("glass", 62), ("solid", 0)):
        scene = ShellScene(options=("--virtual", "--width", 1440, "--height", 900), appearance={"Glass": glass})
        try:
            # The first start of each session also builds the list of applications.
            times = []
            for _ in range(3):
                scene.process.terminate()
                scene.process.wait(5)
                time.sleep(0.5)
                start = time.monotonic()
                scene.open(wait=False)
                while scene.session.evaluate(
                        "workspace.windowList().filter(w => w.resourceName == 'orla-shell').length") < 7:
                    pass
                times.append(time.monotonic() - start)
            time.sleep(3)
            pids = scene.process.pid, scene.session.kwin
            before = processor(pids[:1]), processor(pids[1:])
            time.sleep(REST)
            after = processor(pids[:1]), processor(pids[1:])
            private, shared = memory(pids[0])
            print(f"{name}: opens in {min(times):.2f} to {max(times):.2f} s (up to 0.15 s of it is the measure); "
                  f"{private:.0f} MiB of its own, {shared:.0f} MiB with its part of what is shared; at rest "
                  f"{(after[0] - before[0]) / REST:.2%} of a processor, KWin {(after[1] - before[1]) / REST:.2%}")
        finally:
            scene.stop()


if __name__ == "__main__":
    main()

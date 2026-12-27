#!/usr/bin/env python3
"""Derive the SVG icons of the product from the frozen ones in design/img.

Qt ignores clip-path and colors written as #rrggbbaa. The derived files say the same with a mask and with a separate
opacity, which Qt draws. The originals never change. With --check nothing is written: it fails when a derived file is
missing, outdated or left over.
"""

import argparse
from pathlib import Path
import re
import sys

ROOT = Path(__file__).resolve().parents[1]
SOURCE = ROOT / "design/img"
TARGET = ROOT / "qml/Orla/icons"

CLIP_DEFINITION = re.compile(r'<clipPath id="(\w+)">(<path d="[^"]*")/></clipPath>')
TRANSLUCENT = re.compile(r'(?P<name>fill|stroke)="(?P<rgb>#[0-9a-fA-F]{6})(?P<alpha>[0-9a-fA-F]{2})"'
                         r'(?: (?P=name)-opacity="(?P<opacity>[\d.]+)")?')


def derive(svg):
    svg = CLIP_DEFINITION.sub(r'<mask id="\1">\2 fill="#fff"/></mask>', svg)
    svg = svg.replace('clip-path="', 'mask="')

    def split_color(match):
        opacity = int(match["alpha"], 16) / 255 * float(match["opacity"] or 1)
        return f'{match["name"]}="{match["rgb"]}" {match["name"]}-opacity="{opacity:.3f}"'

    svg = TRANSLUCENT.sub(split_color, svg)
    if "clipPath" in svg or re.search(r'"#[0-9a-fA-F]{8}"', svg):
        raise ValueError("a construction that Qt ignores is still there")
    return svg


def expected_files():
    return {path.name: derive(path.read_text(encoding="utf-8")) for path in sorted(SOURCE.glob("*.svg"))}


def differences(expected):
    present = {path.name: path.read_text(encoding="utf-8") for path in TARGET.glob("*.svg")}
    return sorted(name for name in expected.keys() | present.keys() if expected.get(name) != present.get(name))


def main():
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("--check", action="store_true", help="only compare with the files in the module")
    expected = expected_files()
    if not parser.parse_args().check:
        TARGET.mkdir(exist_ok=True)
        for name in differences(expected):
            if name in expected:
                (TARGET / name).write_text(expected[name], encoding="utf-8")
            else:
                (TARGET / name).unlink()
    wrong = differences(expected)
    if wrong:
        sys.exit(f"FAIL: run tools/derive_icons.py, these icons differ: {', '.join(wrong)}")
    print(f"PASS: {len(expected)} icons match design/img.")


if __name__ == "__main__":
    main()

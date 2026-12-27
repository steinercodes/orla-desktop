#!/usr/bin/env python3
"""Bring resources/translations up to date with the texts of the sources.

New texts are added without a translation, and texts that no longer exist are removed. With --check nothing is written:
it fails if the file is out of date, if a translation is missing, or if a visible text in QML is not marked with qsTr.
"""

import argparse
from pathlib import Path
import re
import shutil
import subprocess
import sys
import tempfile
import xml.etree.ElementTree as ElementTree

ROOT = Path(__file__).resolve().parents[1]
TRANSLATION = ROOT / "resources/translations/orla_pt_BR.ts"
SOURCES = [ROOT / name for name in ("qml/Orla", "src", "apps", "examples")]
LUPDATE = "/usr/lib/qt6/bin/lupdate"
# A property that a person reads, with a plain text that has a letter.
UNMARKED = re.compile(
    r'\b(?:text|title|note|label|placeholder|error|Accessible\.name|Accessible\.description):\s*"[^"]*[^\W\d_][^"]*"')


def update(path):
    subprocess.run([LUPDATE, "-silent", "-no-obsolete", "-locations", "none", "-source-language", "en",
                    "-target-language", "pt_BR", *map(str, SOURCES), "-ts", str(path)], check=True)


def problems(path):
    found = []
    for context in ElementTree.parse(path).getroot().iter("context"):
        for message in context.iter("message"):
            translation = message.find("translation")
            texts = [form.text for form in translation.iter("numerusform")] or [translation.text]
            if translation.get("type") == "unfinished" or not all(texts):
                found.append(f'{context.findtext("name")}: no translation for "{message.findtext("source")}"')
    for source in SOURCES:
        for qml in sorted(source.rglob("*.qml")):
            for number, line in enumerate(qml.read_text(encoding="utf-8").splitlines(), 1):
                if UNMARKED.search(line):
                    found.append(f"{qml.relative_to(ROOT)}:{number}: text without qsTr: {line.strip()}")
    return found


def main():
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("--check", action="store_true", help="only report what is missing")
    if parser.parse_args().check:
        with tempfile.TemporaryDirectory() as directory:
            current = Path(directory) / TRANSLATION.name
            shutil.copy(TRANSLATION, current)
            update(current)
            found = problems(current)
            if not found and current.read_bytes() != TRANSLATION.read_bytes():
                found = ["the file is out of date: run tools/update_translations.py"]
    else:
        TRANSLATION.parent.mkdir(parents=True, exist_ok=True)
        update(TRANSLATION)
        found = problems(TRANSLATION)
    if found:
        sys.exit("FAIL: " + "\n      ".join(found))
    print("PASS: every text has a translation.")


if __name__ == "__main__":
    main()

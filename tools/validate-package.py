#!/usr/bin/env python3
"""Validate the design baseline and the native package scope (not a runtime test)."""

import hashlib
import json
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]


def read_json(name):
    return json.loads((ROOT / "dados" / name).read_text(encoding="utf-8"))


def require(condition, message):
    if not condition:
        raise SystemExit(f"FAIL: {message}")


def main():
    manifest = ROOT / "docs/reference-manifest.sha256"
    expected_files = {}
    for line in manifest.read_text(encoding="utf-8").splitlines():
        digest, relative = line.split("  ", 1)
        path = ROOT / relative
        require(path.is_file(), f"Missing reference: {relative}")
        require(hashlib.sha256(path.read_bytes()).hexdigest() == digest,
                f"Reference changed: {relative}")
        expected_files[relative] = digest
    actual_visual_files = {
        str(path.relative_to(ROOT))
        for directory in ("design", "referencias")
        for path in (ROOT / directory).rglob("*")
        if path.is_file()
    }
    require(actual_visual_files == {
        path for path in expected_files if path.startswith(("design/", "referencias/"))
    }, "Unexpected or missing visual reference")
    require(len(list((ROOT / "referencias").glob("*.jpg"))) == 33,
            "Expected 33 reference captures")

    for path in (ROOT / "dados").glob("*.json"):
        read_json(path.name)
    profile = read_json("native-profile.json")
    apps = read_json("aplicativos.json")
    defaults = read_json("padroes.json")
    styles = read_json("estilos.json")
    native = set(profile["nativeApps"])
    external = set(profile["externalApps"])
    require(len(profile["nativeApps"]) == len(native) == 9, "Expected nine native apps")
    require(external == {"browser", "terminal"}, "Only browser and terminal are external")
    require(native.isdisjoint(external), "Native/external overlap")
    require(native | external == set(apps["janelas"]), "Application coverage mismatch")
    require(external <= set(defaults["pins"]), "External dock slots are missing")
    for entry in profile["externalApps"].values():
        require((ROOT / entry["icon"]).is_file(), "Missing external slot icon")
    for path in profile["visualReferenceOnly"]:
        require(path in expected_files, f"Missing historical reference: {path}")
    baseline = profile["designBaseline"]
    require(len(styles) == 6 and styles[0]["id"] == baseline["defaultStyle"] == "ilhas",
            "Wrong default or style count")
    require(baseline["glass"] == defaults["glass"] == 62 and baseline["solidGlass"] == 0,
            "Glass baseline mismatch")
    for key, expected in styles[0]["p"].items():
        require(defaults.get(key) == expected, f"Default layout mismatch: {key}")
    privacy = profile["nativeDefaultOverrides"]
    require(privacy["lockNotif"] == "app" and privacy["lockAfter"] == 15
            and not privacy["lockAgenda"] and not privacy["lockMedia"]
            and privacy["lockSleep"] and privacy["loginBoot"],
            "Native lock-screen defaults are inconsistent")
    for qml_file in ("Theme.qml", "Icon.qml", "IconPaths.qml"):
        require((ROOT / "qml/Orla" / qml_file).is_file(), f"Missing {qml_file}")
    require((ROOT / "qml/Sample.qml").is_file(), "Missing QML sample")
    print(f"PASS: {len(expected_files)} frozen reference files; 33 captures; "
          "6 styles; 9 native apps; 2 external apps; native privacy defaults.")


if __name__ == "__main__":
    main()

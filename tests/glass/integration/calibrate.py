"""Compares every KWin blur strength with the approved capture and saves a side-by-side image.

    python3 tests/glass/integration/calibrate.py OUTPUT_DIRECTORY
"""

from pathlib import Path
import sys

from glass_scene import DOCK, GlassScene, ISLANDS, REFERENCE, screen

# Thin strips of the approved capture without icons or text, as x, y, width, height.
FREE_STRIPS = ((446, 827, 548, 4), (24, 10, 240, 4), (654, 10, 132, 4), (1164, 10, 252, 4))
CELL = 12


def cells():
    for x, y, width, height in FREE_STRIPS:
        for left in range(x, x + width - CELL + 1, CELL):
            yield left, y, CELL, height


def differences(image, reference):
    """Absolute color difference per cell, averaged over the three channels (0 to 255)."""
    return [sum(abs(a - b) for a, b in zip(image.mean(*cell), reference.mean(*cell))) / 3 for cell in cells()]


def main():
    output = Path(sys.argv[1])
    output.mkdir(parents=True, exist_ok=True)
    reference = screen.Image.load(REFERENCE)
    results = {}
    scene = GlassScene()
    try:
        for strength in range(1, 16):
            scene.set_blur_strength(strength)
            image = scene.settled_capture()
            values = differences(image, reference)
            results[strength] = (sum(values) / len(values), max(values), image)
            print(f"strength {strength:2}: mean {results[strength][0]:.2f}, worst {results[strength][1]:.2f}")
    finally:
        scene.stop()
    best = min(results, key=lambda strength: results[strength][0])
    print("closest:", best)
    image = results[best][2]
    x, y, width, height, _ = DOCK
    rows = [part.crop(x - 40, y - 24, width + 80, height + 34) for part in (reference, image)]
    left, top, _, tall, _ = ISLANDS[2]
    rows += [part.crop(1440 - width - 80, 0, width + 80, top + tall + 12) for part in (reference, image)]
    screen.stacked(rows).save(output / "side-by-side.png")
    image.save(output / "closest.png")


if __name__ == "__main__":
    main()

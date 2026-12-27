"""What orla-sound-filter does to the sound that reaches the output, measured there."""

import cmath
import math
import os
from pathlib import Path
import struct
import subprocess
import sys
import tempfile
import time
import unittest

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tests/support"))
from simulated_services import SimulatedServices  # noqa: E402

FILTER = Path(os.environ["ORLA_BUILD_DIR"]) / "lib/orla/orla-sound-filter"
RATE = 48000
BANDS = (60, 230, 910, 3600, 14000)
RIGHT_TONE = 500
AMPLITUDE = 2000


def sound(seconds):
    """The five bands on the left side, and another tone on the right one."""
    frames = []
    for i in range(int(seconds * RATE)):
        turn = 2 * math.pi * i / RATE
        frames.append(struct.pack("<hh", round(sum(AMPLITUDE * math.sin(turn * band) for band in BANDS)),
                                  round(AMPLITUDE * math.sin(turn * RIGHT_TONE))))
    return b"".join(frames)


def strength(samples, tone):
    """How much of this tone there is."""
    # Whole turns of the lowest tone, so that the others do not count.
    samples = samples[:len(samples) // 4800 * 4800]
    total = sum(value * cmath.exp(-2j * math.pi * tone * i / RATE) for i, value in enumerate(samples))
    return 2 * abs(total) / len(samples)


def response(gains, tone):
    """What the filters of the Audio EQ Cookbook, which a browser also has, do to a tone."""
    result = 1
    for i, (band, gain) in enumerate(zip(BANDS, gains)):
        a = 10 ** (gain / 40)
        w = 2 * math.pi * band / RATE
        shelf = i in (0, len(BANDS) - 1)
        alpha = math.sin(w) / (2 * (math.sqrt(0.5) if shelf else 0.9))
        c, root = math.cos(w), 2 * math.sqrt(a) * alpha
        if shelf:
            s = 1 if i == 0 else -1
            b = (a * ((a + 1) - s * (a - 1) * c + root), s * 2 * a * ((a - 1) - s * (a + 1) * c),
                 a * ((a + 1) - s * (a - 1) * c - root))
            d = ((a + 1) + s * (a - 1) * c + root, -s * 2 * ((a - 1) + s * (a + 1) * c), (a + 1) + s * (a - 1) * c - root)
        else:
            b = (1 + alpha * a, -2 * c, 1 - alpha * a)
            d = (1 + alpha / a, -2 * c, 1 - alpha / a)
        z = cmath.exp(-2j * math.pi * tone / RATE)
        result *= abs((b[0] + b[1] * z + b[2] * z * z) / (d[0] + d[1] * z + d[2] * z * z))
    return result


class SoundFilterTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.file = tempfile.NamedTemporaryFile(suffix=".raw")
        cls.addClassCleanup(cls.file.close)
        cls.file.write(sound(12))
        cls.file.flush()

    def setUp(self):
        self.services = SimulatedServices()
        self.addCleanup(self.services.close)
        self.environment = os.environ | self.services.environment
        self.services.pactl("set-sink-volume", "orla.speakers", "100%")
        self.player = subprocess.Popen(["pacat", "--raw", "--format=s16le", f"--rate={RATE}", "--channels=2",
                                        "--latency-msec=40", "--volume=65536", self.file.name], env=self.environment)
        self.addCleanup(self.end, self.player)
        self.filter = None

    @staticmethod
    def end(process):
        process.kill()
        process.wait()

    def start(self, *line):
        self.filter = subprocess.Popen([FILTER], env=self.environment, stdin=subprocess.PIPE, text=True)
        self.addCleanup(self.filter.stdin.close)
        self.addCleanup(self.end, self.filter)
        self.tell(*line)

    def tell(self, *line):
        self.filter.stdin.write(" ".join(map(str, line)) + "\n")
        self.filter.stdin.flush()

    def heard(self):
        """The two sides of what reaches the output, a moment from now."""
        time.sleep(0.4)
        record = subprocess.Popen(["pw-cat", "--record", "--raw", "--format", "s16", "--rate", str(RATE), "--channels", "2",
                                   "--properties", "{ node.autoconnect = false node.name = probe }", "-"],
                                  env=self.environment, stdout=subprocess.PIPE)
        # A program that asks for the output would be taken to the entry of the filter.
        for side in ("FL", "FR"):
            for _ in range(100):
                if subprocess.run(["pw-link", f"orla.speakers:monitor_{side}", f"probe:input_{side}"], env=self.environment,
                                  capture_output=True).returncode == 0:
                    break
                time.sleep(0.02)
        time.sleep(0.8)
        record.terminate()
        data = record.stdout.read()
        record.wait()
        record.stdout.close()
        values = struct.unpack(f"<{len(data) // 2}h", data)
        # Without the start, where one side may have come before the other.
        return values[0::2][-24000:], values[1::2][-24000:]

    def check(self, side, tone, expected):
        """Within half a decibel: the recording itself already loses some samples."""
        self.assertAlmostEqual(strength(side, tone) / AMPLITUDE, expected, delta=max(0.03, expected * 0.06), msg=f"{tone} Hz")

    def test_equalizer(self):
        left, right = self.heard()
        for band in BANDS:
            self.check(left, band, 1)
        self.check(right, RIGHT_TONE, 1)
        self.start(7, 4, 0, 0, -12, 0)
        for gains in ((7, 4, 0, 0, -12), (-6, -2, 2, 1, -3)):
            self.tell(*gains, 0)
            left, right = self.heard()
            for band in BANDS:
                self.check(left, band, response(gains, band))
            self.check(right, RIGHT_TONE, response(gains, RIGHT_TONE))
            self.check(left, RIGHT_TONE, 0)
        # It ends with its input, and the sound goes on without it.
        self.filter.stdin.close()
        self.assertEqual(self.filter.wait(3), 0)
        left, _ = self.heard()
        for band in BANDS:
            self.check(left, band, 1)

    def test_mono(self):
        self.start(0, 0, 0, 0, 0, 1)
        for side in self.heard():
            self.check(side, 910, 0.5)
            self.check(side, RIGHT_TONE, 0.5)
        self.tell(0, 0, 0, 0, 0, 0)
        left, right = self.heard()
        self.check(left, 910, 1)
        self.check(right, 910, 0)

    def test_follows_the_output(self):
        """The other output is chosen while it plays, and lines that make no sense change nothing."""
        self.start(12, 0, 0, 0, 0, 0)
        self.tell("rubbish")
        self.tell(1, 2, 3)
        self.tell(99, 0, 0, 0, 0, 0)
        left, _ = self.heard()
        self.check(left, 60, response((12, 0, 0, 0, 0), 60))
        self.services.pactl("set-default-sink", "orla.monitor")
        left, _ = self.heard()
        self.check(left, 60, 0)
        links = subprocess.run(["pw-link", "--links"], env=self.environment, capture_output=True, text=True, check=True).stdout
        self.assertRegex(links, r"orla\.monitor:playback_FL\n +\|<- orla\.equalizer\.\d+\.output:output_FL")

    def test_without_a_server(self):
        self.services.stop_sound()
        self.start(1, 0, 0, 0, 0, 0)
        self.assertEqual(self.filter.wait(5), 1)

    def test_server_that_leaves(self):
        self.start(1, 0, 0, 0, 0, 0)
        self.heard()
        self.services.stop_sound()
        self.assertEqual(self.filter.wait(5), 1)


if __name__ == "__main__":
    unittest.main(verbosity=2)

"""Hears the short sounds of Orla at an output, and knows them by all their notes. The start of one may be missing, while the
device wakes up."""

import array
import functools
import math
import subprocess
import tempfile

RATE = 48000
LOW_RATE = 4800  # Enough for these notes.
MOMENT = RATE // 200  # 5 ms.
SILENCE = 0.0003
PAUSE = 0.06  # Seconds of silence that end a sound.
NOTES = range(80, 1400, 20)  # Hertz.
SIMILAR = 0.75
# As O.sfx() of design/orla-media.js, in water: each tone with its pitch, its start, its length, its strength, and where it
# glides to. Of the alarm, one ring.
SOUNDS = {
    "open": [(420, 0, .12, .07, 640)], "volume": [(660, 0, .09, .13, 660)],
    "notice": [(784, 0, .32, .13, 784), (1175, .1, .45, .1, 1175)], "trash": [(260, 0, .16, .13, 90), (180, .07, .14, .08, 70)],
    "link": [(523, 0, .16, .11, 523), (784, .1, .26, .11, 784)], "unlink": [(659, 0, .16, .1, 659), (440, .1, .26, .1, 440)],
    "enter": [(440, 0, .3, .08, 440), (554, .07, .3, .08, 554), (659, .14, .42, .09, 659)],
    "refused": [(196, 0, .13, .13, 196), (165, .12, .2, .13, 165)], "alarm": [(880, 0, .2, .2, 880), (1320, .12, .22, .15, 1320)]}


def spectrum(samples):
    """How strong each of the notes is, all together as 1. "samples" are at the low rate."""
    found = []
    for note in NOTES:
        turn = 2 * math.pi * note / LOW_RATE
        found.append(math.hypot(sum(value * math.cos(turn * i) for i, value in enumerate(samples)),
                                sum(value * math.sin(turn * i) for i, value in enumerate(samples))))
    whole = math.sqrt(sum(value * value for value in found)) or 1
    return [value / whole for value in found]


@functools.cache
def expected(sound):
    tones = SOUNDS[sound]
    samples = [0.0] * int(max(start + length for _, start, length, _, _ in tones) * LOW_RATE + 1)
    for pitch, start, length, strength, end in tones:
        turn = 0
        for i in range(int(length * LOW_RATE)):
            time = i / LOW_RATE
            loudness = strength * (time / .008 if time < .008 else (.0001 / strength) ** ((time - .008) / (length - .008)))
            samples[int(start * LOW_RATE) + i] += loudness * math.sin(turn)
            turn += 2 * math.pi * pitch * (end / pitch) ** (time / length) / LOW_RATE
    return spectrum(samples)


def bursts(samples):
    """Where there is something to hear, as pairs of places."""
    loud = [i for i in range(0, len(samples) - MOMENT, MOMENT) if max(map(abs, samples[i:i + MOMENT])) > SILENCE]
    found = []
    for place in loud:
        if found and place - found[-1][1] <= PAUSE * RATE:
            found[-1][1] = place + MOMENT
        else:
            found.append([place, place + MOMENT])
    return found


def name(samples):
    step = RATE // LOW_RATE
    heard = spectrum([sum(samples[i:i + step]) / step for i in range(0, len(samples) - step, step)])
    likeness = {sound: sum(a * b for a, b in zip(heard, expected(sound))) for sound in SOUNDS}
    best = max(likeness, key=likeness.get)
    return best if likeness[best] > SIMILAR else f"unknown, {likeness[best]:.2f} like {best}"


class Listener:
    def __init__(self, environment, source="orla.speakers.monitor"):
        # Not a pipe, which would be full before anybody reads it.
        self.file = tempfile.TemporaryFile()
        self.program = subprocess.Popen(["parec", f"--device={source}", "--format=float32le", f"--rate={RATE}", "--channels=1",
                                         "--latency-msec=20"], env=environment, stdout=self.file)

    def stop(self):
        """The names of what was heard, in order."""
        self.program.terminate()
        self.program.wait(timeout=10)
        self.file.seek(0)
        data = self.file.read()
        self.file.close()
        samples = array.array("f", data[:len(data) // 4 * 4])
        return [name(samples[start:end]) for start, end in bursts(samples)]

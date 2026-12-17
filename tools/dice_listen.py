"""Make the guide's four short audio examples from the sequencer test traces.

At 120 BPM a tick is exactly 125 samples at 24 kHz. The sound sources here
are illustrative. The notes, articulation and moving pitches come from Dice.
"""

from array import array
from math import exp, pi, sin
from pathlib import Path
from random import Random
import sys
import wave

BUILD = Path(__file__).resolve().parents[1] / "build"
RATE = 24000
TICK = RATE // 192


def percussion(track, start, row, rng):
    # Kick, closed hat and snare correspond to the three rows in the example.
    seconds = (0.32, 0.11, 0.22)[row]
    count = int(seconds * RATE)
    last = 0
    for i in range(count):
        t = i / RATE
        if row == 0:
            phase = 2 * pi * (54 * t + 1.72 * (1 - exp(-70 * t)))
            value = 0.9 * (sin(phase) + 0.12 * sin(phase * 2)) * exp(-16 * t)
        else:
            sample = rng.uniform(-1, 1)
            noise = (sample - last) * 0.5
            last = sample
            if row == 1:
                value = 0.33 * noise * exp(-51 * t)
            else:
                value = (0.54 * sample + 0.13 * noise) * exp(-20 * t)
                value += 0.45 * sin(2 * pi * 185 * t) * exp(-32 * t)
        track[start + i] += value * min(1, i / 14, (count - i) / 180)


def tone(track, start, notes, legato):
    # Follow each bend through the whole gate. Never round to MIDI keys.
    phase = 0
    gate = len(notes) * TICK
    for i in range(gate + RATE // 6):
        idx, part = divmod(i, TICK)
        a = notes[min(idx, len(notes) - 1)]
        b = notes[min(idx + 1, len(notes) - 1)]
        cents = a + (b - a) * part / TICK
        phase += (2 * pi * 440 / RATE) * 2 ** ((cents - 6900) / 1200)
        t = i / RATE
        envelope = min(1, i / 100) * exp(-max(0, i - gate) / (RATE * 0.024))
        envelope *= 0.75 + 0.25 * exp(-10 * t) if legato else 0.13 + 0.87 * exp(-7 * t)
        value = sin(phase) + exp(-5 * t) * (0.25 * sin(phase * 2) + 0.1 * sin(phase * 3))
        track[start + i] += value * envelope


def render(name):
    path = BUILD / f"dice-patch-{name}"
    rows = [list(map(int, line.split())) for line in path.with_suffix(".txt").read_text().splitlines()]
    assert len(rows) == (1920 if name in ("steps", "beat") else 1536)
    assert all(len(row) == 3 for row in rows)
    track = [0.0] * (len(rows) * TICK + RATE // 3)
    rng = Random(33)
    for row, line in enumerate(zip(*rows)):
        i = 0
        while i < len(line):
            if not line[i]:
                i += 1
                continue
            start = i
            while i < len(line) and line[i]:
                i += 1
            if name == "beat":
                assert line[start] == (5300, 5900, 5600)[row]
                percussion(track, start * TICK, row, rng)
            else:
                tone(track, start * TICK, line[start:i], name == "steps")
    gain = 24600 / max(map(abs, track))
    samples = array("h", (round(x * gain) for x in track))
    if sys.byteorder != "little":
        samples.byteswap()
    with wave.open(str(path.with_suffix(".wav")), "wb") as audio:
        audio.setparams((1, 2, RATE, len(track), "NONE", "PCM"))
        audio.writeframes(samples.tobytes())


if __name__ == "__main__":
    for example in ("beat", "ratios", "steps", "round"):
        render(example)

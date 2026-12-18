"""Match the three real routes against the notes used for the site demo."""
import json
from pathlib import Path

root = Path(__file__).resolve().parents[1]
script = (root / "docs/site/parts-data.js").read_text()
data = json.JSONDecoder().raw_decode(script.split("const diceParts = ", 1)[1])[0]["rain-session"]
assert data["bpm"] == 100 and len(data["lanes"]) == 3
rows = [list(map(int, line.split())) for line in (root / "build/dice-session-rain-three.txt").read_text().splitlines()]
assert len(rows) == 3072
for i, lane in enumerate(data["lanes"]):
    expected = [[0, 0] for _ in rows]
    for tick, length, velocity, cents in lane["events"]:
        for j in range(length):
            expected[tick+j] = [cents, velocity if j == 0 else 0]
    for tick, row in enumerate(rows):
        assert row[2*i:2*i+2] == expected[tick], (lane["sound"], tick, row, expected[tick])
print("After the Rain on three synths matches every pitch, gate and velocity in the site demo.")

#!/bin/sh
set -eu
cd "$(dirname "$0")"
mi=vendor/eurorack
python3 build.py
cmp dice.pack build/dice.pack
python3 - <<'PY'
import build
host = build.OUT / 'host'
host.mkdir(exist_ok=True)
build.recipe('dice', host)
src = (host / 'dice.cpp').read_text()
(host / 'dice.inc').write_text(src.split('\n', 1)[1])
PY
# Open Field's line rasterizer shifts signed slopes, defined in C++20.
clang++ -std=c++20 -O1 -g -Isrc -I"${OPEN_FIELD:-vendor/open-field}/module" \
 -fsanitize=address,undefined -fno-sanitize-recover=all tests/dice.cpp -o build/dice-test
build/dice-test
build/dice-test --trio-cold
build/dice-test --timing
build/dice-test --beat
build/dice-test --holds
build/dice-test --drums
build/dice-test --live-kit
build/dice-test --first-kit
build/dice-test --kit-transport
build/dice-test --field-recall
build/dice-test --field-recall-slow
build/dice-test --switch-kit
build/dice-test --switch-synth
build/dice-test --quick-kit
build/dice-test --quick-synth
build/dice-test --three-y
build/dice-test --steps
build/dice-test --notice
build/dice-test --bias
for patch in beat ratios steps round; do
    build/dice-test --patch "$patch"
done
python3 tools/dice_listen.py
for example in range rain rain-three seven five tide; do
    build/dice-test --session "$example"
done
python3 tests/rain.py
build/dice-test --views
DICE_CLASSIC=1 build/dice-test --roll-synth
DICE_CLASSIC=1 build/dice-test --roll-kit
build/dice-test --roll-synth
build/dice-test --roll-kit
build/dice-test --panel
build/dice-test --first-loop
build/dice-test --keys
build/dice-test --shared-keys
build/dice-test --keys-card
build/dice-test --shared
build/dice-test --stock
build/dice-test --stock-keys
sh tests/marbles.sh
clang++ -std=c++17 -O2 -Isrc tests/dice_events.cpp -o build/dice-events
python3 - <<'PY'
from hashlib import sha256
from subprocess import Popen, PIPE
for args, reference, expected in [
    (["--steady"], "v3/v4, fixed Field divisions", "e93eacf0f7c1d1d8803910ed81e430c7bdf2e91494f20f399018c981e3d06222"),
    ([], "v5 before CPU changes, both clocks", "c083967e189e7be0eab182b2df8a381ab4134e3882030c5963a6fab153fc38e8"),
]:
    with Popen(["build/dice-events", *args], stdout=PIPE) as run:
        h = sha256()
        for chunk in iter(lambda: run.stdout.read(65536), b""):
            h.update(chunk)
    if run.returncode or h.hexdigest() != expected:
        raise RuntimeError(f"Dice event stream differs from {reference}")
    print(f"Dice: 786,432 ticks match {reference}.")
PY

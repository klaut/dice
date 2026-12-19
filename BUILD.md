# Build Dice v21

The root file `dice.pack` is the v21 beta build. If you only want to play, use the [quick start](manual.md).

For a rebuild, use Python 3.10 or later, Git, Clang++ with C++20 and the Open Field Blackfin tools. The catalog test uses Node 22 or later. These instructions use Open Field 0.54 and the published base 82. No device, firmware image or rebuilt base is needed.

```sh
mkdir -p vendor
git clone https://github.com/LaP0573/open-field.git vendor/open-field
git -C vendor/open-field checkout --detach 9328c93ce66992c788d198e51949fb460acd4a22
git clone https://github.com/etcetc000/open-xy.git vendor/open-field/open-xy
git -C vendor/open-field/open-xy checkout --detach f10f6bdc397b2766bb02ee68041687fcc478bdd1
python3 vendor/open-field/open-xy/sdk.py toolchain fetch
git clone --no-checkout --filter=blob:none https://github.com/pichenettes/eurorack.git vendor/eurorack
git -C vendor/eurorack sparse-checkout set marbles
git -C vendor/eurorack checkout --detach f4cfa7697095a28d292bff758beb51deb49b5a86
git -C vendor/eurorack submodule update --init stmlib
./test.sh
node tests/catalog.mjs
```

`python3 build.py` generates the Marbles tables and builds the sequencer and its Send layer into one file under `build/`. The test script checks the result against the root file, exercises the card under address and undefined behaviour sanitizers, and runs the Marbles reference tests. The browser catalog test reads local files by default.

For optional timing measurements, pass the Blackfin simulator executable to `python3 tests/dice_cpu.py --steps /path/to/run`. The same script without `--steps` tests ordinary playback. Use `python3 tests/dice_cpu.py --three /path/to/run` for three synths. This checks notes, bends, gates and routing against v21. The measurements cover the sequencer only. The host test in `tests/rain.py` compares all three parts against the piano roll for After the Rain.

After `sh test.sh`, run `build/dice-test --three-y` to repeat the same-note test. It sends C4 to three slots at different velocities. It checks live pattern changes with HOLD on, Y on velocity, pitch and grey, and recovery when Open Field can accept extra notes again.

To test the roll on its own, run `build/dice-test --roll-synth` and `build/dice-test --roll-kit` after `./test.sh`. The tests compare each screen update with a full redraw.

The instrument runs at the Field's 96 ticks per beat. Shared Steps changes how X applies the Steps setting in Random. The high half of the saved Lengths word stores the switch. Older patterns have zero there and use Original Steps. Pattern size remains 896 bytes. Save Shared patterns in separate memories if you intend to return to v18.

## Beta download

After the tests pass, run `python3 tools/beta_zip.py`. It bundles the pack, offline guides and notices under `dist/` and verifies each file in the ZIP against the original. Run `shasum -a 256 -c SHA256SUMS` from the repository root to verify the source files used for the download.

## Website player

Run `./test.sh` first. It records the notes, the T2 loop and the Y position at 96 ticks per beat for each example. With Pillow installed, run `python3 tools/site_parts.py` to refresh the player data and the T2 images. The pack and recordings stay unchanged.

To test the player locally, run `python3 -m http.server 8000 --bind 127.0.0.1 --directory docs`. In a second terminal, run `node tests/site.mjs` with Playwright and Chromium installed. The test also accepts a URL, such as `node tests/site.mjs https://klaut.github.io/dice/`.

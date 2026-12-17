# Build Dice v20

The root file `dice.pack` is ready to install. If you only want to play, use the [quick start](manual.md).

For a rebuild, use Python 3.10 or later, Git, Clang++ with C++17 and the Open Field Blackfin tools. The catalog test uses Node 22 or later. Use the released Open Field base. No device, firmware image or rebuilt base is needed.

```sh
mkdir -p vendor
git clone https://github.com/LaP0573/open-field.git vendor/open-field
git -C vendor/open-field checkout --detach fe8798b72abfe8eb54187adfa84e8b64581f657d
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

`python3 build.py` generates the Marbles tables and builds the sequencer and its Send layer into one file under `build/`. The test script checks the result against the release, exercises the card under address and undefined behaviour sanitizers, and runs the Marbles reference tests. The browser catalog test reads local files by default.

For optional timing measurements, pass the Blackfin simulator executable to `python3 tests/dice_cpu.py --steps /path/to/run`. The same script without `--steps` tests ordinary playback. The measurements cover the sequencer only.

To test the roll on its own, run `build/dice-test --roll-synth` and `build/dice-test --roll-kit` after `./test.sh`. The tests compare each screen update with a full redraw.

The instrument runs at the Field's 96 ticks per beat. Shared Steps changes how X applies the Steps setting in Random. The high half of the saved Lengths word stores the switch. Older patterns have zero there and use Original Steps. Pattern size remains 896 bytes. Save Shared patterns in separate memories if you intend to return to v18.

<p align="center"><img src="pictures/dice.png" width="144" alt="Dice"></p>

# Dice

**Dice is a sequencer for the OP-1 Field based on Mutable Instruments’ Marbles.** Hold a key and Dice makes a melody or a drum beat. Loop the whole pattern, or keep the rhythm and let the notes change.

**[Download Dice v21 beta](https://github.com/klaut/dice/releases/download/v21-beta/dice.pack)** · [Quick start](https://klaut.github.io/dice/#start) · [Illustrated manual](Dice.pdf)

## Install

You’ll need an OP-1 Field running OS **1.7.3** with [Open Field](https://github.com/LaP0573/open-field/blob/main/docs/guide.md) installed.

1. Back up your work. Connect the Field by USB and click **Connect** in the [Open Field installer](https://lap0573.github.io/open-field/).
2. Open **Packs**, choose **Add your own** and select `dice.pack`.
3. Review the changes, click **Send to your OP-1** and follow the prompts on the Field.

## Play

1. Choose a sound in **Synth** or a kit in **Drum**.
2. Press **Shift + Sequencer**. Turn **blue** to **dice**, then press **Sequencer** to switch it on.
3. Hold a key to play. Let go to stop.

**To play hands-free**, hold a key on **Loop** and click **grey**. Let go when **HOLD** appears. Click grey again to stop.

**Watch the three parts** · On Loop, press **T2** for the roll. Press **T2** again to return to Loop. You can switch views while Dice plays.

| Synth | Drum |
|---|---|
| ![Synth loop](docs/screens/dice-default-loop.png) | ![Drum loop](docs/screens/dice-kit-loop.png) |
| Start with one melody. Add up to two more on the same synth or give each part its own sound. | Dice starts on the first three keys of your kit. Choose any three keys to use your own kick, hi-hat and snare. |
| [Make a melody](docs/Guide.md#synth--1-pick-a-sound) | [Set up a kit](docs/Guide.md#drum--1-pick-a-kit) |

| Synth · Pitch and length | Drum · Hit strength |
|---|---|
| ![Three rows of notes](docs/screens/dice-roll-synth.png) | ![Drum hits at different levels](docs/screens/dice-roll-drum.png) |

**T3 controls X. T4 controls Y.** On T3, Spread, Bias and Steps shape the pitches in Synth or the hits in Drum. On T4, the same three knobs shape a separate signal. Click blue on T4 to choose what Y controls. For example, send Y to velocity to vary the strength of the hits without changing the notes.

## Loop a pattern

On **Loop**, set **Length** with **grey**. Click **ochre** to set **Déjà Vu** to **50**.

- Turn **blue** to **On** to repeat the rhythm.
- Turn **orange** to **On** to repeat the notes in Synth or the accents in Drum.

Leave both on to repeat the whole pattern. The [quick start](manual.md#save-and-load) shows how to save it and bring it back later.

## Guides and examples

[Marbles control map](docs/Marbles.md) · [Four examples you can play in a browser](https://github.com/klaut/dice/releases/download/v21-beta/Dice-Patches.html) · [Pack and guides in one ZIP](https://github.com/klaut/dice/releases/download/v21-beta/Dice-v21-beta.zip)

**Beta testing** · We tested v21 on the Field with three Twine24 synth slots and Y controlling velocity. If you try it on your Field, [tell us how it went](https://github.com/klaut/dice/issues).

Dice is an independent project by [klaut](https://github.com/klaut), adapted from Emilie Gillet’s [Marbles firmware](https://github.com/pichenettes/eurorack/tree/f4cfa7697095a28d292bff758beb51deb49b5a86/marbles).

[Testing](TESTING.md) · [Build instructions](BUILD.md) · [Credits](NOTICES.md) · [MIT license](LICENSE)

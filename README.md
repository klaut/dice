<p align="center"><img src="pictures/dice.png" width="166" alt="Dice"></p>

# Dice

**Dice is a sequencer for the OP-1 Field based on Mutable Instruments’ Marbles.** It runs in Synth and Drum with [Open Field](https://github.com/LaP0573/open-field). Choose your own synth or kit. Dice decides when to play each part and which notes or accents to use.

**[Download dice.pack · v19 beta](https://github.com/klaut/dice/releases/download/v19-beta/dice.pack)** · [Quick start](manual.md) · [Illustrated manual](Dice.pdf) · [Marbles control map](docs/Marbles.md) · [Offline guides and pack](https://github.com/klaut/dice/releases/download/v19-beta/Dice-v19-beta.zip)

| Synth | Drum |
|---|---|
| ![Synth Loop](pictures/loop.png) | ![Drum Loop](pictures/repeat.png) |
| Start with one melody. Add a bass line and an answer on the same synth or use different slots. | Assign a kick, hat and snare from one kit. Each part can vary its strength, tuning or choice of pad. |

## Install

You need an OP-1 Field on OS **1.7.3** with Open Field. New to Open Field? Read the [setup guide](https://github.com/LaP0573/open-field/blob/main/docs/guide.md) first. Open Field supplies the base pack.

1. Back up your work. Connect by USB and click **connect** in the [Open Field installer](https://lap0573.github.io/open-field/).
2. In **Packs** choose **Add your own** and select `dice.pack`. If Dice is listed under **Beta**, you can add it there instead.
3. Review the changes. Choose **Send to your OP-1** and follow the prompts on the Field. Wait for the installer to verify the transfer.

## Play

1. In **Synth**, pick a sound. In **Drum**, pick a kit.
2. Press **Shift + Sequencer**. Turn **blue** to **dice** and press **Sequencer** to switch it on.
3. Hold a key to play. While the key is down, press **T2** and click **grey** to keep playing. Release the key. Click **grey** on T2 again to stop.

The [quick start](manual.md) covers the three parts, drum assignments, looping, Y, saving and recall. The [sound examples](https://github.com/klaut/dice/releases/download/v19-beta/Dice-Patches.html) let you mute each part and follow the settings in four pieces. Download the HTML file and open it in a browser.

## Shared Steps

In **Synth**, press **Shift + T3** and release Shift. Turn **blue** to **Random** and **ochre** to **mirror** or **tilt**. Click **ochre** to switch between the two settings below.

| Original Steps | Shared Steps |
|---|---|
| ![Mirror with Original Steps](pictures/original.png) | ![Mirror with Shared Steps](pictures/shared.png) |
| Marbles reverses Steps on some parts, so one part can play notes in the scale while another glides. This is the default. | All three parts follow the same Steps setting. Spread and Bias still follow Mirror or Tilt. Try **T3 → grey → 75** with MI Major. |

Keep Shift released for this click. **Shift + click ochre** loads a pattern and replaces unsaved changes.

## About this beta

We tested earlier builds on the Field. We tested v19 on the computer with Open Field 0.53. [What to try and how to report a problem](TESTING.md) · [Report a problem](https://github.com/klaut/dice/issues)

[Build and verify](BUILD.md) · [Release notes](changes.json) · [MIT license](LICENSE) · [Sources and credits](NOTICES.md)

Dice by [klaut](https://github.com/klaut) adapts the [Marbles firmware](https://github.com/pichenettes/eurorack/tree/f4cfa7697095a28d292bff758beb51deb49b5a86/marbles) by Emilie Gillet to the Open Field sequencer. This is an independent community project.

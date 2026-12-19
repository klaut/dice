# Dice

Dice is a three-part sequencer based on Mutable Instruments’ Marbles. Choose **Synth** for a melody or **Drum** for a beat. Dice plays the sound you select on the Field.

## Start and stop

1. Choose a sound in `synth` or a kit in `drum`.
2. Press `shift` + `sequencer`. Turn `blue` to **dice**. Press `sequencer` to switch it on.
3. Hold a piano key to play. Release it to stop.

**Hands-free playback** · On **T2 · Loop**, hold a key and click **grey**. When **HOLD** appears, let go. Click **grey** on Loop with the keys up to stop.

![Visual display in Synth with both loops off](pictures/play-start.png)

In **Visual**, **T1** shows the rhythm. Turn `blue` for Rate. More blue marks mean a faster pulse. Turn `grey` to shift the pulses away from the beat. Turn `orange` to change the rhythm.

**T2** shows the loop. When both switches are off, the Déjà Vu and Length bars dim. A preset beat still shows its own length. Each dot is one step. The white dot follows the rhythm, or X when only X repeats. Grey lines show jumps between steps.

**T3 controls X. T4 controls Y.** On T3, Spread, Bias and Steps shape the pitches in Synth or the hits in Drum. On T4, the same three knobs shape a separate signal. Click blue on T4 to choose what Y controls. For example, send Y to velocity to vary the strength of the hits without changing the notes.

On Marbles, hold **N** to edit Y. Dice gives Y its own page. Hold **Shift** on any main page for shortcuts.

## Watch the three parts

On **Loop**, press `T2` for the roll. Each row shows one part. In Synth, higher marks mean higher notes. In Drum, taller bars mean stronger hits.

![Synth roll with three parts](pictures/roll.png)

Click `grey` for Hold in either view. Press `T2` again to return to Loop. From another page, press `T2` once to open Loop.

## Synth · Make a melody

1. Press `T3` for **Melody**. Turn `orange` to **2** octaves and `grey` to **75** for notes in the scale.
2. Click `blue`, turn it to pick a scale, then click it again.
3. On `T1` turn `orange` to try a different rhythm. Turn `ochre` to change the pattern.

![Melody with Steps at 75 and two octaves](pictures/melody.png)

## Synth · Add two parts

Press `shift` + `T4` for **Routing**. Release Shift. Turn `blue` to **Main** and `ochre` to **current**. Click `grey` twice to confirm **One synth?** All three parts now use the same sound.

To choose the octave of each part, turn `blue` to the part and turn `grey` to the octave. Try **0** for Main, **−1** for Pulse and **+1** for Answer.

![Main, Pulse and Answer sharing one synth](pictures/routing.png)

## Synth · Keep all three parts in the scale

1. Press `shift` + `T3` for **Input**. Release Shift.
2. Turn `blue` to **Random** and `ochre` to **mirror**.
3. Click `ochre` until the top line says **Shared Steps**. On `T3` set `grey` to **75**.

**Original Steps** lets some parts glide in Mirror and Tilt, just like Marbles. **Shared Steps** applies the same Steps setting to all three. With **Keys**, Dice already does this.

![Shared Steps in Mirror](pictures/shared.png)

## Drum · Choose your drums

Pick a kit and find the kick, closed hat and snare on the keyboard. Open Dice in Drum and press `shift` + `T4`. Release Shift.

1. Turn `blue` to **Main**, set `ochre` to **Accent**, click `grey` and tap the kick.
2. Choose **Pulse** and repeat for the hat.
3. Choose **Answer** and repeat for the snare.

For **Alt pad**, click grey once and tap two keys, A then B.

Hold a key to play. On `T3`, **Expression** controls how each hit changes. Choose **Fixed** on Routing to keep a part steady. Y can still change its strength.

![Drum Routing on one kit](pictures/kit.png)

## Repeat a pattern

On **T2 · Loop**, use blue and orange to choose what repeats.

- Turn `blue` to **On** to repeat the rhythm.
- Turn `orange` to **On** to repeat the melody or drum accents.

Click `ochre` for **Déjà Vu 50**. Turn `grey` to **8** for eight steps. **Shift + T3 → Lengths** sets the available choices. **Original** gives you 1–8, 10, 12, 14 and 16. **1–16** adds 9, 11, 13 and 15.

![An eight-step drum loop](pictures/play-repeat.png)

In **Visual**, the arrows show which side follows Déjà Vu. Crossed arrows mean **Off**. A padlock keeps that side repeating even as you turn `ochre`.

Turn `ochre` left from **50** to let in new choices. Turn right to shuffle the steps you already have. Click `ochre` to repeat them in order. The heading tells you what changes. With **Seven** and Jitter at zero, the beat stays the same while you vary the notes.

To try **Tresillo**, press **Shift + T1**, release Shift and click blue until you see its name. **Drums** is a separate rhythm. Turning orange on T1 leaves the preset beat.

## Add movement with Y

Press `T4`. Turn `orange` to **/1**. Click `blue` to open **Send**. Set `blue` to **Y**, `ochre` to **velocity** and `grey` to **+25**. Y now varies the strength of the hits. Click `grey` to turn the depth down to zero.

## Save and load

1. Press `shift` + `T2` for **Memory**. Release Shift.
2. Turn `ochre` to **save**. Turn `blue` until **Slot** says **Empty**.
3. Click `orange` once. Look for **Saved to** and the number. Press `T2` to return.

![Memory after saving pattern 3](pictures/saved.png)

To load, choose the same sound or kit. In Dice, hold `shift`, turn `ochre` to your number and click `ochre` once. Release Shift.

> Loading replaces unsaved edits. Synth and Drum each have eight memories. The Field keeps the sound and its effects in the instrument slot.

## Where to find each page

| Key | Press | With Shift |
|---|---|---|
| T1 | Rhythm | Timing |
| T2 | Loop and roll | Memory |
| T3 | Melody or Expression | Input |
| T4 | Motion | Routing |

Release Shift after opening a page. While you hold it, the knobs are shortcuts. **Shift + click ochre** always loads a pattern from the main playing pages.

**Classic view.** Press **Shift + COM**, then **T1**. Open **PACKS**. Turn **ochre** to **dice** and click it. Turn **orange** to set **Display** to **Classic**. Choose **Visual** to switch back.

[Full manual](https://github.com/klaut/dice/blob/main/Dice.pdf) · [Marbles control map](https://github.com/klaut/dice/blob/main/docs/Marbles.md) · [Four playable examples](https://github.com/klaut/dice/releases/download/v21-beta/Dice-Patches.html)

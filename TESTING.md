# Try Dice v21 beta

Pick either Synth or Drum. You can do both if you like. See the [installation instructions](https://github.com/klaut/dice#install) and [quick start](https://github.com/klaut/dice/blob/main/manual.md).

## Synth · Three different sounds

Use Open Field 0.54 for this comparison. Start with the tape stopped and master effects bypassed, including SMASH.

1. Select three spare Synth slots and put a different sound in each. For three Twine24 sounds, use v18. Select the first slot again. Start with short releases and bypass effects.
2. In Dice, press **Shift + T4** and release Shift. Turn **blue** to select each part and **ochre** to choose its sound. Set Main to **current**, Pulse to your second slot and Answer to your third.
3. On **T4**, click **blue** for Send. Choose **Y**, **velocity** and **+34** with blue, ochre and grey. On **T2**, hold a key and click **grey** to turn HOLD on. Let go.
4. Listen to each part. On Routing, select a row and click **ochre** to solo it. Click again to hear all three. Return to T2 and click grey to stop.

If several notes start together when the Field is busy, Dice can skip a new note on an extra slot. The current part keeps playing. Shorten Pulse’s release first if its notes overlap. Take a photo of **PERFS → YOUR SOUND → PEAK** before changing sounds.

## Try the roll in Synth or Drum

1. On Loop, hold a key and click **grey**. Let go of the key when **HOLD** appears.
2. Press **T2** for the roll. Press it twice more to go back to the knobs and return to the roll. Check that the rhythm keeps going.
3. With your fingers off the keys, click **grey** to stop. Start again and check that the previous notes clear.

## Synth · One sound, three parts

1. Choose a polyphonic synth with a little sustain. Open Dice. Press **Shift + T4** and release Shift. Set **Main** to **current**. Click **grey**, then click it again at **One synth?** Check that all three rows say **current**.
2. Press **T4** and click **grey** to set modulation depth to zero. On **T3**, click **blue**, turn to **MI Major** and click again. Turn **grey** to **75** and **orange** to **2** octaves.
3. Press **Shift + T3**. Release Shift. Choose **Random**, **mirror** and **all t2** with the first three knobs.
4. Hold C, press **T2** and click **grey** for HOLD. Let go of C. Return to **Shift + T3** and release Shift. Click **ochre** to compare **Original Steps** and **Shared Steps**. Repeat with **tilt**.
5. On Original, Main should glide. On Shared, the notes should change in steps. Try **Keys** with a chord too. It always uses one Steps setting.

## Drum · One kit

1. Choose a kit and find three keys for a kick, hat and snare. Open Dice in Drum.
2. Press **Shift + T4** and release Shift. Choose **Main** with blue, **Accent** with ochre, click **grey** and tap the kick. Repeat for **Pulse** with the hat and **Answer** with the snare.
3. With HOLD off, hold a key, release it and play again. Each fresh press should start on the first beat. Try HOLD as in Synth.

## Both · Save and switch while playing

On **T4** click **blue** to open Send. Choose **Y**, **velocity**, **+25**, **/1**. In Synth you can also try **pitch**.

1. Press **Shift + T2** and release Shift. Choose **Empty** with blue and **save** with ochre. Click **orange** once. Check for **Saved to** and your number. Skip this if every memory is full. T2 cancels a replace prompt.
2. Return to T2. Start HOLD and change the rhythm on T1. Hold Shift, turn **ochre** to your number and click **ochre** once. Release Shift. Did playback continue? Did the saved settings return?
3. Drum continues at the current beat. Synth returns to the saved position. Check that Y still changes the sound. With all keys up, click **grey** on **T2** to stop.

## Tell us how it went

[Open an issue](https://github.com/klaut/dice/issues). Include your Open Field version, Synth or Drum, the sound or kit, the settings you changed and what happened. Mention any clicks, missing or stuck notes, or shutdowns. If the Field showed a warning, include its exact wording. Keep raw logs and personal information private.

For a performance reading, open **Shift + COM → T1**, select **PERFS** and click **ochre**. Click **orange** once for **NEW PEAKS** before playing. After 15 seconds, note **FREE** and any high rows. Include any running effects, tape playback or extra slots.

## What we tested

In the v21 desktop test, the three slots played all 104 notes in After the Rain. The pitch, duration and velocity of every note matched the demo. The test uses stand-ins for the Field’s note queues.

### Version 20

On an OP-1 Field running Open Field 0.53, three parts shared Twine24 in Synth and the Cherry kit in Drum. The roll returned after loading a Synth pattern with Hold on. Y kept moving on both instruments. Each fresh Drum start began on the first beat.

We’d like more feedback on changing beats in Drum. Start a beat with Hold on. From the roll, hold **Shift** and click **ochre** to load another saved beat. Did the roll return? Did the new beat pick up where the last one left off?

On the computer, the roll matched a full redraw across 1,288 frames per instrument. We also tested 64 pattern changes per instrument with Hold and Y on. All four example performances produced the same notes and timing as v19.

### Visual and Classic on the Field

With three independent Twine24 slots and Y controlling velocity, PERFS showed a sound peak of 84% in both runs. Dice’s screen peak was 13% in Visual and 22% in Classic. SMASH was active on the master. Over the full session the Field logged an 86.1% audio peak and no pack shutdowns. Changing the rhythm can make more notes land together. **High load** means Dice skipped an extra note. The next note can still play.

## Compare the two views

Press **Shift + COM**, then **T1**. Open **PACKS**, turn **ochre** to **dice** and click it. Turn **orange** to set **Display** to **Classic**. Choose **Visual** to switch back.

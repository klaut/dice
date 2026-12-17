# Try Dice v19 beta

Pick either Synth or Drum. You can do both if you like. See the [installation instructions](https://github.com/klaut/dice#install) and [quick start](https://github.com/klaut/dice/blob/main/manual.md).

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

## What we tested on the computer

- The v19 build and installer checks used Open Field 0.53. The installer simulated an upgrade from v18 while keeping Twine24 v16 installed.
- All 480 combinations of source, Steps setting, X mode, X clock and Original or Shared passed. The new scale search matched v18 for all 4,095 nonempty keyboard scales, six Marbles scales and 12 weighted test scales.
- In both instruments, HOLD and Y continued through live loads. The tests also covered missing files, cancelling during a read, releasing extra notes, and loading v18 memories.
- In a six-rhythm test with HOLD, Y pitch and three parts on one synth, the biggest simulated sequencer tick went from 6,043 cycles in v18 to 5,609 in v19. Individual cases vary. For example, Tilt peaked at 5,121 in v18, 4,966 in v19 Original and 5,321 with Shared Steps. These figures exclude synthesis, display, storage and the Field mixer.
- Earlier builds ran on hardware with Cherry and FM Klockspiel. The v19 pack itself still needs a hardware test.

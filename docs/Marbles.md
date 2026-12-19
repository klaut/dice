# Marbles to Dice

[Quick start](../manual.md) · [Full manual](Guide.md) · [PDF](../Dice.pdf)

Follow a page link for its shortcuts. For example, **C · Jitter** is on **T1 · Rhythm**. Turn **grey** to loosen the timing.

| Page | Blue | Ochre | Grey | Orange |
|---|---|---|---|---|
| [T1 · Rhythm (t)](Guide.md#t--rhythm) | A · Rate | D · Bias | C · Jitter | E · Mode |
| [T2 · Loop (Déjà Vu)](Guide.md#déjà-vu--loop) | F · Rhythm | H · Déjà Vu | I · Length | G · Melody in Synth, Hits in Drum |
| [T3 · Melody in Synth](Guide.md#x--melody) | K · Spread | L · Bias | M · Steps | J · Range |
| [T3 · Expression in Drum](Guide.md#x-in-drum) | K · Spread | L · Bias | M · Steps | J · Range |
| [T4 · Motion (Y)](Guide.md#y--motion) | Spread | Bias | Steps | Y rate |

See [where the patch cables go](Guide.md#where-the-patch-cables-go) to pair rhythms with pitches and use Y to move a control.

The letters and socket numbers below follow the [Mutable Instruments online manual](https://pichenettes.github.io/mutable-instruments-documentation/modules/marbles/manual/). The booklet uses different letters in places. On the Field, **click** means press the knob down. For a Shift page, hold Shift, tap the T button and release Shift.

### Play it like Marbles

On a modular synth you might patch **t1** to the gate input and **X1** to the pitch input. In Dice that pair is **Main**. Here’s how to play it on its own, even after you’ve changed settings.

1. Choose a synth. In Dice, press **Shift + T4**, then let go of Shift. Turn **blue** to Main, **ochre** to **current**, **grey** to octave **0** and **orange** to **90**. Choose Pulse and Answer in turn and set each sound to **mute**.
2. Press **Shift + T3**. Set **Random**, **together**, **per part**, **Original** from left to right. Click **ochre** if needed so the top says **Original Steps**. Each t pulse now picks a pitch for its own X output.
3. Press **Shift + T1**. Choose **Field** and click **ochre** for **x1**. If a beat name appears, click **blue** until it says **Beat off**. For a separate tempo, turn blue to **Free** and set **120 BPM** on T1.
4. Press **T1**. Choose **1 · coin toss** with **orange**. For Field clock set **blue** to **1/4**. Click **ochre** for Bias 50 and **grey** for Jitter 0.
5. On **T2**, turn both outside switches **Off** for fresh rhythms and pitches. On **T4**, click **grey** to set Send depth to zero.
6. Press **T3**. Click **blue**, turn to **33 · MI Major** and click blue again. Hold Shift and click **grey** for transpose 0. Set the first three knobs to **50** and **orange** to **2** octaves. Hold C and turn **grey** towards **75**. Listen as the pitches settle into C major.

To hear the other side of the coin toss, give **Answer** the **current** sound at **+1** octave. With **Pulse** muted, you can hear t1 and t3 take turns. For a repeating rhythm with changing pitches, press **T2**, click **ochre** for 50 and click **blue** to turn rhythm repeat **On**. [Try four patches](Guide.md#four-patches) for more ways to use the outputs.

### What changes on the Field

| On Marbles | In Dice |
|---|---|
| You choose where triggers and voltages go by patching cables. | Main pairs t1 with X1, Pulse pairs t2 with X2 and Answer pairs t3 with X3. On **Shift + T4** choose a sound in Synth or a key and an X action in Drum. |
| The original Drums mode generates two rhythms around a clock pulse. | Turn orange on T1 to **3 · drums**. Dice starts a fresh kit on **Backbeat**, one of five additional patterns. [Try the original drum patch](Guide.md#a-marbles-drum-patch). |
| The X outputs span 0 to 2 V, 0 to 5 V or −5 to +5 V. | Random centres a span of 2, 5 or 10 octaves on the key you play. Choose **current** for fine tuning and slides. Other synth slots play in semitones. |
| Steps at noon holds each voltage. Left smooths the changes. Right quantizes them. | On **T3**, grey at **50** can play between keys. Try **75** with **MI Major** for a major scale, **100** for the root. [How Steps works](Guide.md#how-steps-works) explains the stages and the differences between scales. |
| Button N sets how all three X outputs follow Spread, Bias and Steps. | In **Random**, **Original Steps** follows Marbles. Dice adds [Shared Steps](Guide.md#shared-steps) so only Spread and Bias change direction in Mirror or Tilt. |
| Button O samples an incoming pitch voltage. Holding O teaches the module a scale. | **Keys** takes pitches from the keyboard or MIDI. One held key repeats. A chord lets Dice pick a different key each time. **Learn** saves a scale for later. The two jobs have separate controls. |
| You can patch several voltages to different destinations. | **Send** routes one source at a time. Choose Y or an X output. A bend sent to **pitch** moves the current synth after quantization, including any parts sharing it. |
| The module can run from its own clock or an incoming pulse. | Dice runs on the Field’s sequencer clock. **Free** sets a separate tempo. Use **/4**, **x1** or **x4** for the original range choices. Extra ratios and the five beats on Timing are Dice additions. |
| Déjà Vu keeps a set of choices while you play. | The two Loop switches do that here too. **Hold** lets you lift your fingers. **Memory** saves the pattern, including its routing. Keep the synth sounds in their slots. |

These settings follow the [original Marbles controls](https://pichenettes.github.io/mutable-instruments-documentation/modules/marbles/manual/). The tables below show where to find each one on the Field.

### t · Rhythm

![T1 puts Rate, rhythm Bias, Jitter and Mode under the four knobs](screens/dice-default-rhythm.png)

| Marbles | Dice |
|---|---|
| **A · Rate** | **T1** · turn **blue**. Synth starts at 1/4 and Drum at 1/8. For a separate tempo, set Clock to Free on Shift + T1. The starting tempo is 120 BPM. |
| **B · Clock range** | **Shift + T1** · turn **ochre** for slower or faster pulses. Click for **x1**. [Read the ratios](Guide.md#how-to-read-range). |
| **C · Jitter** | **T1** · turn **grey**. Click for steady timing. |
| **D · t Bias** | **T1** · turn **ochre**. Click for 50. |
| **E · Rhythm mode** | **T1** · turn **orange** for all six modes. With Beat off, click to cycle through the first three. Hold until the screen names the alternate, then release. Click once to return to its partner. |
| **Hold E + Bias** | On **T1**, hold **orange** and turn **ochre** for Gate. Or use Shift + T1, grey. |
| **Hold E + Jitter** | On **T1**, hold **orange** and turn **grey** for Variation. Or use Shift + T1, orange. |

| Marbles mode light | Steady | Blinking |
|---|---|---|
| Green | **1 Coin toss** · one side at a time | **4 Separate** · independent chances |
| Yellow | **2 Bursts** · changing speed ratios | **5 Ratios** · a fixed pair of speeds |
| Red | **3 Drums** · kick and snare patterns | **6 Rests** · one side or a gap |

A short click in an alternate mode returns to its partner. These are the six modes available from the [original mode button](https://github.com/pichenettes/eurorack/blob/f4cfa7697095a28d292bff758beb51deb49b5a86/marbles/ui.cc#L341-L357).

### Déjà Vu · Loop

![The rhythm and melody switches sit on either side of Déjà Vu and Length](screens/dice-default-loop.png)

| Marbles | Dice |
|---|---|
| **F · t switch** | **T2** · click **blue** to repeat the rhythm. |
| **G · X switch** | **T2** · click **orange** to repeat notes in Synth or X choices in Drum. |
| **H · Déjà Vu** | **T2** · turn **ochre**. Left introduces new choices, centre repeats and right shuffles. Click for 50. |
| **I · Length** | **T2** · turn **grey**. Click grey while holding a key for hands-free play. |
| **Hold F or G** | **T2** · turn **blue** or **orange** to **Lock**, or hold until **Release to lock** appears and let go. Lock ignores Déjà Vu. Click to return to On. |
| **New choices** | For the manual’s double-tap gesture, use **Shift + T2**. Turn ochre to **new**, grey to rhythm, notes (expression in Drum) or both, then click orange twice. |
| **Reset t or X** | **Shift + T2** · choose **restart**, select the side with grey, then click orange once. |

Marbles [firmware 1.3](https://pichenettes.github.io/mutable-instruments-documentation/modules/marbles/firmware/) uses **E + N** to switch two voltage inputs to reset duties. In Dice, use **Restart** on the Memory page. Drum restarts each time you stop and play again. Synth restarts after a pause longer than both three seconds and four pulse intervals. The knob settings stay in place.

### X · Melody

In **Synth**, X chooses pitches. For a kit, see [X in Drum](Guide.md#x-in-drum).

![T3 puts Spread, pitch Bias, Steps and the octave span under the knobs](screens/dice-default-melody.png)

| Marbles | Dice |
|---|---|
| **J · Voltage range** | **T3** · turn or click **orange**. The three spans become 2, 5 or 10 octaves centred on the key you hold in Random. |
| **K · Spread** | **T3** · turn **blue**. Narrow the pitch choices or push them towards the edges. |
| **L · X Bias** | **T3** · turn **ochre**. Favour low or high notes. Click for 50. |
| **M · Steps** | **T3** · turn **grey**. Turn left for slides. At 50, pitches can fall between keys. Turn right to hear the scale. [Hear the same loop four ways](Guide.md#melody-1--hear-what-steps-does). |
| **N · X mode** | **Shift + T3** · turn **ochre**. Green is Together, yellow is Mirror, red is Tilt. In Random, release Shift and click **ochre** for [Original or Shared Steps](Guide.md#shared-steps). |
| **O · External processing** | Press **Shift + T3** and release Shift. Turn **blue** to **Keys**. Hold one note for a repeating pitch or a chord for a changing melody. Choose **Random** to go back. |
| **Hold J · Pick a scale** | Press **T3** and click **blue**. Turn **blue** one scale at a time. Click **blue** to go back. |
| **Hold O · Record a scale** | Press **T3** and click **blue**. Turn **orange** to **Learn** and click it. Play your scale. Pick a custom slot with **ochre** and click **orange** to save. |
| **Restore a factory scale** | Choose it again from scales 33–38. Dice keeps the six originals separate from your custom slots. |

**J and O are buttons on Marbles.** Follow the right column on the Field. In Scales, you can skip ahead with **ochre**. It jumps between **Common** (1–32), **Marbles** (33–38) and your saved **Custom** scales (39–46).

**Keys** uses the notes under your fingers right now. Choosing from a chord is an extra Dice feature. **Learn** counts how often you play each note to make a scale you can use later.

With a shared X clock and **Keys + Together**, X2 echoes X1 one step later and X3 follows two steps later. Try **all t2** for the X clock to hear it.

### X in Drum

![The X action for each part appears above the Expression controls](screens/dice-kit-mixed.png)

The Marbles X outputs send changing voltages. In Drum you choose how to use each one. Press **Shift + T4**, release Shift and select a row with **blue**. Turn **ochre** to choose its job.

| Patch idea | X action in Dice |
|---|---|
| Leave X unpatched | **Fixed** leaves the assigned key at its set strength. |
| Send X to a drum’s level | **Accent** changes the velocity at each strike. |
| Send X to a drum’s pitch | **Tune** sets the pitch at the start of a hit. Use a sampled drum for the clearest effect. |
| Switch between two sounds | **Alt pad** picks A or B. Click grey once, tap A and then B. This choice is built into Dice. |

On **T3**, Spread and Bias shape the X values. **Steps** smooths them to the left and reduces the number of choices to the right. **Range** limits the change in velocity or tuning. A drum does not glide while it rings. **Keys**, **Learn**, scales and keyboard transpose belong to Synth.

**To repeat the hat choices**, set Déjà Vu to **50** and turn **orange** on Loop to **On**. Each part counts its own X steps with the default clock. A two-hit snare line takes longer to repeat eight choices than a hat that plays every step. Locking X leaves Y free. If Y controls velocity you can still hear changes in strength on a Fixed row.

[Play a Marbles drum patch](Guide.md#a-marbles-drum-patch) · [Set up a kit from scratch](Guide.md#play-a-drum-kit)

### Y · Motion

On Marbles, hold **N** while turning Spread, Bias, Steps or Rate to adjust Y. Dice puts those controls on **T4**. **T3** keeps control of X.

![T4 gives Y its own Spread, Bias, Steps and rate](screens/dice-default-motion.png)

| Marbles | Dice |
|---|---|
| **Hold N + Spread** | **T4** · turn **blue** for Y Spread. |
| **Hold N + X Bias** | **T4** · turn **ochre** for Y Bias. |
| **Hold N + Steps** | **T4** · turn **grey** for Y Steps. |
| **Hold N + Rate** | **T4** · turn **orange**. Choose a new value every 1 to 64 X2 steps. |
| **Patch Y or X to a control** | **T4** · click **blue** for Send. Turn blue to choose Y or X1–X3, ochre for the destination and grey for the amount. |

Y keeps moving through a locked loop. Dice starts at **/8**, following the [published initial setting](https://github.com/pichenettes/eurorack/blob/f4cfa7697095a28d292bff758beb51deb49b5a86/marbles/settings.cc#L182-L198) and [divider table](https://github.com/pichenettes/eurorack/blob/f4cfa7697095a28d292bff758beb51deb49b5a86/marbles/marbles.cc#L181-L194). To try the slower rate in the printed instructions, turn orange to **/16**.

### Where the patch cables go

![Routing pairs t1 and X1 with Main, t2 and X2 with Pulse, and t3 and X3 with Answer](screens/dice-panel-shared.png)

| Original sockets | Field equivalent |
|---|---|
| **1 · Rhythm inputs** | Send can move **t bias**, **rate** or **jitter**. |
| **2 · Rhythm clock** | **Shift + T1** · choose Field or Free. Field follows the Field’s clock. |
| **3 · t outputs** | **Shift + T4** · t1 triggers Main, t2 triggers Pulse and t3 triggers Answer. |
| **4 · Déjà Vu input** | Choose **deja vu** on Send. Turn the relevant Loop switch On. |
| **5 · X inputs** | Send can move **steps**, **spread** or **X bias**. For a live melody in Synth, select Keys. |
| **6 · X clock** | **Shift + T3** · turn grey to **per part**, **all t1**, **all t2**, **all t3** or a separate division. |
| **7 · X and Y outputs** | X1, X2 and X3 choose pitches in Synth or shape hits in Drum. Y or any X can also move one Send destination. |

Dice uses the Field’s keyboard, MIDI input, internal clocks and sounds. It has one Send assignment, no physical control-voltage sockets and no separate MIDI outputs for the three lines. In Synth, a kit row plays a fixed key and you can mix drums and synths across rows. In Drum, all three rows use the current kit.

**Shift knobs.** In [Drum](Guide.md#drum--shift-shortcuts) they control Part, Load, Pad A and Pad B. In [Synth](Guide.md#synth--shift-shortcuts) they control Scale, Load, Transpose and Tool.

**Extra Field shortcuts.** Click **grey** on Loop for Hold. In Synth, **Shift + a piano key** transposes a phrase. **Shift + T2** opens the eight memories for the current instrument. **Shift + T4** opens Routing. Select a synth row and click grey twice to share a single synth.

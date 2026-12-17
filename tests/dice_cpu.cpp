// Include exactly the generated card. The simulator has no Field synth or disk.
// Supply successful note queues and measure tick(), including note bookkeeping.
#include "../build/host/dice.cpp"
#include "dice_legacy.inc"
extern "C" {
const unsigned op1f_note_at_drum_1 = 1;
unsigned results[480 + 11 * 7 * 6];
unsigned op1f_mask() { return 0; }
void op1f_unmask(unsigned) {}
int op1f_note_on(const Op1fCard *, unsigned, unsigned, unsigned) { return 1; }
int op1f_note_on_at(const Op1fCard *, unsigned, unsigned, unsigned, int) { return 1; }
int op1f_note_bend(const Op1fCard *, unsigned, int) { return 1; }
int op1f_note_off(const Op1fCard *, unsigned, unsigned) { return 1; }
int op1f_extra_note_on(const Op1fCard *, unsigned, unsigned, unsigned) { return 1; }
int op1f_extra_note_off(const Op1fCard *, unsigned, unsigned) { return 1; }
int op1f_extra_stop(const Op1fCard *) { return 1; }
int op1f_extra_lost(const Op1fCard *, Op1fExtraLost *) { return 0; }
}
static unsigned stamp() {
    unsigned value;
    asm volatile("%0 = CYCLES;" : "=d"(value) : : "memory");
    return value;
}
static void pressKey(unsigned code, bool shift = false) {
    static Op1fInput e;
    e.bytes = sizeof e;
    e.mode = 7;
    e.mine = 1;
    e.key = code;
    e.shift = shift;
    e.what = shift ? OP1F_DOWN_SHIFT : OP1F_DOWN;
    knob(&e);
    e.what = OP1F_UP;
    knob(&e);
}
extern "C" void measure() {
    using namespace dice;
    static Op1fTick b;
    b.bytes = sizeof(b);
    b.tempo = 12000;
    b.us = 5208;
    // Start-up is a run/frame cost. Keep it out of the first timed tick.
    init();
    latch = joined = true;
    constexpr int runs = 9;
    for (int i = 0; i < runs; ++i) {
        Song &s = song();
        s.p.init();
        s.eg.init(i ? 27 : 0x6a09e667u);
        if (i) {
            s.p.model = i <= 6 ? i - 1 : i == 7 ? 1 : 4;
            s.p.range = 2;
            s.p.tBias = 78;
            s.p.variation = 89;
            s.p.jitter = 78;
            s.p.divider = 11;
            s.p.mod = PitchBias;
            s.p.depth = 70;
            s.p.out[1].sound = Kit1;
            s.p.out[2].sound = Synth1 + 2;
            copyTo(s.p.tuning, originals[4]);
        }
        if (i > 6) {
            // Keep recalculating the free-running clock under modulation.
            s.p.freeRate = 1;
            s.p.freeBpm = 239;
            s.p.mod = Rate;
            s.p.ySteps = 10;
            b.tempo = 12300;
            b.us = 5081;
        }
        unsigned peak = 0, sum = 0;
        for (int j = 0; j < 2048; ++j) {
            unsigned before = stamp();
            tick(&b);
            unsigned time = stamp() - before;
            if (time > peak)
                peak = time;
            sum += time;
        }
        results[i * 2] = sum / 2048;
        results[i * 2 + 1] = peak;
        // Fingerprint the generated state outside the timed section.
        results[runs * 2 + i] = digest(&s.eg, sizeof(s.eg));
    }
    static Op1fWaveBlock wave;
    static Op1fExtraState host;
    info = &host;
    wave.bytes = sizeof(wave);
    wave.engine_count = 8;
    wave.effect_count = 4;
    wave.on = 1;
    Patch &p = song().p;
    p.init();
    p.depth = 100;
    for (int src = 0; src < 4; ++src) {
        p.modSource = src;
        for (int dest = SynthOchre; dest <= FxOrange; ++dest) {
            p.mod = dest;
            for (int v = -6000; v <= 6000; v += 50) {
                song().eg.volt[src ? src - 1 : 3].value = v;
                for (int i = 0; i < 4; ++i) {
                    wave.engine_high[i] = 100;
                    wave.engine_values[i] = 50;
                    wave.effect_high[i] = 32767;
                    wave.effect_low[i] = -32768;
                    wave.effect_values[i] = 0;
                }
                unsigned before = stamp();
                dice_wave(&wave);
                unsigned time = stamp() - before;
                unsigned &peak = results[27 + (dest >= FxBlue)];
                if (time > peak)
                    peak = time;
                if (wave.engine_values[0] != 50)
                    ++results[29];
                // Check the temporary values as well as the time taken.
                // Include every knob so a change on the wrong knob is caught.
                for (int i = 0; i < 4; ++i) {
                    results[31] = (results[31] ^ unsigned(wave.engine_values[i])) * 16777619u;
                    results[31] = (results[31] ^ unsigned(wave.effect_values[i])) * 16777619u;
                    results[32] += wave.engine_values[i] != 50 || wave.effect_values[i] != 0;
                }
            }
        }
    }
    // Exercise the Blackfin division loop outside the timed sections.
    // Include the top bit, zero divisors and the reciprocals used by Free.
    unsigned seed = 27, hash = 2166136261u;
    for (unsigned i = 0; i < 65536; ++i) {
        seed = seed * 1664525u + 1013904223u;
        unsigned d = i < 32768 ? i : seed >> (i & 31);
        if (!(i & 1))
            seed = seed * 1664525u + 1013904223u;
        unsigned n = i & 1 ? ~0u : seed;
        hash = (hash ^ quotient(n, d)) * 16777619u;
    }
    results[30] = hash;
    // The old three-sound fixture still exercises the actual recall path.
    run_event(0, 1);
    host.ready = host.room = 1;
    visible(0, OP1F_SHOWN_UP);
    recallLegacy();
    results[33] = message == Recalled && !latch && !hasLink() && !linkJob;
    results[34] = song().p.depth;
    results[35] = song().p.mod == SynthGrey && song().p.divider == 10;
    pressKey(click0 + 2);
    b.tempo = 12000;
    b.us = 5208;
    for (int beat = 0; beat < 8; ++beat) {
        tick(&b);
        for (int i = 0; i < 3; ++i) {
            const Active &a = voices[i];
            results[36 + 3 * beat + i] = a.left ? a.note | (a.sound << 8) : 0;
        }
        for (int j = 1; beat < 7 && j < 96; ++j)
            tick(&b);
    }
    // Stop on the final attack with no subsequent clock tick.
    pressKey(click0 + 2);
    results[60] = !wasPlaying && !voices[0].left && !voices[1].left && !voices[2].left;

    // Play the actual preset for 32 loops. Time the tick separately from
    // the audio-rate Send hook. Compare the three gates, notes, routes and
    // temporary grey value on every tick, including the spaces between hits.
    recallLegacy();
    pressKey(click0 + 2);
    unsigned sum = 0, peak = 0, wavePeak = 0, stream = 2166136261u;
    constexpr int ticks = 96 * 4 * 32;
    for (int j = 0; j < ticks; ++j) {
        unsigned before = stamp();
        tick(&b);
        unsigned elapsed = stamp() - before;
        sum += elapsed;
        if (elapsed > peak)
            peak = elapsed;
        wave.engine_values[2] = 50;
        before = stamp();
        dice_wave(&wave);
        elapsed = stamp() - before;
        if (elapsed > wavePeak)
            wavePeak = elapsed;
        for (const auto &a : voices) {
            unsigned event = a.left ? a.note | (a.sound << 8) | (a.left << 16) : 0;
            stream = (stream ^ event) * 16777619u;
        }
        stream = (stream ^ unsigned(wave.engine_values[2])) * 16777619u;
        results[65] += wave.engine_values[2] != 50;
    }
    results[61] = sum / ticks;
    results[62] = peak;
    results[63] = wavePeak;
    results[64] = stream;
    // Ask for Trio again on the beat, while HOLD is still on.
    recallLegacy();
    unsigned before = stamp();
    tick(&b);
    results[66] = stamp() - before;
    results[67] = job == Idle && latch && voices[0].left && voices[1].left && voices[2].left;
    // Stage an old memory with a single tick until the next pulse.
    for (int i = 1; i < 96; ++i)
        tick(&b);
    int prior = live;
    recallLegacy();
    tick(&b);
    results[68] = live != prior && job == Idle && song().eg.t.index == 0 && song().eg.phase == unity / 96 && latch &&
                  voices[0].note == 63 && voices[1].note == 48 && voices[2].note == 72;
    pressKey(click0 + 2);
    // Stage the saved chord before the first key, without an idle tick.
    recallLegacy();
    results[69] = !wasPlaying && !voices[0].left && !voices[1].left && !voices[2].left;
    static Op1fKey key;
    key.bytes = sizeof key;
    key.what = OP1F_DOWN;
    key.key = 7;
    key.note = 60;
    key.velocity = 100;
    key_event(&key);
    tick(&b);
    results[70] = wasPlaying && job == Idle && voices[0].note == 63 && voices[1].note == 48 &&
                  voices[2].note == 72 && voices[0].left && voices[1].left && voices[2].left;
    key.what = OP1F_UP;
    key_event(&key);
    results[71] = !wasPlaying && !voices[0].left && !voices[1].left && !voices[2].left;
    // Same host room bit on all beats, changing block load. Measure the
    // branches that suppress attacks separately from normal playback.
    recallLegacy();
    pressKey(click0 + 2);
    static const unsigned loads[] = {177, 178, 208, 209, 256, 0, 200, 0};
    for (int beat = 0; beat < 8; ++beat) {
        host.load = loads[beat];
        for (int j = 0; j < 96; ++j) {
            unsigned start = stamp();
            tick(&b);
            unsigned time = stamp() - start;
            if (time > results[80])
                results[80] = time;
            if (!j)
                for (int i = 0; i < 3; ++i)
                    if (voices[i].left)
                        results[72 + beat] |= 1u << i;
        }
    }
    pressKey(click0 + 2);
    results[81] = !wasPlaying && !voices[0].left && !voices[1].left && !voices[2].left;

    // One live slot, no extras. Follow the Trio pitches and gate lengths.
    // Fingerprint every tick including the three bends and the actual Y send.
    joined = false;
    host.room = 0;
    host.live = wave.place = 5;
    for (int test = 0; test < 10; ++test) {
        makeTrio(song());
        Patch &shared = song().p;
        for (Route &route : shared.out)
            route.sound = Current;
        shared.mod = test >= 8 ? CurrentPitch : test >= 4 ? FxGrey :
                     test & 1 ? CurrentPitch : SynthGrey;
        wave.engine_count = shared.mod == SynthGrey ? 8 : 0;
        if (test == 5) {
            // Three unison notes with different lengths. Frequent handoffs.
            for (auto &route : shared.out)
                route.octave = 0;
            shared.spread = 0;
            shared.width = 25;
        }
        if (test == 2 || test == 3 || test == 5 || test == 7 || test == 9) {
            shared.range = 2;
            shared.rate = 8;
            shared.steps = 15;
            shared.divider = 11;
            shared.depth = -85;
            shared.jitter = 65;
        }
        if (test >= 6) {
            // All three X clocks pick from one live chord. Y moves an FX knob
            // or bends the shared synth, including same-key handoffs.
            shared.source = 1;
            shared.follow[1] = Fresh;
            shared.xBias = 50;
            shared.steps = 50;
            for (int i = 0; i < 3; ++i) {
                key.what = OP1F_DOWN;
                key.note = i == 0 ? 60 : i == 1 ? 64 : 67;
                key.key = key.note - 53;
                key_event(&key);
                shared.out[i].octave = 0;
            }
        }
        latch = true;
        unsigned *row = results + 82 + test * 6;
        unsigned seq = 2166136261u, total = 0;
        for (int j = 0; j < ticks; ++j) {
            unsigned start = stamp();
            tick(&b);
            unsigned time = stamp() - start;
            total += time;
            if (time > row[1]) row[1] = time;
            wave.engine_values[2] = 50;
            wave.effect_values[2] = 0;
            start = stamp();
            dice_wave(&wave);
            time = stamp() - start;
            if (time > row[2]) row[2] = time;
            for (const Active &a : voices) {
                seq = (seq ^ unsigned(a.left ? a.note | (a.left << 8) : 0)) * 16777619u;
                seq = (seq ^ unsigned(a.left ? a.bend : 0)) * 16777619u;
                row[4] += a.left && a.sound == Current;
                if (test >= 6 && a.left) {
                    if (a.note == 60 || a.note == 64 || a.note == 67)
                        results[142 + test - 6] |= 1u << (a.note - 60);
                    else
                        results[142 + test - 6] |= 1u << 31;
                }
            }
            seq = (seq ^ unsigned(wave.engine_values[2])) * 16777619u;
            if (test >= 4)
                seq = (seq ^ unsigned(wave.effect_values[2])) * 16777619u;
            row[5] += wave.engine_values[2] != 50 || wave.effect_values[2] != 0;
        }
        row[0] = total / ticks;
        row[3] = seq;
        run_event(0, 1);
    }
    // The chord freezes once on the first release with Hold on. Measure
    // that key event separately from the sequencer and audio callbacks.
    for (int test = 0; test < 3; ++test) {
        int size = test == 0 ? 3 : test == 1 ? 24 : 128;
        latch = true;
        key.from = test == 2 ? OP1F_FROM_MIDI : OP1F_FROM_KEYS;
        for (int pass = 0; pass < 2; ++pass) {
            key.what = pass ? OP1F_UP : OP1F_DOWN;
            for (int i = 0; i < size; ++i) {
                key.note = test == 2 ? i : i + 53;
                key.key = int(key.note) - 53;
                key.velocity = pass ? 0 : 100;
                unsigned start = stamp();
                key_event(&key);
                unsigned elapsed = stamp() - start;
                unsigned &peakKey = results[146 + test * 2 + pass];
                if (elapsed > peakKey) peakKey = elapsed;
            }
        }
        results[152 + test] = keyPool.count == unsigned(size) && !keyPool.held && !top;
        for (int i = 0; i < size; ++i)
            if (keyPool.playing[i] != (test == 2 ? i : i + 53))
                results[152 + test] = 0;
        run_event(0, 1);
    }
    // Five beats x eight live setups. Keep the same current synth and no
    // room for extras. Exercise both event-time Y and the audio-rate FX send.
    static_assert(160 + beatCount * 8 * 8 + (tModes + beatCount) * 7 * 6 == sizeof(results) / sizeof(*results),
                  "Update result rows when changing the beat tests");
    static const int targets[] = {CurrentPitch, CurrentPitch, FxGrey, CurrentPitch,
                                  FxGrey, RhythmBias, Rate, Stair};
    for (int bank = 1; bank <= beatCount; ++bank) {
        for (int scenario = 0; scenario < 8; ++scenario) {
            const bool keys = scenario < 3 || scenario == 5;
            const bool fast = scenario != 0 && scenario != 3;
            initSong(song(), 317u + 31 * bank + scenario);
            Patch &p = song().p;
            p.model = bank * tModes;
            p.tBias = 90;
            p.follow[0] = p.follow[1] = Fresh;
            p.xBias = 50;
            p.ySpread = 70;
            p.depth = fast ? -85 : 50;
            p.divider = 11;
            p.source = keys;
            p.mod = targets[scenario];
            p.rate = fast ? 8 : 6;
            p.range = fast ? (scenario == 6 ? 24 : 2) : 1;
            p.jitter = fast ? 75 : 0;
            p.width = fast ? 96 : 50;
            p.variation = fast ? 80 : 0;
            p.freeRate = scenario == 6;
            p.freeBpm = 219;
            p.xClock = scenario == 7 ? 2 : 0;
            p.steps = keys ? 50 : 75;
            p.ySteps = 0;
            p.xRange = 0;
            copyTo(p.tuning, originals[0]);
            for (int i = 0; i < 3; ++i) {
                p.out[i].sound = Current;
                p.out[i].octave = scenario == 1 ? 0 : i == 0 ? 0 : i == 1 ? -1 : 1;
                if (keys || !i) {
                    key.from = OP1F_FROM_KEYS;
                    key.what = OP1F_DOWN;
                    key.note = i == 0 ? 62 : i == 1 ? 66 : 69;
                    key.key = key.note - 53;
                    key.velocity = 100;
                    key_event(&key);
                }
            }
            unsigned *row = results + 160 + ((bank - 1) * 8 + scenario) * 8;
            unsigned total = 0, h = 2166136261u;
            constexpr int count = 4096;
            for (int j = 0; j < count; ++j) {
                unsigned start = stamp();
                tick(&b);
                unsigned time = stamp() - start;
                total += time;
                if (time > row[1]) row[1] = time;
                wave.effect_values[2] = 0;
                start = stamp();
                dice_wave(&wave);
                time = stamp() - start;
                if (time > row[2]) row[2] = time;
                for (int i = 0; i < 3; ++i) {
                    const auto &a = voices[i];
                    if (a.left) row[4] |= (a.sound == Current ? 1u : 8u) << i;
                    h = (h ^ unsigned(a.left ? a.note | (a.left << 8) : 0)) * 16777619u;
                    h = (h ^ unsigned(a.left ? a.bend : 0)) * 16777619u;
                }
                h = (h ^ unsigned(wave.effect_values[2])) * 16777619u;
                h = (h ^ unsigned(song().eg.volt[3].value)) * 16777619u;
                row[5] += !!wave.effect_values[2];
                row[6] += !!song().eg.volt[3].value;
            }
            row[0] = total / count;
            row[3] = h;
            run_event(0, 1);
            row[7] = !wasPlaying && !joined && !voices[0].left && !voices[1].left &&
                     !voices[2].left && !writingOutput && !pendingOutput;
        }
    }
    // Three parts on one kit, no room for any extra instrument. Exercise
    // Y on velocity, gliding rate and a linked FX with a full word span.
    host.live = wave.place = 11;
    host.room = 0;
    run_event(1, 1);
    b.host = 1;
    b.tempo = 12000;
    wave.on = 1;
    wave.effect_count = 4;
    wave.effect_low[2] = -32768;
    wave.effect_high[2] = 32767;
    for (int bank = 0; bank < tModes + beatCount; ++bank) {
        for (int k = 0; k < 7; ++k) {
            Song &s = song();
            Patch &p = s.p;
            s.eg.init(34543 + bank);
            p.model = bank < tModes ? bank : (bank - tModes + 1) * tModes;
            p.rate = 8;
            p.range = k ? 2 : 1;
            p.freeRate = k == 3;
            p.freeBpm = 233;
            p.mod = k == 3 ? Rate : k == 2 || k == 4 ? FxGrey : Velocity;
            p.depth = 73;
            p.jitter = k == 3 ? 56 : 0;
            p.steps = k == 1 ? 2 : k == 2 ? 93 : 50;
            p.tBias = k ? 78 : 50;
            // Quantized Y at every pulse, then independent X clocks
            // with a held pad retriggered from a second part.
            p.ySteps = k == 4 ? 93 : k == 5 ? 100 : 14;
            p.xClock = k == 4 ? 2 : k == 5 ? 7 : 0;
            p.out[2].pad = k == 5 ? 0 : 2;
            // Also test away from the centre detents, with simultaneous
            // interpolation on both axes of every X and Y draw.
            p.spread = k == 6 ? 73 : 50;
            p.xBias = k == 6 ? 27 : 50;
            p.ySpread = k == 6 ? 81 : 50;
            p.yBias = k == 6 ? 41 : 50;
            if (k == 6) {
                p.mod = FxGrey;
                p.steps = 87;
                p.ySteps = 94;
                p.xClock = 2;
            }
            p.divider = 11;
            p.out[0].expression() = k ? Tune : Accent;
            p.out[1].expression() = k ? AltPad : Accent;
            p.out[2].expression() = Accent;
            unsigned *row = results + 480 + (bank * 7 + k) * 6;
            unsigned total = 0, h = 2166136261u;
            latch = true;
            constexpr int count = 1536;
            for (int j = 0; j < count; ++j) {
                unsigned start = stamp();
                tick(&b);
                unsigned elapsed = stamp() - start;
                total += elapsed;
                if (elapsed > row[1]) row[1] = elapsed;
                wave.effect_values[2] = 0;
                start = stamp();
                dice_wave(&wave);
                elapsed = stamp() - start;
                if (elapsed > row[2]) row[2] = elapsed;
                for (int i = 0; i < 3; ++i) {
                    const Active &a = voices[i];
                    if (a.left) row[4] |= 1u << i;
                    h = (h ^ unsigned(a.left ? a.note | a.left << 8 : 0)) * 16777619u;
                    h = (h ^ unsigned(a.left ? a.bend : 0)) * 16777619u;
                    h = (h ^ unsigned(s.eg.volt[i].value)) * 16777619u;
                }
                h = (h ^ unsigned(wave.effect_values[2])) * 16777619u;
            }
            row[0] = total / count;
            row[3] = h;
            run_event(1, 0);
            row[5] = !wasPlaying && !joined && !voices[0].left && !voices[1].left &&
                     !voices[2].left && !writingOutput && !pendingOutput;
        }
    }
}

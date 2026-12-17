#pragma once
// Included after Dice's card and transport state. The sequencer is ask 0.
// A wave only receives temporary knob values for a sound that has linked it.
namespace dice {
enum { waveAsk = 1 };
static const volatile Op1fExtraState *info;
static int liveSlot = -1;
static volatile int linkedSlot = -1, linkQuestion = -1, linkJob;
static int linkFrames;
static volatile unsigned capabilities;
static bool linkPlace() { return (unsigned(liveSlot) >> 3) == instrument; }
static bool hasLink() { return linkPlace() && linkedSlot == liveSlot; }
static void cancelLink() {
    linkQuestion = -1;
    linkJob = 0;
}
static void toggleLink() {
    if (!linkPlace() || linkJob)
        return;
    if (hasLink()) {
        linkJob = -(liveSlot + 1);
    } else if (linkQuestion == liveSlot) {
        linkJob = liveSlot + 1;
    } else {
        linkQuestion = liveSlot;
        linkFrames = 140;
        return;
    }
    linkQuestion = -1;
    linkFrames = 30;
}
// Never start a layer from a note, pattern load or encoder turn. Starting
// one replaces a different community LFO. Confirm on the same synth slot.
static void serviceLink(const Op1fFrame *f) {
    bool motion = pageId == MotionPage;
    if ((!motion && pageId != SendPage) || f->page != &CARD || !(shown & OP1F_SHOWN_UP) ||
        (shown & (OP1F_SHOWN_OFF | OP1F_SHOWN_COVERED)) || f->disk || !linkPlace()) {
        cancelLink();
        return;
    }
    if (linkQuestion >= 0 && (liveSlot != linkQuestion || --linkFrames <= 0))
        cancelLink();
    bool riding = (op1f_riding(&CARD, waveAsk) & (1u << liveSlot)) != 0;
    linkedSlot = riding ? liveSlot : -1;
    if (!riding)
        capabilities = 0;
    // T4 also shows the link. A sound change or an external unlink
    // must update its icon without opening Send or starting a layer.
    if (motion)
        return;
    int action = linkJob;
    if (!action)
        return;
    if (ab(action) != liveSlot + 1 || (action > 0) == riding || !info || info->live != liveSlot) {
        cancelLink();
        return;
    }
    int result = action > 0 ? op1f_layer_start(&CARD, waveAsk, liveSlot)
                            : op1f_layer_end(&CARD, waveAsk, liveSlot);
    if (result == OP1F_NOT_NOW && --linkFrames > 0)
        return;
    cancelLink();
    if (result) {
        notify(LinkFailed);
        return;
    }
    linkedSlot = action > 0 ? liveSlot : -1;
    capabilities = 0;
}
// Scale an already bounded source by half of the knob's span. One percent
// of depth moves up to half a percent of the range in either direction.
// The wave never calls a host function, allocates memory or writes a preset.
static inline __attribute__((always_inline)) int moveKnob(int &value, int lo, int hi, int amount) {
    unsigned span = unsigned(hi) - unsigned(lo);
    unsigned offset = unsigned(value) - unsigned(lo);
    if (lo >= hi || span > 65535u || offset > span)
        return 0;
    unsigned magnitude = ab(amount);
    int delta;
    if (span == 100)
        delta = int((magnitude + 1) >> 1);
    else if (span == 65535)
        // Round 65535 * magnitude / 200. The multiplier is rounded up so
        // ties go up. Its error through 100 is < 0.005, below 1/40 step.
        delta = int((magnitude * ((65535u * 4096 + 199) / 200) + 2048) >> 12);
    else
        delta = boundedQuotient<200, 7, 65535 * 100 + 100>(span * magnitude + 100u);
    // Add in zero-based coordinates so even a range at INT_MIN or INT_MAX
    // can be clamped without an overflowing intermediate.
    int moved = limit(int(offset) + (amount < 0 ? -delta : delta), 0, int(span));
    value = lo + moved;
    return moved - int(offset);
}
// The usual knob has exactly 101 positions. For this range the two
// integer roundings collapse to floor((abs(drive) + 6000) / 12000).
// The reciprocal is exact on 0..606000 after dividing by 32 first.
static inline __attribute__((always_inline)) int sendTo(int &v, int lo, int hi, int drive) {
    if (lo == 0 && hi == 100 && unsigned(v) <= 100) {
        int d = (((unsigned(ab(drive)) + 6000u) >> 5) * 22370u) >> 23;
        int before = v;
        v = pct(before + (drive < 0 ? -d : d));
        return v - before;
    }
    return moveKnob(v, lo, hi, modulationPercent(drive));
}
} // namespace dice

extern "C" void dice_wave(Op1fWaveBlock *b) OP1F_NAMED("dice_wave");
extern "C" void dice_wave(Op1fWaveBlock *b) {
    using namespace dice;
    if (b->bytes < OP1F_WAVE_BYTES || !info || info->live != int(b->place) ||
        (b->place >> 3) != instrument)
        return;
    const Song &s = song();
    const Patch &p = s.p;
    unsigned target = p.mod;
    if (target < SynthOchre || target >= ModCount)
        return;
    bool fx = target >= FxBlue;
    unsigned i = fx ? target - FxBlue : target - SynthOchre + 1;
    bool present = fx ? i < b->effect_count : i < b->engine_count;
    unsigned status = !present ? 1 : fx && !b->on ? 2 : 3;
    int delta = 0;
    if (status == 3 && wasPlaying) {
        int raw = s.eg.drive(p);
        delta = fx ? sendTo(b->effect_values[i], b->effect_low[i], b->effect_high[i], raw)
                   : sendTo(b->engine_values[i], b->engine_low[i], b->engine_high[i], raw);
    }
    // Publish the actual clamped change and its destination together.
    // One word, no locks, logging, allocations or callbacks.
    capabilities = (unsigned(delta) << 12) | (b->place << 8) | (target << 3) | status;
}

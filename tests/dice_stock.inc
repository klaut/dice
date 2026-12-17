// The Blackfin simulator has no stock sound ROM, mixer or ADSR. Exercise
// the *interface* those engines present to Dice. Replay observed and
// hypothetical block loads, including when the host has no room for extras.
#include "build_b59_extra_limits.h"
static void loadAt(unsigned perMille) {
    constexpr unsigned scale = (256u << 21) / OP1F_EXTRA_BUDGET;
    unsigned cycles = (OP1F_EXTRA_BLOCK * perMille + 500) / 1000;
    state.load = cycles * scale >> 21;
    // No prior reservations in this fixture.
    state.room = cycles + OP1F_EXTRA_ROOM <= OP1F_EXTRA_BUDGET;
}
static void stockTests(bool keys = false) {
    // The earlier 90% block contained two *extra slot* renders. Isolate
    // their contributions as load inputs only. Neither is a per-voice cost.
    constexpr unsigned dsynth = 181, fm = 243, peak = 900, twine = 110;
    constexpr unsigned rest = peak - dsynth - fm - twine;
    constexpr unsigned levels[] = {rest, rest + dsynth, rest + fm, peak - twine, peak, 980};
    const char *cases[] = {"residual", "plus Shino", "plus Klockspiel",
                           "plus both", "recorded whole block", "synthetic 98%"};
    auto &s = song();
    auto &p = s.p;
    state.live = 2;
    page();
    // Use only physical controls from a cold start. Do not load Trio.
    tab(4, true);
    button(56);
    button(56);
    rawTurn(0, 1);
    rawTurn(2, -1);
    page("shared-routes");
    assert(!joined && !joins && p.out[1].octave == -1);
    for (auto &route : p.out)
        assert(route.sound == Current);
    tab(1);
    rawTurn(3, 4);
    page("shared-rhythm");
    tab(3);
    rawTurn(3, -2);
    rawTurn(2, 25);
    page("shared-melody");
    key(7, true);
    play(384);
    key(7, false);
    quiet();
    assert(starts[0] >= 8 && starts[0] <= 12);
    tab(4);
    rawTurn(0, 20);
    rawTurn(3, 5);
    page("shared-motion");
    button(54);
    rawTurn(1, CurrentPitch - Velocity);
    rawTurn(2, 50);
    assert(p.model == 4 && p.tBias == 50 && p.xRange == 0 && p.steps == 75);
    assert(!p.modSource && p.mod == CurrentPitch && p.depth == 50 && p.divider == 11);
    assert(p.ySpread == 70 && !p.ySteps && !links && !hasLink());
    page("shared-pitch");
    key(7, true);
    play(1);
    for (int i = 0; i < 3; ++i)
        assert(voices[i].sound == Current && voices[i].left == 48);
    play(32);
    assert(s.eg.modulation(p) && bends);
    page("shared-bend");
    button(56);
    assert(!p.depth);
    for (int i = 0; i < 3; ++i)
        assert(voices[i].bend == s.eg.volt[i].value - voices[i].basePitch);
    key(7, false);
    quiet();
    // A stock engine has no engine_values to move. The display should
    // show the fallback, never success. An active effect still has knobs.
    rawTurn(1, SynthGrey - CurrentPitch);
    rawTurn(2, 75);
    button(54);
    button(54);
    page();
    assert(links == 1 && linked == 4 && hasLink());
    auto block = [] {
        Op1fWaveBlock b{};
        b.bytes = sizeof(b);
        b.place = state.live;
        b.on = 1;
        b.frames = 64;
        b.effect_count = 4;
        for (int &v : b.engine_values)
            v = 17;
        for (int i = 0; i < 4; ++i) {
            b.effect_low[i] = -32768;
            b.effect_high[i] = 32767;
        }
        return b;
    };
    auto unchanged = [&](Op1fWaveBlock b) {
        auto prior = b;
        dice_wave(&b);
        assert(!std::memcmp(&prior, &b, sizeof b));
    };
    key(7, true);
    play(32, true);
    unchanged(block());
    assert((capabilities & 7) == 1 && !sendValue(p, capabilities));
    rawTurn(1, FxGrey - SynthGrey);
    auto off = block();
    off.on = 0;
    unchanged(off);
    assert((capabilities & 7) == 2);
    off = block();
    off.effect_count = 0;
    unchanged(off);
    assert((capabilities & 7) == 1);
    key(7, false);
    quiet();
    // A stock sound change can refuse a note-on. Keep the two accepted
    // gates, recover on the next beat and send no unmatched key-up.
    key(7, true);
    declineStart = true;
    int prior = starts[0];
    play(1, true);
    assert(!declineStart && !voices[0].left && starts[0] > prior && warning == 1);
    play(96);
    assert(voices[0].left);
    key(7, false);
    quiet();
    // Follow a changed slot and an externally removed layer from Motion.
    tab(4);
    page();
    assert(hasLink());
    linked = 0;
    page();
    assert(!hasLink());
    linked = 255;
    // Compare identical musical inputs under *every* pressure level.
    // Cover all six modes, five beats and all live slots, transitions between depth
    // signs, clock jumps, key release without another tick and long gates.
    unsigned reference = 0;
    if (keys) {
        p.source = 1;
        p.follow[1] = Fresh;
        for (auto &route : p.out)
            route.octave = 0;
    }
    const auto saved = s;
    constexpr int duration = 1536;
    for (int scenario = 0; scenario < 6; ++scenario) {
        loadAt(levels[scenario]);
        int before = starts[0], priorBends = bends, fx = 0, blocks = 0;
        unsigned stream = 2166136261u;
        for (int slotIndex = 0; slotIndex < 8; ++slotIndex) {
            state.live = slotIndex;
            page();
            assert(hasLink());
            for (int rhythm = 0; rhythm < tModes + beatCount; ++rhythm) {
                s = saved;
                s.eg.init(517 + slotIndex * tModes + rhythm);
                p.model = rhythm < tModes ? rhythm : (rhythm - tModes + 1) * tModes;
                p.range = (slotIndex & 1) ? 2 : 1;
                p.rate = (slotIndex & 1) ? 8 : 4;
                p.tBias = slotIndex == 0 ? 50 : 65;
                if (rhythm >= tModes) {
                    p.tBias = slotIndex * 100 / 7;
                    // Exercise both fractional speeds and the fastest clock.
                    if (slotIndex == 2) p.range = 23;
                    if (slotIndex == 3) p.range = 24;
                }
                p.steps = (slotIndex & 2) ? 15 : 75;
                p.width = (slotIndex & 4) ? 95 : 50;
                p.jitter = (slotIndex & 4) ? 70 : 0;
                int tempo = (slotIndex & 1) ? 24000 : 12000;
                int framesPerBeat = (slotIndex & 1) ? 11025 : 22050;
                if (keys) {
                    p.xClock = slotIndex;
                    p.mode = rhythm % 3;
                    for (int k : {9, 13, 16}) key(k, true);
                } else
                    key(7, true);
                int ticks = 0;
                for (int frame = 0; frame * 96 < duration * framesPerBeat; frame += 64) {
                    if (frame * 96 >= ticks * framesPerBeat) {
                        if (keys) {
                            if (ticks == 220) key(16, false);
                            if (ticks == 550) key(17, true);
                            if (ticks == 800) key(9, false);
                            if (ticks == 1000) key(9, true);
                        }
                        p.mod = (ticks & 128) ? FxBlue + ((ticks >> 8) & 3) : CurrentPitch;
                        p.depth = (ticks & 256) ? -75 : 75;
                        play(1, ticks == 0 || ticks == 799, tempo);
                        for (const auto &v : voices) {
                            assert(!v.left || (v.sound == Current && active[0][v.note]));
                            stream = (stream ^ unsigned(v.left ? (v.note | (v.left << 8)) : 0))
                                     * 16777619u;
                            stream = (stream ^ unsigned(v.left ? v.bend : 0)) * 16777619u;
                        }
                        ++ticks;
                    }
                    auto b = block();
                    auto want = b;
                    if (p.mod >= FxBlue) {
                        int n = mi::limit(s.eg.volt[3].value, -6000, 6000) * p.depth / 6000;
                        int delta = (std::abs(n) * 65535 + 100) / 200;
                        want.effect_values[p.mod - FxBlue] = n < 0 ? -delta : std::min(32767, delta);
                        fx += delta != 0;
                    }
                    dice_wave(&b);
                    assert(!std::memcmp(&want, &b, sizeof b));
                    ++blocks;
                }
                assert(ticks == duration);
                if (keys) {
                    for (int k : {13, 9, 17}) key(k, false);
                } else
                    key(7, false);
                unchanged(block());
                quiet();
                assert(!writingOutput && !pendingOutput && !joins && !joined && hasLink());
            }
        }
        if (!scenario)
            reference = stream;
        assert(stream == reference && starts[0] > before && fx && bends > priorBends);
        std::printf("Stock interface %s %s (%u/1000, load %u, room %u): %d blocks, %d attacks, "
                    "%d releases, %d bends, %d FX moves, %08x. No extras.\n",
                    keys ? "Keys" : "Random", cases[scenario], levels[scenario], state.load, state.room, blocks,
                    starts[0] - before, ends[0] - before, bends - priorBends, fx, stream);
    }
}

// Exercise the generated synth sequencer with two distinct extra slots.
// Queue calls succeed immediately. No audio engine is part of this timing.
#define measure genericMeasure
#include "dice_cpu.cpp"
#undef measure
extern "C" void measure() {
    using namespace dice;
    static Op1fTick b = {32, 0, 0, 0, 10000, 6250, 0, 0};
    static Op1fExtraState host;
    static const unsigned chords[][4] = {{62,65,69,72},{58,62,65,69},{55,58,62,65},{57,61,64,67}};
    init();
    run_event(0, 1);
    host.live = 5;
    host.ready = host.room = 1;
    info = &host;
    visible(0, OP1F_SHOWN_UP);
    for (int mode = 0; mode < 4; ++mode) {
        silence();
        Patch &p = song().p;
        p.init();
        p.model = mode == 1 ? 4 : tModes * 3;
        p.source = 1;
        p.follow[0] = p.follow[1] = Fresh;
        p.length = 5;
        p.xClock = 2;
        p.rate = 6;
        p.divider = 10;
        p.depth = 34;
        p.mod = mode == 2 ? CurrentPitch : Velocity;
        p.steps = p.tBias = p.ySteps = p.deja = p.spread = 50;
        p.out[0] = {Current, -2, 0, 89};
        p.out[1] = {Synth1+7, 0, 1, 56};
        p.out[2] = {Synth1, 1, 2, 74};
        if (mode == 3) {
            p.out[0].sound = Synth1+7;
            p.out[1].sound = Synth1+5;
        }
        song().eg.init(0x6a09e667u);
        latch = joined = true;
        unsigned *row = results + mode * 10;
        unsigned hash = 2166136261u;
        for (int section = 0; section < 4; ++section) for (int j = 0; j < 768; ++j) {
            if (j == 0 || j == 2) {
                bool down = j == 0;
                for (unsigned n : chords[section]) {
                    Op1fKey e{32, down ? OP1F_DOWN : OP1F_UP, 0, int(n)-53, n, down ? 100u : 0u, 0, 0};
                    key_event(&e);
                }
            }
            unsigned before = stamp();
            tick(&b);
            unsigned elapsed = stamp()-before;
            unsigned hit = trace.pending[(trace.time-1) & (RollInput::capacity-1)];
            row[0] += elapsed;
            if (elapsed > row[1]) row[1] = elapsed;
            if (hit >> 24) {
                ++row[2];
                row[3] += elapsed;
            }
            hash = (hash ^ hit) * 16777619u;
            for (int i=0; i<3; ++i) {
                row[4+i] += (hit >> (24+i)) & 1;
                auto &v = voices[i];
                hash = (hash ^ unsigned(v.left ? v.bend + 10000*v.sound : 0)) * 16777619u;
            }
        }
        row[7] = hash;
    }
}

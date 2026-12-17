// A reproducible stream of timing, gate, pitch, velocity and Y data.
// Also compare the engine's internal state every 64 ticks. The 6 x 2048
// parameter sweeps cover both clocks, played input, portamento, all modes
// and varying tempo. With --steady use a fixed Field division per mode
// for comparison to v3/v4. Free timing and live changes were revised in v5.
#include "dice.h"
#include "dice_core.h"
#include <cassert>
#include <cstdio>
#include <cstring>
using namespace dice;
int main(int argc, char **argv) {
    bool steady = argc == 2 && !std::strcmp(argv[1], "--steady");
    if (argc != 1 && !steady)
        return 1;
    unsigned r = 9131;
    for (int m = 0; m < 6; ++m) {
        Patch p;
        p.init();
        Engine eg;
        dice::TickClock clockState{};
        eg.init(0x6a09e667u);
        Engine live = eg;
        TickClock liveClock{};
        p.model = m;
        for (int k = 0; k < 2048; k++) {
            if (k) {
                p.rate = advance(r) % 9;
                p.jitter = k % 4 ? advance(r) % 101 : 0;
                p.width = advance(r) % 101;
                p.variation = k % 3 ? advance(r) % 101 : 0;
                p.range = (k / 3) % 3;
                p.freeRate = k % 2;
                p.freeBpm = 20 + advance(r) % 281;
                p.spread = advance(r) % 101;
                p.xBias = advance(r) % 101;
                p.tBias = advance(r) % 101;
                p.mode = advance(r) % 3;
                p.steps = advance(r) % 101;
                p.source = (k / 5) % 2;
                p.deja = advance(r) % 101;
                p.xClock = advance(r) % 8;
                p.xRange = advance(r) % 3;
                p.divider = advance(r) % 12;
                p.length = 1 + advance(r) % 16;
                p.mod = advance(r) % (Stair + 1); // The original ten destinations.
                p.modSource = advance(r) % 4;
                p.depth = int(advance(r) % 201) - 100;
                p.ySteps = advance(r) % 101;
                if (k & 1)
                    copyTo(p.tuning, originals[k % 6]);
                else
                    keyboard(p.tuning, scales[(k / 2) % 32].mask);
            }
            if (steady) {
                // Keep the host pulse constant while the other controls move.
                // Cover all six rhythms with different rates and clock ranges.
                p.freeRate = 0;
                p.range = m % 3;
                p.rate = 8 - m / 2;
                if (p.mod == Rate)
                    p.depth = 0;
            }
            int bpm = k ? 1000 + advance(r) % 98000 : 12000;
            for (int i = 0; i < 64; ++i) {
                FrameEvents e, sent;
                int input = (int(advance(r) % 128) - 60) * 100;
                eg.process(p, p.tuning, clockState, bpm, 100, input, e);
                live.process<false>(p, p.tuning, liveClock, bpm, 100, input, sent);
                assert(e.master == sent.master && e.mask == sent.mask);
                for (int part = 0; part < 3; ++part) {
                    assert(e.pitch[part] == sent.pitch[part]);
                    if (e.mask & (1 << part))
                        assert(e.gate[part] == sent.gate[part] && e.velocity[part] == sent.velocity[part]);
                }
                assert(eg.volt[3].value == live.volt[3].value);
                fwrite(&e, 1, sizeof e, stdout);
                fwrite(&eg.volt[3].value, 4, 1, stdout);
            }
            assert(!std::memcmp(&eg, &live, sizeof eg));
            fwrite(&eg, 1, sizeof eg, stdout);
        }
    }
}

// Run the unmodified Marbles t and X/Y generators at 32 kHz, using the
// original five-sample block size. Match Dice events at 96 PPQN and 120 BPM.
#include "dice.h"
#include "dice_core.h"
#include "marbles/random/random_generator.h"
#include "marbles/random/random_stream.h"
#include "marbles/random/t_generator.h"
#include "marbles/random/x_y_generator.h"
#include <cassert>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <vector>
using namespace marbles;
#include "scales.inc"
struct Note {
    int tick, cents;
};
static void compare(int model, int biasPct, int &hits, int &pitches) {
    using namespace marbles;
    std::vector<Note> original[3], port[3];
    int seed = 27;
    float bias = biasPct / 100.f, jitter = 0;
    TGenerator t{};
    XYGenerator xy{};
    RandomStream stream{};
    RandomGenerator gen{};
    gen.Init(seed);
    stream.Init(&gen);
    t.Init(&stream, 32000);
    xy.Init(&stream, 32000);
    for (int s = 0; s < 6; s++)
        xy.LoadScale(s, preset_scales[s]);
    t.set_model(TGeneratorModel(model));
    t.set_rate(12.f);
    t.set_range(T_GENERATOR_RANGE_1X);
    t.set_bias(bias);
    t.set_jitter(jitter);
    t.set_pulse_width_mean(.5f);
    t.set_pulse_width_std(0);
    t.set_length(8);
    GroupSettings x{}, y{};
    x.control_mode = y.control_mode = CONTROL_MODE_IDENTICAL;
    x.voltage_range = VOLTAGE_RANGE_NARROW;
    x.spread = .5f;
    x.bias = .5f;
    x.steps = .75f;
    x.length = 8;
    x.ratio = {1, 1};
    y.voltage_range = VOLTAGE_RANGE_FULL;
    y.ratio = {1, 16};
    y.spread = y.bias = .5f;
    y.steps = 0;
    y.length = 1;
    stmlib::GateFlags input[5] = {};
    float ramp[20]{}, v[20]{};
    bool gates[10]{};
    Ramps r{ramp, ramp + 5, {ramp + 10, ramp + 15}};
    bool prev[3] = {};
    for (int k = 0; k < 32000 * 14; k += 5) {
        t.set_deja_vu(0);
        x.deja_vu = 0;
        t.Process(false, input, r, gates, 5);
        xy.Process(CLOCK_SOURCE_INTERNAL_T1_T2_T3, x, y, input, r, v, 5);
        for (int j = 0; j < 5; j++) {
            bool current[3] = {gates[2 * j], r.master[j] < .5f, gates[2 * j + 1]};

            for (int h = 0; h < 3; h++) {
                if (current[h] && !prev[h] && k > 100) {
                    // The first master edge is at sample 8000. Dice starts on a key press.
                    int tick = std::lround((k + j - 8000) * 48. / 8000.);
                    if (tick < 48 * 48)
                        original[h].push_back({tick, int(std::lround(1200 * v[4 * j + h] - 1200))});
                }
                prev[h] = current[h];
            }
        }
    }
    dice::Patch p{};
    p.init();
    p.model = model;
    p.tBias = biasPct;
    p.deja = 0;
    p.rate = 6;
    p.spread = 50;
    dice::copyTo(p.tuning, dice::originals[0]);
    dice::Engine e{};
    dice::TickClock clockState{};
    e.init(seed);
    for (int tick = 0; tick < 48 * 48; tick++) {
        dice::FrameEvents f;
        e.process(p, p.tuning, clockState, 12000, 100, 0, f);
        for (int i = 0; i < 3; i++)
            if (f.mask & (1 << i))
                port[i].push_back({tick, f.pitch[i]});
    }
    int matched = 0, n = 0;
    for (int i = 0; i < 3; i++) {
        assert(original[i].size() == port[i].size());
        for (size_t k = 0; k < port[i].size(); ++k) {
            auto a = port[i][k], b = original[i][k];
            assert(std::abs(a.tick - b.tick) <= 1);
            ++n;
            matched += std::abs(a.cents - b.cents) <= 1;
        }
    }
    std::printf("mode %d: %d onsets, %d pitches within one cent\n", model + 1, n, matched);
    // The order of simultaneous draws can differ at sub-tick ratio boundaries.
    assert((model == 1 || model == 4) ? matched >= n * 9 / 10 : n == matched);
    pitches += matched;
    hits += n;
}
int main() {
    const int bias[] = {50, 77, 86, 50, 64, 55};
    int n = 0, m = 0;
    for (int i = 0; i < 6; i++)
        compare(i, bias[i], n, m);
    std::printf("Marbles: %d onsets within one Field tick, %d matching pitches\n", n, m);
    int total = 0, close = 0;
    for (int i = 0; i < 6; ++i) {
        marbles::Quantizer q;
        q.Init(preset_scales[i]);
        int level = 0;
        for (int steps = 50; steps <= 100; ++steps) {
            for (int x = -1179; x < 1200; x += 7) {
                int out = dice::quantize(x, dice::originals[i], steps, level);
                double ref = 1200 * q.Process(x / 1200.f, (steps - 50) / 50.f, false);
                ++total;
                close += std::abs(ref - out) <= 1;
            }
        }
    }
    std::printf("Scale sweep: %d/%d within one cent\n", close, total);
    assert(close > total * 99 / 100);
    unsigned random = 584;
    double error = 0;
    for (int i = 0; i < 50000; i++) {
        int spread = dice::advance(random) % 101, bias = dice::advance(random) % 101;
        unsigned raw = dice::advance(random);
        double ref =
            marbles::BetaDistributionSample(raw / 4294967296.f, spread * .01f, bias * .01f);
        double port = dice::distribution(raw, spread, bias) / 32767.;
        error += std::abs(ref - port);
    }
    std::printf("50,000 distribution draws: mean difference %.6f of full range\n", error / 50000);
    assert(error / 50000 < .00015);
}

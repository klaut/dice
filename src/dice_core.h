#pragma once
// Event-rate adaptation of Marbles 1.3. All arithmetic on the Field is integer.
// Each tick is 1/96 of a beat. Histories contain decisions, not rendered pitches.
namespace dice {
using namespace mi;
enum {
    mainPart,
    pulsePart,
    answerPart,
    parts = 3,
    originalCount = 6,
    builtins = factoryCount + originalCount,
    memories = 8,
    unity = 73728
};
enum { Fresh, Follow, Locked };
enum { Off, Current, Synth1, Kit1 = Synth1 + 8, LastKit = Kit1 + 7 };
enum {
    NoMod,
    Velocity,
    Duration,
    PitchSpread,
    RhythmBias,
    PitchBias,
    Timing,
    Rate,
    Repeat,
    Stair,
    CurrentPitch,
    SynthOchre,
    SynthGrey,
    SynthOrange,
    FxBlue,
    FxOchre,
    FxGrey,
    FxOrange,
    ModCount
};
struct Tuning {
    int count;
    short cents[12];
    unsigned char weight[12];
};
#include "../build/dice_data.h"
template <class T> inline void copyTo(T &dst, const T &src) {
    unsigned char *a = (unsigned char *)&dst;
    const unsigned char *b = (const unsigned char *)&src;
    for (unsigned i = 0; i < sizeof(T); ++i)
        a[i] = b[i];
}
template <class T> inline void clear(T &value) {
    unsigned char *a = (unsigned char *)&value;
    for (unsigned i = 0; i < sizeof(T); ++i)
        a[i] = 0;
}
// Freestanding Blackfin has no standard library divide helper.
inline unsigned quotient(unsigned n, unsigned d) {
    if (!d || n < d)
        return 0;
    if (d == 1)
        return n;
#ifdef __bfin__
    // Align once with SIGNBITS instead of doubling d in a search loop.
    // The right shift makes the leading-zero count valid for any unsigned
    // word, including one with the top bit set. Emit one bit per iteration.
    unsigned a, b;
    asm("%0.L = SIGNBITS %2; %1.L = SIGNBITS %3; %0 = %0.L (Z); %1 = %1.L (Z);"
        : "=&d"(a), "=&d"(b) : "d"(d >> 1), "d"(n >> 1) : "ASTAT");
    unsigned bits = a - b;
    d <<= bits;
    unsigned q = 0;
    asm volatile("LSETUP(1f,2f) LC0 = %3;\n\t"
                 "1: R0 = %0 - %1; CC = %1 <= %0 (IU); IF CC %0 = R0;\n\t"
                 "%2 = ROT %2 BY 1; 2: %1 >>= 1;"
                 : "+&d"(n), "+&d"(d), "+&d"(q) : "a"(bits + 1)
                 : "R0", "CC", "LC0", "LT0", "LB0", "ASTAT");
    return q;
#else
    unsigned mask = 1, out = 0;
    while (d <= n / 2) {
        d <<= 1;
        mask <<= 1;
    }
    do {
        if (n >= d) {
            n -= d;
            out |= mask;
        }
        d >>= 1;
        mask >>= 1;
    } while (mask);
    return out;
#endif
}
// High word of a 32 x 32 product using four 16-bit multiplies. The
// freestanding target has neither a 64-bit runtime nor a divide instruction.
inline unsigned multiplyHigh(unsigned a, unsigned b) {
    unsigned ah = a >> 16, al = a & 65535, bh = b >> 16, bl = b & 65535;
    unsigned m = ah * bl + ((al * bl) >> 16);
    unsigned n = al * bh + (m & 65535);
    return ah * bh + (m >> 16) + (n >> 16);
}
// GCC still emits a software divide for some constant denominators. An
// underestimate of 2^32/d misses by at most one, corrected by the remainder.
inline unsigned fixedQuotient(unsigned n, unsigned d) {
    unsigned inv;
    switch (d) {
    case 100:
        inv = ~0u / 100;
        break;
    case 10:
        inv = ~0u / 10;
        break;
    case 1000:
        inv = ~0u / 1000;
        break;
    case 6000:
        inv = ~0u / 6000;
        break;
    case 100000:
        inv = ~0u / 100000;
        break;
    case 47:
        inv = ~0u / 47;
        break;
    case 18:
        inv = ~0u / 18;
        break;
    case 200:
        inv = ~0u / 200;
        break;
    case 255:
        inv = ~0u / 255;
        break;
    case 9:
        inv = ~0u / 9;
        break;
    default:
        return quotient(n, d);
    }
    unsigned q = multiplyHigh(n, inv);
    return q + (n - q * d >= d);
}
// Small repeating divisions on the note clock (ratios, glide ramps).
// The 16-bit reciprocal can miss by one for a 16-bit dividend.
inline unsigned shortQuotient(unsigned n, unsigned d) {
    if (d <= 1)
        return d ? n : 0;
    if (d > 16 || n > 65535)
        return quotient(n, d);
    static const unsigned short reciprocal[] = {0,     0,    32768, 21845, 16384, 13107,
                                                10922, 9362, 8192,  7281,  6553,  5957,
                                                5461,  5041, 4681,  4369,  4096};
    unsigned q = (n * reciprocal[d]) >> 16;
    return q + (n - q * d >= d);
}
inline int ab(int n) { return n < 0 ? -n : n; }
inline int pct(int n) { return limit(n, 0, 100); }
// Exact constant division in one 16 x 16 multiply and a remainder check.
// Drop the low bits before multiplying by the rounded-down reciprocal.
// The discarded bits plus reciprocal error must total less than one divisor.
template <unsigned D, unsigned Drop, unsigned Max>
inline unsigned boundedQuotient(unsigned n) {
    constexpr unsigned scale = 1u << (16 + Drop);
    constexpr unsigned inv = scale / D;
    static_assert((Max >> Drop) <= 65535 && inv <= 65535, "16-bit operands");
    static_assert(((1ull << Drop) - 1) * scale + 1ull * Max * (scale % D) < 1ull * D * scale,
                  "one correction must suffice");
    unsigned q = ((n >> Drop) * inv) >> 16;
    return q + (n - q * D >= D);
}
// Keep truncation toward zero for bipolar controls.
template <unsigned D, unsigned Drop, unsigned Max> inline int divideSigned(int n) {
    int q = int(boundedQuotient<D, Drop, Max>(ab(n)));
    return n < 0 ? -q : q;
}
// 2^24 / 100 = 167772 + 4/25. For 0..100, 41/256 gives the same floor as 4/25.
inline int probabilityCut(unsigned pct) { return pct * 167772u + ((pct * 41u) >> 8); }
// Exact over these bounded control ranges. On Blackfin, division by
// even a constant can turn into a library call. See arithmetic() in tests.
inline int hundreds(unsigned n) { return int(n * 5243u >> 19); } // n <= 43690
inline int modulationPercent(int n) {
    // Divide by 6000 = 16 * 375, truncating toward zero. After removing
    // the factor of 16 the largest possible input is 37,500.
    constexpr unsigned inv = ((1u << 23) + 374) / 375;
    int q = ((unsigned(ab(n)) >> 4) * inv) >> 23;
    return n < 0 ? -q : q;
}
inline int frac(int n) { // round(32768 * n / 100), n = 0..100
    constexpr unsigned scale = ((1u << 29) + 50) / 100;
    return (unsigned(n) * scale + 8192u) >> 14;
}
inline int gateWidth90(unsigned n) { // floor(0.9 * n), n = 0..32768
    return n - (((n + 9) * 52429u) >> 19);
}
inline int tenths(unsigned n) { // floor(32768 * n / 10), n = 0..10
    return n * ((1u << 31) / 10 + 1) >> 16;
}
inline int repeatControl(int n) {
    if (n >= 47 && n <= 53)
        return 50;
    // Each side of the centre detent stretches 47 steps to 50.
    int x = n < 47 ? n : 100 - n;
    int scaled = x + (x >= 8) + (x >= 24) + (x >= 40);
    return n < 47 ? scaled : 100 - scaled;
}
inline int mix(int a, int b, int k) { return a + ((b - a) * k >> 15); }
inline unsigned advance(unsigned &s) { return s = Loop::next(s); }
// NextVector seeds the LCG from a single-precision probability on Marbles.
// Round to nearest even before hashing, without floating-point operations.
inline unsigned roundedWord(unsigned n) {
    if (n < 16777216u)
        return n;
#ifdef __bfin__
    // SIGNBITS counts redundant sign bits. Shifting in a zero first
    // yields the leading-zero count for every unsigned decision word.
    unsigned zeros;
    asm("%0.L = SIGNBITS %1; %0 = %0.L (Z);" : "=d"(zeros) : "d"(n >> 1) : "ASTAT");
    unsigned bit = 128u >> zeros;
#else
    unsigned bit = 128;
    while (!(n & (bit << 24)))
        bit >>= 1;
#endif
    return (n + bit - 1 + ((n & (bit << 1)) ? 1 : 0)) & ~(bit * 2 - 1);
}
inline int sampleTable(int b, int s, int i, int k) {
    int idx = (b * 9 + s) * 387 + i;
    return icdf[idx] + (((int(icdf[idx + 1]) - icdf[idx]) * k) >> 16);
}
// Eight intervals per knob. One fixed-point multiply gives both the
// table index and its 15-bit interpolation weight. At a table edge the
// weight is exactly zero, so the next table is never read.
inline int tablePosition(unsigned n) {
    constexpr unsigned scale = ((1u << 29) + 50) / 100;
    return (n * scale + 1024u) >> 11;
}
inline int distribution(unsigned word, int spread, int bias) {
    bool flip = bias > 50;
    if (flip) {
        bias = 100 - bias;
        word = ~word;
    }
    // Use the high-resolution tails of the original beta distribution.
    unsigned u = word >> 8;
    int off = 0;
    if (u <= 838860) {
        off = 129;
        u *= 20;
    } else if (u >= 15938356) {
        off = 258;
        u = u * 20 - 19 * 16777216u;
    }
    int i = off + int(u >> 17), k = (u >> 1) & 65535;
    int bp = tablePosition(bias), pos = tablePosition(spread);
    int b = bp >> 15, s = pos >> 15;
    int bs = bp & 32767, sp = pos & 32767;
    // At centre bias or an exact spread stop, unused neighbours contribute
    // zero. Skip those table reads, including both duplicates at the edges.
    int n = sampleTable(b, s, i, k);
    if (sp)
        n = mix(n, sampleTable(b, s + 1, i, k), sp);
    if (bs) {
        int hi = sampleTable(b + 1, s, i, k);
        if (sp)
            hi = mix(hi, sampleTable(b + 1, s + 1, i, k), sp);
        n = mix(n, hi, bs);
    }
    return flip ? 32767 - n : n;
}
// Share the table interpolation between X1..3 and Y. Duplicating the
// whole calculation at each site forces spills in the tick loop.
__attribute__((noinline)) inline int pitchDistribution(unsigned word, int spread, int bias) {
    // At noon both table coordinates are exact. Let the compiler
    // collapse interpolation to one sample without approximating it.
    if (spread == 50 && bias == 50)
        return distribution(word, 50, 50);
    if (spread <= 1)
        return limit(frac(bias), 0, 32767);
    if (spread >= 99)
        return int(word >> 17) >= frac(100 - bias) ? 32767 : 0;
    int v = distribution(word, spread, bias);
    if (spread < 5)
        v = mix(v, frac(bias), frac(limit(125 - 25 * spread, 0, 100)));
    if (spread > 95)
        v = mix(v, int(word >> 17) >= frac(100 - bias) ? 32767 : 0, frac(25 * (spread - 95)));
    return limit(v, 0, 32767);
}
inline void keyboard(Tuning &t, unsigned mask) {
    clear(t);
    for (int i = 0; i < 12; ++i)
        if (mask & (1u << i)) {
            t.cents[t.count] = i * 100;
            t.weight[t.count++] = 255;
        }
}
inline unsigned keyMask(const Tuning &t) {
    unsigned m = 0;
    for (int i = 0; i < t.count; ++i) {
        int pc = (t.cents[i] + 50) / 100;
        m |= 1u << (pc == 12 ? 0 : pc);
    }
    return m;
}
inline bool validScale(const Tuning &t) {
    if (t.count < 1 || t.count > 12)
        return false;
    int last = -1, maximum = 0;
    for (int i = 0; i < t.count; ++i) {
        int c = t.cents[i];
        if (c <= last || c >= 1200 || !t.weight[i])
            return false;
        last = c;
        if (t.weight[i] > maximum)
            maximum = t.weight[i];
    }
    return maximum == 255;
}
// Same hysteresis as Marbles' level quantizer. Keep the preceding
// level between steps so a small turn does not flicker between scales.
inline int pitchLevel(int steps, int prior) {
    if (steps <= 50)
        return 0;
    int n = (steps - 50) * 14;
    return hundreds(n + (n > prior * 100 ? 25 : 75));
}
inline int thresholdFor(const Tuning &t, int level) {
    static const unsigned char cut[] = {0, 0, 16, 32, 64, 128, 192, 255};
    int threshold = cut[level];
    if (level == 6)
        for (int i = 0; i < t.count; ++i)
            if (t.weight[i] > threshold && t.weight[i] < 255)
                threshold = t.weight[i];
    return threshold;
}
inline int quantize(int cents, const Tuning &t, int steps, int &level, bool kit = false) {
    level = pitchLevel(steps, level);
    if (!level || !t.count)
        return cents;
    // Drum Y only uses the equally weighted twelve-tone keyboard. This
    // rounds half steps upward just like the search, even below zero.
    if (kit)
        return hundreds(cents + 6050) * 100 - 6000;
    int threshold = thresholdFor(t, level);
    // The widest played input with Bias is +/-8400 cents. Shift by eight
    // octaves before taking the remainder. 1748/2^17 gives the exact floor
    // of division by 75 over the resulting range of 16-cent units.
    unsigned n = unsigned(cents + 9600);
    int pc = int(n - (((n >> 4) * 1748u) >> 17) * 1200u);
    // Scales are sorted. Stop at the first eligible pitch above pc.
    // Only its two neighbours across the octave boundary can wrap.
    int low = -1, high = 1200;
    for (int i = 0; i < t.count; ++i) {
        if (t.weight[i] < threshold)
            continue;
        int c = t.cents[i];
        if (c >= pc) {
            high = c;
            break;
        }
        low = c;
    }
    if (low < 0) {
        int i = t.count - 1;
        while (i > 0 && t.weight[i] < threshold) --i;
        low = t.cents[i] - 1200;
    } else if (high == 1200) {
        int i = 0;
        while (i + 1 < t.count && t.weight[i] < threshold) ++i;
        high = t.cents[i] + 1200;
        // A lone note exactly half an octave below keeps its original
        // octave, as in the circular search. All other ties round up.
        if (high - low == 1200 && pc - low == 600)
            return cents - 600;
    }
    return cents + (2 * pc < low + high ? low : high) - pc;
}
enum { Fixed, Accent, Tune, AltPad };
struct Route {
    int sound, octave, pad, level;
    // In a kit the destination is always the current sound. Repurpose the
    // two unused fields. Synth and Drum files have distinct signatures.
    int &expression() { return sound; }
    int expression() const { return sound; }
    int &padB() { return octave; }
    int padB() const { return octave; }
};
struct Patch {
    int deja, length, follow[2], previous[2];
    int rate, jitter, tBias, model, range, freeBpm, freeRate, width, variation;
    int spread, xRange, xBias, steps, mode, source, xClock;
    int divider, ySpread, yBias, ySteps, mod, depth, modSource;
    int scale, transpose, root;
    // v18 stored Lengths as a little-endian 32-bit 0 or 1. Its upper
    // half is zero in every valid older memory, selecting Original.
    unsigned short extended, sharedSteps;
    Route out[3];
    bool drums() const { return scale == -1; }
    Tuning tuning;
    void init() {
        clear(*this);
        deja = 32;
        length = 8;
        follow[0] = follow[1] = previous[0] = previous[1] = Follow;
        rate = 8;
        tBias = 35;
        range = 1;
        freeBpm = 120;
        width = 50;
        spread = 48;
        xBias = 50;
        steps = 75;
        divider = 4;
        ySpread = yBias = 50;
        mod = Velocity;
        root = 60;
        for (int i = 0; i < 3; ++i) {
            out[i].pad = i;
            out[i].level = 90;
        }
        out[0].sound = Current;
        out[2].octave = 1;
        keyboard(tuning, scales[0].mask);
    }
};
// Live keyboard input stays outside the pattern. Only the notes picked for
// a loop are saved. A keyboard and MIDI key at the same pitch share a place.
struct KeyPool {
    unsigned char notes[128], position[128], copies[128];
    unsigned char latched[128];
    const unsigned char *playing;
    unsigned held, count;
    void add(unsigned n) {
        if (!copies[n]++) {
            position[n] = held;
            notes[held++] = n;
        }
        unhold();
    }
    void unhold() {
        playing = notes;
        count = held;
    }
    void remove(unsigned n, bool hold) {
        if (!--copies[n]) {
            // Freeze the order once per held chord, before a release swaps
            // two indices. Otherwise lifting fingers reshuffles a locked loop.
            if (hold && count == held) {
                for (unsigned i = 0; i < held; ++i)
                    latched[i] = notes[i];
                playing = latched;
            }
            unsigned at = position[n], other = notes[--held];
            notes[at] = other;
            position[other] = at;
            notes[held] = n;
        }
        if (!hold)
            count = held;
    }
    void reset() {
        while (held)
            copies[notes[--held]] = 0;
        count = 0;
    }
    unsigned pick(unsigned word) const {
        // Mix the existing decision word rather than advancing the generator.
        // Even when Deja Vu restricts its high bits, all pitches stay available.
        unsigned draw = ((word ^ (word >> 16)) * 0x9e3779b9u) >> 16;
        return playing[(draw * count) >> 16] * 100u;
    }
};
struct Memory {
    unsigned words[16], external;
    int head, index;
    void seed(unsigned &rng) {
        external = head = index = 0;
        for (auto &word : words)
            word = advance(rng);
    }
    unsigned get(unsigned &rng, int length, int deja, int played = -1,
                 const KeyPool *keys = nullptr) {
        unsigned decision = advance(rng) >> 8;
        // At zero every step is fresh. Keep the RNG advance above identical.
        bool mutate = !deja || decision < unsigned(probability[ab(deja - 50)]);
        if (mutate && deja <= 50) {
            unsigned bit = 1u << head;
            unsigned picked;
            if (played >= 0) {
                picked = keys && keys->count ? keys->pick(rng) : unsigned(played);
                external |= bit;
            } else {
                picked = advance(rng);
                external &= ~bit;
            }
            words[head] = picked;
            head = (head + 1) & 15;
            index = length - 1;
            return picked;
        } else if (mutate)
            index = ((advance(rng) >> 8) * unsigned(length)) >> 24;
        else {
            ++index;
            while (index >= length)
                index -= length;
        }
        int slot = (head + 16 - length + index) & 15;
        if (played >= 0 && !(external & (1u << slot))) {
            // A frozen Random loop contains decisions, not key numbers.
            // Map each decision onto the held notes without rewriting the
            // original loop. Switching back to Random keeps the same phrase.
            return keys && keys->count ? keys->pick(words[slot]) : 0x80000000u;
        }
        if (played < 0 && (external & (1u << slot))) {
            // Recorded pitches share the loop with generated values.
            return limit(int(words[slot]), 0, 12000) * 357913u;
        }
        return words[slot];
    }
};
inline int ratioIndex(int bias, int previous) {
    int pos = bias * 17;
    return limit(hundreds(pos + (pos > previous * 100 + 50 ? -10 : 10)), 0, 16);
}
// The low six choices are the original t modes. A preset adds a bank
// to the stored mode, so switching it off restores the original choice.
constexpr int tModes = 6;
struct Beat {
    unsigned char steps;
    unsigned char main, answer, moreMain, moreAnswer;
};
// Original two-line beats. Bit 0 is the downbeat. Pulse keeps every step.
// The extra masks contain only the quieter subdivisions added above noon.
static constexpr Beat beats[] = {
    {8, 0x11, 0x44, 0x44, 0x22}, // Backbeat
    {8, 0x55, 0xaa, 0x20, 0x10}, // Offbeat
    {8, 0x49, 0x24, 0x10, 0x82}, // Tresillo 3+3+2
    {5, 0x09, 0x14, 0x04, 0x02}, // Five 3+2
    {7, 0x15, 0x4a, 0x40, 0x20}  // Seven 2+2+3
};
constexpr int beatCount = sizeof(beats) / sizeof(*beats);
constexpr int modelCount = tModes * (beatCount + 1);
inline int beatBank(int model) {
    // Exact floor(model / 6) across every stored mode (0..35).
    static_assert(tModes == 6 && modelCount <= 128, "Check the beat bank reciprocal");
    return (unsigned(model) * 43u) >> 8;
}
inline int baseMode(int model) { return model - tModes * beatBank(model); }
inline int beatMask(const Beat &b, int step, int bias) {
    // Five density levels with a stable middle. Thin to the first hit
    // on each side before dropping the answer completely.
    unsigned main = b.main, answer = b.answer;
    if (bias < 40) {
        main &= 0u - main;
        answer &= 0u - answer;
        if (bias < 20)
            answer = 0;
    } else if (bias >= 60) {
        main |= b.moreMain;
        if (bias >= 80)
            answer |= b.moreAnswer;
    }
    return ((main >> step) & 1) | (((answer >> step) & 1) << 1);
}
struct Rhythm {
    int pending, drumStep, drumIndex, remain, previousModel;
    int numerator[2], denominator[2], progress[2], width[2];
    int jitterFactor, ratioPair;
    void reset() {
        clear(*this);
        previousModel = -1;
        jitterFactor = 4096;
        drumStep = 7;
    }
    int decide(const Patch &p, unsigned u, unsigned v, int bias, bool edit) {
        int a = int(u >> 8), b = int(v >> 8);
        int cut = probabilityCut(bias);
        int nextMask;
        if (p.model == 0)
            nextMask = a > cut ? 1 : 2;
        else if (p.model == 3)
            nextMask = (a > cut ? 1 : 0) | (b <= cut ? 2 : 0);
        else if (p.model == 5) {
            int none = probabilityCut(75 - ab(bias - 50));
            int edge = none + int(unsigned(16777216 - none) * (50 + bias) / 200u);
            nextMask = a <= none ? 0 : (a > edge ? 1 : 2);
        } else {
            if (!edit && ++drumStep == 8)
                drumStep = 0;
            if (edit || !drumStep) {
                drumIndex = limit((((u >> 16) * ab(bias * 2 - 100) * 18) / 100) >> 16, 0, 17);
                if (bias <= 50)
                    drumIndex &= ~1;
            }
            nextMask = drums[drumIndex * 8 + drumStep];
        }
        return nextMask;
    }
    int schedule(const Patch &p, unsigned raw, int bias, int jitter, int gateWidth) {
        // Ratios and fixed beats use this word only for jitter or gate
        // variation. The t loop still advances once per pulse.
        unsigned w0 = 0, w1 = 0, u = 0, v = 0;
        if (jitter || p.variation || (p.model < tModes && p.model != 4)) {
            w0 = roundedWord(raw);
            w1 = Loop::next(w0);
            u = Loop::next(w1);
            v = Loop::next(u);
        }
        jitterFactor = 4096;
        if (jitter) {
            unsigned j = Loop::next(Loop::next(v));
            int jt = int(j >> 25);
            int random = mix(icdf[39 * 387 + jt], icdf[39 * 387 + jt + 1], (j >> 10) & 32767);
            int amt = jitter * jitter;
            int power = boundedQuotient<100000, 12, 100050000>(unsigned(amt) * amt + 50000u);
            int scaled = divideSigned<1000, 8, 16384000>((random - 16384) * power);
            int bend = limit((scaled * 384) >> 14, -384, 384);
            jitterFactor = rateFactors[384 + bend];
        }
        if (previousModel != p.model || !remain) {
            if (!p.variation)
                width[0] = width[1] = 1638 + gateWidth90(frac(gateWidth));
            else
                for (int i = 0; i < 2; ++i) {
                    unsigned g = distribution(i ? w1 : w0, p.variation, gateWidth);
                    width[i] = 1638 + gateWidth90(g);
                }
        }
        if (previousModel != p.model) {
            remain = pending = 0;
            drumStep = 0;
            previousModel = p.model;
        }
        if (p.model >= tModes) {
            const Beat &beat = beats[beatBank(p.model) - 1];
            int result = beatMask(beat, drumStep, bias);
            if (++drumStep >= beat.steps)
                drumStep = 0;
            return result;
        }
        if (p.model == 1 || p.model == 4) {
            if (!remain) {
                const unsigned char *a;
                bool reverse = false;
                if (p.model == 4) {
                    if (bias == 50) {
                        // The centre pair spans one pulse on both sides.
                        ratioPair = 8;
                        numerator[0] = numerator[1] = 1;
                        denominator[0] = denominator[1] = 1;
                        progress[0] = progress[1] = 0;
                        return 0;
                    }
                    ratioPair = ratioIndex(bias, ratioPair);
                    a = ratios + 5 * ratioPair;
                } else {
                    int strength = frac(ab(bias * 2 - 100)), z = int(u >> 17);
                    z = mul(mul(z, mix(z, 32768, mul(strength, strength))), strength);
                    a = bursts + 5 * limit((z * 17) >> 15, 0, 16);
                    reverse = bias < 50;
                }
                for (int i = 0; i < 2; ++i) {
                    int side = reverse ? 1 - i : i;
                    numerator[i] = a[2 * side];
                    denominator[i] = a[2 * side + 1];
                    progress[i] = 0;
                }
                remain = a[4];
            }
            --remain;
            return 0;
        }
        int nextMask = decide(p, u, v, bias, false);
        int result = pending;
        pending = nextMask;
        return result;
    }
};
static const int divisions[] = {64, 48, 32, 24, 16, 12, 8, 6, 4, 3, 2, 1};
static const int increments[] = {192, 256, 384, 512, 768, 1152, 1536, 2304, 3072};
// Periods at normal speed. The first three range IDs are part of the
// pattern file format. The knob orders them separately, from slow to fast.
static const unsigned short ticksPerPulse[] = {384, 288, 192, 144, 96, 64, 48, 32, 24};
struct ClockRatio {
    unsigned char divide, multiply;
};
static constexpr ClockRatio clockRanges[] = {
    {4, 1}, {1, 1}, {1, 4}, {2, 1}, {3, 1}, {5, 1}, {6, 1}, {7, 1},
    {8, 1}, {9, 1}, {10, 1}, {11, 1}, {12, 1}, {13, 1}, {14, 1}, {15, 1},
    {16, 1}, {24, 1}, {32, 1}, {48, 1}, {64, 1}, {1, 2}, {1, 3}, {23, 10},
    {10, 23}, {3, 2}, {2, 3}, {4, 3}, {3, 4}, {5, 4}, {4, 5}, {5, 3},
    {3, 5}, {7, 4}, {4, 7}, {8, 7}, {7, 8}, {2, 5}, {2, 7}
};
constexpr int rangeCount = sizeof(clockRanges) / sizeof(*clockRanges);
static const unsigned hashes[] = {0, 0xbeca55e5, 0xf0cacc1a};
struct Curve {
    int value, target, from, phase, increment, slope, blend, curve, level;
    void begin(int cents, int steps, int period) {
        target = cents;
        if (steps >= 50) {
            value = from = target;
            phase = 32768;
            return;
        }
        from = value;
        phase = 0;
        increment = limit(shortQuotient(32768, period), 1, 32768);
        slope = steps >= 48 ? 32768 : limit((glide[steps] * increment) >> 8, 1, 32768);
        blend = tenths(limit(20 - steps, 0, 10));
        curve = tenths(limit(steps, 0, 10));
    }
    void move() {
        if (!increment)
            return;
        if (phase == 32768) {
            value = target;
            return;
        }
        phase = limit(phase + increment, 0, 32768);
        int f = mix(cosine[phase >> 8], phase, curve);
        int lp = mix(value, target, slope);
        value = mix(lp, mix(from, target, f), blend);
    }
};
// X is sampled at the hit, including on a shared or divided X clock.
// Below noon a one-pole filter smooths successive draws. Above noon,
// progressively coarser steps lead to just low, centre and high.
inline int expressionValue(int value, int prior, int steps) {
    if (steps < 50)
        return prior + (((value - prior) * (38 + 4 * steps) + 128) >> 8);
    if (steps == 50)
        return value;
    int shift = steps < 64 ? 3 : steps < 77 ? 2 : steps < 90 ? 1 : 0;
    int q = modulationPercent((ab(value) << shift) + 3000) * (6000 >> shift);
    return value < 0 ? -q : q;
}
struct FrameEvents {
    int mask, gate[3], velocity[3], pitch[3], master, mainPosition, pitchPosition;
};
// The fraction of a phase unit belongs to the running Field clock, not the
// saved pattern. Keep it separate so memories still have the v3 layout.
struct TickClock {
    int remainder, error, period;
    unsigned divisor, inverse;
    // A gliding Rate changes the numerator every tick. Cache the reciprocal
    // until the tempo or divider changes. Correct the final bit exactly.
    int rateStep(unsigned n, unsigned d) {
        if (divisor != d) {
            divisor = d;
            inverse = quotient(~0u, d);
        }
        unsigned q = multiplyHigh(n, inverse);
        return q + (n - q * d >= d);
    }
};
struct Engine {
    unsigned rng;
    Memory t, x[3], y;
    Rhythm rhythm;
    Curve volt[4];
    int phase, step, drift, remainingY, externalWait, elapsed[3], lastPeriod[3], sourceHistory[3];
    int cachedBpm, cachedClock, cachedStep, previousClock, first, overflow;
    void resetT() {
        rhythm.reset();
        phase = 0;
        step = 0;
        drift = 0;
        first = 1;
        t.index = 15;
    }
    void resetX() {
        for (int i = 0; i < 3; ++i) {
            x[i].index = 15;
            elapsed[i] = 0;
            lastPeriod[i] = 24;
        }
        remainingY = externalWait = 0;
    }
    void init(unsigned seed) {
        clear(*this);
        rng = seed;
        t.seed(rng);
        for (auto &a : x)
            a.seed(rng);
        y.seed(rng);
        rhythm.reset();
        first = 1;
        for (auto &v : sourceHistory)
            v = 6000;
        for (auto &v : lastPeriod)
            v = 24;
    }
    void restart(const Patch &p, int groups, bool reseed) {
        if (groups & 1) {
            if (reseed)
                t.seed(rng);
            resetT();
            t.index = p.length - 1;
            if (!reseed && p.xClock < 4)
                groups |= 2;
        }
        if (groups & 2) {
            if (reseed)
                for (auto &a : x)
                    a.seed(rng);
            resetX();
            for (auto &a : x)
                a.index = p.length - 1;
        }
    }
    int drive(const Patch &p) const {
        int value = p.modSource ? volt[p.modSource - 1].value : volt[3].value;
        if (p.modSource && !p.source && p.xRange != 2 && !p.drums()) {
            value = p.xRange == 0 ? value * 5 : value * 2;
        }
        return limit(value, -6000, 6000) * p.depth;
    }
    int modulation(const Patch &p) const {
        return !p.depth || !p.mod ? 0 : modulationPercent(drive(p));
    }
    static int amount(const Patch &p, int group, int control) {
        if (p.follow[group] == Fresh)
            return 0;
        if (p.follow[group] == Locked)
            return 50;
        return control;
    }
    bool setRate(const Patch &p, int tempo, int mod, TickClock &clock) {
        int bpm = limit(tempo, 1000, 99900);
        // Keep the legacy IDs. Each new band sits above the largest
        // possible Free rate key (300 * 200 * 64 + 64).
        int band = p.range < 3 ? 16 * p.range : p.range << 22;
        int rate = p.rate;
        int key = band;
        bool changed = false;
        if (p.freeRate) {
            rate = p.freeBpm * (100 + mod);
            key += 64 + rate * 64;
            changed = bpm != cachedBpm;
        } else {
            if (mod)
                rate = limit(rate + divideSigned<100, 2, 800>(mod * 8), 0, 8);
            key += rate;
        }
        changed |= key != cachedClock;
        cachedBpm = bpm;
        // Both flags are already available on every tick. One branch on the BF707.
        if (!(int(changed) | first))
            return false;
        updateRate(p, rate, bpm, clock);
        cachedClock = key;
        return true;
    }
    // The selected rate usually stays the same across many ticks.
    // Keep the divider and Free clock arithmetic off that path.
    __attribute__((noinline)) void updateRate(const Patch &p, int rate, int bpm, TickClock &clock) {
        const ClockRatio r = clockRanges[p.range];
        if (!p.freeRate && p.range < 3) {
            // The original three speeds are exact shifts.
            cachedStep = (increments[rate] << (2 * p.range)) >> 2;
            clock.period = (ticksPerPulse[rate] << 2) >> (2 * p.range);
            clock.error = clock.remainder = 0;
        } else if (!p.freeRate) {
            unsigned n = increments[rate] * r.multiply;
            unsigned ticks = ticksPerPulse[rate] * r.divide;
            cachedStep = shortQuotient(n, r.divide);
            clock.period = shortQuotient(ticks + r.multiply / 2, r.multiply);
            clock.error = clock.remainder = 0;
            // /5, /7, etc. cannot always be expressed in whole phase units.
            if (cachedStep * r.divide != int(n)) {
                clock.remainder = n - cachedStep * r.divide;
                clock.divisor = r.divide;
                clock.inverse = 0; // Free uses a denominator of at least 1000.
            }
        } else {
            // Apply the range BEFORE dividing. Carry the remainder rather
            // than rounding the phase again on every 1/96-beat host tick.
            unsigned n = 768u * r.multiply * rate;
            int denom = bpm * r.divide;
            if (p.range == 0) {
                n >>= 2;
                denom = bpm;
            }
            int whole = clock.rateStep(n, denom);
            cachedStep = limit(whole, 1, unity);
            // Very slow divisions sometimes advance less than one phase
            // unit per tick. Keep step positive for cue and jitter maths.
            clock.remainder = !n || whole >= unity || (!whole && p.range < 3)
                                  ? 0 : int(n) - cachedStep * denom;
            if (first || unsigned(clock.error) >= unsigned(denom))
                clock.error = 0;
            clock.period = 0; // Only an actual attack needs a gate length.
        }
    }
    // Ticks between events still count toward the next X period and
    // advance all active synth glides and the independent Y curve.
    template <bool fullEvent>
#ifdef __bfin__
    __attribute__((optimize("unroll-loops")))
#endif
    void advanceCurves(const Patch &p, FrameEvents &e) {
        if (!fullEvent && p.drums()) {
            // Expression changes only on X clocks. Still advance the
            // elapsed counters and independent Y ramp on every tick.
            for (int i = 0; i < 3; ++i)
                if (elapsed[i] < 32768) ++elapsed[i];
            volt[3].move();
            return;
        }
        // Stepped X pitches can stay still while Y continues to glide.
        // Check the actual ramps, since Steps can change mid-glide.
        if (volt[0].increment | volt[1].increment | volt[2].increment)
            for (int i = 0; i < 3; ++i)
                volt[i].move();
        for (int i = 0; i < 3; ++i) {
            if (elapsed[i] < 32768)
                ++elapsed[i];
            if (fullEvent)
                e.gate[i] = e.velocity[i] = 0;
            e.pitch[i] = volt[i].value;
        }
        volt[3].move();
        if (fullEvent) {
            e.mainPosition = t.index;
            e.pitchPosition = x[0].index;
        }
    }
    // One call per Field tick. Rates include the absolute phase error, so
    // humanization pulls back towards the tape clock after a long gap.
    // The live output only reads gates and velocities selected by mask.
    // Full event dumps also include positions and zeros on silent ticks.
    template <bool fullEvent = true>
#ifdef __bfin__
    // On the BF707, expanding the fixed three-part loops costs much less
    // than repeated branch and index work on every single 96th of a beat.
    __attribute__((optimize("unroll-loops")))
#endif
    void process(const Patch &p, const Tuning &tuning, TickClock &clock, int tempo, int velocity,
                 int input, FrameEvents &e, const KeyPool *keys = nullptr) {
        e.master = e.mask = 0;
        // Between attacks only Rate needs modulation on every host tick.
        // first is always 0/1, even on recall. No short-circuit branch.
        bool boundary = first | (phase >= unity);
        const bool needsMod = (int(boundary) & (p.mod < CurrentPitch)) | (p.mod == Rate);
        int mod = needsMod ? modulation(p) : 0;
        bool retime = setRate(p, tempo, p.mod == Rate ? mod : 0, clock);
        int base = cachedStep;
        int control = 0;
        if (boundary) {
            control = repeatControl(pct(p.deja + (p.mod == Repeat ? mod : 0)));
            if (!first)
                phase -= unity;
            first = 0;
            e.master = 1;
            e.mask = 2;
            unsigned word = t.get(rng, p.length, amount(p, 0, control));
            int j = pct(p.jitter + (p.mod == Timing ? mod : 0));
            int hits = rhythm.schedule(p, word, pct(p.tBias + (p.mod == RhythmBias ? mod : 0)), j,
                                       pct(p.width + (p.mod == Duration ? mod : 0)));
            e.mask |= (hits & 1) | ((hits & 2) << 1);
        } else if (!fullEvent && !retime && !clock.remainder && !drift && step == base &&
                   rhythm.jitterFactor == 4096 && previousClock == p.xClock &&
                   (p.xClock < 4 || externalWait)) {
            // Between equal pulses at the centre of Ratios both clocks
            // follow the same phase. A division, tempo edit, fractional
            // clock or jitter still takes the full timing path below.
            bool straight = p.model != 1 && p.model != 4;
            if (straight || (p.model == 4 && rhythm.previousModel == 4 &&
                             rhythm.ratioPair == 8 && rhythm.progress[0] == phase &&
                             rhythm.progress[1] == phase)) {
                phase += step;
                if (!straight)
                    rhythm.progress[0] = rhythm.progress[1] = phase;
                if (p.xClock >= 4) --externalWait;
                advanceCurves<false>(p, e);
                return;
            }
        }
        int factor = rhythm.jitterFactor;
        if (boundary || retime || (!p.jitter && p.mod != Timing)) {
            if (factor == 4096 && !drift) {
                step = base;
            } else {
                int error = limit(drift, -3 * unity, 3 * unity);
                int adjust = boundedQuotient<18, 2, 3 * unity>(ab(error));
                int correction = error >= 0 ? 4096 + adjust
                                            : int(quotient(4096u * 4096u, 4096 + adjust));
                int combined = limit((factor * correction) >> 12, 1, 32768);
                step = limit(int((unsigned(base) * combined + 2048) >> 12), 1, unity);
            }
        }
        int travel = step;
        if (clock.remainder) {
            clock.error += clock.remainder;
            if (unsigned(clock.error) >= clock.divisor) {
                int carry = clock.error < 0 ? -1 : 1;
                clock.error -= carry * int(clock.divisor);
                base += carry;
                if (step == cachedStep)
                    travel += carry;
            }
        }
        phase += travel;
        drift = limit(drift + base - travel, -3 * unity, 3 * unity);
        bool ratio = p.model == 1 || p.model == 4;
        if (ratio && rhythm.previousModel == p.model) {
            for (int s = 0; s < 2; ++s) {
                int threshold = rhythm.denominator[s] * unity;
                int &pos = rhythm.progress[s];
                if ((!pos && boundary) || pos >= threshold) {
                    e.mask |= 1 << (s * 2);
                    if (pos >= threshold)
                        pos -= threshold;
                }
                pos += travel * rhythm.numerator[s];
                if (pos >= 2 * threshold) {
                    overflow = 1;
                    pos = threshold;
                }
            }
        }
        if (previousClock != p.xClock) {
            if (previousClock && !p.xClock && p.source)
                for (int i = 1; i < 3; ++i)
                    copyTo(x[i], x[0]);
            externalWait = 0;
            previousClock = p.xClock;
        }
        int triggers = e.mask;
        if (p.xClock > 0 && p.xClock <= 3)
            triggers = e.mask & (1 << (p.xClock - 1)) ? 7 : 0;
        if (p.xClock >= 4) {
            triggers = 0;
            if (!externalWait) {
                externalWait = 96 >> (p.xClock - 4);
                triggers = 7;
            }
            --externalWait;
        }
        if (!e.mask && !triggers) {
            advanceCurves<fullEvent>(p, e);
            return;
        }
        if (!boundary) {
            if (p.mod != Rate && p.mod < CurrentPitch)
                mod = modulation(p);
            if (triggers)
                control = repeatControl(pct(p.deja + (p.mod == Repeat ? mod : 0)));
        }
        int period = 0;
        if (e.mask) {
            if (step != cachedStep) {
                period = limit(quotient(unity + step / 2, step), 1, p.range < 3 ? 8192 : unity);
            } else {
                if (!clock.period) {
                    int rate = p.freeBpm * (100 + (p.mod == Rate ? mod : 0));
                    const ClockRatio r = clockRanges[p.range];
                    unsigned span = 96u * r.divide * cachedBpm;
                    rate *= r.multiply;
                    clock.period = rate ? limit(quotient(span + rate / 2, rate), 1,
                                                p.range < 3 ? 8192 : int(span)) : 8192;
                }
                period = clock.period;
            }
        }
        for (int i = 0; i < 3; ++i) {
            if (elapsed[i] < 32768)
                ++elapsed[i];
            if (e.mask & (1 << i)) {
                int duration = period;
                if (i == 1) {
                    e.gate[i] = (period + 1) >> 1;
                } else {
                    if (ratio && rhythm.previousModel == p.model &&
                        rhythm.denominator[i / 2] != rhythm.numerator[i / 2]) {
                        duration = shortQuotient(period * rhythm.denominator[i / 2],
                                                 rhythm.numerator[i / 2]);
                        if (p.range < 3 && duration > 16384)
                            duration = 16384;
                    }
                    int width = rhythm.width[i / 2];
                    // Usual gates fit one multiply. Split only very long divisions.
                    int gate = duration <= 65535 ? (duration * width + 16384) >> 15
                        : (duration >> 15) * width + (((duration & 32767) * width + 16384) >> 15);
                    e.gate[i] = gate ? gate : 1;
                }
                e.velocity[i] =
                    limit(hundreds(velocity * p.out[i].level + 50) + (p.mod == Velocity ? mod : 0),
                          1, 127);
            } else if (fullEvent)
                e.gate[i] = e.velocity[i] = 0;
        }
        // All triggered X parts sample the same knobs and modulation.
        const int spread = pct(p.spread + (p.mod == PitchSpread ? mod : 0));
        const int bias = pct(p.xBias + (p.mod == PitchBias ? mod : 0));
        const int stair = pct(p.steps + (p.mod == Stair ? mod : 0));
        // All three Keys parts use the same interval. Truncation towards
        // zero is symmetric, so only the sign varies across the parts.
        const int interval = p.source && bias != 50
            ? divideSigned<100, 2, 240000>(spread * (bias - 50) * 48) : 0;
        int deja = amount(p, 1, control);
        unsigned common = 0;
        for (int i = 0; i < 3; ++i) {
            Curve &ch = volt[i];
            if (triggers & (1 << i)) {
                int span = elapsed[i] > 1 ? elapsed[i] : lastPeriod[i];
                lastPeriod[i] = span;
                elapsed[i] = 0;
                // Together, Mirror and Tilt. Columns are X1, X2 and X3.
                static const signed char sense[3][3] = {{1, 1, 1}, {-1, 1, -1}, {-1, 0, 1}};
                int direction = sense[p.mode][i];
                // Preserve the X mode for Spread, Bias and the Keys delay.
                int steps = (p.source | p.sharedSteps) ? stair : 50 + (stair - 50) * direction;
                unsigned raw;
                if (!i || !p.xClock) {
                    raw = x[i].get(rng, p.length, deja,
                                   p.source ? limit(6000 + input, 0, 12000) : -1, keys);
                    if (!i) {
                        common = raw;
                        if (p.source) {
                            sourceHistory[2] = sourceHistory[1];
                            sourceHistory[1] = sourceHistory[0];
                            sourceHistory[0] = int(raw <= 12700 ? raw : 6000);
                        }
                    }
                } else if (p.source)
                    raw = sourceHistory[p.mode == 0 ? i : p.mode == 1 && i == 2 ? 1 : 0];
                else
                    raw = Loop::next(roundedWord(common) ^ hashes[i]);
                int cents;
                if (p.source)
                    cents = (raw <= 12700 ? int(raw) - 6000 : 0) +
                            interval * direction;
                else {
                    int value = pitchDistribution(raw, 50 + (spread - 50) * direction,
                                                  50 + (bias - 50) * direction);
                    if (p.drums()) {
                        int xValue = ((value * 12000 + 16384) >> 15) - 6000;
                        ch.value = expressionValue(xValue, ch.value, steps);
                        e.pitch[i] = ch.value;
                        continue;
                    }
                    // Centre each span around the held root on a keyboard.
                    int extent = p.xRange == 0 ? 2400 : p.xRange == 1 ? 6000 : 12000;
                    cents = ((value * extent + 16384) >> 15) - extent / 2;
                }
                ch.begin(quantize(cents, tuning, steps, ch.level), steps, span);
            }
            ch.move();
            e.pitch[i] = ch.value;
        }
        if (triggers & 2) {
            if (!remainingY) {
                remainingY = divisions[p.divider];
                int yV = pitchDistribution(y.get(rng, 1, 0), p.ySpread, p.yBias);
                int cents = ((yV * 12000 + 16384) >> 15) - 6000;
                int target = quantize(cents, tuning, p.ySteps, volt[3].level, p.drums());
                volt[3].begin(target, p.ySteps, limit(lastPeriod[1] * remainingY, 1, 32768));
            }
            --remainingY;
        }
        volt[3].move();
        if (fullEvent) {
            e.mainPosition = t.index;
            e.pitchPosition = x[0].index;
        }
    }
};
} // namespace dice

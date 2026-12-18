#pragma once
// T1 and T2. Keep all graphics in the frame callback. One compact word
// captures the live changes for each of Open Field's two retained pictures.
static void strip(void *c, int k, const char *label, int n) {
    int x = 60 + k * 120;
    center(c, x, 132, label, colours[k], 2);
    box(c, x - 45, 156, 90, 3, dark);
    box(c, x - 45, 156, hundreds(90 * limit(n, 0, 100) + 50), 3, colours[k]);
}
static int turnFocus(const Op1fFrame *f, int view) {
    unsigned key = touched;
    if (!key || (key > 4) != modeHeld || f->ms - touchedAt >= 600u || f->shift || view > LoopPage ||
        warningFrames || job || message || (heldButtons && !adjusted))
        return 0;
    int k = (key - 1) & 3;
    // The T1 mode name is already in the header. Leave its pattern in view.
    return view == RhythmPage && k == 3 ? 0 : k + 1;
}
static void readout(void *c, int view, const Patch &p, int k) {
    char value[12];
    const char *name = nullptr;
    int n = 0;
    if (view == RhythmPage) {
        if (!k && !p.freeRate)
            name = rates[p.rate];
        else
            n = !k       ? p.freeBpm
                : k == 1 ? (modeHeld ? p.width : p.tBias)
                         : (modeHeld ? p.variation : p.jitter);
    } else if (!k || k == 3)
        name = locks[p.follow[k == 3]];
    else
        n = k == 1 ? p.deja : p.length;
    if (!name) {
        number(value, n);
        name = value;
    }
    center(c, 240, 56, name, colours[k], 5);
}
static void dot(void *c, int x, int y, unsigned col) {
    box(c, x - 2, y - 3, 5, 7, col);
    box(c, x - 3, y - 2, 7, 5, col);
}
static bool pegMode(int model) { return model == 0 || model == 3 || model == 5; }
static unsigned rhythmState(const Patch &p, const Rhythm &r, bool playing) {
    unsigned lamps = unsigned(!!gates[0]) | (unsigned(!!gates[1]) << 1) | (unsigned(!!gates[2]) << 2);
    unsigned pattern = 0;
    if (playing && r.previousModel == p.model) {
        if (p.model == 2)
            pattern = limit(r.drumIndex, 0, 17);
        else if (p.model == 1 || p.model == 4) {
            // Snapshot each pair before drawing. The clock may advance
            // while the rasterizer is in the middle of a frame.
            for (int i = 0; i < 2; ++i) {
                int n = limit(r.numerator[i], 1, 16), d = limit(r.denominator[i], 1, 8);
                pattern |= unsigned((n - 1) | ((d - 1) << 4)) << (i * 7);
            }
            ++pattern;
        }
    }
    return (lamps << 8) | (pattern << 11);
}
static void hitLights(void *c, int model, unsigned progress, unsigned changed) {
    bool pegs = pegMode(model);
    for (int i = 0; i < 3; ++i) {
        unsigned bit = 256u << i;
        if (changed & bit)
            dot(c, pegs ? 52 + 170 * i : 20, pegs ? 102 : 52 + 24 * i,
                progress & bit ? ink[i] : dark);
    }
}
static void pegs(void *c, const Patch &p) {
    // The grid tilts with Bias. The small marks show straight time and
    // the grey ticks show the amount of Jitter, not a forecast of notes.
    for (int i = 0; i < 17; ++i) {
        int x = 40 + 25 * i;
        static const signed char offsets[] = {0,  3, -5, 8, -7, 4, -2, 1, 0,
                                              -5, 7, -4, 6, -8, 3, -2, 0};
        int drift = offsets[i] * p.jitter;
        box(c, x, 41, 2, 6, dark);
        box(c, x + ((drift * 328) >> 15), 41, 2, (i & 3) ? 4 : 7, p.jitter ? grey : blue);
    }
    int tilt = p.tBias - 50;
    for (int j = 0; j < 4; ++j) {
        for (int i = 0; i < j + 2; ++i) {
            int d = 2 * i - j - 1;
            box(c, 239 + 21 * d, 55 + 10 * j + ((d * tilt) >> 6), 3, 3, muted);
        }
    }
    dot(c, 240 + 2 * tilt, 69, ochre);
    for (int i = 0; i < 2; ++i) {
        int x = i ? 350 : 26;
        int n = i ? p.tBias : 100 - p.tBias;
        if (p.model == 5) n = hundreds(n * (25 + ab(tilt)));
        box(c, x, 76, 104, 3, dark);
        box(c, x + (i ? 0 : 104 - n), 76, n, 3, ochre);
        if (p.model == 3) dot(c, x + 52, 58, ink[2 * i]);
    }
}
static void rhythmPattern(void *c, const Patch &p, unsigned progress) {
    if (pegMode(p.model)) {
        pegs(c, p);
        return;
    }
    unsigned state = progress >> 11;
    if (p.model == 1 || p.model == 4) {
        int pair = p.model == 1 ? 0 : ratioIndex(p.tBias, 8);
        const unsigned char *a = (p.model == 1 ? bursts : ratios) + 5 * pair;
        for (int row = 0; row < 3; ++row) {
            int n = 1, d = 1;
            if (row != 1) {
                const unsigned part = (state - 1) >> (row ? 7 : 0);
                n = state ? 1 + int(part & 15) : a[row];
                d = state ? 1 + int((part >> 4) & 7) : a[row + 1];
            }
            // Four clock periods. Keep even the densest burst bounded.
            int stride = shortQuotient(84 * d, n);
            int y = 52 + 24 * row;
            box(c, 80, y, 336, 1, dark);
            for (int x = 80; x < 416; x += stride)
                box(c, x, y - 5, 4, 11, ink[row]);
            digit(c, 434, y - 7, n, ink[row]);
            textAt(c, 444, y - 7, "/", muted);
            digit(c, 465, y - 7, d, ink[row]);
        }
    } else {
        const Beat *beat = p.model >= tModes ? &beats[beatBank(p.model) - 1] : nullptr;
        int steps = beat ? beat->steps : 8;
        int dx = shortQuotient(392, steps);
        for (int j = 0; j < steps; ++j) {
            int mask = beat ? beatMask(*beat, j, p.tBias) : drums[state * 8 + j];
            int x = 78 + dx * j;
            box(c, x, 46, dx - 6, 12, mask & 1 ? ink[0] : dark);
            box(c, x, 74, dx - 6, 4, ink[1]);
            box(c, x, 94, dx - 6, 12, mask & 2 ? ink[2] : dark);
        }
    }
}
static void rhythmArt(void *c, const Patch &p, unsigned progress) {
    bool pegs = pegMode(p.model);
    for (int i = 0; i < 3; ++i) {
        static const char *const names[] = {"t1", "t2", "t3"};
        textAt(c, pegs ? 67 + 170 * i : 34, pegs ? 95 : 45 + 24 * i, names[i], ink[i]);
    }
    rhythmPattern(c, p, progress);
    hitLights(c, p.model, progress, ~0u);
}
static void rhythmStrip(void *c, const Patch &p) {
    char rate[10] = "Rate";
    int end = 4;
    if (p.freeRate) {
        rate[0] = 'B';
        rate[1] = 'P';
        rate[2] = 'M';
        end = 3;
    }
    if (p.range != 1) {
        rate[end++] = ' ';
        const char *suffix = ranges[rangePosition(p.range)];
        while (*suffix)
            rate[end++] = *suffix++;
    }
    rate[end] = 0;
    strip(c, 0, rate, p.freeRate ? shortQuotient(100 * (p.freeBpm - 20), 280) : p.rate * 100 >> 3);
    strip(c, 1, modeHeld ? "Gate" : "Bias", modeHeld ? p.width : p.tBias);
    strip(c, 2, modeHeld ? "Variation" : "Jitter", modeHeld ? p.variation : p.jitter);
    bool beat = p.model >= tModes;
    int m = beat ? beatBank(p.model) : p.model + 1;
    strip(c, 3, beat ? "Beat" : "Mode", beat ? 20 * m : (m * 100 + 3) / 6);
}
static void loopSide(void *c, const Patch &p, int i, bool show) {
    int k = i * 3, f = p.follow[i], x = i ? 420 : 60;
    if (show)
        icon(c, x - (f == Locked ? 9 : 13), 67,
             f == Locked  ? Lock
             : f == Fresh ? NoChain
                          : Chain,
             f == Fresh ? muted : colours[k]);
    strip(c, k, i ? (p.drums() ? "X Hits" : "X Melody") : "t Rhythm", f * 50);
}
// One quarter-wave table covers all lengths. The marker follows the
// rhythm memory's actual read position, including a shuffled jump.
static void ringDot(void *c, int length, int step, bool selected, unsigned col) {
    static const unsigned char quarter[] = {0,  3,  7,  10, 13, 16, 19, 22, 24,
                                            26, 28, 30, 31, 33, 33, 34, 34};
    static const unsigned short stride[] = {0,    16384, 8192, 5461, 4096, 3277, 2731, 2341, 2048,
                                            1820, 1638,  1489, 1365, 1260, 1170, 1092, 1024};
    int a = (step * stride[length] + 128) >> 8;
    int q = a & 15;
    int x = quarter[(a & 16) ? 16 - q : q], y = quarter[(a & 16) ? q : 16 - q];
    dot(c, 240 + ((a & 32) ? -x : x), 76 + (((a + 16) & 32) ? y : -y), selected ? white : col);
}
static unsigned ringColour(const Patch &p) {
    return p.follow[0] == Fresh && p.follow[1] == Fresh ? muted : orange;
}
static void ring(void *c, const Patch &p, unsigned progress) {
    unsigned col = ringColour(p);
    static const signed char outline[][2] = {{0, -34},   {13, -31}, {24, -24}, {31, -13},  {34, 0},
                                             {31, 13},   {24, 24},  {13, 31},  {0, 34},    {-13, 31},
                                             {-24, 24},  {-31, 13}, {-34, 0},  {-31, -13}, {-24, -24},
                                             {-13, -31}, {0, -34}};
    // An open arc closes at noon. Above noon short chords indicate
    // reshuffling. A forced lock ignores the amount, just as memory does.
    bool follow = p.follow[0] == Follow || p.follow[1] == Follow;
    int amount = follow ? p.deja : 50;
    int segments = amount < 50 ? hundreds(32 * amount) : 16;
    for (int i = 0; i < segments; ++i) {
        int j = amount > 50 && !(i & 3) ? (i + 2 + hundreds((amount - 50) * 4)) & 15 : i + 1;
        line(c, 240 + outline[i][0], 76 + outline[i][1], 240 + outline[j][0], 76 + outline[j][1],
             dark);
    }
    for (int j = 0; j < p.length; ++j)
        ringDot(c, p.length, j, unsigned(j + 1) == (progress >> 8), col);
    char size[4];
    number(size, p.length);
    center(c, 240, 66, size, white, 3);
}

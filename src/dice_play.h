#pragma once
// T1 and T2. Keep all graphics in the frame callback. One compact word
// captures the live changes for each of Open Field's two retained pictures.
static void strip(void *c, int k, const char *label, int n, int focus) {
    int x = 60 + k * 120;
    if (focus != k + 1) center(c, x, 132, label, colours[k], 2);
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
    center(c, 60 + k * 120, 127, name, colours[k], 3);
}
static void dot(void *c, int x, int y, unsigned col) {
    box(c, x - 2, y - 3, 5, 7, col);
    box(c, x - 3, y - 2, 7, 5, col);
}
static bool pegMode(int model) { return model == 0 || model == 3 || model == 5; }
static unsigned rhythmState(const Patch &p, const Rhythm &r, bool playing) {
    unsigned lamps = unsigned(!!gates[0]) | (unsigned(!!gates[1]) << 1) | (unsigned(!!gates[2]) << 2);
    unsigned pattern = 0;
    if (!playing && p.model == 2) {
        // A possible pattern at the current bias. Once the clock starts,
        // take the actual pair of drum rows straight from the sequencer.
        pattern = (17 * 2 * ab(p.tBias - 50) * 328u) >> 15;
        if (p.tBias < 50) pattern &= ~1u;
    } else if (playing && r.previousModel == p.model) {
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
// One line shows the selected division over eight Field beats at x1.
// Free uses the same width for four seconds. Coordinates are in half
// pixels so the 1/16 division fits exactly. Range is shown separately.
static void timeMarks(void *c, const Patch &p) {
    const unsigned step = p.freeRate ? shortQuotient(12960, limit(p.freeBpm, 20, 300))
                                     : (ticksPerPulse[p.rate] * 9u) >> 3;
    static const signed char offsets[] = {0, 8, -6, 3, -7, 6, -2, 5, 0, -8, 4, -5, 7, -3, 6, -2};
    int spread = limit((int(step) * 3) >> 4, 4, 36);
    unsigned i = 0;
    for (unsigned pos = 0; pos < 864; pos += step, ++i) {
        int x = 24 + (pos >> 1);
        int drift = (offsets[i & 15] * p.jitter * spread * 41) >> 15;
        int hit = limit(x + drift, 18, 459);
        if (hit != x) {
            box(c, x, 32, 3, 8, blue);
            box(c, hit < x ? hit : x, 35, ab(hit - x), 2, dark);
            box(c, hit, 30, 4, 12, grey);
        } else
            box(c, x, 31, 4, 9, blue);
    }
}
// A held orange knob changes Bias and Jitter to Gate and Variation.
// Show the same five example pulses each time, with their lengths scaled.
static void gatePicture(void *c, const Patch &p) {
    static const signed char offsets[] = {-3, 1, 4, -1, -4};
    for (int j = 0; j < 5; ++j) {
        const int x = 30 + j * 86;
        int amount = limit(p.width + offsets[j] * p.variation / 4, 0, 100);
        int edge = 4 + ((amount * 187) >> 8);
        box(c, x, 94, 81, 2, dark);
        box(c, x, 59, edge, 4, ochre);
        box(c, x, 59, 3, 37, ochre);
        box(c, x + edge, 59, 3, 37, grey);
    }
}
static void pegs(void *c, const Patch &p) {
    int tilt = p.tBias - 50;
    if (p.model == 0) {
        for (int j = 0; j < 4; ++j)
            for (int i = 0; i < j + 2; ++i) {
                int d = 2 * i - j - 1;
                box(c, 238 + 21 * d, 52 + 10 * j + ((d * tilt) >> 5), 4, 4, muted);
            }
        dot(c, 240 + 2 * tilt, 68, ochre);
    } else if (p.model == 3) {
        // Independent choices can both fire.
        for (int j = 0; j < 2; ++j) {
            int x = j ? 300 : 180;
            for (int k = -1; k <= 1; ++k)
                dot(c, x + 15 * k, 82, muted);
            dot(c, x, 54, ink[j * 2]);
            dot(c, x + (j ? -1 : 1) * tilt / 2, 68, ink[j * 2]);
        }
    } else {
        // Rests leave the biggest gap at noon.
        int gap = 82 - ab(tilt);
        for (int side = -1; side <= 1; side += 2)
            for (int j = 0; j < 3; ++j)
                box(c, 238 + side * (gap + j * 12), 62, 4, 20, ochre);
        box(c, 231, 68, 18, 5, grey);
    }
    for (int i = 0; i < 2; ++i) {
        int x = i ? 350 : 26;
        int n = i ? p.tBias : 100 - p.tBias;
        if (p.model == 5) n = hundreds(n * (25 + ab(tilt)));
        box(c, x, 76, 104, 6, dark);
        box(c, x + (i ? 0 : 104 - n), 76, n, 6, ochre);
    }
}
static void rhythmPattern(void *c, const Patch &p, unsigned progress) {
    if (pegMode(p.model)) {
        pegs(c, p);
        return;
    }
    unsigned state = progress >> 11;
    if (p.model == 1 || p.model == 4) {
        // When stopped, illustrate the range of possible bursts.
        static const unsigned char examples[] = {0, 1, 3, 9, 16};
        int pair = p.model == 1 ? examples[(ab(p.tBias - 50) * 6) >> 6] : ratioIndex(p.tBias, 8);
        const unsigned char *a = (p.model == 1 ? bursts : ratios) + 5 * pair;
        for (int row = 0; row < 3; ++row) {
            int n = 1, d = 1;
            if (row != 1) {
                const unsigned part = (state - 1) >> (row ? 7 : 0);
                int side = p.model == 1 && p.tBias < 50 ? 2 - row : row;
                n = state ? 1 + int(part & 15) : a[side];
                d = state ? 1 + int((part >> 4) & 7) : a[side + 1];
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
    if (modeHeld && adjusted) {
        gatePicture(c, p);
        return;
    }
    timeMarks(c, p);
    bool pegs = pegMode(p.model);
    for (int i = 0; i < 3; ++i) {
        static const char *const names[] = {"t1", "t2", "t3"};
        textAt(c, pegs ? 67 + 170 * i : 34, pegs ? 95 : 45 + 24 * i, names[i], ink[i]);
    }
    rhythmPattern(c, p, progress);
    hitLights(c, p.model, progress, ~0u);
}
static void rhythmStrip(void *c, const Patch &p, int focus) {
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
    strip(c, 0, rate, p.freeRate ? shortQuotient(100 * (p.freeBpm - 20), 280) : 12 + 11 * p.rate,
          focus);
    strip(c, 1, modeHeld ? "Gate" : "Bias", modeHeld ? p.width : p.tBias, focus);
    strip(c, 2, modeHeld ? "Variation" : "Jitter", modeHeld ? p.variation : p.jitter, focus);
    bool beat = p.model >= tModes;
    int m = beat ? beatBank(p.model) : p.model + 1;
    strip(c, 3, beat ? "Beat" : "Mode", beat ? 20 * m : (m * 100 + 3) / 6, focus);
}
static void loopSide(void *c, const Patch &p, int i, int focus) {
    int k = i * 3, f = p.follow[i], x = i ? 420 : 60;
    // Repeat, unlocked and locked should be distinct at arm's length.
    unsigned col = f == Fresh ? muted : colours[k];
    if (f == Locked) {
        box(c, x - 16, 70, 32, 23, col);
        box(c, x - 11, 57, 4, 14, col);
        box(c, x + 7, 57, 4, 14, col);
        box(c, x - 8, 54, 16, 4, col);
        box(c, x - 2, 78, 4, 9, 0);
        box(c, x - 4, 76, 8, 6, 0);
    } else {
        for (int s = -1; s <= 1; s += 2) {
            box(c, x - 20, 74 + s * 12, 40, 4, col);
            box(c, s < 0 ? x - 21 : x + 17, s < 0 ? 64 : 76, 4, 12, col);
            for (int j = 0; j < 7; ++j) {
                box(c, x - s * (18 - j) - 2, 74 + s * 12 - j, 4, 4, col);
                box(c, x - s * (18 - j) - 2, 74 + s * 12 + j, 4, 4, col);
            }
        }
        if (f == Fresh) {
            for (int j = -18; j <= 18; ++j)
                box(c, x + j - 3, 74 - j, 8, 4, 0);
            for (int j = -18; j <= 18; ++j)
                box(c, x + j - 1, 74 - j, 4, 4, grey);
        }
    }
    strip(c, k, i ? (p.drums() ? "X Hits" : "X Melody") : "t Rhythm", f * 50, focus);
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
    bool follow = (p.follow[0] == Follow && !fixedBeat(p)) || p.follow[1] == Follow;
    int amount = follow ? repeatControl(p.deja) : 50;
    int segments = amount < 50 ? hundreds(32 * amount) : 16;
    for (int i = 0; i < segments; ++i) {
        int j = amount > 50 && !(i & 3) ? (i + 2 + hundreds((amount - 50) * 4)) & 15 : i + 1;
        line(c, 240 + outline[i][0], 76 + outline[i][1], 240 + outline[j][0], 76 + outline[j][1],
             follow ? ochre : dark);
    }
    for (int j = 0; j < p.length; ++j)
        ringDot(c, p.length, j, unsigned(j + 1) == (progress >> 8), col);
    char size[4];
    number(size, p.length);
    center(c, 240, 66, size, white, 3);
}

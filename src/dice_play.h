#pragma once
// T1 and T2. Keep all graphics in the frame callback. One compact word
// captures the live changes for each of Open Field's two retained pictures.
static void stripBar(void *c, int x, int n, unsigned colour) {
    box(c, x - 45, 156, 90, 3, dark);
    box(c, x - 45, 156, hundreds(90 * limit(n, 0, 100) + 50), 3, colour);
}
static void strip(void *c, int k, const char *label, int n, int focus) {
    int x = 60 + k * 120;
    if (focus != k + 1) center(c, x, 132, label, colours[k], 2);
    stripBar(c, x, n, colours[k]);
}
static int turnFocus(const Op1fFrame *f, int view) {
    unsigned key = touched;
    if (!key || (key > 4) != modeHeld || f->ms - touchedAt >= 600u || f->shift || view > MotionPage ||
        warningFrames || job || message || (heldButtons && !adjusted))
        return 0;
    int k = (key - 1) & 3;
    if ((view == NotesPage || view == MotionPage) && key == 4) return 0;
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

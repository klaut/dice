#pragma once
// Included inside namespace dice.
static unsigned pointerCount;
static int pointerIndex = -1, currentSize;
static unsigned char moves[4];
static unsigned jumped;
static bool wasShuffle;
static int lastLane = -1;
static bool xOnly(const Patch &p) { return (fixedBeat(p) || !p.follow[0]) && p.follow[1]; }
static int source(const Patch &p) {
    if (xOnly(p)) return 2;
    if (fixedBeat(p) && p.model >= tModes) return 3;
    if (!p.follow[0] || fixedBeat(p)) return 0;
    return 1;
}
static int sizeOfRing(const Patch &p, int lane) {
    return lane == 3 ? beats[beatBank(p.model) - 1].steps : p.length;
}
static void observeStep(const Patch &p, const Engine &e, int lane, int n, unsigned steps) {
    int next = lane == 2 ? e.x[p.xClock ? 0 : 1].index : e.t.index;
    if (lane == 3) next = e.rhythm.drumStep + n - 1;
    int amount = lane == 2 || lane == 1
                     ? repeatControl(pct(p.deja + (p.mod == Repeat ? e.modulation(p) : 0)))
                     : 0;
    bool shuffling = (lane == 1 || lane == 2) && amount > 50 && p.follow[lane == 2] == Follow;
    if (shuffling != wasShuffle) {
        jumped = 0;
        wasShuffle = shuffling;
    }
    if (lane == 0 || ((lane == 1 || lane == 2) && amount < 50 && p.follow[lane == 2] != Locked))
        next = pointerIndex + int(steps <= 16 ? steps : steps - quotient(steps, n) * n);
    if (next < 0) next += n;
    while (next >= n) next -= n;
    if (shuffling && steps == 1 && pointerIndex >= 0 && next != pointerIndex && next != (pointerIndex + 1 == n ? 0 : pointerIndex + 1)) {
        moves[jumped++ & 3] = (pointerIndex << 4) | next;
    }
    pointerIndex = next;
    pointerCount += steps;
}
// Read the live positions on the display thread. No display callbacks,
// drawing decisions or extra event queues on the musical clock.
static unsigned sampleVersion, seenPulses, sampleAt[3];
static void updateVisual() {
    const Song &s = song();
    const Patch &p = s.p;
    const Engine &e = s.eg;
    unsigned epoch = trace.epoch, now = trace.time, pulses = drumPulses;
    if (epoch != trace.epoch || &s != &song()) return;
    int lane = source(p), n = sizeOfRing(p, lane);
    const bool restart = lastEpoch != epoch;
    bool changed = restart || lastLane != lane || currentSize != n;
    if (changed) {
        pointerIndex = -1;
        jumped = 0;
        ++pointerCount;
        currentSize = n;
        lastLane = lane;
    }
    if (restart) {
        seenPulses = 0;
        for (int i = 0; i < 3; ++i) countX[i] = sampleAt[i] = 0;
        ++sampleVersion;
        lastEpoch = epoch;
    }
    if (!wasPlaying || !now) return;
    unsigned steps = changed ? pulses : pulses - seenPulses;
    seenPulses = pulses;
    if (lane != 2 && steps) observeStep(p, e, lane, n, steps);
    for (int i = 0; i < 3; ++i) {
        if (e.elapsed[i] >= 32768 || unsigned(e.elapsed[i]) >= now) continue;
        unsigned at = now - e.elapsed[i];
        bool edge = at != sampleAt[i];
        if (lane == 2 && i == (p.xClock ? 0 : 1) && (edge || changed))
            observeStep(p, e, lane, n, 1);
        if (!edge) continue;
        sampleAt[i] = at;
        samples[i][countX[i]++ & 7] = p.drums() ? e.volt[i].value : e.volt[i].target;
        ++sampleVersion;
    }
}
static int trig(int a, int r) {
    static const unsigned char q[] = {0,  12,  25,  37,  49,  60,  71,  81, 90,
                                      98, 106, 112, 117, 122, 126, 127, 128};
    int k = a & 15;
    return (a & 32 ? -1 : 1) * ((r * q[a & 16 ? 16 - k : k] + 64) >> 7);
}
static void marble(void *c, int x, int y, int r, unsigned col) {
    // Combine adjacent scanlines of equal width. The outline uses the
    // same integer circle as before, including its one-pixel tolerance.
    int k = 0, start = -r;
    for (int i = -r; i <= 0; ++i) {
        int next = r;
        while (next > 0 && next * next + i * i > r * r + 1) --next;
        if (i == -r || k == next) { k = next; continue; }
        box(c, x - k, y + start, 2 * k + 1, i - start, col);
        box(c, x - k, y - i + 1, 2 * k + 1, i - start, col);
        k = next;
        start = i;
    }
    box(c, x - k, y + start, 2 * k + 1, 1 - 2 * start, col);
}
static void badges(void *c, const Patch &p) {
    // Let the loop be the biggest object on this screen.
    for (int k = 0; k < 2; k++) {
        int f = p.follow[k], x = k ? 420 : 60, cy = 75;
        unsigned col = f ? colours[3 * k] : muted;

        if (f == Locked) {
            box(c, x - 10, cy - 3, 21, 15, col);
            box(c, x - 7, cy - 11, 15, 9, col);
            box(c, x - 4, cy - 8, 9, 5, 0);
            box(c, x - 1, cy + 2, 3, 6, 0);
        } else {
            for (int s = -1; s <= 1; s += 2) {
                int a = x + s * 14, b = cy - s * 8;
                box(c, x - 14, b, 29, 2, col);
                segment(c, a, b, a - s * 5, b - 5, col);
                segment(c, a, b, a - s * 5, b + 5, col);
                box(c, x - s * 14, s < 0 ? cy + 1 : b, 2, 8, col);
            }
            if (!f) {
                segment(c, x - 10, cy + 12, x + 10, cy - 12, 0, 6);
                segment(c, x - 10, cy + 12, x + 10, cy - 12, grey, 2);
            }
        }
    }
}
// A temporary ochre cue keeps the control legible even with both loops
// off. Only the white playhead and grey jump lines report actual playback.
static void dejaCue(void *c, int value) {
    int amount = repeatControl(value);
    if (amount <= 50) {
        int end = 12 + amount * 52 / 50;
        for (int j = 0; j < end; ++j)
            segment(c, 146 + trig(j,16), 75 - trig(j+16,16),
                    146 + trig(j+1,16), 75 - trig(j+17,16), ochre, 3);
        dot(c, 146 + trig(end,16), 75 - trig(end+16,16), ochre);
    } else {
        int h = 6 + (amount - 50) * 12 / 50;
        for (int s = -1; s <= 1; s += 2) {
            int y = 75 + s * h;
            segment(c, 126, 75 - s*h, 158, y, ochre, 3);
            segment(c, 158, y, 170, y, ochre, 3);
            segment(c, 170, y, 164, y - 5, ochre);
            segment(c, 170, y, 164, y + 5, ochre);
        }
    }
}
static int ringAmount(const Patch &p, int src) {
    if (src == 0) return 0;
    if (src == 3 || p.follow[src == 2] != Follow) return 50;
    return repeatControl(pct(p.deja + (p.mod == Repeat ? song().eg.modulation(p) : 0)));
}
static void liveRing(void *c, const Patch &p, int hot, bool moving = false) {
    int src = source(p), n = sizeOfRing(p, src);
    if (!moving) {
        badges(c, p);
        if (hot == 1) dejaCue(c, p.deja);
    }
    // A preset beat has its own length. Keep the playhead on the beat
    // while previewing the separate loop length next to it.
    const bool separateLength = hot == 2 && src == 3;
    if (separateLength && !moving) {
        for (int i = 0; i < 16; ++i)
            box(c, 308 + (i % 8) * 8, 62 + (i / 8) * 15, 5, 11, i < p.length ? grey : dark);
    }
    const bool emphasize = hot == 2 && !separateLength;
    const int amount = ringAmount(p, src);
    const int arc = amount >= 50 ? 64 : 8 + amount * 56 / 50;
    const bool live = wasPlaying && currentSize == n && lastLane == src && pointerIndex >= 0;
    const unsigned edge = OP1F_COLOUR(158, 66, 35), jumpCol = OP1F_COLOUR(151, 157, 163);

    const unsigned quietStep = OP1F_COLOUR(79, 90, 99);
    const int R = 41, cy = 75;
    auto x = [&](int j) { return 240 + trig(shortQuotient(j * 64 + n / 2, n), R); };
    auto y = [&](int j) { return cy - trig(shortQuotient(j * 64 + n / 2, n) + 16, R); };
    // Keep all step positions visible when only part of the loop repeats.
    if (arc < 64 || emphasize)
        for (int j = 0; j < n; ++j)
            marble(c, x(j), y(j), emphasize ? 5 : 3, emphasize ? grey : quietStep);
    int start = live && arc < 64 ? (pointerIndex * 64 + n / 2) / n : 0;
    for (int k = start; k < start + arc; ++k)
        segment(c, 240 + trig(k, R), cy - trig(k + 16, R), 240 + trig(k + 1, R), cy - trig(k + 17, R),
                arc == 64 ? edge : orange, arc == 64 ? 2 : 4);
    if (arc < 64) {
        for (int k = 1; k <= 6; ++k) {
            int j = start + arc + 2 * k;
            marble(c, 240 + trig(j, R + k), cy - trig(j + 16, R + k), k < 4 ? 2 : 1,
                   k < 4 ? grey : muted);
        }
    }
    if (amount > 50 && n > 2) {
        int count = live ? limit(int(jumped), 0, 4) : 1 + (amount - 51) / 14;
        for (int i = 0; i < count; ++i) {
            int step = live ? moves[(jumped - 1 - i) & 3] : 0;
            int a = live ? step >> 4 : ((i * 3 + 1) % n),
                b = live ? step & 15 : (a + 2 + (n - 3) * (i + 1) / 5) % n;
            if (a < n && b < n && a != b)
                segment(c, x(a), y(a), x(b), y(b), i ? OP1F_COLOUR(98, 104, 110) : jumpCol, 1);
        }
    }
    for (int j = 0; j < n; ++j) {
        int px = x(j), py = y(j);
        if (arc < 64 && (live ? j - pointerIndex + (j < pointerIndex ? n : 0) : j) * 64 >= arc * n) continue;
        marble(c, px, py, n > 10 ? 3 : 5, emphasize ? grey : orange);
    }
    if (live) {
        int j = pointerIndex;
        marble(c, x(j), y(j), 7, white);
        marble(c, x(j), y(j), 3, pointerCount & 1 ? orange : 0);
    }
    int span = n >= 10 ? 17 : 9;
    box(c, 240 - span, 63, 2 * span, 24, 0);
    digit(c, 240, 64, n, white, 3);
}

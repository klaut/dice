#pragma once
// Visual pages use the existing patch and clock. All guides are drawn on
// demand, independently of the random stream and playback.
static constexpr unsigned quietLine = OP1F_COLOUR(75, 89, 97);
static void rail(void *c, int x, int y, int n, unsigned col) {
    box(c, x - 43, y, 87, 2, quietLine);
    box(c, x, y - 5, 2, 12, quietLine);
    int end = x + (n - 50) * 84 / 100;
    box(c, end < x ? end : x, y - 1, ab(end - x), 4, col);
    marble(c, end, y, 5, col);
}
static void pulses(void *c, int x, int y, int count, unsigned col, int period = 1) {
    // Draw complete and dotted note divisions over the same time span.
    box(c, x - 46, y + 10, 92, 2, dark);
    // At high rates adjacent pulses already occupy every pixel. Draw
    // that continuous run once, including the last occupied column.
    if (count >= 90 * period) {
        int last = ((count - 1) / period) * period;
        box(c, x - 45, y - 11, 1 + last * 90 / count, 23, col);
        return;
    }
    int w = limit(35 * period / count, 1, 15);
    for (int i = 0; i < count; i += period) {
        int a = x - 45 + (i * 90) / count;
        box(c, a, y - 11, w, 23, col);
    }
}
static void gateShape(void *c, int x, int y, int n, unsigned col) {
    int end = x - 35 + 70 * n / 100;
    box(c, x - 45, y + 13, 91, 2, quietLine);
    box(c, x - 41, y - 13, end - x + 42, 3, col);
    box(c, x - 41, y - 13, 3, 29, col);
    box(c, end, y - 13, 3, 29, col);
}
static void variationShape(void *c, int x, int y, int n, unsigned col) {
    static constexpr int weight[] = {1,-3,4,-1};
    for (int j = 0; j < 4; ++j) {
        int width = 47 + weight[j] * n / 10;
        box(c, x - 44, y - 14 + 9 * j, 88, 4, dark);
        box(c, x - 44, y - 14 + 9 * j, width, 4, col);
    }
}
static void jitterShape(void *c, int jitter) {
    static constexpr int drift[] = {-3, 5, -5, 2, 4};
    for (int j = 0; j < 5; ++j) {
        int x = 263 + j * 18;
        box(c, x, 32, 2, 23, dark);
        int y = 43 + drift[j] * jitter / 45;
        marble(c, x + drift[j] * jitter / 60, y, 3, grey);
    }
}
static void rhythmChoice(void *c, const Patch &p) {
    // A branching choice, a group of ticks, a beat or a rest.
    const int m = p.model;
    if (m == 0 || m == 3) {
        for (int sign = -1; sign <= 1; sign += 2) {
            int x = 420 + sign * 26;
            segment(c, m ? x : 420, 33, x, 50, orange, 3);
            dot(c, x, 50, orange);
        }
        if (!m) dot(c, 420, 33, orange);
    } else if (m == 1) {
        for (int i = 0; i < 3; ++i)
            for (int j = 0; j <= i; ++j)
                box(c, 387 + 28 * i + j * 7, 32, 4, 22, orange);
    } else if (m == 4) {
        for (int i = 0; i < 2; ++i) box(c, 388 + i * 36, 31, 13, 7, orange);
        for (int i = 0; i < 3; ++i) box(c, 388 + i * 24, 46, 9, 7, orange);
    } else if (m == 5) {
        for (int i = 0; i < 5; ++i)
            box(c, 385 + 16 * i, 33, 6, 19, i == 2 ? dark : orange);
    } else {
        for (int i = 0; i < 4; ++i) {
            box(c, 386 + 18 * i, 32, 14, 8, i & 1 ? dark : orange);
            box(c, 386 + 18 * i, 46, 14, 8, i & 1 ? orange : dark);
        }
    }
}
static void rhythmRows(void *c, const Patch &p, unsigned state, bool retained) {
    // Retain real pattern masks and the live ratio pair. Each row is
    // aligned with the matching t gate, including muted destinations.
    const Beat *beat = p.model >= tModes ? &beats[beatBank(p.model) - 1] : nullptr;
    const int n = beat ? beat->steps : 8;
    for (int i = 0; i < 3; ++i) {
        int y = 68 + i * 20;
        if (retained) {
            // t2 always shows the reference pulse. The other rows keep
            // their gate labels and update only the changing marks.
            if (i == 1) continue;
        } else {
            dot(c, 20, y, gates[i] ? ink[i] : dark);
            textAt(c, 34, y - 7, i == 0 ? "t1" : i == 1 ? "t2" : "t3", ink[i]);
        }
        if (p.model == 1 || p.model == 4) {
            static const unsigned char examples[] = {0,1,3,9,16};
            int pair = p.model == 1 ? examples[(ab(p.tBias - 50) * 6) >> 6] : ratioIndex(p.tBias, 8);
            const auto *table = (p.model == 1 ? bursts : ratios) + 5 * pair;
            int side = p.model == 1 && p.tBias < 50 ? 2 - i : i;
            unsigned data = (state - 1) >> (i ? 7 : 0);
            int num = i == 1 ? 1 : state ? 1 + (data & 15) : table[side];
            int den = i == 1 ? 1 : state ? 1 + ((data >> 4) & 7) : table[side + 1];
            if (retained) {
                box(c, 80, y - 5, 339, 11, 0);
                box(c, 419, y - 7, 61, 14, 0);
            }
            box(c, 80, y, 336, 1, dark);
            for (int x = 80; x < 416; x += 84 * den / num)
                box(c, x, y - 5, 4, 11, ink[i]);
            digit(c, 431, y - 7, num, ink[i]);
            textAt(c, 444, y - 7, "/", muted);
            digit(c, 465, y - 7, den, ink[i]);
        } else {
            for (int j = 0; j < n; ++j) {
                int mask = beat ? beatMask(*beat,j,p.tBias) : drums[state * 8 + j];
                bool hit = i == 1 || (mask & (i == 0 ? 1 : 2));
                box(c, 78 + 392 * j / n, y - (i == 1 ? 2 : 5), 392 / n - 6,
                    i == 1 ? 4 : 10, hit ? ink[i] : dark);
            }
        }
    }
}
static void rhythmView(void *c, const Patch &p, int focus) {
    const unsigned state = rhythmState(p, song().eg.rhythm, wasPlaying) >> 11;
    if (p.freeRate) pulses(c, 60, 43, p.freeBpm, blue, 20);
    else pulses(c, 60, 43, 768, blue, ticksPerPulse[p.rate]);
    if (modeHeld) {
        gateShape(c, 180, 45, p.width, ochre);
        variationShape(c, 300, 45, p.variation, grey);
    } else {
        rail(c, 180, 43, p.tBias, ochre);
        jitterShape(c, p.jitter);
    }
    rhythmChoice(c, p);
    if (pegMode(p.model)) {
        // Show the three gates. The two sides lean with t Bias.
        for (int i = 0; i < 3; ++i) {
            int x = 70 + 170 * i;
            marble(c, x - 20, 92, gates[i] ? 6 : 4, gates[i] ? ink[i] : quietLine);
            textAt(c, x - 6, 85, i == 0 ? "t1" : i == 1 ? "t2" : "t3", ink[i]);
        }
        int tilt = p.tBias - 50;
        for (int sign = -1; sign <= 1; sign += 2) {
            int x = 220 + sign * 120;
            int level = 50 + sign * tilt;
            if (p.model == 5) level = level * (25 + ab(tilt)) / 100;
            int reach = level * 92 / 100;
            int left = sign < 0 ? x : x - 54;
            box(c, left, 90, 92, 4, dark);
            box(c, sign < 0 ? left + 92 - reach : left, 90, reach, 4, ochre);
        }
    } else {
        rhythmRows(c, p, state, false);
    }
    rhythmStrip(c, p, focus);
    if (focus) readout(c, RhythmPage, p, focus - 1);
}

// T3 and T4 share the same three gestures. These small diagrams explain the
// controls. Only the thin trace underneath uses values from the live pattern.
static void spreadShape(void *c, int n) {
    int prev = 0;
    const int width = 1 + limit(n, 0, 55) * 24 / 55;
    for (int j = 0; j <= 46; ++j) {
        int x = 14 + 2 * j, offset = ab(j - 23);
        int h = limit(46 - 34 * offset * offset / (width * width), 0, 46);
        if (n > 55) {
            int edges = 46 * offset * offset / (23 * 23);
            h = (h * (100 - n) + edges * (n - 55)) / 45;
        }
        int y = 87 - h;
        if (j) segment(c, x - 2, prev, x, y, blue);
        if (j % 3 == 1 && h > 4) box(c, x, y + 4, 2, h - 4, dark);
        prev = y;
    }
}
static void stepsShape(void *c, int n, bool drum) {
    // Below noon successive values glide. Above noon fewer levels remain.
    if (drum) {
        static const int hits[] = {-5200, 5500, -2100, 2800, -3300, 1300, 4600};
        int level = 0;
        for (int j = 0; j < 7; ++j) {
            level = expressionValue(hits[j], level, n);
            int h = 27 + level * 22 / 6000;
            box(c, 253 + j * 14, 89 - h, 10, h, grey);
        }
    } else if (n <= 50) {
        int slide = (50 - n) * 27 / 50;
        static const int y[] = {85, 42, 73, 48};
        for (int j = 0; j < 3; ++j) {
            int x = 255 + j * 30;
            segment(c, x, y[j], x + slide, y[j+1], grey, 3);
            box(c, x + slide, y[j+1], 31 - slide, 3, grey);
        }
    } else {
        const int count = 9 - pitchLevel(n, 0);
        for (int j = 0; j < count; ++j) {
            int x = 255 + 90 * j / count, y = 85 - 43 * j / (count - 1);
            int end = 255 + 90 * (j+1) / count;
            box(c, x, y, end - x, 3, grey);
            if (j) box(c, x, y, 2, 3 + 43 / (count - 1), grey);
        }
    }
}
static void voiceTrace(void *c, const Patch &p) {
    if (!wasPlaying) return;
    int i = part;
    if (!p.drums() || preview) {
        i = 0;
        while (i < 3 && (!soundingOn(i, p) || !p.out[i].level)) ++i;
    }
    if (i == 3) return;
    int n = limit(countX[i], 0, 8);
    const int span = p.drums() || p.source || p.xRange == 2 ? 6000 : p.xRange ? 3000 : 1200;
    for (int j = 0; j < n; ++j) {
        int v = samples[i][(countX[i] - 1 - j) & 7];
        int x = 410 - j * 54, offset = limit(v * 9 / span, -9, 9);
        if (p.drums()) box(c, x, 110 - offset, 44, 11 + offset, j ? quietLine : white);
        else box(c, x, 108 - offset, 44, 4, j ? quietLine : white);
    }
}
static void xyView(void *c, const Patch &p, bool y, int hot) {
    spreadShape(c, y ? p.ySpread : p.spread);
    rail(c, 180, 66, y ? p.yBias : p.xBias, ochre);
    stepsShape(c, y ? p.ySteps : p.steps, p.drums() && !y);
    if (y) {
        pulses(c, 420, 50, 1 + p.divider, orange);
        center(c, 420, 76, dividers[p.divider], orange, 2);
    } else {
        int radius = 13 + 14 * p.xRange;
        box(c, 420 - radius, 50, radius * 2, 2, orange);
        for (int sign = -1; sign <= 1; sign += 2)
            box(c, 419 + sign * radius, 41, 3, 20, orange);
        center(c, 420, 76, rangeLabel(p), orange, 2);
    }
    if (!y) voiceTrace(c, p);
    xyControls(c, p, y, hot);
}
static void clockShape(void *c, bool free) {
    if (free) {
        // A free-running clock.
        for (int a = 0; a < 64; a += 4)
            segment(c, 60 + trig(a, 21), 57 - trig(a+16, 21),
                    60 + trig(a+4, 21), 57 - trig(a+20, 21), blue);
        segment(c, 60, 57, 60, 43, blue, 3);
        segment(c, 60, 57, 71, 62, blue, 3);
    } else {
        for (int i = 0; i < 4; ++i) {
            box(c, 19 + 22 * i, 44, 16, 26, blue);
            if (i) box(c, 22 + 22 * i, 47, 10, 20, 0);
        }
    }
}
static void timeView(void *c, const Patch &p) {
    clockShape(c, p.freeRate);
    int pos = rangePosition(p.range);
    // Two clock edges move closer together as the divider gets faster.
    // Give each detent its own position, even for neighbouring ratios.
    int span = 5 + rangeCount - 1 - pos;
    box(c, 135, 55, 91, 2, quietLine);
    box(c, 180 - span, 54, span * 2, 4, ochre);
    for (int s = -1; s <= 1; s += 2)
        box(c, 178 + s * span, 42, 5, 28, ochre);
    gateShape(c, 300, 55, p.width, grey);
    variationShape(c, 420, 55, p.variation, orange);
    center(c, 60, 94, p.freeRate ? "Free" : "Field", white, 3);
    center(c, 180, 94, ranges[pos], white, 3);
    digit(c, 300, 94, p.width, white, 3);
    digit(c, 420, 94, p.variation, white, 3);
    strip(c, 0, "Clock", p.freeRate * 100, 0);
    strip(c, 1, "Range", pos * 100 / (rangeCount-1), 0);
    strip(c, 2, "Gate", p.width, 0);
    strip(c, 3, "Variation", p.variation, 0);
}
static void slotShape(void *c, int x, int y, unsigned col) {
    for (int j = 0; j < 8; ++j) {
        int xx = x - 43 + (j % 4) * 23, yy = y - 18 + (j / 4) * 21;
        bool selected = j == slot;
        box(c, xx, yy, 18, 16, selected ? col : dark);
        if (available & (1u << j))
            box(c, xx + 4, yy + 6, 10, 4, selected ? 0 : muted);
    }
}
static void memoryView(void *c, const Patch &p) {
    slotShape(c, 60, 56, blue);
    digit(c, 60, 94, slot + 1, white, 3);
    strip(c, 0, "Memory", (slot + 1) * 100 / 8, 0);
    if (command < Restart) {
        const bool load = command == Select;
        int tip = load ? 36 : 66, dy = load ? 8 : -8;
        box(c, 179, 36, 3, 32, ochre);
        for (int s = -1; s <= 1; s += 2) {
            segment(c, 180, tip, 180 + s*10, tip + dy, ochre, 3);
            box(c, 178 + 26*s, 64, 4, 14, ochre);
        }
        box(c, 152, 75, 56, 3, ochre);
        const bool known = checkedSlots & (1 << slot), usedSlot = available & (1 << slot);
        outline(c, 283, 40, 34, 34, quietLine);
        if (known && usedSlot) {
            segment(c, 290, 56, 297, 64, grey, 3);
            segment(c, 297, 64, 311, 48, grey, 3);
        }
        center(c, 300, 94, !known ? "..." : usedSlot ? "Saved" : "Empty", muted, 3);
        center(c, 300, 132, "Slot", muted, 2);
    } else {
        if (command == Restart) {
            box(c, 156, 39, 4, 35, ochre);
            for (int j = 0; j < 18; ++j)
                box(c, 166 + j * 2, 56 - j, 2, 2*j + 2, ochre);
        } else {
            outline(c, 159, 35, 42, 42, ochre);
            for (int j = -1; j <= 1; ++j) dot(c, 180 + 10*j, 56 - 10*j, ochre);
        }
        center(c, 278, 47, "t", group & 1 ? grey : dark, 3);
        center(c, 322, 47, "X", group & 2 ? grey : dark, 3);
        const char *name = group == 2 && p.drums() ? "Hits" : scopeName();
        center(c, 300, 94, name, white, 3);
        strip(c, 2, "Reset", (group-1)*50, 0);
    }
    center(c, 180, 94, commands[command], white, command == Restart ? 2 : 3);
    strip(c, 1, "Action", command * 100 / 3, 0);
    // Orange is a pushbutton. It never acts like a rotary control.
    for (int j = 0; j < 64; j += 4)
        segment(c, 420 + trig(j,21), 56 - trig(j+16,21),
                420 + trig(j+4,21), 56 - trig(j+20,21), orange);
    icon(c, 412, 48, Push, orange);
    center(c, 420, 94, "Click", orange, 3);
    center(c, 420, 132, "Apply", orange, 2);
}
static void partShape(void *c, int x, int y) {
    for (int j = 0; j < 3; ++j)
        box(c, x - 32, y - 16 + 13 * j, 64, 7, part == j ? blue : dark);
}
static void keysShape(void *c, int x, int y, unsigned col) {
    for (int j = 0; j < 7; ++j) {
        box(c, x - 42 + 12 * j, y - 15, 10, 31, col);
        if (j != 0 && j != 3) box(c, x - 46 + j * 12, y - 15, 6, 18, 0);
    }
}
static void inputView(void *c, const Patch &p) {
    if (p.drums()) partShape(c, 60, 56);
    else if (p.source) keysShape(c, 60, 56, blue);
    else {
        outline(c, 40, 36, 40, 40, blue);
        for (int y = 46; y <= 66; y += 20)
            for (int x = 50; x <= 70; x += 20) dot(c, x, y, blue);
        dot(c, 60, 56, blue);
    }
    // Left to right: X1, X2, X3. Arrows show which parts mirror a turn.
    for (int j = 0; j < 3; ++j) {
        int dir = p.mode == 0 ? 1 : p.mode == 1 ? (j == 1 ? 1 : -1) : j - 1;
        int x = 152 + j * 28;
        if (!dir) box(c, x - 8, 55, 17, 3, ochre);
        else {
            box(c, x - 1, 39, 3, 35, ochre);
            for (int s = -1; s <= 1; s += 2)
                segment(c, x, 56 - 17 * dir, x + s * 8, 56 - 9 * dir, ochre, 3);
        }
    }
    if (p.xClock >= 4) {
        pulses(c, 300, 56, 2 << (p.xClock-4), grey);
    } else {
        for (int j = 0; j < 3; ++j) {
            int y = 41 + j * 15;
            dot(c, 268, y, p.xClock == 0 || p.xClock == j+1 ? grey : dark);
            segment(c, 275, p.xClock ? 41 + (p.xClock - 1)*15 : y, 323, y, grey);
            box(c, 326, y - 3, 7, 7, grey);
        }
    }
    for (int j = 0; j < 16; ++j)
        box(c, 378 + (j % 8) * 11, 41 + (j / 8) * 18, 8, 13,
            p.extended || j < 8 || j % 2 ? orange : dark);
    const char *sourceName = p.drums() ? partNames[part] : p.source ? "Keys" : "Random";
    center(c, 60, 94, sourceName, white, 3);
    center(c, 180, 94, modes[p.mode], white, length(modes[p.mode]) > 6 ? 2 : 3);
    center(c, 300, 94, clocks[p.xClock], white, p.xClock == 0 ? 2 : 3);
    center(c, 420, 94, p.extended ? "1-16" : "Original", white, p.extended ? 3 : 2);
    strip(c, 0, p.drums() ? "Part" : "Source", p.drums() ? part * 50 : p.source * 100, 0);
    strip(c, 1, "X mode", p.mode * 50, 0);
    strip(c, 2, "X clock", p.xClock * 100 / 7, 0);
    strip(c, 3, "Lengths", p.extended * 100, 0);
}

static void routeView(void *c, const Patch &p, bool retained, unsigned side) {
    // Remember what was visible on each row. A busy gate must still be
    // restored if a different row or an unrelated control changes.
    static unsigned rows[2][3];
    for (int i = 0; i < 3; ++i) {
        const Route &r = p.out[i];
        const bool selected = i == part, pad = p.drums() || r.sound >= Kit1;
        const bool audible = soundingOn(i,p) && r.level;
        const int y = 32 + i * 32;
        const bool pair = p.drums() && r.expression() == AltPad;
        const int first = assignPad && selected && pendingA >= 0 ? pendingA : r.pad;
        // 5 bits each for sound, pad and octave/second pad, 7 for level.
        const unsigned key = unsigned(r.sound) | (unsigned(first) << 5) |
            (unsigned(r.octave + 4) << 10) | (unsigned(r.level) << 15) |
            (unsigned(selected) << 22) | (unsigned(audible) << 23) |
            (unsigned(preview && audible) << 24) |
            (unsigned(selected && assignPad) << 25) | (unsigned(selected && assignPad && assignB) << 26);
        const unsigned last = rows[side][i];
        rows[side][i] = key;
        if (retained && last == key) {
            box(c, 15, y + 18, 58, 3, audible && gates[i] ? blue : selected ? dark : 0);
            continue;
        }
        if (retained && !selected) box(c, 5, y - 5, 470, 30, 0);
        if (selected) {
            box(c, 5, y - 5, 470, 30, dark);
            box(c, 5, y - 5, 4, 30, blue);
        }
        textAt(c, 14, y, routePairs[i], selected ? blue : muted);
        textAt(c, 84, y, partNames[i], audible || selected ? white : muted);
        if (audible && gates[i]) box(c, 15, y + 18, 58, 3, blue);
        const int action = p.drums() ? r.expression() : r.sound;
        center(c, 215, y, p.drums() ? exprNames[action] : sounds[action],
               selected ? ochre : audible ? white : muted, 2);
        if (selected) {
            // One segment per X action or destination slot.
            int n = p.drums() ? 4 : action < Synth1 ? 2 : 8;
            int active = p.drums() || action < Synth1 ? action :
                         action >= Kit1 ? action - Kit1 : action - Synth1;
            for (int j = 0; j < n; ++j)
                box(c, 175 + j * 80 / n, y + 18, 80 / n - 3, 3, j == active ? ochre : quietLine);
        }
        if (pair) {
            digit(c, 296, y, first + 1, selected && assignPad && !assignB ? ochre : grey);
            textAt(c, 313, y, "/", muted);
            digit(c, 341, y, r.padB()+1, selected && assignPad && assignB ? ochre : grey);
        } else if (pad) {
            digit(c, 318, y, r.pad + 1, selected && assignPad ? ochre : grey);
        } else if (selected || r.sound) {
            textAt(c, 279, y, "oct", muted);
            digit(c, 342, y, r.octave, grey, 2, true);
        }
        if (selected && !pad) {
            box(c, 282, y + 18, 71, 3, quietLine);
            int pos = (r.octave + 4) * 66 / 8;
            box(c, 282 + pos, y + 16, 5, 7, grey);
        }
        if (preview && audible) icon(c, 369, y - 1, Speaker, ochre);
        digit(c, 432, y, r.level, selected ? orange : audible ? white : muted);
        box(c, 393, y+18, 74, 3, quietLine);
        box(c, 393, y+18, r.level * 74 / 100, 3, selected ? orange : muted);
    }
    const Route &r = p.out[part];
    const bool pad = p.drums() || r.sound >= Kit1;
    // The selected row already contains all four position indicators.
    // Only the third label depends on the selected row.
    if (!retained) {
        center(c, 60, 133, "Part", blue, 2);
        center(c, 205, 133, p.drums() ? "X action" : "Sound", ochre, 2);
        center(c, 430, 133, "Level", orange, 2);
    }
    center(c, 318, 133, p.drums() ? padLabel(r)
                                  : pad ? "Key" : "Octave", grey, 2);
}

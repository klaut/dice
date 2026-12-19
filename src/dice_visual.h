#pragma once
// Included inside namespace dice. Use the two existing Picture records.
// The pack stores no pixel buffers. A high bit separates the two designs.
static constexpr unsigned visualBit = 1u << 29;
static short samples[3][8];
static unsigned countX[3];
static unsigned lastEpoch = ~0u;
static void segment(void *c, int x, int y, int a, int b, unsigned col, int w = 2) {
    op1f_paint_line(c, x, y, a, b, w, col);
}
#include "dice_ring.h"
static void bars(void *c, int i, const char *name, int percent, int hot, const char *str = nullptr,
                 int num = 0) {
    strip(c, i, name, pct(percent), hot + 1);
    if (hot == i) {
        char s[10];
        if (!str) {
            number(s, num);
            str = s;
        }
        center(c, 60 + 120 * i, 128, str, colours[i], length(str) <= 6 ? 3 : 2);
    }
}
static __attribute__((noinline)) void loopBars(void *c, const Patch &p, int focus) {
    if (focus != 2) center(c, 180, 132, "Deja vu", ochre, 2);
    const bool off = p.follow[0] == Fresh && p.follow[1] == Fresh;
    stripBar(c, 180, p.deja, off ? OP1F_COLOUR(128, 96, 48) : ochre);
    if (focus != 3) center(c, 300, 132, "Length", grey, 2);
    stripBar(c, 300, (p.length * 100) >> 4, off ? OP1F_COLOUR(112, 116, 120) : grey);
}
static const char *rangeLabel(const Patch &p) {
    static const char *const spans[] = {"2", "5", "10", "Low", "Mid", "High"};
    return spans[p.xRange + (p.drums() ? 3 : 0)];
}
static void xyControls(void *c, const Patch &p, bool y, int hot) {
    const int vals[] = {y ? p.ySpread : p.spread, y ? p.yBias : p.xBias, y ? p.ySteps : p.steps};
    const char *tags[] = {"Spread", "Bias", "Steps"};
    for (int i = 0; i < 3; ++i)
        bars(c, i, tags[i], vals[i], hot, nullptr, vals[i]);
    strip(c, 3, y ? "Y rate" : p.drums() ? "Range" : "Octaves",
          y ? (p.divider + 1) * 100 / 12 : (p.xRange + 1) * 100 / 3, 0);
}
#include "dice_controls.h"
static void shortcuts(void *c, const Patch &p, int hot) {
    const Route &r = p.out[part];
    char value[4][12];
    number(value[0], p.drums() ? part + 1 : p.scale + 1);
    number(value[1], slot + 1);
    format(value[2], p.drums() ? r.pad + 1 : p.transpose, !p.drums());
    number(value[3], r.padB() + 1);
    const char *labels[4] = {p.drums() ? "Part" : "Scale", "Load", p.drums() ? "Pad A" : "Transpose",
                             p.drums() ? "Pad B" : "Tool"};
    // Keep the four shifted T destinations visible under the shortcuts.
    slotShape(c, 180, 51, ochre);
    if (p.drums()) {
        partShape(c, 60, 51);
        for (int j = 0; j < 2; ++j) {
            int pad = j ? r.padB() : r.pad;
            for (int n = 0; n < 24; ++n)
                box(c, 254 + j*120 + (n%12)*8, 38 + n/12*17, 6, 13,
                    n == pad ? colours[j+2] : dark);
        }
    } else {
        unsigned mask = keyMask(p.tuning);
        for (int n = 0; n < 12; ++n)
            box(c, 14 + n*8, 39, 6, 24, mask & (1u<<n) ? blue : dark);
        rail(c, 300, 51, (p.transpose+24)*100/48, grey);
        if (scaleAction) keysShape(c, 420, 51, orange);
        else {
            segment(c, 404, 65, 432, 37, orange, 7);
            box(c, 400, 68, 42, 3, orange);
        }
    }
    for (int i = 0; i < 4; i++) {
        const char *word = i == 3 && !p.drums() ? (scaleAction ? "Learn" : "Edit")
                           : i == 0 && p.drums() ? origins[part + 1] : value[i];
        center(c, 60 + 120*i, 91, word, i == hot ? colours[i] : white, 3);
        center(c, 60 + 120*i, 132, labels[i], colours[i], 2);
    }
}
static void altPage(void *c, const Op1fFrame &f, int v, const Patch &p, int hot, bool sameRoute) {
    if (editing()) return;
    if (f.shift) {
        shortcuts(c, p, hot);
        return;
    }
    if (v == RhythmPage) {
        rhythmView(c, p, turnFocus(&f, v));
        return;
    }
    if (v == LoopPage) liveRing(c, p, hot);
    if (v == NotesPage || v == MotionPage)
        xyView(c, p, v == MotionPage, hot);
    if (v == TimingPage) timeView(c, p);
    if (v == MemoryPage) memoryView(c, p);
    if (v == InputPage) inputView(c, p);
    if (v == RoutePage) routeView(c, p, sameRoute, op1f_frame_picture(&f) & 1);
    if (v == ScalePage || v == SendPage) {
        if (linkQuestion >= 0) return;

        for (int k = 0; k < 4; ++k) {
            char buf[12];
            const char *val = nullptr;
            const char *labels[2][4] = {{"Scale", "Group", "Transpose", "Tool"},
                                        {"Source", "Target", "Depth", "Y rate"}};
            int pos = 0;
            if (v == SendPage) {
                if (k == 0) {
                    val = origins[p.modSource];
                    pos = 100 * p.modSource / 3;
                }
                if (k == 1) {
                    val = modNames[p.mod];
                    pos = 100 * p.mod / (ModCount - 1);
                }
                if (k == 2) {
                    format(buf, p.depth, true);
                    pos = (100 + p.depth) / 2;
                }
                if (k == 3) {
                    val = dividers[p.divider];
                    pos = (p.divider + 1) * 100 / 12;
                }
            } else {
                if (k == 0) {
                    number(buf, p.scale + 1);
                    pos = (p.scale + 1) * 100 / (builtins + used);
                }
                if (k == 1) {
                    val = p.scale < factoryCount ? "Common"
                          : p.scale < builtins   ? "Marbles"
                                                 : "Custom";
                    pos = p.scale < factoryCount ? 0 : p.scale < builtins ? 50 : 100;
                }
                if (k == 2) {
                    format(buf, p.transpose, true);
                    pos = (p.transpose + 24) * 100 / 48;
                }
                if (k == 3) {
                    val = scaleAction ? "Learn" : "Edit";
                    pos = 100 * scaleAction;
                }
            }
            if (!val) val = buf;
            if (v != SendPage || k >= 2)
                center(c, 60 + 120 * k, 97, val, white, length(val) > 6 ? 2 : 3);
            const char *name =
                v == SendPage && k == 2 && p.mod == CurrentPitch ? "Cents" : labels[v == SendPage][k];
            strip(c, k, name, pos, 0);
        }
        return;
    }
}

// Clear the ink left by the last page, including temporary values. Most
// pages have empty space between their header, diagrams and labels. On
// Routing the selected row is opaque and will cover the previous picture.
static void erasePanel(void *c, unsigned old, int previous, unsigned oldFocus, bool route) {
    if (!(old & visualBit)) {
        box(c, 0, 0, 480, 170, 0);
        return;
    }
    const int v = old & 15;
    const bool shifted = old & 16;
    const int row = 27 + 32 * part;
    auto erase = [&](int x, int y, int w, int h) {
        if (!route || y >= row + 30 || y + h <= row) {
            box(c, x, y, w, h, 0);
            return;
        }
        // The new row runs from x=5 to 474 inclusive.
        box(c, x, y, w, row - y, 0);
        box(c, x, row + 30, w, y + h - row - 30, 0);
        if (x < 5) box(c, x, y, 5 - x, h, 0);
        if (x + w > 475) box(c, 475, y, x + w - 475, h, 0);
    };
    box(c, 8, 6, 464, 18, 0);
    if (shifted) {
        erase(10, 32, 460, 41);
        for (int i = 0; i < 4; ++i)
            erase(14 + 120 * i, 91, 92, 21);
        box(c, 0, 132, 480, 14, 0);
        return;
    }
    if (v == RhythmPage) {
        erase(10, 28, 460, 33);
        if (pegMode(previous)) erase(40, 82, 394, 20);
        else erase(14, 61, 462, 54);
    } else if (v == LoopPage) {
        erase(191, 26, 99, 99);
        erase(44, 59, 33, 33);
        erase(404, 59, 33, 33);
        if (oldFocus == 2) erase(121, 50, 54, 51);
        if (oldFocus == 3) erase(308, 62, 61, 26);
    } else if (v == TimingPage || v == MemoryPage || v == InputPage) {
        erase(8, 30, 464, 54);
        erase(0, 94, 480, 21);
    } else if (v == RoutePage) {
        erase(5, 27, 470, 94);
        box(c, 0, 133, 480, 14, 0);
        return;
    } else if (v == NotesPage || v == MotionPage) {
        erase(8, 34, 464, 60);
        erase(15, 99, 450, 23);
    } else {
        erase(0, 25, 480, 101);
    }
    if (!oldFocus && v <= MotionPage) box(c, 0, 132, 480, 14, 0);
    else box(c, 0, 126, 480, 23, 0);
    box(c, 0, 156, 480, 3, 0);
}
// Use the base's retained picture. Only the little moving areas need to
// change between turns. Confirmations and tools share Classic's redraw path.
static __attribute__((noinline)) void paintVisual(const Op1fFrame *f, Picture &old, bool held,
                                                  unsigned gen, int view, const Patch &p,
                                                  int status, int delta) {
    const bool shift = f->shift != 0;
    const bool playing = wasPlaying;
    const unsigned focus = shift ? 0 : turnFocus(f, view);
    const unsigned ui = visualBit | unsigned(view) | (unsigned(shift) << 4) |
        (unsigned(p.drums()) << 5) | (unsigned(playing) << 6) | (unsigned(latch) << 7) |
        (unsigned(preview) << 8) | (unsigned(job) << 12) | (unsigned(hasLink()) << 16) |
        (unsigned(modeHeld) << 17) | (unsigned(adjusted) << 18) | (unsigned(heldButtons) << 19) |
        (unsigned(holdReady(0)) << 24) | (unsigned(holdReady(3)) << 25);
    const unsigned flags = (warningFrames ? warning : 0) | (unsigned(message) << 4) |
        (unsigned(damaged) << 12) | (unsigned(assignPad) << 13) | (unsigned(used) << 14) |
        (unsigned(assignB) << 20) | (unsigned(status) << 21);
    // Checking another empty slot in the background changes no pixels.
    unsigned bank = shift || view == MemoryPage ? available | (unsigned(slot) << 16) : 0;
    if (!shift && view == MemoryPage && command < Restart)
        bank |= (checkedSlots & (1u << slot)) << 8;
    unsigned progress = focus << 26;
    int change = 0;
    if (shift) {
        // The shortcuts do not change when a T key changes the underlying
        // page. Reuse the current picture unless a displayed control moved.
        const auto &r = p.out[part];
        progress = p.drums() ? unsigned(part | (r.pad << 2) | (r.padB() << 7))
                             : keyMask(p.tuning) | (unsigned(p.transpose + 24) << 12) |
                                   (unsigned(scaleAction) << 18);
        change = p.scale;
    } else {
        switch (view) {
        case RhythmPage:
            progress |= rhythmState(p, song().eg.rhythm, playing);
            change = p.model;
            break;
        case LoopPage:
            progress |= p.follow[0] | (p.follow[1] << 2);
            // With Y or X routed to Repeat the arc can change between
            // pulses. Track it without repainting the labels or switches.
            if (p.mod == Repeat && p.depth) {
                int amount = ringAmount(p, source(p));
                // During Shuffle only observed jumps are drawn. A change
                // in depth above the centre cannot move a jump in progress.
                if (playing && pointerIndex >= 0 && amount > 50) amount = 51;
                progress |= unsigned(amount) << 4;
            }
            change = int(pointerCount);
            break;
        case NotesPage:
            change = int(sampleVersion);
            break;
        case MotionPage:
            // Cache the pixel so sub-pixel changes during a glide do no work.
            change = playing ? 240 + limit(song().eg.volt[3].value, -6000, 6000) * 216 / 6000 : 0;
            break;
        case RoutePage:
            for (int i = 0; i < 3; ++i)
                if (gates[i]) progress |= 1u << i;
            break;
        case SendPage: change = delta; break;
        }
    }
    void *c = f->canvas;
    bool full = !held || old.generation != gen || old.ui != ui || old.flags != flags ||
                old.bank != bank || old.live != liveSlot || (old.progress >> 26) != focus;
    if (!full && old.progress == progress && old.change == change) return;
    // A shortcut can change while both retained frames still show Shift.
    if (shift) full = true;
    const unsigned dirty = progress ^ old.progress;
    if (!full && view == RhythmPage && old.change != change) full = true;
    if (!full && view == LoopPage && (dirty & 15)) full = true;
    const unsigned prior = old.ui;
    const bool sameRoute = held && !shift && view == RoutePage &&
                           (prior & (visualBit | 63)) == (ui & (visualBit | 63));
    const bool keepShortcuts = shift && held &&
        (prior & (visualBit | 48)) == (ui & (visualBit | 48)) &&
        old.progress == progress && old.change == change && old.bank == bank;
    const int previous = old.change;
    const unsigned oldFocus = old.progress >> 26;
    old = {gen, ui, flags, bank, progress, liveSlot, change};
    if (!full) {
        if (view == RhythmPage) {
            // Bits 11..25 are the pattern. The six high bits hold focus.
            if (dirty >> 11) rhythmRows(c, p, (progress >> 11) & 32767, true);
            const bool peg = pegMode(p.model);
            for (int i = 0; i < 3; ++i) {
                if (!(dirty & (256u << i))) continue;
                bool on = (progress & (256u << i)) != 0;
                if (peg) {
                    box(c, 43 + 170 * i, 85, 14, 14, 0);
                    marble(c, 50 + 170 * i, 92, on ? 6 : 4, on ? ink[i] : quietLine);
                } else dot(c, 20, 68 + 20 * i, on ? ink[i] : dark);
            }
            return;
        }
        if (view == LoopPage) {
            box(c, 191, 26, 99, 99, 0);
            liveRing(c, p, int(focus) - 1, true);
            return;
        }
        if (view == MotionPage) {
            // Restore just the track beneath the old marker. The right edge
            // of the rail ends at 459, one pixel inside the marker at +6000.
            box(c, previous - 4, 107, 9, 9, 0);
            box(c, previous - 4, 110, previous == 456 ? 8 : 9, 2, dark);
            marble(c, change, 111, 4, white);
            return;
        }
        if (view == NotesPage) {
            box(c, 32, 99, 422, 22, 0);
            voiceTrace(c, p);
            return;
        }
        if (view == RoutePage) {
            for (int i = 0; i < 3; ++i) {
                if (!(dirty & (1u << i))) continue;
                bool on = (progress & (1u << i)) && soundingOn(i, p) && p.out[i].level;
                box(c, 15, 50 + 32 * i, 58, 3, on ? blue : i == part ? dark : 0);
            }
            return;
        }
        if (view == SendPage) {
            box(c, 0, 53, 480, 27, 0);
            middle(c, p, view, status, delta);
            return;
        }
    }
    if (keepShortcuts || sameRoute) {
        box(c, 8, 6, 464, 18, 0);
        if (sameRoute) box(c, 273, 133, 90, 14, 0);
    } else if (held) {
        erasePanel(c, prior, previous, oldFocus, !shift && view == RoutePage);
    }
    head(c, view, p, shift, focus);
    if (keepShortcuts) return;
    if (!shift) {
        if (view == LoopPage) {
            strip(c, 0, "t Rhythm", p.follow[0] * 50, focus);
            loopBars(c, p, focus);
            strip(c, 3, p.drums() ? "X Hits" : "X Melody", p.follow[1] * 50, focus);
            if (focus) readout(c, view, p, focus - 1);
        } else if (view == ScalePage) scaleList(c, p);
        else if (view == SendPage) middle(c, p, view, status, delta);
    }
    altPage(c, *f, view, p, int(focus) - 1, sameRoute);
    if (view == MotionPage && !shift && playing) {
        box(c, 20, 110, 440, 2, dark);
        marble(c, change, 111, 4, white);
    }
}

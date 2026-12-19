#pragma once
// Included inside namespace dice. Use the two existing Picture records.
// The pack stores no pixel buffers. A high bit separates the two designs.
static constexpr unsigned visualBit = 1u << 29;
static bool visual;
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
        center(c, 60 + 120*i, 80, word, i == hot ? colours[i] : white, 3);
        center(c, 60 + 120*i, 112, labels[i], colours[i], 2);
    }
    tabs(c, -1, true);
}
static void altPage(void *c, const Op1fFrame &f, int v, const Patch &p, int hot) {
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
    if (v == NotesPage || v == MotionPage) {
        box(c, 0, 0, 35, 26, 0);
        textAt(c, 7, 8, v == NotesPage ? "T3" : "T4", grey);
        if (v == NotesPage && p.drums() && !warningFrames && !job && !preview && !message) {
            box(c, 35, 0, 378, 25, 0);
            for (int i = 0; i < 3; ++i) {
                const auto &r = p.out[i];
                int x = 48 + i * 125;
                textAt(c, x, 8, origins[i+1], ink[i]);
                textAt(c, x+30, 8, !r.level ? "Mute" :
                       r.expression() == AltPad ? "A/B" : exprNames[r.expression()], white);
            }
        }
        xyView(c, p, v == MotionPage, hot);
    }
    if (v == TimingPage) timeView(c, p);
    if (v == MemoryPage) memoryView(c, p);
    if (v == InputPage) inputView(c, p);
    if (v == RoutePage) routeView(c, p);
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
    const unsigned bank = shift || view == MemoryPage ?
        available | (unsigned(checkedSlots) << 8) | (unsigned(slot) << 16) : 0;
    unsigned progress = focus << 26;
    int change = 0;
    if (!shift) {
        switch (view) {
        case RhythmPage:
            progress |= rhythmState(p, song().eg.rhythm, playing);
            change = p.model;
            break;
        case LoopPage:
            progress |= p.follow[0] | (p.follow[1] << 2);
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
    const unsigned dirty = progress ^ old.progress;
    if (!full && view == RhythmPage && ((dirty >> 11) || old.change != change)) full = true;
    if (!full && view == LoopPage && dirty) full = true;
    const int previous = old.change;
    old = {gen, ui, flags, bank, progress, liveSlot, change};
    if (!full) {
        if (view == RhythmPage) {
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
            box(c, 185, 25, 111, 100, 0);
            liveRing(c, p, int(focus) - 1);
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
    if (held) box(c, 0, 0, 480, 170, 0);
    head(c, view, p, shift, focus);
    if (!shift) {
        if (view == LoopPage) {
            strip(c, 0, "t Rhythm", p.follow[0] * 50, focus);
            strip(c, 1, "Deja vu", p.deja, focus);
            strip(c, 2, "Length", (p.length * 100) >> 4, focus);
            strip(c, 3, p.drums() ? "X Hits" : "X Melody", p.follow[1] * 50, focus);
            if (focus) readout(c, view, p, focus - 1);
        } else if (view == ScalePage) scaleList(c, p);
        else if (view == SendPage) middle(c, p, view, status, delta);
    }
    altPage(c, *f, view, p, int(focus) - 1);
    if (view == MotionPage && !shift && playing) {
        box(c, 20, 110, 440, 2, dark);
        marble(c, change, 111, 4, white);
    }
}

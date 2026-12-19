#pragma once
// Open Field provides 480 x 224 pixels. Classic uses the original upper panel.
namespace dice {
static constexpr unsigned blue = OP1F_COLOUR(102, 190, 245), ochre = OP1F_COLOUR(244, 180, 82),
                          grey = OP1F_COLOUR(209, 215, 220), orange = OP1F_COLOUR(255, 105, 72),
                          white = 0xffff, muted = OP1F_COLOUR(164, 174, 183),
                          dark = OP1F_COLOUR(39, 45, 50);
static const unsigned colours[] = {blue, ochre, grey, orange};
static const unsigned ink[] = {blue, grey, ochre};
static const char *const notes[] = {"C",  "C#", "D",  "D#", "E",  "F",
                                    "F#", "G",  "G#", "A",  "A#", "B"};
static const char *const titles[] = {"Rhythm", "Loop",  "Melody",  "Motion", "Timing",
                                     "Memory", "Input", "Routing", "Scales", "Edit",
                                     "Learn",  "Send"};
static const char *const models[] = {"coin toss", "bursts", "drums", "separate", "ratios", "rests"};
static const char *const beatNames[] = {"Beat off", "Backbeat", "Offbeat", "Tresillo", "Five", "Seven"};
static_assert(sizeof(beatNames) / sizeof(*beatNames) == beatCount + 1, "Missing beat name");
static const char *const modes[] = {"together", "mirror", "tilt"};
static const char *const resetScope[] = {"", "rhythm", "notes", "both"};
static const char *const rates[] = {"1/1",  "1/2.", "1/2",  "1/4.", "1/4",
                                    "1/4T", "1/8",  "1/8T", "1/16"};

static const char *const ranges[] = {
    "/64", "/48", "/32", "/24", "/16", "/15", "/14", "/13", "/12", "/11",
    "/10", "/9", "/8", "/7", "/6", "/5", "/4", "/3", "/2.3", "/2",
    "4:7", "3:5", "2:3", "3:4", "4:5", "7:8", "x1", "8:7", "5:4", "4:3",
    "3:2", "5:3", "7:4", "x2", "x2.3", "5:2", "x3", "7:2", "x4"
};
static_assert(sizeof(ranges) / sizeof(*ranges) == rangeCount, "Every range needs a label");
static const char *const dividers[] = {"/64", "/48", "/32", "/24", "/16", "/12",
                                       "/8",  "/6",  "/4",  "/3",  "/2",  "/1"};
static const char *const locks[] = {"Off", "On", "Locked"};
static const char *const commands[] = {"load", "save", "restart", "new"};
static const char *const modNames[] = {
    "none",  "velocity", "gate",  "spread", "t bias", "X bias", "jitter", "rate", "deja vu",
    "steps", "pitch",    "ochre", "grey",   "orange", "blue",   "ochre",  "grey", "orange"};
static_assert(sizeof(modNames) / sizeof(*modNames) == ModCount, "Every Send needs a label");
static const char *const soundTargets[] = {"pitch",   "synth ochre", "synth grey", "synth orange",
                                           "fx blue", "fx ochre",    "fx grey",    "fx orange"};
static const char *const exprNames[] = {"Fixed", "Accent", "Tune", "Alt pad"};
static const char *const drumTargets[] = {"none", "velocity", "gate", "spread", "t bias",
    "X bias", "jitter", "rate", "deja vu", "steps", "fx blue", "fx ochre", "fx grey", "fx orange"};
static const char *scopeName() { return instrument && group == 2 ? "expression" : resetScope[group]; }
static const char *const origins[] = {"Y", "X1", "X2", "X3"};
static const char *const groups[] = {"t1 main", "t2 pulse", "t3 answer"};
static const char *const routePairs[] = {"t1/X1", "t2/X2", "t3/X3"};
static const char *const partNames[] = {"Main", "Pulse", "Answer"};
static const char *const clocks[] = {"per part", "all t1", "all t2", "all t3",
                                     "1/4",      "1/8",    "1/16",   "1/32"};
static const char *const sounds[] = {"mute",    "current", "synth 1", "synth 2", "synth 3",
                                     "synth 4", "synth 5", "synth 6", "synth 7", "synth 8",
                                     "kit 1",   "kit 2",   "kit 3",   "kit 4",   "kit 5",
                                     "kit 6",   "kit 7",   "kit 8"};
static const char *const messages[] = {"",
                                       "Pick a note",
                                       "Play two notes",
                                       "Read failed",
                                       "Save failed",
                                       "Cannot load",
                                       "Empty memory",
                                       "Saved",
                                       "Loaded",
                                       "Replaced",
                                       "Bank full",
                                       "Scale error",
                                       "Cancelled",
                                       "Exit disk mode",
                                       "Link failed",
                                       "From start",
                                       "New choices"};
static_assert(sizeof(messages) / sizeof(*messages) == NewChoices + 1, "Every notice needs a label");
static const char *const alerts[] = {"",           "Sound busy",  "Slow down",    "High load",
                                     "Low memory", "Slot in use", "Answer rests", "Main only"};
static const char *const auditions[] = {"", "Main", "Answer", "Main + A", "Pulse"};
static const char *const activeMode[] = {"regular", "inverse", "centre"};
static const char *pc(int n) {
    while (n >= 12)
        n -= 12;
    return notes[limit(n, 0, 11)];
}
static void textAt(void *c, int x, int y, const char *s, unsigned col = white, int size = 2) {
    op1f_paint_text(c, x, y, s, col, size);
}
static void box(void *c, int x, int y, int w, int h, unsigned col) {
    if (w > 0 && h > 0)
        op1f_paint_box(c, x, y, w, h, col);
}
static void line(void *c, int x, int y, int end, int bottom, unsigned colour) {
    // These strokes are at most 48 pixels. Use addition for negative
    // Bresenham errors, and paint horizontal segments in one SDK call.
    if (y == bottom) {
        box(c, x < end ? x : end, y, ab(end - x) + 2, 2, colour);
        return;
    }
    int dx = ab(end - x), dy = -ab(bottom - y), sx = x < end ? 1 : -1, sy = y < bottom ? 1 : -1,
        err = dx + dy;
    for (;;) {
        box(c, x, y, 2, 2, colour);
        if (x == end && y == bottom)
            break;
        int e = err + err;
        if (e >= dy) {
            err += dy;
            x += sx;
        }
        if (e <= dx) {
            err += dx;
            y += sy;
        }
    }
}
static int length(const char *s) {
    int n = 0;
    while (s[n])
        ++n;
    return n;
}
static void format(char *buf, int n, bool sign) {
    if (sign && n > 0)
        *buf++ = '+';
    number(buf, n);
}
static void digit(void *c, int x, int y, int n, unsigned col = white, int size = 2,
                  bool sign = false) {
    char str[12];
    format(str, n, sign);
    center(c, x, y, str, col, size);
}
static void outline(void *c, int x, int y, int w, int h, unsigned col) {
    box(c, x, y, w, 2, col);
    box(c, x, y + h - 2, w, 2, col);
    box(c, x, y, 2, h, col);
    box(c, x + w - 2, y, 2, h, col);
}
// These small line drawings use the same two-pixel strokes as the labels.
// No bitmap resources, full-screen images or offscreen drawing buffers.
enum Icon { Push, Speaker, Lock, Chain, NoChain, Arrow, Keys, DiceMark, Tick };
static void icon(void *c, int x, int y, Icon shape, unsigned col) {
    switch (shape) {
    case Push:
        box(c, x + 3, y, 8, 2, col);
        box(c, x + 6, y + 2, 2, 6, col);
        line(c, x + 2, y + 5, x + 7, y + 10, col);
        line(c, x + 7, y + 10, x + 12, y + 5, col);
        box(c, x, y + 13, 15, 2, col);
        break;
    case Speaker:
        box(c, x, y + 5, 5, 7, col);
        for (int a = 0; a < 5; ++a)
            box(c, x + 5 + a, y + 5 - a, 1, 7 + 2 * a, col);
        line(c, x + 13, y + 4, x + 16, y + 8, col);
        line(c, x + 16, y + 8, x + 13, y + 12, col);
        break;
    case Lock:
        outline(c, x + 4, y, 10, 10, col);
        box(c, x + 1, y + 6, 16, 10, col);
        box(c, x + 8, y + 9, 2, 4, 0);
        break;
    case Chain:
    case NoChain:
        outline(c, x, y + 3, 11, 10, col);
        outline(c, x + 15, y + 3, 11, 10, col);
        if (shape == Chain)
            box(c, x + 6, y + 7, 14, 2, col);
        else {
            line(c, x + 16, y, x + 10, y + 15, orange);
        }
        break;
    case Arrow:
        box(c, x, y + 7, 29, 2, col);
        line(c, x + 21, y, x + 29, y + 8, col);
        line(c, x + 29, y + 8, x + 21, y + 15, col);
        break;
    case Keys:
        box(c, x, y, 26, 16, col);
        for (int k = 1; k < 4; ++k) {
            box(c, x + 6 * k, y, 1, 16, 0);
            if (k < 3)
                box(c, x + 6 * k - 2, y, 5, 10, 0);
        }
        break;
    case DiceMark:
        box(c, x, y, 17, 16, col);
        for (int i = 0; i < 3; ++i)
            box(c, x + 3 + 4 * i, y + 2 + 4 * i, 3, 3, 0);
        break;
    case Tick:
        line(c, x + 1, y + 7, x + 6, y + 12, col);
        line(c, x + 6, y + 12, x + 16, y + 1, col);
        break;
    }
}
// Four physical encoder columns. The small down arrow always means push.
static void action(void *c, int k, const char *word, Icon symbol = Push) {
    if (!word)
        return;
    int x = 60 + 120 * k, w = length(word) * 12;
    icon(c, x - w / 2 - 13, 126, symbol, colours[k]);
    center(c, x + 12, 127, word, colours[k], 2);
}
static void dial(void *c, int k, const char *label, const char *value,
                 const char *press = nullptr) {
    int x = 60 + 120 * k;
    center(c, x, 83, label, grey, 2);
    int size = length(value) > 6 ? 2 : 3;
    center(c, x, size == 3 ? 101 : 105, value, colours[k], size);
    action(c, k, press);
}
static void val(void *c, int k, const char *label, int n, const char *press = nullptr,
                bool sign = false) {
    char str[12];
    format(str, n, sign);
    dial(c, k, label, str, press);
}
// One row directly above the four T buttons. On Shift pages the arrow
// and underline stay visible after the musician releases Shift.
static bool visual;
static void navigation(void *c, int view, bool shift, bool off, bool held, unsigned side) {
    static unsigned char previous[2];
    const bool roll = view == LoopPage && rollOpen && !shift;
    const bool detail = view >= TimingPage && view <= RoutePage;
    const bool second = shift || detail;
    const int active = detail ? view - TimingPage : shift ? -1 : view == SendPage ? 3 :
                       view >= ScalePage ? 2 : view;
    const unsigned bank = second ? 8 : 16 + 8 * (instrument != 0) + 16 * roll;
    const unsigned state = !visual || off ? 0 : bank + active + 1;
    const unsigned old = held ? previous[side] : 0;
    if (held && old == state) return;
    previous[side] = state;
    const int last = int(old & 7) - 1;
    const bool same = (old & ~7u) == bank;
    // Keep the inactive labels on the retained picture. An arrow always
    // fits in the blank space before even the longest Shift label, Routing.
    if (old && (!same || !state)) box(c, 0, 187, 480, 14, 0);
    if (last >= 0 && (!state || last != active)) {
        box(c, 18 + last * 120, 210, 84, 4, 0);
        if (state && same && second) box(c, 2 + last * 120, 187, 26, 14, 0);
    }
    if (!state) return;
    const unsigned colour = second ? ochre : white;
    for (int i = 0; i < 4; ++i) {
        if (same && i != active && i != last) continue;
        const char *label = second ? titles[i + TimingPage] : roll && i == LoopPage ? "Roll" :
            i == 2 && instrument ? "Expression" : titles[i];
        center(c, 60 + 120 * i, 187, label, i == active ? colour : OP1F_COLOUR(132, 145, 153), 2);
    }
    if (active >= 0) {
        int x = 120 * active;
        box(c, x + 18, 210, 84, 4, colour);
        if (second) {
            const int arrow = x + 50 - 6 * length(titles[TimingPage + active]);
            box(c, arrow, 188, 2, 13, ochre);
            line(c, arrow - 4, 193, arrow, 189, ochre);
            line(c, arrow + 1, 189, arrow + 5, 193, ochre);
        }
    }
}
static void tabs(void *c, int active, bool shift, bool trace = false) {
    if (visual) return;
    for (int i = 0; i < 4; ++i) {
        int mid = 60 + 120 * i;
        const char *label = trace && i == LoopPage ? "Roll" : !shift && i == 2 && instrument ? "Expression" : titles[i + (shift ? 4 : 0)];
        center(c, mid, 151, label, active == i ? white : muted, 2);
        if (active == i)
            box(c, mid - 38, 147, 76, 2, shift ? ochre : white);
    }
}
static const char *target(int n);
static const char *pressCaption(int view, const Patch &p) {
    if (!heldButtons || adjusted)
        return nullptr;
    if (view == RhythmPage) {
        int m = p.model;
        if (unsigned(m) < 3) {
            static const char *const wait[] = {"Hold for separate", "Hold for ratios", "Hold for rests"};
            static const char *const ready[] = {"Release for separate", "Release for ratios", "Release for rests"};
            return holdReady() ? ready[m] : wait[m];
        }
    } else if (view == LoopPage) {
        if (heldButtons == (bluePress | orangePress)) {
            bool blueLocked = p.follow[0] == Locked, orangeLocked = p.follow[1] == Locked;
            if (blueLocked && orangeLocked)
                return "Release to unlock both";
            if (blueLocked || orangeLocked) {
                if (holdReady(blueLocked ? 3 : 0))
                    return "Release to swap locks";
                return blueLocked ? "Blue unlocks" : "Orange unlocks";
            }
            if (holdReady(0))
                return holdReady(3) ? "Release both to lock" : "Release blue to lock";
            return holdReady(3) ? "Release orange to lock" : "Hold both to lock";
        }
        int i = heldButtons & bluePress ? 0 : 3;
        if (p.follow[i == 3] == Locked)
            return "Release to unlock";
        return holdReady(i) ? "Release to lock" : "Hold to lock";
    }
    return nullptr;
}
// Ratios and the five set beats use rhythm memory only for gate
// variation and jitter. Name the choices the ochre knob can change.
static bool fixedBeat(const Patch &p) {
    return (p.model >= tModes || p.model == 4) && !p.jitter && !p.variation;
}
static const char *loopCaption(const Patch &p, bool turning) {
    bool fixed = fixedBeat(p);
    bool t = p.follow[0] == Follow && !fixed;
    bool x = p.follow[1] == Follow;
    if (t || x) {
        const int amount = repeatControl(p.deja);
        const int action = !amount ? 0 : amount < 50 ? 1 : amount == 50 ? 2 : 3;
        static const char *const label[][4] = {
            {"New rhythm", "Vary rhythm", "Repeat rhythm", "Shuffle rhythm"},
            {"New notes", "Vary notes", "Repeat notes", "Shuffle notes"},
            {"New hits", "Vary hits", "Repeat hits", "Shuffle hits"},
            {"All new", "Vary both", "Repeat both", "Shuffle both"}
        };
        return label[t ? (x ? 3 : 0) : (p.drums() ? 2 : 1)][action];
    }
    if (turning) {
        if (fixed && p.follow[0] == Follow) return "Fixed beat";
        if (p.follow[0] == Locked && p.follow[1] == Locked) return "Both locked";
        return "Deja vu off";
    }
    if (!wasPlaying) return "Hold a key";
    if (p.follow[0] == Locked && p.follow[1] == Locked) return "Locked";
    if (p.follow[0] == Locked) return "Rhythm locked";
    if (p.follow[1] == Locked) return p.drums() ? "Expression locked" : "Melody locked";
    return fixed ? "Fixed beat" : "Free";
}
// The grey encoder always edits one pad. Clicking it starts the same
// assignment for every X action. Only Alt pad needs a second key.
static const char *padLabel(const Route &r) {
    if (assignPad && assignB) return "Pad B";
    return r.expression() == AltPad ? "Pad A" : "Pad";
}
static void head(void *c, int view, const Patch &p, bool shift, int focus = -1) {
    // Keep both layouts anchored while switching pages or holding Shift.
    icon(c, 11, 8, DiceMark, shift ? ochre : blue);
    if (!shift && view <= MotionPage) {
        if (p.drums() && view != MotionPage && view != NotesPage)
            textAt(c, 42, 8, "KIT", blue);
        const char *caption = nullptr;
        if (warningFrames)
            caption = alerts[warning];
        else if (job)
            caption = job == Recall ? "On beat" : "Memory";
        else if (const char *hint = pressCaption(view, p))
            caption = hint;
        else if (message)
            caption = messages[message];
        else if (damaged && !p.drums())
            caption = "Scale error";
        else if (preview)
            caption = auditions[preview];
        else if (view == RhythmPage)
            caption = modeHeld ? "Gate time" : p.model < tModes ? models[p.model]
                                                              : beatNames[beatBank(p.model)];
        else if (view == LoopPage)
            caption = focus >= 0 ? loopCaption(p, focus == 2) : !wasPlaying                                      ? "Hold a key"
                      : p.follow[0] == Fresh && p.follow[1] == Fresh   ? "Free"
                      : p.follow[0] == Locked && p.follow[1] == Locked ? "Locked"
                      : p.follow[0] == Locked                          ? "Rhythm locked"
                      : p.follow[1] == Locked                          ? (p.drums() ? "Expression locked" : "Melody locked")
                      : p.deja == 50                                   ? "Repeat"
                      : p.deja > 50                                    ? "Shuffle"
                                                                       : "Deja vu";
        else if (view == NotesPage) {
            if (p.drums()) {
                for (int i = 0; i < 3; ++i) {
                    int x = visual ? 48 + 125 * i : 36 + 127 * i;
                    textAt(c, x, 8, origins[i + 1], ink[i]);
                    const Route &r = p.out[i];
                    textAt(c, x + (visual ? 30 : 33), 8, !r.level ? "Mute" : r.expression() == AltPad ?
                           "A/B" : exprNames[r.expression()], white);
                }
            } else {
                if (p.source)
                    textAt(c, 44, 8, "Keys", blue);
                caption = scaleName(p.scale);
            }
        } else {
            textAt(c, 87, 8, origins[p.modSource], blue);
            icon(c, 126, 7, Arrow, grey);
            center(c, 240, 8, target(p.mod), white, 2);
            digit(c, 361, 8, p.depth, ochre, 2, true);
        }
        if (caption)
            center(c, 240, 8, caption, warningFrames || (damaged && !p.drums()) ? orange : grey, 2);
        if (latch)
            textAt(c, 418, 8, "HOLD", grey);
        if (view == MotionPage && p.mod >= SynthOchre && !caption)
            icon(c, 43, 7, hasLink() ? Chain : NoChain, hasLink() ? blue : grey);
        return;
    }
    constexpr int y = 8;
    if (visual && (shift || (view >= TimingPage && view <= RoutePage))) {
        if (shift) textAt(c, 42, y, "Shift", ochre);
        else if (p.drums()) textAt(c, 42, y, "KIT", blue);
    } else {
        textAt(c, 42, y, shift ? "Shift" : titles[view]);
    }
    if (warningFrames)
        center(c, 240, y, alerts[warning], orange, 2);
    else if (job)
        center(c, 240, y,
               job == Recall ? "On beat"
               : (job == ReadPattern || job == PrepareDrum) ? "Loading"
                                                            : "Saving",
               ochre, 2);
    else if (message && !savedPattern())
        center(c, 240, y, messages[message],
               message == Saved || message == Recalled ? blue : orange, 2);
    else if (damaged && !p.drums())
        center(c, 240, y, "Scale error", orange, 2);
    else if (!shift && assignPad && view == RoutePage)
        center(c, 240, y, !p.drums() ? "Tap a key" : assignB ? "Tap pad B" :
               p.out[part].expression() == AltPad ? "Tap pad A" : "Tap a pad", ochre, 2);
    else if (preview && view != SendPage) {
        icon(c, 164, y - 1, Speaker, ochre);
        center(c, 251, y, auditions[preview], ochre, 2);
    } else if (!shift && view == RoutePage && (p.drums() || p.out[part].sound >= Kit1))
        center(c, 240, y, "Click grey", grey, 2);
    else if (view == RoutePage && !shift && p.out[0].sound == Current &&
               p.out[1].sound == Current && p.out[2].sound == Current)
        center(c, 240, y, "One synth", blue, 2);
    else if (view == TimingPage && !shift)
        center(c, 240, y, beatNames[beatBank(p.model)], blue, 2);
    else if (editing())
        center(c, 240, y, slots[destination], ochre, 2);
    else if (view == InputPage && !shift && !p.drums() && !p.source)
        center(c, 240, y, p.sharedSteps ? "Shared Steps" : "Original Steps", ochre, 2);
    else if (view == InputPage && p.source && !shift) {
        unsigned n = keyPool.count;
        if (!n)
            center(c, 240, y, "Play a chord", blue, 2);
        else if (n == 1)
            center(c, 240, y, "1 key", blue, 2);
        else {
            char label[12];
            format(label, n, false);
            char *end = label + length(label);
            for (char ch : " keys")
                *end++ = ch;
            center(c, 240, y, label, blue, 2);
        }
    }
    else if (view == SendPage && !shift) {
        if (p.mod >= SynthOchre) {
            bool on = hasLink();
            icon(c, 166, y - 1, on ? Chain : NoChain, on ? blue : grey);
            textAt(c, 206, y, on ? "Linked" : "Unlinked", on ? blue : white);
        } else
            center(c, 240, y, p.mod ? "Internal" : "Off", grey, 2);
    } else {
        const char *name = p.drums() ? (shift ? partNames[part] : "Drum") : scaleName(p.scale);
        center(c, 240, y, name, grey, 2);
    }
    if (view == LearnPage)
        digit(c, 419, y, learned, ochre);
    else if (view == SendPage && preview && !shift) {
        icon(c, 336, y - 1, Speaker, ochre);
        textAt(c, 360, y, "Main", ochre);
        if (latch)
            textAt(c, 418, y, "HOLD", grey);
    } else {
        if (!p.drums() && (!p.source || keyPool.count == 1))
            textAt(c, 348, y, pc(p.source ? played : root()), blue);
        if (p.transpose)
            digit(c, 395, y, p.transpose, white, 2, true);
        if (latch)
            textAt(c, 418, y, "HOLD", grey);
        else if (wasPlaying) {
            for (int i = 0; i < 7; ++i)
                box(c, 446 + 2 * i, y + i, 2, 14 - 2 * i, white);
        }
    }
}
static const char *target(int n) {
    return n >= CurrentPitch ? soundTargets[n - CurrentPitch] : modNames[n];
}
// The turn already applies the choice, including a route or a modulation
// destination. This list only displays the neighbours. It never owns input.
struct Choices {
    const char *label;
    const char *const *names;
    int index, count;
};
static Choices choices(const Patch &p, int view, int k) {
    switch (view * 4 + k) {
    case 47:
        return {"Y rate", dividers, p.divider, 12};
    case 17:
        return {"Range", ranges, rangePosition(p.range), rangeCount};
    case 21:
        return {"Action", commands, command, 4};
    case 25:
        return {"X mode", modes, p.mode, 3};
    case 26:
        return {"X clock", clocks, p.xClock, 8};
    case 29:
        if (p.drums())
            return {partNames[part], exprNames, p.out[part].expression(), AltPad + 1};
        return {partNames[part], sounds, p.out[part].sound, LastKit + 1};
    case 44:
        return {"Source", origins, p.modSource, 4};
    case 45:
        if (p.drums())
            return {"Send", drumTargets, p.mod < CurrentPitch ? p.mod : p.mod - FxBlue + CurrentPitch, CurrentPitch + 4};
        return {"Send", nullptr, p.mod, ModCount};
    default:
        return {"", nullptr, 0, 0};
    }
}
static void selector(void *c, const Patch &p, int view, int k) {
    Choices a = choices(p, view, k);
    if (!a.count)
        return;
    unsigned col = colours[k];
    box(c, 12, 31, 5, 100, col);
    if (view == SendPage && k == 1) {
        center(c, 80, 37, origins[p.modSource], blue, 3);
        icon(c, 63, 71, Arrow, grey);
        center(c, 80, 104,
               p.mod >= FxBlue         ? "FX"
               : p.mod >= SynthOchre   ? "Synth"
               : p.mod == CurrentPitch ? "Pitch"
                                       : "Dice",
               ochre, 2);
    } else {
        textAt(c, 29, 47, a.label, col);
        digit(c, 44, 86, a.index + 1, white);
        textAt(c, 66, 86, "/", muted);
        digit(c, 100, 86, a.count, grey);
    }
    box(c, 146, 30, 323, 31, dark);
    box(c, 146, 102, 323, 31, dark);
    box(c, 146, 61, 323, 41, col);
    for (int j = -1; j <= 1; ++j) {
        int n = a.index + j;
        if (n >= 0 && n < a.count)
            center(c, 308,
                   j < 0   ? 39
                   : j > 0 ? 110
                           : 71,
                   a.names ? a.names[n] : target(n), j ? grey : 0, j ? 2 : 3);
    }
}
static void prompt(void *c, int view) {
    if (view == RoutePage) {
        outline(c, 24, 28, 432, 111, grey);
        center(c, 240, 39, "One synth?", white, 3);
        center(c, 240, 73, "All 3 use the current sound", grey, 2);
        box(c, 34, 98, 412, 1, dark);
        center(c, 137, 111, "T4 back", grey, 2);
        center(c, 343, 111, "Grey share", white, 2);
        return;
    }
    bool link = view == SendPage, edit = editing(), reseed = !edit && !link && command == Reseed;
    const char *title = link     ? "Link Dice?"
                        : edit   ? "Replace scale?"
                        : reseed ? "New choices?"
                                 : "Replace pattern?";
    unsigned col = link ? blue : orange;
    outline(c, 24, 28, 432, 111, col);
    center(c, 240, 39, title, white, 3);
    if (link)
        center(c, 240, 73, "Replaces any other pack LFO", grey, 2);
    else if (edit)
        center(c, 240, 73, slots[destination], ochre, 2);
    else if (reseed)
        center(c, 240, 73, scopeName(), ochre, 2);
    else {
        textAt(c, 192, 73, "Memory", grey);
        digit(c, 281, 73, slot + 1);
    }
    box(c, 34, 98, 412, 1, dark);
    center(c, 137, 111, link ? "T4 back" : edit ? "Grey back" : "T2 back", grey, 2);
    center(c, 343, 111, link ? "Blue link" : reseed ? "Orange new" : "Orange save", col, 2);
}
static void keyboardArt(void *c, const Tuning &t) {
    int y = 31, h = 74;
    const int whites[] = {0, 2, 4, 5, 7, 9, 11};
    unsigned mask = keyMask(t);
    for (int i = 0; i < 7; ++i) {
        int k = whites[i], x = 10 + i * 66;
        bool on = mask & (1u << k);
        box(c, x, y, 64, h, on ? blue : grey);
        center(c, x + 32, y + h - 18, notes[k], 0, 2);
    }
    for (int i = 0; i < 6; ++i)
        if (i != 2) {
            int k = whites[i] + 1, x = 75 + i * 66;
            bool on = mask & (1u << k);
            int bh = 43;
            box(c, x - 21, y, 42, bh + 2, 0);
            box(c, x - 18, y, 36, bh, on ? ochre : dark);
            center(c, x, y + (bh - 14) / 2, notes[k], on ? 0 : white, 2);
        }
    if (pageId == LearnPage)
        for (int i = 0; i < t.count; ++i) {
            const int x[] = {42, 75, 108, 141, 174, 240, 273, 306, 339, 372, 405, 438};
            int k = t.cents[i] / 100, w = t.weight[i] * 30 / 255;
            box(c, x[k] - w / 2, 110, w, 4, ochre);
        }
}
static void scaleList(void *c, const Patch &p) {
    int total = builtins + used;
    if (p.scale >= total)
        total = p.scale + 1;
    for (int j = -1; j <= 1; ++j) {
        int n = p.scale + j, y = 28 + (j + 1) * 17;
        if (n < 0 || n >= total)
            continue;
        if (!j)
            box(c, 6, y - 1, 468, 16, blue);
        digit(c, 41, y, n + 1, j ? muted : 0);
        center(c, 239, y, scaleName(n), j ? muted : 0, 2);
    }
}
static void scalesPage(void *c, const Patch &p) {
    scaleList(c, p);
    val(c, 0, "Scale", p.scale + 1, "Back");
    dial(c, 1, "Group",
         p.scale < factoryCount ? "Common"
         : p.scale < builtins   ? "Marbles"
                                : "Custom",
         "Back");
    val(c, 2, "Transpose", p.transpose, "Zero", true);
    dial(c, 3, "Tool", scaleAction ? "Learn" : "Edit", "Open");
}
static void partRows(void *c, const Patch &p, int view) {
    bool routing = view == RoutePage;
    for (int i = 0; i < 3; ++i) {
        int y = (routing ? 34 : 27) + (routing ? 26 : 18) * i;
        const Route &r = p.out[i];
        bool selected = routing && part == i;
        bool quiet = (!soundingOn(i, p) || !r.level);
        unsigned col = quiet ? muted : ink[i];
        if (selected)
            box(c, 5, y - 5, 470, 24, dark);
        if (selected || (gates[i] && !quiet))
            box(c, 5, y, 5, 14, col);
        textAt(c, 16, y, routePairs[i], col);
        textAt(c, 88, y, partNames[i], col);
        if (p.drums()) {
            textAt(c, 180, y, exprNames[r.expression()], quiet ? muted : white);
            if (r.expression() == AltPad) {
                int a = assignPad && selected && pendingA >= 0 ? pendingA : r.pad;
                digit(c, 299, y, a + 1, assignPad && selected && !assignB ? ochre : grey);
                textAt(c, 315, y, "/", muted);
                digit(c, 345, y, r.padB() + 1, assignPad && selected && assignB ? ochre : grey);
            } else
                digit(c, 321, y, r.pad + 1, assignPad && selected ? ochre : grey);
        } else
            textAt(c, 180, y, sounds[r.sound], quiet ? muted : white);
        if (!p.drums() && r.sound >= Kit1) {
            digit(c, 321, y, r.pad + 1, selected && assignPad ? ochre : grey);
        } else if (!p.drums() && r.sound) {
            textAt(c, 281, y, "oct", muted);
            digit(c, 343, y, r.octave, white, 2, true);
        }
        if (preview && !quiet)
            icon(c, 381, y - 1, Speaker, ochre);
        digit(c, 441, y, r.level, r.level ? white : muted);
    }
}
// Twine's 270-degree sweep, sampled once at build time. No runtime trig or
// image buffer. The three controls on either side follow the MI panel.
static constexpr unsigned wheel[] = {OP1F_COLOUR(68, 133, 191), OP1F_COLOUR(179, 129, 66),
                                     OP1F_COLOUR(180, 182, 184), OP1F_COLOUR(233, 61, 37)};
static constexpr unsigned paper = OP1F_COLOUR(215, 218, 206);
static void face(void *c, int k, const char *label, const char *value, int step,
                 bool large = false) {
    static const signed char xy[49][2] = {
        {-45, 45},  {-49, 41},  {-53, 36},  {-56, 30},  {-59, 24},  {-61, 19},  {-63, 12},
        {-64, 6},   {-64, 0},   {-64, -6},  {-63, -12}, {-61, -19}, {-59, -24}, {-56, -30},
        {-53, -36}, {-49, -41}, {-45, -45}, {-41, -49}, {-36, -53}, {-30, -56}, {-24, -59},
        {-19, -61}, {-12, -63}, {-6, -64},  {0, -64},   {6, -64},   {12, -63},  {19, -61},
        {24, -59},  {30, -56},  {36, -53},  {41, -49},  {45, -45},  {49, -41},  {53, -36},
        {56, -30},  {59, -24},  {61, -19},  {63, -12},  {64, -6},   {64, 0},    {64, 6},
        {63, 12},   {61, 19},   {59, 24},   {56, 30},   {53, 36},   {49, 41},   {45, 45}};
    int x = 60 + k * 120, y = 72, radius = large ? 33 : 29;
    unsigned col = wheel[k];
    int px = 0, py = 0;
    int at = limit(step, 0, 48);
    for (int i = 0; i <= 48; ++i) {
        int dx = xy[i][0], dy = xy[i][1];
        int xx = x + ((radius * dx + 32) >> 6), yy = y + ((radius * dy + 32) >> 6);
        if (i) {
            unsigned tone = i <= at ? col : dark;
            line(c, px, py, xx, yy, tone);
            line(c, px - 1, py - 1, xx - 1, yy - 1, tone);
        }
        if (!(i & 7)) {
            int ax = x + (((radius + 7) * dx + 32) >> 6);
            int ay = y + (((radius + 7) * dy + 32) >> 6);
            box(c, ax, ay, 2, 2, muted);
        }
        px = xx;
        py = yy;
    }
    for (int i = radius - 7; i <= radius + 3; ++i)
        box(c, x - 2 + ((i * xy[at][0] + 32) >> 6), y - 2 + ((i * xy[at][1] + 32) >> 6), 4, 4, col);
    center(c, x, y - 7, value, paper, 2);
    center(c, x, 111, label, grey, 2);
}
static void rotary(void *c, int k, const char *label, int n, bool large = false, int at = -1) {
    char str[12];
    format(str, n, false);
    face(c, k, label, str, at < 0 ? hundreds(48 * n + 50) : at, large);
}
static void lamp(void *c, int k, const char *label, const char *word, bool on) {
    static const unsigned char width[26] = {25, 25, 25, 25, 25, 24, 24, 24, 24, 23, 23, 22, 22,
                                            21, 21, 20, 19, 18, 17, 16, 15, 14, 12, 10, 7,  0};
    int x = 60 + 120 * k;
    for (int y = -25; y <= 25; ++y) {
        int r = width[ab(y)];
        box(c, x - r, 72 + y, 2 * r + 1, 1, wheel[k]);
    }
    if (!on) {
        for (int y = -22; y <= 22; ++y) {
            static const unsigned char inner[23] = {22, 22, 22, 22, 22, 21, 21, 21, 20, 20, 20, 19,
                                                    18, 18, 17, 16, 15, 14, 13, 11, 9,  7,  0};
            int w = inner[ab(y)];
            box(c, x - w, 72 + y, 2 * w + 1, 1, 0);
        }
    }
    center(c, x, 65, word, on ? 0 : paper, 2);
    center(c, x, 111, label, grey, 2);
}
static void rhythmDials(void *c, const Patch &p) {
    rotary(c, 1, modeHeld ? "Gate" : "Bias", modeHeld ? p.width : p.tBias);
    rotary(c, 2, modeHeld ? "Variation" : "Jitter", modeHeld ? p.variation : p.jitter);
}
static void rhythmLamp(void *c, const Patch &p) {
    char v[4];
    number(v, p.model < tModes ? p.model + 1 : beatBank(p.model));
    lamp(c, 3, p.model < tModes ? "Mode" : "Beat", v, true);
}
static void loopLamp(void *c, const Patch &p, int i) {
    int f = p.follow[i];
    lamp(c, 3 * i, i ? (p.drums() ? "X Hits" : "X Melody") : "t Rhythm", f == Locked ? "Lock" : locks[f], f != Fresh);
}
static void panel(void *c, const Patch &p, int view) {
    if (view == RhythmPage) {
        char rate[10] = "Rate";
        int end = 4;
        if (p.freeRate) {
            rate[0] = 'B'; rate[1] = 'P'; rate[2] = 'M'; end = 3;
        }
        if (p.range != 1) {
            rate[end++] = ' ';
            const char *suffix = ranges[rangePosition(p.range)];
            while (*suffix)
                rate[end++] = *suffix++;
        }
        rate[end] = 0;
        if (p.freeRate)
            rotary(c, 0, rate, p.freeBpm, true,
                   p.freeBpm <= 120 ? hundreds(24 * (p.freeBpm - 20) + 50)
                                    : 24 + (((p.freeBpm - 120) * 546 + 2048) >> 12));
        else
            face(c, 0, rate, rates[p.rate], 6 * p.rate, true);
        rhythmDials(c, p);
        rhythmLamp(c, p);
    } else if (view == LoopPage) {
        loopLamp(c, p, 0);
        loopLamp(c, p, 1);
        rotary(c, 1, "Deja vu", p.deja, true);
        // Put the original graduations under the indicator. The bins
        // for the in-between lengths are intentionally narrower.
        static constexpr unsigned char pos[17] = {0,  0,  4,  11, 18, 24, 29, 31, 33,
                                                  37, 40, 42, 44, 45, 46, 47, 48};
        rotary(c, 2, "Length", p.length, false, pos[limit(p.length, 1, 16)]);
    } else {
        bool y = view == MotionPage;
        rotary(c, 0, "Spread", y ? p.ySpread : p.spread, true);
        rotary(c, 1, "Bias", y ? p.yBias : p.xBias);
        rotary(c, 2, "Steps", y ? p.ySteps : p.steps);
        if (y)
            face(c, 3, "Y rate", dividers[p.divider],
                 p.divider <= 6 ? 4 * p.divider : 24 + hundreds(480 * (p.divider - 6) + 50));
        else if (p.drums())
            face(c, 3, "Range", p.xRange == 0 ? "Low" : p.xRange == 1 ? "Mid" : "High", p.xRange * 24);
        else
            lamp(c, 3, "Octaves", p.xRange == 0 ? "2" : p.xRange == 1 ? "5" : "10", true);
    }
}
// A linked knob reports its real change in knob units, including clipping.
// The pitch tap is in cents. Internal destinations display the source amount
// before Dice samples it on the appropriate note or clock edge.
static int sendValue(const Patch &p, unsigned state) {
    if (!wasPlaying || !p.depth)
        return 0;
    if (p.mod < SynthOchre)
        return song().eg.modulation(p);
    return hasLink() && (state & 7) == 3 ? int(state) >> 12 : 0;
}
static void sendView(void *c, const Patch &p, int status, int v, bool meter = false) {
    bool knob = p.mod >= SynthOchre;
    const char *msg = !p.mod               ? "Pick a target"
                      : knob && !hasLink() ? "Press blue to link"
                      : status == 1        ? (p.mod >= FxBlue ? "No FX knob" : "Try pitch or FX")
                      : status == 2        ? "Turn on FX"
                      : !p.depth           ? "Depth off"
                      : !wasPlaying        ? "Hold a key"
                      : knob && !status    ? "Waiting"
                                           : nullptr;
    if (!meter) {
        center(c, 52, 29, origins[p.modSource], blue, 3);
        icon(c, 105, 31, Arrow, grey);
        textAt(c, 156, 29, target(p.mod), knob ? colours[(p.mod - CurrentPitch) & 3] : ochre, 3);
    }
    if (msg) {
        center(c, 238, 60, msg, status == 1 || status == 2 ? orange : grey, 2);
        return;
    }
    if (!meter)
        textAt(c, 11, 59, knob ? "Knob" : p.mod == CurrentPitch ? "Cents" : "Send", grey);
    box(c, 92, 65, 264, 3, dark);
    box(c, 223, 57, 2, 18, white);
    int d = limit(v, -100, 100);
    // A full-depth 0..100 knob reaches +/-50. The number always shows the
    // unscaled difference. Other controls have their own ranges.
    int w = limit(ab(d) * (knob ? 2 : 1), 0, 128);
    box(c, d < 0 ? 224 - w : 224, 63, w, 7, d < 0 ? ochre : blue);
    box(c, 220 + (d < 0 ? -w : w), 59, 8, 15, white);
    if (ab(v) > 999)
        center(c, 414, 59, v < 0 ? "<-999" : ">999", white, 2);
    else
        digit(c, 414, 55, v, white, 3, true);
}
static void middle(void *c, const Patch &p, int view, int status, int delta) {
    switch (view) {
    case RoutePage:
        partRows(c, p, view);
        break;
    case TimingPage:
        if (p.model >= tModes) {
            const Beat &b = beats[beatBank(p.model) - 1];
            textAt(c, 12, 32, "t1", blue);
            textAt(c, 12, 58, "t3", orange);
            int stride = shortQuotient(376, b.steps);
            for (int i = 0; i < b.steps; ++i) {
                int hits = beatMask(b, i, p.tBias);
                box(c, 91 + stride * i, 32, stride - 5, 13, hits & 1 ? blue : dark);
                box(c, 91 + stride * i, 58, stride - 5, 13, hits & 2 ? orange : dark);
            }
            break;
        }
        textAt(c, 12, 32, "t1 t3", blue);
        textAt(c, 12, 58, "t2", grey);
        for (int i = 0; i < 8; ++i) {
            int w = limit(p.width + (i % 2 ? 1 : -1) * p.variation * i / 8, 5, 95);
            box(c, 91 + 47 * i, 32, 43, 13, dark);
            box(c, 91 + 47 * i, 32, hundreds(43 * w), 13, blue);
            box(c, 91 + 47 * i, 60, 22, 8, grey);
        }
        break;
    case MemoryPage:
        for (int i = 0; i < 8; ++i) {
            int x = 11 + 58 * i;
            bool on = slot == i;
            box(c, x, 30, 52, 43, on ? blue : dark);
            digit(c, x + 26, 38, i + 1, on ? 0 : white, 3);
            if (available & (1u << i))
                box(c, x + 14, 64, 24, 4, on ? 0 : ochre);
        }
        break;
    case InputPage:
        for (int i = 0; i < 3; ++i) {
            int x = 80 + 160 * i;
            center(c, x, 31, routePairs[i], ink[i], 2);
            int which = p.mode == 0   ? 0
                        : p.mode == 1 ? (i == 1 ? 0 : 1)
                        : i == 0      ? 1
                        : i == 1      ? 2
                                      : 0;
            center(c, x, 56, activeMode[which], white, 2);
        }
        break;
    case SendPage:
        sendView(c, p, status, delta);
        break;
    }
}
static void controls(void *c, const Patch &p, int view) {
    switch (view) {
    case RhythmPage:
    case LoopPage:
    case NotesPage:
    case MotionPage:
        panel(c, p, view);
        break;
    case TimingPage:
        dial(c, 0, "Clock", p.freeRate ? "Free" : "Field", "Beat");
        dial(c, 1, "Range", ranges[rangePosition(p.range)], "x1");
        val(c, 2, "Gate", p.width);
        val(c, 3, "Variation", p.variation);
        break;
    case MemoryPage:
        if (savedPattern()) {
            char label[] = "Saved to 1";
            label[9] += slot;
            line(c, 123, 98, 131, 106, blue);
            line(c, 131, 106, 148, 89, blue);
            center(c, 257, 88, label, white, 3);
            center(c, 240, 121, "T2  Loop", ochre, 2);
            break;
        }
        val(c, 0, "Memory", slot + 1, "Back");
        dial(c, 1, "Action", commands[command], "Next");
        if (command >= Restart)
            dial(c, 2, "Reset", scopeName());
        dial(c, 3, "Slot",
             !(checkedSlots & (1u << slot)) ? "..."
             : (available & (1u << slot))   ? "Saved"
                                            : "Empty",
             commands[command]);
        break;
    case InputPage:
        if (p.drums()) dial(c, 0, "Part", origins[part+1], "Route");
        else dial(c, 0, "Source", p.source ? "Keys" : "Random");
        dial(c, 1, "X mode", modes[p.mode], !p.drums() && !p.source ? "Steps" : nullptr);
        dial(c, 2, "X clock", clocks[p.xClock]);
        dial(c, 3, "Lengths", p.extended ? "1-16" : "Original");
        break;
    case RoutePage: {
        const Route &r = p.out[part];
        center(c, 60, 108, "Part", blue, 2);
        center(c, 180, 108, p.drums() ? "X action" : "Sound", ochre, 2);
        center(c, 300, 108, p.drums() ? padLabel(r) :
               r.sound >= Kit1 ? "Key" : "Octave", grey, 2);
        center(c, 420, 108, "Level", orange, 2);
        action(c, 0, "Next");
        action(c, 1, preview == (part == 0 ? 1 : part == 1 ? 4 : 2) ? "All" : "Solo", Speaker);
        action(c, 2, p.drums() || r.sound >= Kit1 ? (assignPad ? "Cancel" : "Assign") : "Share");
        action(c, 3, "Send");
        break;
    }
    case SendPage:
        dial(c, 0, "Source", origins[p.modSource],
             p.mod < SynthOchre ? nullptr
             : hasLink()        ? "Unlink"
                                : "Link");
        dial(c, 1,
             p.mod >= FxBlue       ? "FX"
             : p.mod >= SynthOchre ? "Synth"
                                   : "Target",
             modNames[p.mod]);
        action(c, 1, preview ? "All" : "Solo", Speaker);
        val(c, 2, p.mod == CurrentPitch ? "Cents" : "Depth", p.depth, "Zero", true);
        dial(c, 3, "Y rate", dividers[p.divider], "Route");
        break;
    }
}
// Open Field alternates two canvases. Compare only exact paint inputs,
// per picture. Every non-held frame repaints in full, including after
// host popups. No frame buffer is stored in the pack.
struct Picture {
    unsigned generation, ui, flags, bank, progress;
    int live, change;
};
static Picture pictures[2];
// One 32-bit word per six ticks. Three values (zero = rest) and three
// attack flags. Only this frame callback owns the 128-column history.
struct RollTrace {
    unsigned marks[128], count, epoch, generation, read, next, until[3], origin[3], live;
};
static RollTrace roll;
static void updateRoll() {
    unsigned epoch = trace.epoch, now = trace.time;
    if (trace.epoch != epoch) return; // A restart interrupted this frame.
    if (roll.epoch != epoch) {
        roll.epoch = epoch;
        ++roll.generation;
        roll.read = roll.count = roll.next = roll.live = 0;
        for (auto &pitch : roll.origin) pitch = 0;
    }
    // The screen may be hidden for several beats. Skip only the missing
    // columns, preserving earlier marks and the position within the beat.
    if (now - roll.read > RollInput::capacity) {
        roll.read = now - RollInput::capacity;
        unsigned first = roll.read / 6;
        if (first >= roll.count + 128) {
            for (auto &word : roll.marks) word = 0;
            for (auto &pitch : roll.origin) pitch = 0;
        } else {
            for (unsigned j = roll.count; j < first; ++j) roll.marks[j & 127] = 0;
        }
        roll.live = 0;
        if (first >= roll.count) {
            roll.count = first;
            roll.next = roll.read;
        }
    }
    bool kit = instrument;
    while (roll.read != now) {
        unsigned tick = roll.read++;
        unsigned data = trace.pending[tick & (RollInput::capacity - 1)];
        // The clock may have wrapped the ring while drawing was preempted.
        if (trace.time - tick > RollInput::capacity) data = 0;
        bool begin = tick == roll.next;
        if (begin) roll.next = ++roll.count * 6;
        unsigned &word = roll.marks[(roll.count - 1) & 127];
        if (kit) {
            // Drum lamps last twelve ticks. Keep the attack in history
            // even if the light goes out partway through a column.
            if (data || roll.live) {
                for (int i = 0; i < 3; ++i) {
                    unsigned mask = 255u << (8 * i);
                    if (data & mask) {
                        roll.until[i] = tick + 12;
                        roll.live = (roll.live & ~mask) | (data & mask);
                    } else if ((roll.live & mask) && tick == roll.until[i]) {
                        roll.live &= ~mask;
                    }
                }
            }
            if (!begin && !data) continue;
            data = roll.live;
        } else {
            roll.live = data & 0xffffffu;
            // A release changes the name immediately. The note already
            // drawn in this column stays in the history.
            if (!begin && !(data & 0x07000000u)) continue;
            if (data) {
                for (int i = 0; i < 3; ++i)
                    if (!roll.origin[i]) roll.origin[i] = (data >> (8 * i)) & 255;
            }
        }
        if (begin) {
            word = data;
        } else {
            unsigned marks = word;
            for (int i = 0; i < 3; ++i) {
                unsigned mask = 255u << (8 * i);
                if (data & mask) marks = (marks & ~mask) | (data & mask);
            }
            word = marks | (data & 0x07000000u);
        }
    }
}

// The two retained canvases can be several ticks apart. Repair the old
// cursor column as well as the new ones, including across the wrap.
static constexpr unsigned rollInk[3] = {blue, ochre, orange};
static void rollColumn(void *c, unsigned n, unsigned marks, bool kit, bool repair) {
    int x = 90 + int(n * 5 / 2), width = 2 + (n & 1);
    if (repair)
        box(c, x, 29, width, 113, 0);
    if (!(n & 15))
        box(c, x, 29, 1, 113, (n & 63) ? dark : OP1F_COLOUR(70, 82, 88));
    for (int i = 0; i < 3; ++i) {
        int v = (marks >> (8 * i)) & 255;
        if (!v) continue;
        int y = 29 + 38 * i;
        if (kit) {
            int height = 4 + (v * 29 >> 7);
            box(c, x, y + 35 - height, width, height, rollInk[i]);
        } else {
            int dy = limit((v - int(roll.origin[i])) * 3 / 4, -15, 15);
            int gap = (marks >> (24 + i)) & 1;
            box(c, x + gap, y + 16 - dy, width - gap, 5, rollInk[i]);
        }
    }
}
static void rollReading(void *c, int i, int v, bool kit) {
    int y = 39 + 38 * i;
    if (kit) {
        box(c, 442, y + 2, 12, 12, v ? rollInk[i] : dark);
        return;
    }
    if (!v) {
        box(c, 444, y + 7, 8, 2, muted);
        return;
    }
    int pitch = v - 1, octave = -1;
    while (pitch >= 12) { pitch -= 12; ++octave; }
    const char *name = notes[pitch];
    char label[6] = {};
    int k = 0;
    while (*name) label[k++] = *name++;
    if (octave < 0) label[k++] = '-';
    label[k] = '0' + ab(octave);
    center(c, 448, y, label, rollInk[i], 2);
}
static __attribute__((noinline)) void paintRoll(void *c, Picture &old, const Patch &p, bool held) {
    const unsigned id = 0x8000003eu | unsigned(p.drums()) | (unsigned(visual) << 28);
    unsigned epoch = roll.generation, count = roll.count;
    unsigned current = count ? roll.marks[(count - 1) & 127] : 0;
    unsigned flags = (warningFrames ? warning : 0) | (unsigned(message) << 4) |
                     (unsigned(latch) << 16) | (unsigned(wasPlaying) << 17) |
                     (unsigned(job) << 18) | (unsigned(damaged) << 22);
    bool kit = p.drums();
    unsigned advance = count - old.progress;
    bool full = !held || old.ui != id || old.bank != epoch || advance >= 128;
    if (full) {
        if (held) box(c, 0, 0, 480, 170, 0);
        for (int i = 0; i < 3; ++i)
            textAt(c, 6, 39 + 38 * i, partNames[i], rollInk[i]);
        tabs(c, LoopPage, false, true);
    }
    if (full || flags != old.flags) {
        if (!full) box(c, 0, 0, 480, 28, 0);
        head(c, LoopPage, p, false);
    }
    if (full || advance || current != unsigned(old.change)) {
        unsigned first = full ? 0 : old.progress ? old.progress - 1 : 0;
        unsigned end = full ? 128 : count;
        for (unsigned j = first; j < end; ++j) {
            unsigned col = j & 127;
            unsigned word = col >= count ? 0 : col == ((count - 1) & 127) ? current : roll.marks[col];
            if (!full || word || !(col & 15))
                rollColumn(c, col, word, kit, !full);
        }
        if (count) box(c, 89 + int((((count - 1) & 127) + 1) * 5 / 2), 29, 1, 113, white);
    }
    unsigned reading = wasPlaying ? roll.live : 0;
    for (int i = 0; i < 3; ++i) {
        int shift = i * 8;
        if (!full && !(((reading ^ unsigned(old.live)) >> shift) & 255)) continue;
        if (!full && !kit) box(c, 417, 38 + 38 * i, 62, 19, 0);
        rollReading(c, i, (reading >> shift) & 255, kit);
    }
    old = {viewGeneration, id, flags, epoch, count, int(reading), int(current)};
}
static void loadKnob(void *c, int number) {
    rotary(c, 1, "Load", number + 1, false, hundreds(686 * number + 50));
}
#include "dice_play.h"
#include "dice_visual.h"
static void paintPage(const Op1fFrame *f) {
    void *c = f->canvas;
    updateRoll();
    bool held = op1f_frame_held(f) != 0;
    op1f_page_hold(&CARD, 0);
    Picture &old = pictures[op1f_frame_picture(f) & 1];
    unsigned gen = viewGeneration;
    int view = pageId;
    bool edit = view == EditorPage || view == LearnPage;
    bool shift = f->shift && !edit;
    bool off = shown & OP1F_SHOWN_OFF;
    const Song &s = song();
    const Patch &p = s.p;
    navigation(c, view, shift, off, held, op1f_frame_picture(f) & 1);
    if (view == LoopPage && rollOpen && !shift && !off) {
        paintRoll(c, old, p, held);
        return;
    }
    bool list = pickerFrames && !shift && !edit && !warningFrames && !job;
    int choice = list ? pickerKnob : -1;
    bool ask = !shift && !job &&
               ((view == SendPage && linkQuestion >= 0) ||
                (confirm && (view == MemoryPage || view == RoutePage || edit)));
    unsigned state = capabilities;
    if (liveSlot < 0 || ((state >> 3) & 511) != (unsigned(liveSlot) * 32 + p.mod))
        state = 0;
    int status = state & 7;
    int change = view == SendPage && !shift && !ask && !list && !off ? sendValue(p, state) : 0;
    // Confirmation, scale editing, the Send list and the roll stay native.
    if (visual && !edit && !off && !ask && (shift || (!savedPattern() && !(list && view == SendPage)))) {
        paintVisual(f, old, held, gen, view, p, status, change);
        return;
    }
    bool mainPanel = view <= LoopPage && !shift && !off && !list;
    bool playing = wasPlaying;
    // The four performance pages have no play triangle. Only Loop has a
    // playing caption (tracked below). HOLD covers the detail-page triangle.
    bool showPlay = playing && (view == SendPage || (!latch && (shift || view >= TimingPage)));
    unsigned ui = (unsigned(visual) << 28) | unsigned(view) | (unsigned(shift) << 4) | (unsigned(off) << 5) |
                  (unsigned(ask) << 6) | (unsigned(choice + 1) << 7) | (unsigned(job) << 10) |
                  (unsigned(hasLink()) << 14) | (unsigned(preview) << 15) |
                  (unsigned(latch) << 18) | (unsigned(showPlay) << 19) |
                  (unsigned(p.drums()) << 20);
    unsigned flags = (warningFrames ? warning : 0) | (unsigned(message) << 4) |
                     (unsigned(damaged) << 12) | (unsigned(assignPad) << 13) |
                     (unsigned(used) << 14);
    // A Shift turn can happen between frames. Remember the selected number
    // even if the next picture is the regular eight-slot Memory page.
    unsigned bank = !shift && view == MemoryPage
                        ? available | (checkedSlots & (1u << slot)) << 8 | unsigned(slot) << 16
                        : 0;
    unsigned progress = 0;
    if (shift && !off)
        change = slot;
    else if (mainPanel) {
        // Track both knobs on each retained picture. A tap can start and
        // finish before the other picture is presented again.
        if (heldButtons && !adjusted)
            progress = heldButtons | (unsigned(holdReady(0)) << 4) | (unsigned(holdReady(3)) << 5);
        if (view == LoopPage) {
            progress |= unsigned(playing) << 6;
            change = p.follow[0] | (p.follow[1] << 2);
        } else
            change = int(modeHeld) | (p.model << 1);
    } else if (!shift && !ask && !off && choice < 0) {
        if (view == RoutePage)
            for (int i = 0; i < 3; ++i)
                if (gates[i])
                    progress |= 1u << i;
        if (view == SendPage)
            progress = status;
    }
    bool full = !held || gen != old.generation || ui != old.ui || flags != old.flags ||
                old.bank != bank || old.live != liveSlot;
    if (!full && progress == old.progress && change == old.change)
        return;
    if (!full && shift) {
        // Only Load moved. Both the number and the pointer fit in this box.
        box(c, 142, 34, 76, 76, 0);
        loadKnob(c, change);
        old.change = change;
        return;
    }
    if (!full && mainPanel) {
        // A hold crossing two seconds changes only the caption. The knob
        // drawings change on press/release, never on the timer itself.
        box(c, 36, 7, 374, 18, 0);
        head(c, view, p, false);
        int changed = old.change ^ change;
        if (view == RhythmPage) {
            if (changed & 1) {
                box(c, 120, 30, 240, 100, 0);
                rhythmDials(c, p);
            }
            if (changed >> 1) {
                box(c, 360, 30, 120, 100, 0);
                rhythmLamp(c, p);
            }
        } else {
            for (int i = 0; i < 2; ++i)
                if (changed & (3 << (2 * i))) {
                    box(c, 360 * i, 30, 120, 100, 0);
                    loopLamp(c, p, i);
                }
        }
        old.progress = progress;
        old.change = change;
        return;
    }
    // The three gate lamps are the only moving pixels on Routing.
    // The selected row is permanently lit and muted rows never flash.
    if (!full && view == RoutePage) {
        unsigned changed = old.progress ^ progress;
        for (int i = 0; i < 3; ++i)
            if ((changed & (1u << i)) && part != i && soundingOn(i, p) && p.out[i].level)
                box(c, 5, 34 + 26 * i, 5, 14, progress & (1u << i) ? ink[i] : 0);
        old.progress = progress;
        return;
    }
    bool meter = !full && view == SendPage;
    bool moving = meter && progress == old.progress;
    // The tab strip is identical while the page, Shift and power stay put.
    bool keepTabs = held && !(old.ui & visualBit) && !edit && !off && ((old.ui ^ ui) & (63 | (1u << 20) | (1u << 28))) == 0;
    old.generation = gen;
    old.ui = ui;
    old.flags = flags;
    old.bank = bank;
    old.live = liveSlot;
    old.progress = progress;
    old.change = change;
    if (held && full) {
        int bottom = keepTabs ? 147 : 170;
        if (!off && !ask && choice >= 0) {
            // The list paints every pixel of its three bands. Only erase the margins.
            box(c, 0, 0, 480, 30, 0);
            box(c, 0, 30, 146, 103, 0);
            box(c, 469, 30, 11, 103, 0);
            box(c, 0, 133, 480, bottom - 133, 0);
        } else
            box(c, 0, 0, 480, bottom, 0);
    } else if (moving) {
        // The unit label stays put. Clear the moving bar and digits only.
        box(c, 92, 57, 264, 18, 0);
        box(c, 378, 55, 72, 21, 0);
    } else if (held)
        box(c, 0, 53, 480, 27, 0);
    if (off) {
        center(c, 240, 49, "Dice off", grey, 3);
        center(c, 240, 100, "Press Sequencer", white, 2);
        return;
    }
    bool detail = shift || (view >= TimingPage && view <= RoutePage);
    int active = shift               ? (view >= TimingPage && view <= RoutePage ? view - 4 : -1)
                 : view == SendPage  ? 3
                 : view == ScalePage ? 2
                                     : view & 3;
    if (full) {
        head(c, view, p, shift);
        if (!edit && !keepTabs)
            tabs(c, active, detail);
    }
    if (ask) {
        prompt(c, view);
        return;
    }
    if (choice >= 0) {
        selector(c, p, view, choice);
        return;
    }
    if (edit) {
        keyboardArt(c, draft);
        center(c, 240, 120, view == LearnPage ? "Play scale notes" : "Tap keys", grey, 2);
        const char *labels[] = {"Clear", "Slot", "Cancel", "Save"};
        for (int i = 0; i < 4; ++i)
            center(c, 60 + 120 * i, 149, labels[i], colours[i], 2);
        return;
    }
    if (shift && p.drums()) {
        const Route &r = p.out[part];
        face(c, 0, "Part", origins[part + 1], part * 24);
        loadKnob(c, change);
        for (int k = 2; k < 4; ++k) {
            char number[4];
            format(number, 1 + (k == 2 ? r.pad : r.padB()), false);
            lamp(c, k, k == 2 ? "Pad A" : "Pad B", number, true);
            action(c, k, "Assign");
        }
        return;
    }
    if (shift) {
        int last = builtins + used - 1;
        int n = 0;
        while (n < 48 && (2 * n + 1) * last < 96 * p.scale)
            ++n;
        rotary(c, 0, "Scale", p.scale + 1, true, n);
        loadKnob(c, change);
        char number[8];
        format(number, p.transpose, true);
        face(c, 2, "Transpose", number, p.transpose + 24);
        face(c, 3, "Tool", scaleAction ? "Learn" : "Edit", scaleAction ? 48 : 0);
        return;
    }
    if (view == ScalePage) {
        scalesPage(c, p);
        return;
    }
    if (meter)
        sendView(c, p, status, change, moving);
    else
        middle(c, p, view, status, change);
    if (full)
        controls(c, p, view);
}
} // namespace dice

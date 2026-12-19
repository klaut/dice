#pragma once
#include "dice_core.h"
#ifdef __bfin__
// Require the SDK's Drum note-on-at capability (base 69 or later).
static const unsigned *const drumSupport __attribute__((used)) = &op1f_note_at_drum_1;
// GCC sometimes lowers a signed divide by a constant to a runtime call.
extern "C" int __divsi3(int a, int b) {
    unsigned u = dice::fixedQuotient(a < 0 ? 0u - unsigned(a) : unsigned(a),
                                     b < 0 ? 0u - unsigned(b) : unsigned(b));
    return int((a ^ b) < 0 ? 0u - u : u);
}
extern "C" unsigned __udivsi3(unsigned a, unsigned b) { return dice::quotient(a, b); }
extern "C" int __modsi3(int a, int b) {
    return int(unsigned(a) - unsigned(__divsi3(a, b)) * unsigned(b));
}
#endif
namespace dice {
enum Page {
    RhythmPage,
    LoopPage,
    NotesPage,
    MotionPage,
    TimingPage,
    MemoryPage,
    InputPage,
    RoutePage,
    ScalePage,
    EditorPage,
    LearnPage,
    SendPage
};
enum Job { Idle, SaveScale, SavePattern, ReadPattern, PrepareDrum, Recall };
enum Message {
    OK,
    Empty,
    ShortTake,
    ReadError,
    WriteError,
    Invalid,
    Missing,
    Saved,
    Recalled,
    Replaced,
    SlotFull,
    LockedFile,
    Cancelled,
    DiskMode,
    LinkFailed,
    FromStart,
    NewChoices
};
enum { Select, Store, Restart, Reseed };
enum { press0 = 61, click0 = 54, screen0 = 6 };
struct Song {
    Patch p;
    Engine eg;
};
static __attribute__((noinline)) void initSong(Song &s, unsigned seed) {
    s.p.init();
    s.eg.init(seed);
}
struct PatternFile {
    unsigned sig;
    Song data;
    unsigned sum;
};
static_assert(sizeof(PatternFile) == 896, "Keep the v3 pattern format or migrate saved patterns");
// One live pattern, one for the other instrument, one staging buffer.
// The frame owns the staged record until it publishes Recall. Reading
// straight into that record avoids a fourth copy of the entire pattern.
// Neither a host change nor cancelling a read swaps the staged index.
static PatternFile patterns[3];
static int staged = 1, parked = 2;
static int otherSlot, otherPart;
static volatile unsigned instrument;
static unsigned available, checkedSlots;
static unsigned assignB;
static int pendingA = -1;
static TickClock transport;
static volatile int live;
static Song *volatile currentSong = &patterns[0].data;
static Song &pendingSong() { return patterns[staged].data; }
static Song &song() { return *currentSong; }
static volatile unsigned revision;
// Display changes other than the musical traces. Each physical picture
// caches its own generation. This is transient, never part of a saved Song.
static volatile unsigned viewGeneration;
// Transient choice list. No extra page, timer callback or input capture.
static int pickerKnob = -1, pickerFrames;
static void closeList() { pickerKnob = -1; pickerFrames = 0; }
static volatile int pageId = LoopPage, job;
static volatile bool rollOpen, recallRoll;
// The input callback may cancel and request another file while the frame
// reads the first. A song tick changes revision, so use a separate serial.
static volatile unsigned loadSerial;
enum { AnswerRest = 6, BothRest };
static int part, destination, slot, command, group = 3, scaleAction, preview, learned;
static int warning, warningFrames, message;
// Use the Field's clock so a slow display frame doesn't extend a notice.
// Questions, pending jobs and the slot's occupancy are separate state.
static unsigned messageAt;
constexpr unsigned noticeMs = 3000;
static bool savedPattern() {
    return pageId == MemoryPage && message == Saved;
}
static bool latch, confirm, editPreview, assignPad, booted, joined;
static volatile bool wasPlaying;
// Shared by Drum recall and the loop display. Never saved. Only tick
// advances it. One count per t2, including steps with muted parts.
static volatile unsigned drumPulses;
enum OutputAction : unsigned { CheckRoutes = 1, StopOutput = 2, RefreshPitch = 4 };
static void requestOutput(unsigned action);
static int heldVelocity = 108, played = 60;
static unsigned restartGroups, newGroups;
static int extraFailures;
static volatile unsigned frameMs;
// The most recent manual change, separate from playback or automation.
static volatile unsigned touchedAt, touched;
static inline void touchKnob(int k, bool alt) {
    touchedAt = frameMs;
    touched = 1 + k + 4 * int(alt);
}
// The host sends key-up to the page that took key-down. Cancel outstanding
// gestures when the page changes so that a late release cannot edit a new patch.
// On Loop the two holds may overlap. Keep the physical knob bits separate
// from pending clicks, which can outlive the corresponding release.
static unsigned pressTime[2];
constexpr unsigned bluePress = 1u << 0, orangePress = 1u << 3;
static unsigned char heldButtons, handledPress;
static bool modeHeld, adjusted;
static bool holdReady(int i = 3) {
    return (heldButtons & (1u << i)) && !adjusted && unsigned(frameMs - pressTime[i == 3]) >= 2000;
}
static void cancelGesture() {
    heldButtons = 0;
    modeHeld = adjusted = false;
}
static unsigned lastTickMs, idleTicks;
static const char *const originalNames[] = {"MI Major", "MI Minor",   "MI Pentatonic",
                                            "MI Pelog", "MI Bhairav", "MI Shri"};
static const char *const slots[] = {"Custom 1", "Custom 2", "Custom 3", "Custom 4",
                                    "Custom 5", "Custom 6", "Custom 7", "Custom 8"};
static int used;
static Tuning custom[slotCount], draft, renderDraft;
static int counts[12];
static bool loaded, damaged;
static void init() {
    if (booted)
        return;
    initSong(song(), 0x6a09e667u);
    // Fresh panel only. A saved song and the reference comparisons
    // each have their own starting patch. MI settings.cc sets both switches
    // off, the full X range and factory scale 0. The 75-bin Length curve
    // gives 5 at noon. y_divider = 128 selects entry 6 (1/8) in marbles.cc.
    Patch &p = song().p;
    p.deja = p.tBias = p.spread = p.xBias = p.steps = 50;
    p.length = 5;
    p.follow[0] = p.follow[1] = p.previous[0] = p.previous[1] = Fresh;
    p.rate = 4; // Field quarter note. Free retains 120 BPM.
    p.jitter = 0;
    p.xRange = 2;
    p.scale = factoryCount;
    copyTo(p.tuning, originals[0]);
    p.divider = 6;
    // Drum starts with three useful, separate keys. The kit determines
    // what they sound like. No extra instrument slots are ever opened.
    Song &kit = patterns[2].data;
    initSong(kit, 0x510e527fu);
    Patch &d = kit.p;
    d.deja = d.tBias = d.spread = d.xBias = d.steps = 50;
    d.length = 5;
    d.follow[0] = d.follow[1] = d.previous[0] = d.previous[1] = Fresh;
    d.model = tModes; // Backbeat
    d.rate = 6; // Eight pulses to a bar in 4/4.
    d.xRange = 1;
    d.scale = -1;
    d.divider = 6;
    keyboard(d.tuning, 4095); // Y only. X does not quantize to a scale.
    for (int i = 0; i < 3; ++i) {
        d.out[i].expression() = Accent;
        d.out[i].padB() = i + 3;
        d.out[i].level = 80;
    }
    booted = true;
}
static const char *scaleName(int index) {
    if (index < 0) return "Drum";
    if (index < factoryCount)
        return scales[index].name;
    if (index < builtins)
        return originalNames[index - factoryCount];
    return slots[index - builtins];
}
static void choose(Patch &p, int k) {
    p.scale = limit(k, 0, builtins + used - 1);
    if (p.scale < factoryCount)
        keyboard(p.tuning, scales[p.scale].mask);
    else
        copyTo(p.tuning,
               p.scale < builtins ? originals[p.scale - factoryCount] : custom[p.scale - builtins]);
}
static void notify(int n) {
    closeList();
    messageAt = frameMs;
    message = n;
}
// Keep one copy of the screen and warning handlers. Inlining repeats
// their global addresses in the Field's pack relocation table.
static __attribute__((noinline)) void warn(int n) {
    warning = n;
    warningFrames = 120;
    // A successful load says nothing about whether all three voices played.
    if (message == Recalled || message == FromStart || message == NewChoices)
        message = OK;
}
} // namespace dice
#include "dice_send.h"
namespace dice {
static __attribute__((noinline)) void screen(int n) {
    cancelGesture();
    cancelLink();
    closeList();
    if (n != RhythmPage || pageId != RhythmPage)
        preview = 0;
    ++viewGeneration;
    rollOpen = false;
    touched = 0;
    pageId = n;
    confirm = false;
    assignPad = false;
    assignB = 0;
    pendingA = -1;
    message = OK;
    editPreview = false;
}
static bool editing() { return pageId == EditorPage || pageId == LearnPage; }
static void startEdit(bool learn) {
    Patch &p = song().p;
    screen(learn ? LearnPage : EditorPage);
    learned = 0;
    for (auto &v : counts)
        v = 0;
    destination =
        p.scale >= builtins ? limit(p.scale - builtins, 0, limit(used, 0, 7)) : limit(used, 0, 7);
    if (learn)
        clear(draft);
    else
        copyTo(draft, p.tuning);
    editPreview = !learn;
}
static void learn(int n) {
    int index = n;
    while (index >= 12)
        index -= 12;
    if (counts[index] < 32767)
        ++counts[index];
    if (learned < 999)
        ++learned;
    int most = 1;
    for (int i : counts)
        if (i > most)
            most = i;
    clear(draft);
    for (int i = 0; i < 12; ++i)
        if (counts[i]) {
            draft.cents[draft.count] = i * 100;
            draft.weight[draft.count++] = limit(quotient(255 * counts[i], most), 1, 255);
        }
}
static void flipNote(int pc) {
    // Keep fine tuning and relative emphasis on any untouched degrees.
    Tuning &tmp = renderDraft;
    clear(tmp);
    int i = 0;
    for (int k = 0; k < 12; ++k) {
        bool present = i < draft.count && (draft.cents[i] + 50) / 100 == k;
        if (present != (pc == k)) {
            tmp.cents[tmp.count] = present ? draft.cents[i] : 100 * k;
            tmp.weight[tmp.count++] = present ? draft.weight[i] : 255;
        }
        if (present)
            ++i;
    }
    int most = 1;
    for (i = 0; i < tmp.count; ++i)
        if (tmp.weight[i] > most)
            most = tmp.weight[i];
    if (most < 255)
        for (i = 0; i < tmp.count; ++i)
            tmp.weight[i] = quotient(tmp.weight[i] * 255, most);
    copyTo(draft, tmp);
    editPreview = true;
}

// Random follows the most recent key. Keys chooses from distinct pitches.
// Both use constant-time updates, even when keyboard and MIDI notes overlap.
static KeyPool keyPool;
// The delayed X outputs need a real pitch until their first clock edges.
// This flag belongs to the live keyboard, never to a saved pattern.
static bool primeKeys = true;
struct Press {
    unsigned char older, newer, note, velocity;
};
static Press pressed[1 + 24 + 128];
static unsigned top, down[5];
static void release(unsigned id) {
    unsigned bit = 1u << (id & 31);
    if (!(down[id >> 5] & bit))
        return;
    down[id >> 5] &= ~bit;
    const Press &p = pressed[id];
    keyPool.remove(p.note, latch);
    if (p.newer)
        pressed[p.newer].older = p.older;
    else
        top = p.older;
    if (p.older)
        pressed[p.older].newer = p.newer;
}
static void press(unsigned id, unsigned note, unsigned velocity) {
    keyPool.add(note);
    Press &p = pressed[id];
    p.older = top;
    p.newer = 0;
    p.note = note;
    p.velocity = velocity;
    if (top)
        pressed[top].newer = id;
    down[id >> 5] |= 1u << (id & 31);
    top = id;
}

static int root() { return top ? pressed[top].note : song().p.root; }
static int shifted(int x, int d, int max, int min = 0) { return limit(x + d, min, max); }
// Keep the on-disk IDs independent of the order seen on the ochre knob.
static constexpr unsigned char rangeOrder[] = {
    20, 19, 18, 17, 16, 15, 14, 13, 12, 11, 10, 9, 8, 7, 6,
    5, 0, 4, 23, 3, 33, 31, 25, 27, 29, 35, 1, 36, 30, 28,
    26, 32, 34, 21, 24, 37, 22, 38, 2
};
static_assert(sizeof(rangeOrder) == rangeCount, "Every range needs a knob position");
static int rangePosition(int id) {
    for (int i = 0; i < rangeCount; ++i)
        if (rangeOrder[i] == id)
            return i;
    return 0;
}
static const int lengths[] = {1, 2, 3, 4, 5, 6, 7, 8, 10, 12, 14, 16};
// Physical controls follow Marbles, but keep the underlying parameter IDs and
// saved data stable. Shift and setup pages use the original Field controls.
static int panelParam(int page, int knob) {
    static constexpr unsigned char map[4][4] = {
        {0, 2, 1, 3}, // t   Rate, Bias, Jitter, Mode
        {2, 0, 1, 3}, //     t button, Deja vu, Length, X button
        {0, 2, 3, 1}, // X   Spread, Bias, Steps, Range
        {1, 2, 3, 0}  // Y   Spread, Bias, Steps, Rate
    };
    return unsigned(page) < 4 ? map[page][knob] : knob;
}
// A hand edit applies on the next Pulse. Leave the in-flight notes,
// X/Y, the t random stream and the clock phase alone. Automatic modulation
// retains the original group timing.
static void setBias(int value) {
    Patch &p = song().p;
    if (p.tBias == value)
        return;
    p.tBias = value;
    Engine &eg = song().eg;
    Rhythm &r = eg.rhythm;
    if (eg.first || r.previousModel != p.model || p.model >= tModes)
        return;
    int bias = pct(value + (p.mod == RhythmBias ? eg.modulation(p) : 0));
    if (p.model == 4 || p.model == 1) {
        // Keep subdivisions playing until t2. Do not restart a long ratio
        // when the knob hasn't actually crossed into a different pair.
        if (p.model == 1 || ratioIndex(bias, r.ratioPair) != r.ratioPair)
            r.remain = 0;
        return;
    }
    // Other modes queue one hit ahead. Re-evaluate that same draw at
    // the new bias, without consuming an extra step or rewinding drums.
    int i = (eg.t.head + 16 - p.length + eg.t.index) & 15;
    unsigned word = roundedWord(eg.t.words[i]);
    advance(word);
    unsigned u = advance(word), v = advance(word);
    r.pending = r.decide(p, u, v, bias, true);
}
static void armPad(bool second) {
    pendingA = -1;
    assignPad = !assignPad || assignB != unsigned(second);
    assignB = assignPad && second;
}
static void rotate(int knobIndex, int d, bool shift) {
    if (job || !d)
        return;
    Patch &p = song().p;
    cancelLink();
    Route &r = p.out[part];
    confirm = assignPad = false;
    assignB = 0;
    pendingA = -1;
    message = OK;
    if (shift && p.drums()) {
        if (knobIndex == 0) part = shifted(part, d, 2);
        if (knobIndex == 1) slot = shifted(slot, d, 7);
        return;
    }
    if (editing()) {
        if (knobIndex == 1)
            destination = shifted(destination, d, limit(used, 0, 7));
        return;
    }
    if (shift) {
        switch (knobIndex) {
        case 0:
            choose(p, p.scale + d);
            break;
        case 1:
            slot = shifted(slot, d, 7);
            break;
        case 2:
            p.transpose = shifted(p.transpose, d, 24, -24);
            break;
        case 3:
            scaleAction = shifted(scaleAction, d, 1);
            break;
        }
        return;
    }
    if (pageId <= MotionPage)
        touchKnob(knobIndex, modeHeld);
    if (modeHeld && (knobIndex == 1 || knobIndex == 2)) {
        int &v = knobIndex == 1 ? p.width : p.variation;
        v = pct(v + d);
        return;
    }
    const int physical = knobIndex;
    knobIndex = panelParam(pageId, physical);
    int control = pageId * 4 + knobIndex;
    switch (control) {
    case 17: case 21:
    case 25: case 26: case 29: case 44: case 45: case 47:
        pickerKnob = physical;
        pickerFrames = 54;
        break;
    }
    switch (control) {
    case 0:
        if (p.freeRate)
            p.freeBpm = shifted(p.freeBpm, d, 300, 20);
        else
            p.rate = shifted(p.rate, d, 8);
        break;
    case 1:
        p.jitter = pct(p.jitter + d);
        break;
    case 2:
        setBias(pct(p.tBias + d));
        break;
    case 3:
        p.model = shifted(baseMode(p.model), d, tModes - 1);
        break;
    case 4:
        p.deja = pct(p.deja + d);
        break;
    case 5: {
        if (p.extended)
            p.length = shifted(p.length, d, 16, 1);
        else {
            int at = 0;
            while (at < 11 && lengths[at] < p.length)
                ++at;
            if (d > 0 && lengths[at] > p.length)
                --at;
            p.length = lengths[shifted(at, d, 11)];
        }
        break;
    }
    case 6:
    case 7: {
        int i = knobIndex - 2;
        p.follow[i] = shifted(p.follow[i], d, 2);
        if (p.follow[i] != Locked)
            p.previous[i] = p.follow[i];
        break;
    }
    case 8:
        p.spread = pct(p.spread + d);
        break;
    case 9:
        p.xRange = shifted(p.xRange, d, 2);
        break;
    case 10:
        p.xBias = pct(p.xBias + d);
        break;
    case 11:
        p.steps = pct(p.steps + d);
        break;
    case 12:
    case 47: {
        int next = shifted(p.divider, d, 11);
        if (next != p.divider) {
            p.divider = next;
            song().eg.remainingY = 0;
        }
        break;
    }
    case 13:
        p.ySpread = pct(p.ySpread + d);
        break;
    case 14:
        p.yBias = pct(p.yBias + d);
        break;
    case 15:
        p.ySteps = pct(p.ySteps + d);
        break;
    case 16:
        p.freeRate = shifted(p.freeRate, d, 1);
        break;
    case 17:
        p.range = rangeOrder[shifted(rangePosition(p.range), d, rangeCount - 1)];
        break;
    case 18:
        p.width = pct(p.width + d);
        break;
    case 19:
        p.variation = pct(p.variation + d);
        break;
    case 20:
        slot = shifted(slot, d, 7);
        break;
    case 21:
        command = shifted(command, d, 3);
        break;
    case 22:
        if (command >= Restart)
            group = shifted(group, d, 3, 1);
        break;
    case 24:
        if (p.drums()) {
            part = shifted(part, d, 2);
            break;
        }
        if (p.source != (d > 0)) {
            p.source = d > 0;
            primeKeys = p.source;
            if (!p.source && (top || latch))
                p.root = played;
        }
        break;
    case 25:
        p.mode = shifted(p.mode, d, 2);
        break;
    case 26:
        p.xClock = shifted(p.xClock, d, 7);
        break;
    case 27:
        p.extended = d > 0;
        break;
    case 28:
        part = shifted(part, d, 2);
        break;
    case 29:
        if (p.drums())
            r.expression() = shifted(r.expression(), d, AltPad);
        else
            r.sound = shifted(r.sound, d, LastKit);
        break;
    case 30:
        r.octave = shifted(r.octave, d, 4, -4);
        break;
    case 31:
        r.level = pct(r.level + d);
        break;
    case 32:
        choose(p, p.scale + d);
        break;
    case 33:
        // One group at a time. At either end, leave the chosen scale alone.
        // In particular an empty Custom group must not select MI Shri.
        if (d > 0) {
            if (p.scale < factoryCount)
                choose(p, factoryCount);
            else if (p.scale < builtins && used)
                choose(p, builtins);
        } else if (p.scale >= factoryCount)
            choose(p, p.scale >= builtins ? factoryCount : 0);
        break;
    case 34:
        p.transpose = shifted(p.transpose, d, 24, -24);
        break;
    case 35:
        scaleAction = shifted(scaleAction, d, 1);
        break;
    case 44:
        p.modSource = shifted(p.modSource, d, 3);
        break;
    case 45:
        if (p.drums()) {
            // The Drum wave exposes FX knobs, never synth knobs or bends.
            int index = p.mod >= FxBlue ? p.mod - (FxBlue - CurrentPitch) : p.mod;
            index = shifted(index, d, CurrentPitch + 3);
            p.mod = index >= CurrentPitch ? index + FxBlue - CurrentPitch : index;
        } else
            p.mod = shifted(p.mod, d, ModCount - 1);
        break;
    case 46:
        p.depth = shifted(p.depth, d, 100, -100);
        break;
    }
}
static void doMemory(bool fromRoll = false) {
    if (command == Select) {
        if ((checkedSlots & (1u << slot)) && !(available & (1u << slot))) {
            notify(Missing);
            return;
        }
        ++loadSerial;
        recallRoll = fromRoll;
        job = ReadPattern;
    } else if (command == Store) {
        if ((available & (1u << slot)) && !confirm) {
            confirm = true;
            return;
        }
        job = SavePattern;
    } else {
        if (command == Reseed && !confirm) {
            confirm = true;
            return;
        }
        if (command == Reseed)
            newGroups |= group;
        else
            restartGroups |= group;
        screen(LoopPage);
        notify(command == Reseed ? NewChoices : FromStart);
    }
}
// The original orange audition cycle has masks Main, Answer, both, Pulse.
// Ochre on Routing and Send is a direct shortcut, with the same releases.
static void solo(int i) {
    static const int single[] = {1, 4, 2};
    preview = preview == single[i] ? 0 : single[i];
}
static void click(int i, bool shift) {
    // A click on the confirmation reveals the knobs. Never act on a hidden
    // command such as a second save.
    if (savedPattern()) {
        message = OK;
        if (!shift)
            return;
    }
    // Allow the same Back gesture during a busy read, cue preparation
    // or a wait for the next pulse. Leave Hold and the live song alone.
    if (job >= ReadPattern && !shift && i == 0 && pageId == MemoryPage) {
        job = Idle;
        screen(LoopPage);
        notify(Cancelled);
        return;
    }
    if (job)
        return;
    Patch &p = song().p;
    if (editing()) {
        if (i == 2) {
            screen(NotesPage);
            notify(Cancelled);
        } else if (i == 0) {
            learned = 0;
            for (auto &count : counts)
                count = 0;
            confirm = false;
            message = OK;
            clear(draft);
        } else if (i == 3) {
            if (!draft.count)
                notify(Empty);
            else if (pageId == LearnPage && draft.count < 2)
                notify(ShortTake);
            else if (destination < used && !confirm)
                confirm = true;
            else
                job = SaveScale;
        }
        return;
    }
    if (shift && i == 1) {
        // Use the same deferred read and next-pulse swap as Memory → Load.
        // Ignore the last Memory action, even on a pending overwrite prompt.
        bool fromRoll = rollOpen;
        screen(MemoryPage);
        command = Select;
        doMemory(fromRoll);
        return;
    }
    if (shift && p.drums()) {
        screen(RoutePage);
        if (i >= 2)
            armPad(i == 3);
        return;
    }
    if (shift) {
        if (pageId == RoutePage)
            confirm = false;
        if (i == 0)
            screen(ScalePage);
        if (i == 2)
            p.transpose = 0;
        if (i == 3)
            startEdit(scaleAction);
        return;
    }
    if ((pageId == LoopPage && i == 1) || (pageId == RhythmPage && (i == 1 || i == 2)))
        touchKnob(i, false);
    if (pageId == LoopPage) {
        if (i == 1)
            p.deja = 50;
        else if (i == 2) {
            latch = !latch;
            if (!latch)
                keyPool.unhold();
            if (top && !p.source)
                p.root = pressed[top].note;
        }
    } else if (pageId == RhythmPage) {
        if (i == 0)
            preview = preview == 4 ? 0 : preview + 1;
        if (i == 1)
            setBias(50);
        if (i == 2)
            p.jitter = 0;
    } else if (pageId == NotesPage) {
        if (i == 0)
            screen(p.drums() ? RoutePage : ScalePage);
        if (i == 1)
            p.xBias = 50;
        if (i == 2) {
            if (p.drums()) p.steps = 50;
            else startEdit(false);
        }
        if (i == 3)
            p.xRange = p.xRange == 2 ? 0 : p.xRange + 1;
    } else if (pageId == MotionPage) {
        if (i == 0) {
            screen(SendPage);
            pickerKnob = 1;
            pickerFrames = 100;
        }
        if (i == 2)
            p.depth = 0;
    } else if (pageId == TimingPage && i == 0) {
        p.model += tModes;
        if (p.model >= modelCount)
            p.model -= modelCount;
    } else if (pageId == TimingPage && i == 1) {
        p.range = 1;
    } else if (pageId == MemoryPage) {
        if (i == 3)
            doMemory();
        else if (i == 0)
            screen(LoopPage);
        else if (i == 1) {
            command = (command + 1) & 3;
            confirm = false;
        }
    } else if (pageId == ScalePage) {
        if (i == 3)
            startEdit(scaleAction);
        else if (i == 2)
            p.transpose = 0;
        else
            screen(NotesPage);
    } else if (pageId == InputPage) {
        if (p.drums() && i == 0)
            screen(RoutePage);
        else if (!p.drums() && !p.source && i == 1)
            p.sharedSteps ^= 1;
    } else if (pageId == RoutePage) {
        if (p.drums() && i == 2) {
            if (assignPad) assignPad = false;
            else armPad(false);
            return;
        }
        // Sharing only changes working destinations. Never allocate an extra
        // sound or modify a slot, level, octave, kit key or saved pattern.
        if (i == 2 && p.out[part].sound < Kit1) {
            if (!confirm) {
                confirm = true;
                return;
            }
            for (auto &o : p.out)
                o.sound = Current;
            preview = 0;
            confirm = false;
            return;
        }
        confirm = false;
        if (i == 0) {
            // A pending pad belongs to the highlighted row only. A blue
            // click must cancel it just as turning blue already does.
            assignPad = false;
            part = part == 2 ? 0 : part + 1;
        }

        if (i == 1) {
            assignPad = false;
            solo(part);
        }
        if (i == 2 && p.out[part].sound >= Kit1)
            assignPad = !assignPad;
        if (i == 3)
            screen(SendPage);
    } else if (pageId == SendPage) {
        if (i == 0 && p.mod >= SynthOchre)
            toggleLink();
        else
            cancelLink();
        if (i == 1)
            solo(0);
        if (i == 2)
            p.depth = 0;
        if (i == 3)
            screen(RoutePage);
    }
}
static bool timedSwitch(int i) {
    return (pageId == RhythmPage && i == 3) || (pageId == LoopPage && (i == 0 || i == 3));
}
static void tapOrHold(int i, bool held) {
    Patch &p = song().p;
    if (pageId == RhythmPage) {
        if (p.model >= tModes)
            p.model = baseMode(p.model);
        else if (held) {
            if (p.model < 3) p.model += 3;
        } else
            p.model = p.model >= 3 ? p.model - 3 : p.model == 2 ? 0 : p.model + 1;
    } else {
        int j = i == 3;
        int f = p.follow[j];
        p.follow[j] = f == Locked ? Follow : held ? Locked : f == Follow ? Fresh : Follow;
        if (p.follow[j] != Locked) p.previous[j] = p.follow[j];
    }
}
static void releasePanel(const Op1fInput &e) {
    unsigned i = e.key - press0;
    if (i >= 4 || !(heldButtons & (1u << i)))
        return;
    unsigned m = op1f_mask();
    bool active = e.mine && e.mode == 7 && !e.shift && (shown & OP1F_SHOWN_UP) &&
                  !(shown & (OP1F_SHOWN_OFF | OP1F_SHOWN_COVERED));
    if (!adjusted && active && !job && timedSwitch(i)) {
        tapOrHold(i, holdReady(i));
        heldButtons &= ~(1u << i);
        ++revision;
        if (!heldButtons)
            cancelGesture();
    } else
        cancelGesture();
    op1f_unmask(m);
}
static void pageKey(int i, bool shift) {
    if (job)
        return;
    if (shift) {
        screen(pageId == i + 4 ? i : i + 4);
        if (i == 3)
            preview = 0;
    } else {
        // T2 always returns from another page to the normal Loop controls.
        bool showRoll = i == LoopPage && pageId == LoopPage && !rollOpen;
        screen(i);
        rollOpen = showRoll;
    }
}
static bool selectHost(unsigned host);
static void releaseKeys() {
    keyPool.reset();
    primeKeys = true;
    top = 0;
    for (auto &bits : down)
        bits = 0;
}
} // namespace dice
extern "C" int knob(const Op1fInput *e) OP1F_NAMED("knob");
extern "C" int knob(const Op1fInput *e) {
    using namespace dice;
    if (e->bytes < 36)
        return 0;
    if (e->what == OP1F_UP) {
        releasePanel(*e);
        return 1;
    }
    if (!e->mine || e->mode != 7 || !(shown & OP1F_SHOWN_UP) ||
        (shown & (OP1F_SHOWN_OFF | OP1F_SHOWN_COVERED)))
        return 0;
    bool shift = e->shift || e->what == OP1F_DOWN_SHIFT;
    bool downEvent = e->what == OP1F_DOWN || e->what == OP1F_DOWN_SHIFT;
    // A quick Shift press can fall entirely between two screen frames.
    // Leave Shift itself with the host and suppress the late encoder click.
    if (heldButtons && (shift || (downEvent && e->key == 38)))
        cancelGesture();
    bool turn = e->what == OP1F_TURN && e->key < 4;
    bool tab = downEvent && e->key >= screen0 && e->key < screen0 + 4;
    bool press = downEvent && e->key >= press0 && e->key < press0 + 4;
    bool clicked = downEvent && e->key >= click0 && e->key < click0 + 4;
    // Leaving an audition via Synth, Drum, Tape or Mixer must end borrowed
    // notes here. The frame callback cannot send note-offs on the live slot.
    bool leave = preview && downEvent && e->key >= 2 && e->key <= 5;
    if (!turn && !tab && !press && !clicked && !leave)
        return 0;
    init();
    if (place > 1 || place != instrument)
        return 0;
    unsigned was = op1f_mask();
    // A kit key is always picked on the keyboard. Consume encoder travel
    // before it can cancel a pending A/B pair or disturb a sounding route.
    if (turn && (shift ? instrument && e->key >= 2
                       : pageId == RoutePage && e->key == 2 &&
                             (instrument || song().p.out[part].sound >= Kit1))) {
        op1f_unmask(was);
        return 1;
    }
    if (shift || clicked || tab || press)
        touched = 0;
    // Keep the Loop mappings. Bring back their labels before changing one.
    // HOLD has its own indicator on the roll, so grey can stay here.
    if (rollOpen && !shift && ((turn && (e->turn >> 10)) ||
        (clicked && e->key != click0 + 2) ||
        (press && timedSwitch(e->key - press0)))) {
        rollOpen = false;
        ++viewGeneration;
    }
    if (press) {
        int i = e->key - press0;
        // A turn may have suppressed the previous click. A new physical
        // down always starts afresh, including Shift and other pages.
        handledPress &= ~(1u << i);
        if (shift || job || !timedSwitch(i)) {
            op1f_unmask(was);
            return 0;
        }
        handledPress |= 1u << i;
        heldButtons |= 1u << i;
        adjusted = false;
        modeHeld = pageId == RhythmPage;
        pressTime[i == 3] = frameMs;
        closeList();
        op1f_unmask(was);
        return 1;
    } else if (clicked) {
        unsigned bit = 1u << (e->key - click0);
        if (handledPress & bit) {
            handledPress &= ~bit;
            op1f_unmask(was);
            return 1;
        }
    }
    // The Shift page tracks its Load knob on each retained picture.
    // Selecting a number cannot change a note or its destination.
    const bool slotTurn = turn && shift && e->key == 1 && !editing();
    if (!slotTurn)
        ++viewGeneration;
    closeList();
    bool held = latch;
    int audition = preview;
    bool routing = !slotTurn && (pageId == RoutePage || (shift && instrument));
    bool pitchControl = !shift && (pageId == SendPage || pageId == MotionPage ||
                                  pageId == NotesPage || pageId == InputPage);
    bool hadPitch = song().p.mod == CurrentPitch;
    if (turn) {
        if (heldButtons && (e->turn >> 10)) {
            if (modeHeld)
                adjusted = true;
            else
                cancelGesture();
        }
        rotate(e->key, e->turn >> 10, shift);
    }
    if (clicked) {
        cancelGesture();
        int i = e->key - click0;
        if (!shift && !job && timedSwitch(i))
            tapOrHold(i, false);
        else
            click(i, shift);
    }
    if (tab)
        pageKey(e->key - screen0, shift);
    if (leave)
        screen(LoopPage);
    bool refresh = pitchControl && (turn || clicked) && (hadPitch || song().p.mod == CurrentPitch);
    ++revision;
    op1f_unmask(was);
    if (held && !latch && !top)
        requestOutput(StopOutput);
    else if (wasPlaying && (routing || preview != audition || (editPreview && !draft.count)))
        requestOutput(CheckRoutes);
    else if (wasPlaying && refresh)
        requestOutput(RefreshPitch);
    return leave ? 0 : 1;
}
extern "C" int key_event(const Op1fKey *e) OP1F_NAMED("key_event");
extern "C" int key_event(const Op1fKey *e) {
    using namespace dice;
    if (e->bytes < 32 || e->host > 1 || e->note > 127 || (e->what != OP1F_DOWN && e->what != OP1F_UP))
        return 0;
    init();
    if (e->host != instrument && (e->what == OP1F_UP || !selectHost(e->host)))
        return 0;
    bool midi = e->from == OP1F_FROM_MIDI;
    if (midi ? (e->key < -53 || e->key > 74) : (e->key < 0 || e->key >= 24))
        return 0;
    unsigned id = midi ? 78 + e->key : 1 + e->key;
    unsigned was = op1f_mask();
    Patch &p = song().p;
    // T1 and T2 show transport state but no individual notes. A chord edit
    // changes the music without invalidating the four encoder drawings.
    if ((pageId > LoopPage && (!p.drums() || assignPad)) || e->shift)
        ++viewGeneration;
    closeList();
    bool hadKey = top != 0;
    bool changedPad = false;
    release(id);
    if (e->what == OP1F_DOWN) {
        bool panel = (shown & OP1F_SHOWN_UP) && !(shown & (OP1F_SHOWN_OFF | OP1F_SHOWN_COVERED));
        if (panel && editing()) {
            if (!job) {
                confirm = false;
                message = OK;
                if (pageId == LearnPage)
                    learn(e->note);
                else {
                    int pc = midi ? int(e->note) : e->key + 5;
                    while (pc >= 12)
                        pc -= 12;
                    flipNote(pc);
                }
            }
        } else if (panel && assignPad && !midi && pageId == RoutePage) {
            Route &r = p.out[part];
            if (p.drums() && r.expression() == AltPad && !assignB) {
                // Leave the old pair sounding until the second key. A page
                // change, turn or Cancel discards the incomplete pair.
                pendingA = e->key;
                assignB = 1;
            } else {
                if (p.drums() && assignB) {
                    if (pendingA >= 0) r.pad = pendingA;
                    r.padB() = e->key;
                } else
                    r.pad = e->key;
                pendingA = -1;
                assignB = assignPad = false;
                changedPad = true;
            }
        } else if (panel && !midi && e->shift && !p.drums()) {
            p.transpose = limit(int(e->note) - (top     ? int(pressed[top].note)
                                                : latch ? (p.source ? played : p.root)
                                                        : 60),
                                -24, 24);
        } else {
            // In Synth a new chord can arrive before the next X clock edge
            // after a short rest. Drum handles fresh starts in tick().
            // Keep the delayed notes during Hold, legato and loop playback.
            if (!hadKey && !latch && p.source && p.follow[1] == Fresh)
                primeKeys = true;
            press(id, e->note, e->velocity);
            played = e->note;
            heldVelocity = e->velocity;
            if (!p.source)
                p.root = e->note;
        }
    }
    if (top) {
        played = pressed[top].note;
        heldVelocity = pressed[top].velocity;
        if (!p.source)
            p.root = played;
    }
    bool released = hadKey && !top && !latch;
    ++revision;
    op1f_unmask(was);
    // The next pulse might never arrive if an external clock has stopped.
    if (released)
        requestOutput(StopOutput);
    else if (wasPlaying && (changedPad || (editPreview && !draft.count) ||
                            !(shown & OP1F_SHOWN_UP)))
        requestOutput(CheckRoutes);
    return 1;
}

namespace dice {
struct Active {
    int left, note, sound, bend, basePitch;
    // Null for an independent gate. During a unison all participants
    // point at the one part currently allowed to bend the physical key.
    Active *owner;
};
static Active voices[3];
static unsigned char gates[3];

// The clock publishes all three lanes in one aligned store. A byte per
// lane holds MIDI note + 1 (including sustained notes) or drum velocity.
// The top byte identifies new synth attacks, including retriggers.
struct RollInput {
    enum { capacity = 64 };
    volatile unsigned pending[capacity];
    volatile unsigned time, epoch;
    void reset() {
        time = 0;
        ++epoch;
    }
};
static RollInput trace;

static volatile bool extrasEnded;
static int soundingOn(int i, const Patch &p) {
    if (p.drums()) {
        static const unsigned char allowed[] = {7, 1, 4, 5, 2};
        return (allowed[preview] & (1 << i)) ? Current : Off;
    }
    if (!preview)
        return p.out[i].sound;
    static constexpr unsigned char masks[] = {0, 1, 4, 5, 2};
    return masks[preview] & (1 << i) ? (p.out[i].sound ? p.out[i].sound : Current) : Off;
}
static int destinationFor(int i, const Patch &p) {
    int target = soundingOn(i, p);
    // A slot can become current between display frames. The frame's cached
    // slot belongs to the link prompt, not the real-time note queue.
    return target >= Synth1 && info && target - Synth1 == info->live ? Current : target;
}
// All three parts can usually check the current synth without consulting
// the SDK slot table. Explicit slots still follow live slot changes.
static inline __attribute__((always_inline)) bool stillRouted(int i, const Active &a,
                                                               const Patch &p) {
    const Route &r = p.out[i];
    if (!r.level)
        return false;
    if (p.drums())
        return soundingOn(i, p) && (a.note == 53 + r.pad ||
            (r.expression() == AltPad && a.note == 53 + r.padB()));
    if (!preview && r.sound == Current)
        return a.sound == Current;
    return a.sound == destinationFor(i, p) && (a.sound < Kit1 || a.note == 53 + r.pad);
}
// Only three parts exist. When one leaves a unison there are one or
// two gates left. Keep the original driver until it leaves, then hand
// its last bend to one survivor. The last gate sends the only note-off.
static __attribute__((noinline)) void leaveUnison(Active &a) {
    Active *driver = a.owner;
    a.owner = nullptr;
    a.left = 0;
    Active *next = nullptr, *other = nullptr;
    for (auto &v : voices)
        if (v.owner == driver) {
            if (!next)
                next = &v;
            else
                other = &v;
        }
    bool handoff = driver == &a;
    if (handoff) {
        driver = next;
        driver->bend = a.bend;
    }
    next->owner = other ? driver : nullptr;
    if (other)
        other->owner = driver;
    // Queue the new owner's X pitch and Y bend for the end of the
    // current release pass. Solo also works when the clock is stopped.
    if (handoff)
        requestOutput(RefreshPitch);
}
static void finish(Active &a) {
    if (!a.left)
        return;
    if (a.owner) {
        leaveUnison(a);
        return;
    }
    if (a.sound == Current)
        op1f_note_off(&CARD, a.note, OP1F_NOTE_NO_MIDI);
    else if (!op1f_extra_note_off(&CARD, a.sound - Synth1, a.note)) {
        // A full release queue makes the base release all extras. Drop
        // those gates now so they can't suppress new attacks this tick.
        for (auto &other : voices)
            if (other.sound >= Synth1)
                other.left = 0;
        warn(1);
    }
    a.left = 0;
}
static void silence() {
    bool extras = false;
    for (auto &a : voices) {
        if (!a.left)
            continue;
        if (a.sound == Current)
            finish(a);
        else {
            extras = true;
            a.left = 0;
        }
    }
    // One stop also covers queued extra notes, without filling the queue with offs.
    if (extras)
        op1f_extra_stop(&CARD);
    wasPlaying = false;
}
// A key (audio thread) can interrupt a tick in the middle of a note-on.
// Only lock the ownership flags. All calls that play or release notes run
// with interrupts restored. The writer finishes any pending release on exit.
static volatile bool writingOutput;
static volatile unsigned pendingOutput;
static bool takeOutput(unsigned action) {
    unsigned was = op1f_mask();
    bool acquired = !writingOutput;
    if (acquired)
        writingOutput = true;
    else
        pendingOutput |= action;
    op1f_unmask(was);
    return acquired;
}
static inline void bendNote(Active &a, int pitch, int movement) {
    int cents = limit(pitch - a.basePitch + movement, -4800, 4800);
    if (cents != a.bend && (!a.owner || a.owner == &a) &&
        op1f_note_bend(&CARD, a.note, cents))
        a.bend = cents;
}
// A release arriving during a note-on must run before the writer is
// free. Keep ownership while a deferred request needs draining.
static inline __attribute__((always_inline)) unsigned finishOutput() {
    unsigned was = op1f_mask();
    unsigned action = pendingOutput;
    if (action)
        pendingOutput = 0;
    else
        writingOutput = false;
    op1f_unmask(was);
    return action;
}
static void returnOutput(unsigned action) {
    do {
        if ((action & StopOutput) || (editPreview && !draft.count && wasPlaying)) {
            silence();
        } else if (action) {
            // A held note can outlast the external clock. Reapply its X pitch
            // immediately on a Send edit, without drawing another X or Y value.
            const Song &s = song();
            int movement = (action & RefreshPitch) && s.p.mod == CurrentPitch
                               ? s.eg.modulation(s.p) : 0;
            for (int i = 0; i < 3; ++i) {
                Active &a = voices[i];
                if (!a.left)
                    continue;
                if ((action & CheckRoutes) && !stillRouted(i, a, s.p))
                    finish(a);
                else if ((action & RefreshPitch) && a.sound == Current)
                    bendNote(a, s.eg.volt[i].value, movement);
            }
        }
        action = finishOutput();
    } while (action);
}
static void requestOutput(unsigned action) {
    if (takeOutput(action))
        returnOutput(action);
}
// Open Field advertises room for ONE extra. Simultaneous note-ons can
// all see the same reading before the audio thread runs. For three
// different synths use the host's 60k reserve for each extra and 31k
// for the live note, as in the previous Current/Main layout.
// These estimates cannot cover every engine, effect or release.
static constexpr unsigned extraUnits = 31, leadUnits = 16;
static constexpr unsigned threeLimit = 256 - 3 * extraUnits;
static constexpr unsigned twoLimit = 256 - leadUnits - 2 * extraUnits;
static constexpr unsigned oneLimit = 256 - leadUnits - extraUnits;
static __attribute__((noinline)) int guardChord(const Patch &p, unsigned load, int attacks = 7) {
    if (!info || load < threeLimit)
        return attacks;
    // T1 can audition Main and Answer together. In that view Pulse
    // contributes no attack, even if its clock fires on the same tick.
    if (preview) {
        if (preview != 3) return attacks;
        attacks &= 5;
        if (attacks != 5) return attacks;
    }
    const int now = info->live;
    if (unsigned(now) >= 8)
        return attacks;
    int used = 0, liveBit = 0;
    for (int i = 0; i < parts; ++i) {
        if (preview && i == 1) continue;
        const Route &r = p.out[i];
        if (!r.level || r.sound < Current || r.sound >= Kit1)
            return attacks;
        const int slot = r.sound == Current ? now : r.sound - Synth1;
        if (used & (1 << slot))
            return attacks; // shared sound
        used |= 1 << slot;
        if (slot == now)
            liveBit = 1 << i;
    }
    // Keep the live part wherever it is routed. When only extras
    // coincide reserve space for those attacks only, in row order.
    const int liveAttack = attacks & liveBit;
    int extras = attacks & ~liveBit;
    if (!(extras & (extras - 1)))
        return attacks;
    if (!info->room) {
        warn(3);
        return liveAttack;
    }
    int keep = liveAttack;
    if (liveAttack) {
        if (load < twoLimit) return attacks;
        if (load < oneLimit) keep |= extras & -extras;
    } else {
        // The existing host check still applies to each individual note.
        for (int bit = 1; bit <= 4; bit <<= 1) {
            if (!(extras & bit)) continue;
            load += extraUnits;
            if (load >= 256) break;
            keep |= bit;
        }
    }
    if (keep != attacks)
        warn(keep == 3 ? AnswerRest : keep == 1 && attacks == 7 ? BothRest : 3);
    return keep;
}
static inline __attribute__((always_inline)) int synthDestination(int i, const Patch &p) {
    if (preview) return destinationFor(i, p);
    int target = p.out[i].sound;
    return target >= Synth1 && info && target - Synth1 == info->live ? Current : target;
}
// Called only by the synth tick. Extra notes have no continuous
// pitch queue, so only the live part needs an X or Y bend check.
template <bool shared>
static inline __attribute__((always_inline)) unsigned sustain(int i, const Patch &p,
                                                              const FrameEvents &e, int movement,
                                                              int liveRoute) {
    Active &a = voices[i];
    if (!a.left) return 0;
    const Route &r = p.out[i];
    if (a.left <= 1 || (e.mask & (1 << i)) || !r.level) {
        finish(a);
        return 0;
    }
    const int target = shared ? Current
                     : preview ? destinationFor(i, p)
                     : r.sound == liveRoute ? Current : r.sound;
    if (a.sound != target || (target >= Kit1 && a.note != 53 + r.pad)) {
        finish(a);
        return 0;
    }
    --a.left;
    if (a.sound == Current)
        bendNote(a, e.pitch[i], movement);
    return unsigned(a.note + 1) << (i * 8);
}
template <bool shared>
#ifdef __bfin__
__attribute__((optimize("unroll-loops")))
#endif
static unsigned playSynth(Patch &p, FrameEvents &e) {
    unsigned hits = 0;
    int movement = p.mod == CurrentPitch ? song().eg.modulation(p) : 0;
    // A lost-record overflow makes the base stop every pending/held extra.
    // Do not let those old gates suppress a new attack on the same note.
    if (extrasEnded) {
        extrasEnded = false;
        for (auto &a : voices)
            if (a.sound >= Synth1)
                a.left = 0;
    }
    if (voices[0].left | voices[1].left | voices[2].left) {
        // Use one view of the live slot for all three releases. Attacks
        // below still check the host again before sending a new note.
        const int liveRoute = shared || !info ? -1 : info->live + Synth1;
        hits = sustain<shared>(0, p, e, movement, liveRoute);
        hits |= sustain<shared>(1, p, e, movement, liveRoute);
        hits |= sustain<shared>(2, p, e, movement, liveRoute);
    }
    if (!e.mask)
        return hits;
    // The original mask has already released every retriggered gate.
    // Filter new attacks and their screen marks only, never the clocks.
    if (!shared && info && (e.mask & (e.mask - 1))) {
        unsigned load = info->load;
        if (load >= threeLimit)
            e.mask = guardChord(p, load, e.mask);
    }
    for (int i = 0; i < 3; ++i) {
        if (!(e.mask & (1 << i)) || (pendingOutput & StopOutput))
            continue;
        Route &r = p.out[i];
        const int target = shared ? Current : synthDestination(i, p);
        if (!target || !r.level)
            continue;
        // Respect the host's reserve for a new extra attack before its
        // full budget is spent. Never hold up releases or the current synth.
        if (target != Current && info && !info->room) {
            e.mask &= ~(1 << i);
            warn(3);
            continue;
        }
        int offset = 0, bend = 0, n = 53 + r.pad;
        if (target < Kit1) {
            // Bias by 16 octaves for unsigned rounding, including saved bends.
            offset = hundreds(e.pitch[i] + 19250) - 192;
            bend = e.pitch[i] - offset * 100 + movement;
            n = (p.source ? 60 : p.root) + p.transpose + r.octave * 12 + offset;
            while (n < 0)
                n += 12;
            while (n > 127)
                n -= 12;
        }
        // A live synth accepts one note-on per key. Keep all of the
        // matching gates, including a longer note arriving on a later tick.
        Active *match = nullptr;
        for (auto &v : voices)
            if (v.left && v.sound == target && v.note == n) {
                match = &v;
                break;
            }
        bool ok = false;
        if (match) {
            if (target != Current)
                continue;
            if (!match->owner)
                match->owner = match;
            voices[i].owner = match->owner;
            ok = true;
        } else if (target == Current) {
            ok = bend ? op1f_note_on_at(&CARD, n, e.velocity[i], OP1F_NOTE_NO_MIDI, bend)
                      : op1f_note_on(&CARD, n, e.velocity[i], OP1F_NOTE_NO_MIDI);
        } else if (joined)
            ok = op1f_extra_note_on(&CARD, target - Synth1, n, e.velocity[i]);
        if (ok) {
            Active &a = voices[i];
            gates[i] = 4;
            a.left = e.gate[i];
            a.note = n;
            a.sound = target;
            a.bend = bend;
            a.basePitch = offset * 100;
            hits |= (unsigned(n + 1) << (i * 8)) | (1u << (24 + i));
        } else {
            e.mask &= ~(1 << i);
            warn(1);
        }
    }
    return hits;
}
static inline __attribute__((always_inline)) unsigned sound(Patch &p, FrameEvents &e) {
    if (p.out[1].sound == Current && p.out[0].sound == Current && p.out[2].sound == Current && !preview)
        return playSynth<true>(p, e);
    return playSynth<false>(p, e);
}
// A Drum hit always uses the current kit. One pad can have only one live
// gate. Retrigger an older hit, and coalesce simultaneous hits on the same
// pad (Main first, then Pulse, then Answer). There is no continuous bend.
static inline int drumDelta(int x, int range, bool pitch) {
    static const unsigned char span[] = {16, 32, 56, 2, 5, 7};
    int d = modulationPercent(ab(x) * span[range + (pitch ? 3 : 0)] + 3000);
    return x < 0 ? -d : d;
}
static inline void endPad(Active &a) {
    op1f_note_off(&CARD, a.note, OP1F_NOTE_NO_MIDI);
    a.left = 0;
}
// On a rest only count gates. No synth unison or pitch checks. On a
// hit remember the pads still ringing to avoid scanning for collisions.
static inline __attribute__((always_inline)) unsigned expirePad(Active &a, bool attack) {
    if (!a.left) return 0;
    if (attack || a.left == 1) {
        endPad(a);
        return 0;
    }
    --a.left;
    return 1u << (a.note - 53);
}
static __attribute__((noinline)) unsigned drumSound(const Patch &p, FrameEvents &e) {
    unsigned hits = 0;
    unsigned held = expirePad(voices[0], e.mask & 1);
    held |= expirePad(voices[1], e.mask & 2);
    held |= expirePad(voices[2], e.mask & 4);
    if (!e.mask)
        return hits;
    unsigned struck = 0;
    for (int i = 0; i < parts; ++i) {
        if (!(e.mask & (1 << i)) || (pendingOutput & StopOutput))
            continue;
        const Route &r = p.out[i];
        if (!r.level || (preview && !soundingOn(i, p)))
            continue;
        int x = e.pitch[i], mode = r.expression();
        int pad = mode == AltPad && x > 1200 ? r.padB() : r.pad;
        unsigned bit = 1u << pad;
        if (struck & bit)
            continue;
        int n = pad + 53;
        if (held & bit)
            for (auto &v : voices)
                if (v.left && v.note == n)
                    endPad(v);
        int velocity = e.velocity[i], cents = 0;
        if (mode == Accent)
            velocity = limit(velocity + drumDelta(x, p.xRange, false), 1, 127);
        else if (mode == Tune)
            cents = drumDelta(x, p.xRange, true) * 100;
        bool ok = cents ? op1f_note_on_at(&CARD, n, velocity, OP1F_NOTE_NO_MIDI, cents)
                        : op1f_note_on(&CARD, n, velocity, OP1F_NOTE_NO_MIDI);
        if (!ok) {
            warn(1);
            continue;
        }
        struck |= bit;
        hits |= unsigned(velocity) << (i * 8);
        voices[i] = {e.gate[i], n, Current, cents, 0, nullptr};
        gates[i] = 4;
    }
    return hits;
}
// A save can land anywhere between two t2 pulses. Move only the clocks
// to the next edge. Never draw a new random number or skip a loop entry.
// Called on the staged pattern, outside both the tick and the critical section.
static void cuePattern(Engine &eg) {
    eg.cachedClock = -1; // Rebuild the clock cache against the current Field tempo.
    if (eg.first || eg.phase >= unity)
        return;
    // Keep a separately divided X clock aligned with the new edge, and
    // count the rest of the saved gap when measuring the next glide.
    if (eg.step > 0) {
        int skipped = quotient(unity - eg.phase + eg.step - 1, eg.step);
        for (int &elapsed : eg.elapsed)
            elapsed = limit(elapsed + skipped, 0, 32768);
        if (eg.previousClock >= 4) {
            int period = 96 >> (eg.previousClock - 4);
            int shift = skipped - quotient(skipped, period) * period;
            eg.externalWait -= shift;
            if (eg.externalWait < 0)
                eg.externalWait += period;
        }
    }
    Rhythm &r = eg.rhythm;
    if (r.previousModel == 1 || r.previousModel == 4) {
        for (int i = 0; i < 2; ++i) {
            unsigned span = r.denominator[i] * unity;
            unsigned pos = r.progress[i] + (unity - eg.phase) * r.numerator[i];
            r.progress[i] = pos - quotient(pos, span) * span;
        }
    }
    eg.phase = unity;
}
// The next t2 edge may fall partway through a Field tick. A same-speed
// change must keep that fraction and the divider's rounding remainder.
// Only the clock and an unchanged Drum Y motion cross the boundary.
static __attribute__((noinline)) bool continueClock(const Song &old, Song &next) {
    const Patch &a = old.p, &b = next.p;
    const Engine &from = old.eg;
    Engine &to = next.eg;
    if (b.drums() && a.xClock == b.xClock && a.divider == b.divider &&
        a.ySteps == b.ySteps && a.ySpread == b.ySpread && a.yBias == b.yBias) {
        to.volt[3] = from.volt[3];
        to.remainingY = from.remainingY;
        to.lastPeriod[1] = from.lastPeriod[1];
        to.elapsed[1] = from.elapsed[1];
        if (b.xClock >= 4 && from.previousClock == b.xClock) {
            to.externalWait = from.externalWait;
            to.previousClock = b.xClock;
        }
    }
    if (a.range != b.range || a.freeRate != b.freeRate ||
        (b.freeRate ? a.freeBpm != b.freeBpm : a.rate != b.rate))
        return false;
    // setRate will still react to changes in tempo or rate modulation.
    to.cachedBpm = from.cachedBpm;
    to.cachedClock = from.cachedClock;
    to.cachedStep = from.cachedStep;
    to.first = 0;
    to.phase = from.phase;
    if (a.jitter == b.jitter && a.mod == b.mod)
        to.drift = from.drift;
    Rhythm &r = to.rhythm;
    if (b.drums() && r.remain && (b.model == 1 || b.model == 4)) {
        // The staged group has advanced to the exact edge. Account for
        // the same fraction on its two divided clocks. Zero is a hit.
        for (int i = 0; i < 2; ++i) {
            if (!r.progress[i]) r.progress[i] = r.denominator[i] * unity;
            r.progress[i] += (from.phase - unity) * r.numerator[i];
        }
    }
    return true;
}
static void swapSong(bool keepClock = false) {
    if (warning == AnswerRest || warning == BothRest)
        warningFrames = 0;
    int prior = live;
    Song &next = pendingSong();
    live = staged;
    staged = prior;
    currentSong = &next;
    if (!keepClock) transport.error = 0;
    // A saved Keys phrase already has its own delayed notes.
    primeKeys = next.p.source && (next.p.follow[1] == Fresh || !next.eg.x[0].external);
    lastTickMs = frameMs;
    idleTicks = 0;
    if (top && !next.p.source)
        next.p.root = pressed[top].note;
    // A queued pattern starts without the preceding pattern’s gate marks.
    for (int i = 0; i < parts; ++i) {
        gates[i] = 0;
    }
    preview = 0;
    newGroups = restartGroups = 0;
    screen(LoopPage);
    // Only the shortcut can originate on Roll. Ordinary loads keep
    // returning to the Loop controls, even after a cancelled shortcut.
    rollOpen = recallRoll;
    notify(Recalled);
    job = Idle;
}
// The SDK stops a sequencer on instrument change, but may resume it
// with a tick or a key instead of a fresh RUN_ON. Ignore stale stop/up
// notifications. Never send a previous instrument's offs to a new host.
static __attribute__((noinline)) bool selectHost(unsigned host) {
    if (host > 1)
        return false;
    bool stopExtras = false;
    unsigned was = op1f_mask();
    if (instrument != host) {
        if (writingOutput) {
            op1f_unmask(was);
            return false;
        }
        int prior = live;
        live = parked;
        parked = prior;
        currentSong = &patterns[live].data;
        instrument = host;
        // A late STOP cannot release these after the live slot changes.
        // Only extra notes belong to this card independently of the host.
        for (auto &a : voices) {
            if (a.left && a.sound >= Synth1)
                stopExtras = true;
            a.left = 0;
            a.owner = nullptr;
        }
        extrasEnded = false;
        for (auto &g : gates) g = 0;
        releaseKeys();
        wasPlaying = latch = false;
        trace.reset();
        heldVelocity = 108;
        played = song().p.root;
        preview = newGroups = idleTicks = 0;
        job = Idle;
        command = Select;
        group = restartGroups = 3;
        transport.error = 0;
        song().eg.cachedClock = -1;
        int temp = part; part = otherPart; otherPart = temp;
        temp = slot; slot = otherSlot; otherSlot = temp;
        available = checkedSlots = 0;
        linkedSlot = liveSlot = -1;
        capabilities = warningFrames = 0;
        screen(LoopPage);
        ++revision;
    }
    op1f_unmask(was);
    if (stopExtras)
        op1f_extra_stop(&CARD);
    return true;
}
} // namespace dice
extern "C" void run_event(unsigned host, unsigned how) OP1F_NAMED("run_event");
extern "C" void run_event(unsigned host, unsigned how) {
    using namespace dice;
    if (host > 1 || (!how && host != instrument))
        return;
    init();
    if (host != instrument && !selectHost(host))
        return;
    requestOutput(StopOutput);
    unsigned was = op1f_mask();
    releaseKeys();
    latch = false;
    preview = 0;
    newGroups = 0;
    if (job == Recall)
        swapSong();
    if (!job)
        screen(LoopPage);
    if (!how)
        restartGroups = 3;
    ++revision;
    op1f_unmask(was);
}
extern "C" void tick(const Op1fTick *b) OP1F_NAMED("tick");
extern "C" void tick(const Op1fTick *b) {
    if (b->bytes < 32)
        return;
    using namespace dice;
    init();
    if (b->host != instrument && !selectHost(b->host))
        return;
    if (!top && !latch && !wasPlaying && job != Recall) {
        if (idleTicks < 500000)
            ++idleTicks;
        return;
    }
    if (!takeOutput(0))
        return;
    // silence() releases the previous pattern's notes on a live swap.
    // Sample play state before that release so Hold and legato keep time.
    const bool starting = !wasPlaying;
    const bool startKit = instrument && starting;
    if (job == Recall) {
        const Song &old = song();
        bool playing = !startKit && wasPlaying && (top || latch) && !b->jumped && !old.eg.first;
        if (!playing || old.eg.phase >= unity) {
            bool carry = playing && continueClock(old, pendingSong());
            if (voices[0].left | voices[1].left | voices[2].left)
                silence();
            swapSong(carry);
            ++revision;
        }
    }
    if (!top && !latch) {
        if (idleTicks < 500000)
            ++idleTicks;
        if (wasPlaying)
            silence();
        returnOutput(0);
        return;
    }
    Song &s = song();
    Patch &p = s.p;
    Engine &eg = s.eg;
    bool reset = startKit || b->jumped;
    // Account both for a stopped host clock and a rest while the clock runs.
    if (!reset && eg.cachedStep > 0 && (idleTicks || unsigned(frameMs - lastTickMs) > 3000)) {
        unsigned beats = quotient(4 * unity, eg.cachedStep);
        unsigned us = limit(b->us, 1, 62500);
        unsigned thousands = fixedQuotient(beats, 1000);
        unsigned ms = thousands * us + (beats - thousands * 1000) * us / 1000;
        if ((idleTicks > beats && idleTicks > unsigned(limit(b->tempo, 1000, 99900)) * 48 / 1000) ||
            (unsigned(frameMs - lastTickMs) > 3000 && unsigned(frameMs - lastTickMs) > ms))
            reset = true;
    }
    lastTickMs = frameMs;
    idleTicks = 0;
    if (reset)
        restartGroups = 3;
    if (starting || ((restartGroups | newGroups) & 1)) {
        trace.reset();
        drumPulses = 0;
    }
    if (restartGroups || newGroups) {
        if (reset || (newGroups & 2))
            primeKeys = true;
        if ((restartGroups | newGroups) & 1) {
            if (wasPlaying)
                silence();
        }
        if (restartGroups)
            eg.restart(p, restartGroups, false);
        if (newGroups)
            eg.restart(p, newGroups, true);
        newGroups = restartGroups = 0;
    }
    wasPlaying = true;
    FrameEvents e;
    const Tuning &tuning = editPreview ? draft : p.tuning;
    if (p.source && primeKeys && keyPool.count) {
        primeKeys = false;
        // All t1 / all t3 can strike a part before the selected clock
        // fires. Also seed both delays for the first two shared steps.
        // No extra draws, triggers or advances through the loop.
        for (int i = 0; i < 3; ++i) {
            eg.sourceHistory[i] = played * 100;
            if (p.xClock) {
                Curve &v = eg.volt[i];
                v.begin((played - 60) * 100, 50, 1);
            }
        }
    }
    eg.process<false>(p, tuning, transport, b->tempo, heldVelocity, (played - 60) * 100, e,
                      &keyPool);
    if (e.master)
        ++drumPulses;
    unsigned hits = 0;
    // Skip the voice pass on rests only after advancing all X/Y curves.
    if (!tuning.count || (pendingOutput & StopOutput))
        silence();
    else if (e.mask || (voices[0].left | voices[1].left | voices[2].left) || extrasEnded) {
        hits = p.drums() ? drumSound(p, e) : sound(p, e);
    }
    unsigned time = trace.time;
    trace.pending[time & (RollInput::capacity - 1)] = hits;
    trace.time = time + 1;
    if (eg.overflow) {
        warn(2);
        eg.overflow = 0;
    }
    ++revision;
    if (editPreview && !draft.count)
        returnOutput(0);
    else if (unsigned action = finishOutput())
        returnOutput(action);
}

namespace dice {
// Only the frame callback touches disk. The second Song is a staging buffer.
// A frame interrupted by a tick retries the snapshot rather than saving torn state.
static unsigned digest(const void *data, unsigned size) {
    const unsigned char *p = (const unsigned char *)data;
    unsigned v = 2166136261u;
    for (unsigned i = 0; i < size; ++i)
        v = (v ^ p[i]) * 16777619u;
    return v;
}
static unsigned check(const unsigned *v) {
    unsigned hash = 2166136261u;
    for (int i = 0; i < 9; ++i)
        hash = (hash ^ v[i]) * 16777619u;
    return hash;
}
struct ScaleFile {
    unsigned sig, n;
    Tuning scales[slotCount];
    unsigned sum;
};
static ScaleFile bank;
static const char *const files[] = {"loop1.bin", "loop2.bin", "loop3.bin", "loop4.bin",
                                    "loop5.bin", "loop6.bin", "loop7.bin", "loop8.bin"};
static const char *const drumFiles[] = {"drum1.bin", "drum2.bin", "drum3.bin", "drum4.bin",
                                        "drum5.bin", "drum6.bin", "drum7.bin", "drum8.bin"};
static const char *patternName(int i) { return instrument ? drumFiles[i] : files[i]; }
static unsigned patternSignature() { return instrument ? 0x44494410u : 0x44495003u; }
static int readBank() {
    int n = op1f_read(&CARD, 0, "scales3.bin", &bank, sizeof(bank));
    if (n == OP1F_NOT_NOW)
        return 0;
    if (n == OP1F_NO_FILE) {
        unsigned old[10];
        n = op1f_read(&CARD, 0, "scales.bin", old, sizeof(old));
        if (n == OP1F_NOT_NOW)
            return 0;
        bank.n = 0;
        if (n != OP1F_NO_FILE) {
            if (n != sizeof(old) || old[0] != 0x44494301u || old[9] != check(old))
                return -1;
            for (unsigned i = 0; i < slotCount; ++i)
                if (old[i + 1]) {
                    if (bank.n != i || old[i + 1] > 4095)
                        return -1;
                    keyboard(bank.scales[bank.n++], old[i + 1]);
                }
        }
    } else {
        if (n != sizeof(bank) || bank.sig != 0x44495303u || bank.n > 8 ||
            bank.sum != digest(&bank, sizeof(bank) - 4))
            return -1;
        for (unsigned i = 0; i < bank.n; ++i)
            if (!validScale(bank.scales[i]))
                return -1;
    }
    for (unsigned i = 0; i < bank.n; ++i)
        copyTo(custom[i], bank.scales[i]);
    used = bank.n;
    return 1;
}
static bool validLoop(const Memory &a) { return unsigned(a.head) < 16 && unsigned(a.index) < 16; }
static bool validSong(const Song &s, bool drums = false) {
    const Patch &p = s.p;
    const Engine &eg = s.eg;
    const Rhythm &r = eg.rhythm;
    if (drums ? (!p.drums() || p.source || (p.mod >= CurrentPitch && p.mod < FxBlue))
              : unsigned(p.scale) >= builtins + 8)
        return false;
    if (drums) {
        // Kit Y rounds directly to the nearest equally weighted semitone.
        if (p.tuning.count != 12) return false;
        for (int i = 0; i < 12; ++i)
            if (p.tuning.cents[i] != 100 * i || p.tuning.weight[i] != 255)
                return false;
    }
    if (!validScale(p.tuning) ||
        unsigned(p.length - 1u) >= 16 || unsigned(p.deja) > 100 || unsigned(p.model) >= modelCount ||
        unsigned(p.rate) > 8 || unsigned(p.mode) > 2 || unsigned(p.xClock) > 7 ||
        unsigned(p.divider) > 11 || unsigned(p.range) >= rangeCount || unsigned(p.xRange) > 2 ||
        unsigned(p.mod) >= ModCount || unsigned(p.modSource) > 3 || p.depth < -100 ||
        p.depth > 100 || p.transpose < -24 || p.transpose > 24 || unsigned(p.root) > 127 ||
        p.freeBpm < 20 || p.freeBpm > 300 || unsigned(p.freeRate) > 1 || unsigned(p.source) > 1 ||
        p.extended > 1 || p.sharedSteps > (drums ? 0 : 1) || unsigned(p.jitter) > 100 || unsigned(p.width) > 100 ||
        unsigned(p.variation) > 100 || unsigned(p.tBias) > 100 || unsigned(p.spread) > 100 ||
        unsigned(p.xBias) > 100 || unsigned(p.steps) > 100 || unsigned(p.ySteps) > 100 ||
        unsigned(p.ySpread) > 100 || unsigned(p.yBias) > 100)
        return false;
    for (int i = 0; i < 2; ++i)
        if (unsigned(p.follow[i]) > 2 || unsigned(p.previous[i]) > 1 ||
            unsigned(r.numerator[i]) > 16 || unsigned(r.denominator[i]) > 16 ||
            unsigned(r.progress[i]) > 32 * unity || unsigned(r.width[i]) > 32768 ||
            ((r.previousModel == 1 || r.previousModel == 4) &&
             (!r.numerator[i] || !r.denominator[i])))
            return false;
    for (int i = 0; i < 3; ++i) {
        const Route &o = p.out[i];
        if (drums ? (unsigned(o.expression()) > AltPad || unsigned(o.padB()) > 23 ||
                     unsigned(eg.volt[i].value + 6000u) > 12000 || eg.volt[i].increment)
                  : (unsigned(o.sound) > LastKit || o.octave < -4 || o.octave > 4))
            return false;
        if (unsigned(o.pad) > 23 || unsigned(o.level) > 100 || !validLoop(eg.x[i]) ||
            unsigned(eg.elapsed[i]) > 32768 || unsigned(eg.lastPeriod[i]) > 32768 ||
            unsigned(eg.sourceHistory[i]) > 12700)
            return false;
    }
    for (const Curve &v : eg.volt)
        if (unsigned(v.value + 16000u) > 32000 || unsigned(v.target + 16000u) > 32000 ||
            unsigned(v.from + 16000u) > 32000 || unsigned(v.phase) > 32768 ||
            unsigned(v.slope) > 32768 || unsigned(v.blend) > 32768 || unsigned(v.curve) > 32768 ||
            unsigned(v.level) > 7 || unsigned(v.increment) > 32768)
            return false;
    return validLoop(eg.t) && validLoop(eg.y) && unsigned(r.drumIndex) < 18 &&
           unsigned(r.drumStep) < 8 && unsigned(r.pending) < 4 && unsigned(r.remain) < 21 &&
           unsigned(r.ratioPair) <= 16 && unsigned(r.jitterFactor) <= 32768 &&
           unsigned(eg.phase) <= 2 * unity && unsigned(eg.step) <= unity &&
           unsigned(eg.drift + 3u * unity) <= 6 * unity && unsigned(eg.remainingY) < 65 &&
           unsigned(eg.externalWait) < 97 && unsigned(eg.cachedStep) <= unity &&
           unsigned(eg.first) <= 1 && unsigned(eg.previousClock) <= 7;
}
static void requestSounds(const Patch &p) {
    if (joined || p.drums())
        return;
    for (const auto &o : p.out)
        if (o.level && o.sound >= Synth1 && o.sound - Synth1 != liveSlot) {
            joined = op1f_extra_join(&CARD) != 0;
            break;
        }
}
// Load a kit at the next live t2, regardless of the step it was saved on.
// All seeking happens on the display thread, with no simulated clock ticks,
// note calls or new random draws. Memory::get advances before reading.
static unsigned wrapPosition(unsigned n, unsigned span) {
    // The saved loop length is 1..16, even for a very long performance.
    // Compute the whole-loop count exactly with a 32-bit reciprocal.
    static const unsigned inverse[] = {0,0,~0u/2,~0u/3,~0u/4,~0u/5,~0u/6,~0u/7,
        ~0u/8,~0u/9,~0u/10,~0u/11,~0u/12,~0u/13,~0u/14,~0u/15,~0u/16};
    if (n < span) return n;
    if (!(span & (span - 1))) return n & (span - 1);
    unsigned remainder = n - multiplyHigh(n, inverse[span]) * span;
    return remainder < span ? remainder : remainder - span;
}
static int beforeStep(unsigned count, unsigned length) {
    return count ? int(wrapPosition(count - 1, length)) : int(length - 1);
}
// Count triggers in a saved sequence without replaying it in real time.
// A repeated word at the start of a group marks a whole cycle we can skip.
// There are at most 16 different starting words. The eight-hit Drums
// phrase only checks at its downbeat, after its first pending decision.
static void cueGenerator(const Patch &p, Engine &eg, unsigned pulses, int bias, unsigned *side) {
    struct Point { unsigned short pulse, main, answer; };
    Point seen[16];
    unsigned visited = 0, done = 0;
    bool skipped = false;
    Rhythm &r = eg.rhythm;
    const bool divided = p.model == 1 || p.model == 4;
    while (done < pulses) {
        unsigned index = wrapPosition(done, p.length);
        if (!skipped && (divided || (done && (p.model != 2 || !r.drumStep)))) {
            Point &point = seen[index];
            if (visited & (1u << index)) {
                unsigned span = done - point.pulse;
                unsigned passes = quotient(pulses - done, span);
                done += passes * span;
                side[0] += passes * (side[0] - point.main);
                side[1] += passes * (side[1] - point.answer);
                if (done == pulses) break;
                skipped = true;
            } else {
                visited |= 1u << index;
                point.pulse = done;
                point.main = side[0];
                point.answer = side[1];
            }
        }
        // In Drums only the eighth decision chooses another row.
        // Count the preceding hits from the row already in use. Only
        // the final decision needs scheduling to prime the next hit.
        if (p.model == 2 && pulses - done > 1) {
            unsigned skip = pulses - done >= 8 ? 7 : pulses - done - 1;
            const auto *row = drums + 8 * r.drumIndex;
            for (unsigned i = 0; i < skip; ++i) {
                int mask = i ? row[i] : r.pending;
                side[0] += mask & 1;
                side[1] += mask >> 1;
            }
            r.previousModel = 2;
            r.drumStep = skip;
            r.pending = row[skip];
            index = wrapPosition(index + skip, p.length);
            done += skip;
        }
        unsigned word = eg.t.words[(eg.t.head + 16 - p.length + index) & 15];
        int mask = r.schedule(p, word, bias, 0, p.width);
        if (!divided) {
            side[0] += mask & 1;
            side[1] += mask >> 1;
            ++done;
            continue;
        }
        // Bursts and Ratios choose a pair of divisions per group. Advance
        // both fractions together, including the last partial group.
        unsigned span = r.remain + 1;
        unsigned count = pulses - done < span ? pulses - done : span;
        r.remain = span - count;
        for (int i = 0; i < 2; ++i) {
            unsigned n = r.numerator[i] * count, d = r.denominator[i];
            unsigned whole = quotient(n, d);
            r.progress[i] = (n - whole * d) * unity;
            side[i] += whole + (r.progress[i] != 0);
        }
        done += count;
    }
}
static void cueDrum(Song &next, unsigned pulses) {
    const Patch &p = next.p;
    Engine &eg = next.eg;
    eg.restart(p, 1, false);
    eg.cachedClock = -1;
    if (!pulses)
        return;
    Rhythm &r = eg.rhythm;
    eg.t.index = beforeStep(pulses, p.length);
    const int bias = pct(p.tBias + (p.mod == RhythmBias ? eg.modulation(p) : 0));
    unsigned side[2] = {0, 0};
    if (p.model >= tModes) {
        // A beat's length and X loop length need not match. Count actual
        // kick and snare triggers, including complete passes through the beat.
        const Beat &beat = beats[beatBank(p.model) - 1];
        unsigned passes = quotient(pulses, beat.steps);
        r.drumStep = pulses - passes * beat.steps;
        r.previousModel = p.model;
        for (int i = 0; i < beat.steps; ++i) {
            int mask = beatMask(beat, i, bias);
            unsigned count = passes + (i < r.drumStep);
            if (mask & 1) side[0] += count;
            if (mask & 2) side[1] += count;
        }
    } else if (p.model == 4 && bias == 50) {
        // Both sides play on every t2. schedule() sets up the next pair.
        side[0] = side[1] = pulses;
    } else {
        cueGenerator(p, eg, pulses, bias, side);
    }
    // Independent X clocks retain their own saved phase. The other X
    // clocks follow the selected part, even when that part is muted.
    if (!p.xClock) {
        eg.x[0].index = beforeStep(side[0], p.length);
        eg.x[1].index = eg.t.index;
        eg.x[2].index = beforeStep(side[1], p.length);
    } else if (p.xClock <= 3) {
        eg.x[0].index = p.xClock == 2 ? eg.t.index : beforeStep(side[p.xClock >> 1], p.length);
    }
}
// Only the display frame prepares a pattern. The tick swaps the two buffers
// at the next t2 pulse, just as it does for a pattern loaded from disk.
static void queuePattern(Song &next, Job expected, unsigned serial = loadSerial) {
    if (job != expected || serial != loadSerial)
        return;
    requestSounds(next.p);
    unsigned at = wasPlaying ? drumPulses : 0;
    if (next.p.drums())
        cueDrum(next, at);
    else
        cuePattern(next.eg);
    unsigned was = op1f_mask();
    // A pulse can interrupt the display while it prepares the cue. Retry
    // from the staging buffer next frame, without reading the file twice.
    if (job == expected && serial == loadSerial) {
        if (next.p.drums() && wasPlaying && at != drumPulses)
            job = PrepareDrum;
        else if (!wasPlaying && !writingOutput)
            swapSong();
        else
            job = Recall;
    }
    op1f_unmask(was);
}
// A zero-room read checks the file size without opening the pattern. Check
// the highlighted slot first and do at most one such probe per display frame.
static bool checkSlot(int i) {
    unsigned bit = 1u << i;
    if (checkedSlots & bit)
        return true;
    unsigned host = instrument;
    int n = op1f_read(&CARD, 0, patternName(i), nullptr, 0);
    if (host != instrument || n == OP1F_NOT_NOW)
        return false;
    if (n != OP1F_NO_FILE)
        available |= bit; // protect an unreadable or empty file from replacement too
    checkedSlots |= bit;
    return true;
}
static void storage(const Op1fFrame *f) {
    frameMs = f->ms;
    if (heldButtons && (f->page != &CARD || f->shift || f->disk ||
        !(shown & OP1F_SHOWN_UP) || (shown & (OP1F_SHOWN_COVERED | OP1F_SHOWN_OFF)))) {
        cancelGesture();
        ++viewGeneration;
    }
    if (!booted && f->page != &CARD)
        return;
    init();
    if (f->page == &CARD && (shown & OP1F_SHOWN_UP) && place != instrument && !selectHost(place))
        return;
    if (pickerFrames && !--pickerFrames)
        closeList();
    if (warningFrames > 0)
        --warningFrames;
    if (message && unsigned(f->ms - messageAt) >= noticeMs) {
        // A recall can arrive on the sequencer tick between frames.
        unsigned was = op1f_mask();
        if (unsigned(f->ms - messageAt) >= noticeMs)
            message = OK;
        op1f_unmask(was);
    }
    for (auto &n : gates)
        if (n > 0)
            --n;
    // Open Field publishes the current slot even before a pack joins extras.
    // Joining reserves memory until reboot. Only do it for a second sound.
    if (!info)
        info = op1f_extra_state();
    if (info)
        liveSlot = info->live;
    if (pageId == SendPage || linkJob || linkQuestion >= 0 ||
        (pageId == MotionPage && song().p.mod >= SynthOchre))
        serviceLink(f);
    if (f->page == &CARD || wasPlaying || top || latch)
        requestSounds(song().p);
    if (joined) {
        Op1fExtraLost lost;
        for (int i = 0; i < 16 && op1f_extra_lost(&CARD, &lost); ++i) {
            // Drain late Synth failures without alarming Drum or leaving
            // the Synth-only gate cleanup pending on every silent tick.
            if (instrument) continue;
            if (lost.how == OP1F_EXTRA_MISSED)
                extrasEnded = true;
            ++extraFailures;
            warn(lost.why == OP1F_EXTRA_WHY_LOAD        ? 3
                 : lost.why == OP1F_EXTRA_WHY_NO_MEMORY ? 4
                 : lost.why == OP1F_EXTRA_WHY_TWICE     ? 5
                                                        : 1);
        }
    }
    if (f->disk) {
        if (savedPattern())
            message = OK;
        // Disk mode can hide the page. Re-read the bank and recheck even
        // empty slots before permitting a write after the computer lets go.
        loaded = false;
        checkedSlots = available = 0;
        confirm = false;
        unsigned was = op1f_mask();
        if (job == SaveScale || job == SavePattern || job == ReadPattern || job == PrepareDrum) {
            notify(DiskMode);
            job = Idle;
        }
        op1f_unmask(was);
        return;
    }
    if (job == Recall) {
        unsigned was = op1f_mask();
        if (job == Recall && !wasPlaying && !writingOutput)
            swapSong();
        op1f_unmask(was);
        return;
    }
    if (f->page != &CARD && !job)
        return;
    if (!loaded && !instrument) {
        int ok = readBank();
        if (!ok)
            return;
        damaged = ok < 0;
        loaded = true;
        if (job == SaveScale && destination < used) {
            job = Idle;
            confirm = true;
            return;
        }
    }
    if (job == Idle && pageId == MemoryPage && checkedSlots != 255u) {
        int i = slot;
        while (checkedSlots & (1u << i))
            i = (i + 1) & 7;
        checkSlot(i);
        return;
    }
    if (job == SaveScale) {
        if (damaged) {
            job = Idle;
            notify(LockedFile);
            return;
        }
        int dest = destination;
        if (dest > used || !validScale(draft)) {
            job = Idle;
            notify(Invalid);
            return;
        }
        bank.sig = 0x44495303u;
        bank.n = used + (dest == used);
        for (int i = 0; i < slotCount; ++i)
            copyTo(bank.scales[i], i == dest ? draft : custom[i]);
        bank.sum = digest(&bank, sizeof(bank) - 4);
        if (op1f_write(&CARD, 0, "scales3.bin", &bank, sizeof(bank)) != sizeof(bank)) {
            if (job == SaveScale) {
                notify(WriteError);
                job = Idle;
            }
            return;
        }
        unsigned was = op1f_mask();
        copyTo(custom[dest], draft);
        used = bank.n;
        if (!instrument && job == SaveScale) {
            choose(song().p, builtins + dest);
            screen(NotesPage);
            notify(Saved);
            job = Idle;
        }
        op1f_unmask(was);
    } else if (job == SavePattern) {
        if (!checkSlot(slot))
            return;
        if ((available & (1u << slot)) && !confirm) {
            confirm = true;
            job = Idle;
            return;
        }
        unsigned before = revision, host = instrument;
        const char *path = patternName(slot);
        PatternFile &file = patterns[staged];
        file.sig = patternSignature();
        copyTo(file.data, song());
        if (before != revision || job != SavePattern)
            return;
        // This attempt consumes the replacement approval. A failed write must
        // show its error, and retrying it must ask before replacing a slot.
        confirm = false;
        file.sum = digest(&file, sizeof(file) - 4);
        if (!validSong(file.data, host))
            notify(Invalid);
        else {
            int n = op1f_write(&CARD, 0, path, &file, sizeof(file));
            if (host != instrument || job != SavePattern)
                return;
            if (n != sizeof(file)) {
                notify(WriteError);
                job = Idle;
                return;
            }
            available |= 1u << slot;
            screen(MemoryPage);
            notify(Saved);
        }
        job = Idle;
    } else if (job == PrepareDrum) {
        queuePattern(pendingSong(), PrepareDrum);
    } else if (job == ReadPattern) {
        unsigned serial = loadSerial;
        unsigned host = instrument;
        int index = slot;
        PatternFile &file = patterns[staged];
        int n = op1f_read(&CARD, 0, patternName(index), &file, sizeof(file));
        if (n == OP1F_NOT_NOW || job != ReadPattern || serial != loadSerial)
            return;
        // Keep validation outside the short critical section. Only the
        // request still selected may update its bank or report an error.
        bool valid = n == sizeof(file) && file.sig == patternSignature() &&
                     file.sum == digest(&file, sizeof(file) - 4) && validSong(file.data, host);
        unsigned was = op1f_mask();
        if (host != instrument || job != ReadPattern || serial != loadSerial) {
            op1f_unmask(was);
            return;
        }
        checkedSlots |= 1u << index;
        if (n == OP1F_NO_FILE)
            available &= ~(1u << index);
        else
            available |= 1u << index;
        if (!valid) {
            notify(n == OP1F_NO_FILE ? Missing : n < 0 ? ReadError : Invalid);
            job = Idle;
        }
        op1f_unmask(was);
        if (!valid)
            return;
        queuePattern(file.data, ReadPattern, serial);
    }
}
static void away() {
    closeList();
    if (editing() || assignPad || confirm || preview) {
        unsigned was = op1f_mask();
        if (!job)
            screen(LoopPage);
        op1f_unmask(was);
    }
}
} // namespace dice

// Exercise the generated sequencer card with desktop stand-ins for Open Field.
#include <cassert>
#include <cstdlib>
#include <climits>
#include <cstdio>
#include <cstring>
#include <initializer_list>
#define OP1F_NAMED(x)
#define OP1F_BUILD_R1_CARD_H
#include "build_r6b_paint.cpp"
#define OP1F_COLOUR(r, g, b) ((((r) & 248) << 8) | (((g) & 252) << 3) | ((b) >> 3))
enum { OP1F_DOWN = 1, OP1F_DOWN_SHIFT, OP1F_UP, OP1F_TURN };
#include <map>
#include <string>
#include <vector>
enum {
    OP1F_SHOWN_UP = 1,
    OP1F_SHOWN_OFF = 2,
    OP1F_SHOWN_COVERED = 4,
    OP1F_FROM_MIDI = 1,
    OP1F_EXTRA_MISSED = 3,
    OP1F_NOTE_NO_MIDI = 1
};
struct Op1fCard {};
static int displayOption;
static int op1f_option(const Op1fCard *, unsigned i) { assert(i == 0); return displayOption; }
struct Op1fInput {
    unsigned bytes, what, key;
    int turn;
    unsigned mode, screen, shift, mine;
};
struct Op1fFrame {
    unsigned bytes, frame, ms, mode, screen, shift, popup;
    const Op1fCard *page;
    unsigned disk;
    void *canvas;
};
struct Op1fFrameHeld { Op1fFrame frame; unsigned held, picture; };
static unsigned op1f_frame_held(const Op1fFrame *f) {
    return f->bytes>=sizeof(Op1fFrameHeld) ? ((const Op1fFrameHeld*)f)->held : 0;
}
static unsigned op1f_frame_picture(const Op1fFrame *f) {
    return f->bytes>=sizeof(Op1fFrameHeld) ? ((const Op1fFrameHeld*)f)->picture : 0;
}
static unsigned holds;
int op1f_page_hold(const Op1fCard*, unsigned) { ++holds;return 1; }
struct Op1fKey {
    unsigned bytes, what, host;
    int key;
    unsigned note, velocity, shift, from;
};
struct Op1fTick {
    unsigned bytes, host, pulse, count, tempo, us, clock, jumped;
};
struct Op1fExtraState {
    int live;
    unsigned room = 1, load = 0;
};
struct Op1fWaveBlock {
    unsigned bytes, place, frames, period, playing, fresh, blocks, on, effect_count;
    int effect_values[4], effect_low[4], effect_high[4];
    unsigned engine_count;
    int engine_values[8], engine_low[8], engine_high[8];
};
enum {
    OP1F_WAVE_BYTES = 184,
    OP1F_EXTRA_WHY_TWICE = 3,
    OP1F_EXTRA_WHY_NO_MEMORY = 6,
    OP1F_EXTRA_WHY_LOAD = 9
};
static_assert(sizeof(Op1fWaveBlock) == OP1F_WAVE_BYTES);
struct Op1fExtraLost {
    unsigned char sound, note, how, why;
};
static Op1fExtraState state{0};
static unsigned short canvas[480 * 256];
extern "C" unsigned op1f_cards_calling() { return 1; }
extern "C" void *op1f_cards_canvas() { return canvas; }
int op1f_page_stand_in(const Op1fCard *, unsigned, void *) { return 1; }
static bool masked;
static unsigned linked, links, unlinks;
static int layerError;
unsigned op1f_riding(const Op1fCard *, unsigned ask) {
    assert(ask == 1 && !masked);
    return linked;
}
int op1f_layer_start(const Op1fCard *, unsigned ask, unsigned place) {
    assert(ask == 1 && !masked && place < 16);
    if (layerError)
        return layerError;
    ++links;
    linked |= 1u << place;
    return 0;
}
int op1f_layer_end(const Op1fCard *, unsigned ask, unsigned place) {
    assert(ask == 1 && !masked && place < 16 && (linked & (1u << place)));
    ++unlinks;
    linked &= ~(1u << place);
    return 0;
}
static void (*interruptBeforeMask)();
unsigned op1f_mask() {
    assert(!masked);
    if (interruptBeforeMask) {
        auto fn = interruptBeforeMask;
        interruptBeforeMask = nullptr;
        fn();
    }
    masked = true;
    return 73;
}
void op1f_unmask(unsigned state) {
    assert(masked && state == 73);
    masked = false;
}
enum { OP1F_NO_FILE = -1, OP1F_NOT_NOW = -3 };
static std::map<std::string, std::vector<unsigned char>> disk;
static bool failWrite, busy, reject, lostOne, overflowLoss;
static int reads, probes, patternReads, joins;
static void (*onPatternRead)();
int op1f_read(const Op1fCard *, unsigned folder, const char *name, void *out, unsigned bytes) {
    assert(!folder && !masked);
    ++reads;
    if (!bytes)
        ++probes;
    else if (!std::strncmp(name, "loop", 4) || !std::strncmp(name, "drum", 4))
        ++patternReads;
    if (busy)
        return OP1F_NOT_NOW;
    if (bytes && onPatternRead) {
        auto fn=onPatternRead; onPatternRead=nullptr; fn();
    }
    if (!disk.count(name))
        return OP1F_NO_FILE;
    auto &f = disk[name];
    if (f.size() > bytes)
        return -2;
    if (!f.empty())
        std::memcpy(out, f.data(), f.size());
    return f.size();
}
int op1f_write(const Op1fCard *, unsigned folder, const char *name, const void *in,
               unsigned bytes) {
    assert(!folder && !masked);
    if (failWrite)
        return -6;
    auto a = (const unsigned char *)in;
    disk[name] = {a, a + bytes};
    return bytes;
}
static bool active[17][128];
static void (*interruptOnStart)();
static int starts[17], ends[17], last[17], bends;
// Capture the velocity of actual note-ons, including retriggers without a gap.
static int attackVelocity[17][128];
static unsigned kitTrace;
static void traceWord(unsigned v) { kitTrace = (kitTrace ^ v) * 16777619u; }
static bool expectKit;
static int tuned;
static bool declineBend, declineStart;
static int on(unsigned slot, unsigned note, unsigned velocity) {
    assert(!masked);
    assert(slot <= 16 && note < 128 && velocity && velocity <= 127 && !active[slot][note]);
    if (expectKit) assert(!slot && note >= 53 && note <= 76);
    if (slot > 8)
        assert(note >= 53 && note <= 76);
    if (!slot && declineStart) {
        declineStart = false;
        return 0;
    }
    if (slot && reject)
        return 0;
    active[slot][note] = true;
    if (expectKit) traceWord(0x10000u | (note << 8) | velocity);
    attackVelocity[slot][note] = velocity;
    starts[slot]++;
    last[slot] = note;
    if (interruptOnStart) {
        auto run = interruptOnStart;
        interruptOnStart = nullptr;
        run();
    }
    return 1;
}
static void off(unsigned slot, unsigned note) {
    assert(!masked);
    assert(slot <= 16 && note < 128 && active[slot][note]);
    if (expectKit) traceWord(0x20000u | note);
    active[slot][note] = false;
    ends[slot]++;
}
static void quiet() {
    for (int i = 0; i < 17; ++i)
        assert(starts[i] == ends[i]);
}
int op1f_note_on(const Op1fCard *, unsigned n, unsigned v, unsigned f) {
    assert(f == 1);
    return on(0, n, v);
}
int op1f_note_on_at(const Op1fCard *, unsigned n, unsigned v, unsigned f, int bend) {
    assert(f == 1);
    if (expectKit) {
        assert(bend && !(bend % 100) && bend >= -700 && bend <= 700);
        traceWord(0x30000u + bend);
        ++tuned;
    } else assert(bend >= -150 && bend <= 150);
    return on(0, n, v);
}
int op1f_note_bend(const Op1fCard *, unsigned n, int bend) {
    assert(!masked && n < 128 && active[0][n] && bend >= -4800 && bend <= 4800);
    assert(!expectKit);
    ++bends;
    if (declineBend) {
        declineBend = false;
        return 0;
    }
    return 1;
}
int op1f_note_off(const Op1fCard *, unsigned n, unsigned f) {
    assert(f == 1);
    off(0, n);
    return 1;
}
int op1f_extra_join(const Op1fCard *) {
    ++joins;
    return 1;
}
int op1f_extra_note_on(const Op1fCard *, unsigned s, unsigned n, unsigned v) {
    assert(s != unsigned(state.live));
    return on(s + 1, n, v);
}
static bool fullReleaseQueue;
int op1f_extra_stop(const Op1fCard *);
int op1f_extra_note_off(const Op1fCard *card, unsigned s, unsigned n) {
    if (fullReleaseQueue) {
        fullReleaseQueue = false;
        op1f_extra_stop(card);
        return 0;
    }
    off(s + 1, n);
    return 1;
}
static int extraStops;
int op1f_extra_stop(const Op1fCard *) {
    assert(!masked);
    ++extraStops;
    for (int i = 1; i < 17; ++i)
        for (int n = 0; n < 128; ++n)
            if (active[i][n])
                off(i, n);
    return 1;
}
const volatile Op1fExtraState *op1f_extra_state() { return &state; }
int op1f_extra_lost(const Op1fCard *card, Op1fExtraLost *event) {
    if (overflowLoss) {
        overflowLoss = false;
        op1f_extra_stop(card);
        *event = {0, 0, OP1F_EXTRA_MISSED, 0};
        return 1;
    }
    if (!lostOne)
        return 0;
    lostOne = false;
    *event = {1, 60, 1, 0};
    return 1;
}
static int checkedText(void *c,int x,int y,const char *s,unsigned colour,int scale) {
    if (!std::strcmp(s,"HOLD"))
        assert(colour==OP1F_COLOUR(209,215,220));
    int width=(int(std::strlen(s))*6-1)*scale;
    if(scale<2||x<0||y<0||x+width>480||y+7*scale>224) {
        std::fprintf(stderr,"Text overflow %s at %d %d x %d scale %d\n",s,x,y,width,scale);
        std::abort();
    }
    return op1f_paint_text(c,x,y,s,colour,scale);
}
#define op1f_paint_text checkedText
#include "../build/host/dice.inc"
#undef op1f_paint_text
extern "C" const Op1fCard CARD = {};
// Replay the existing v10 parameter tests through the new physical controls.
// The separate panel test below uses raw physical indices, with no translation.
static unsigned controlKnob(unsigned i, bool shift, bool press) {
    int v = dice::pageId;
    if (shift || unsigned(v) >= 4)
        return i;
    static const unsigned char turnMap[4][4] = {
        {0,2,1,3}, {1,2,0,3}, {0,3,1,2}, {3,0,1,2}};
    if(press && v==0) return i==0?3:i==3?0:turnMap[v][i];
    if(press && v==3) return i==0?0:i==3?2:i==2?1:3;
    return turnMap[v][i];
}
static void rawTurn(unsigned i, int steps, bool shift = false) {
    Op1fInput e{40, OP1F_TURN, i, steps * 1024, 7, 0, shift, 1};
    assert(knob(&e));
}
static void turn(unsigned i, int steps, bool shift = false) {
    rawTurn(controlKnob(i,shift,false),steps,shift);
}
// The Field reports physical encoder travel on 61..64. Only after a
// stationary press does it synthesize a separate, instantaneous click.
static bool panelEvent(unsigned code, unsigned what, bool shift = false) {
    Op1fInput e{40, what, code, 0, 7, 0, shift, 1};
    return knob(&e);
}
static void button(unsigned code, bool shift = false, unsigned duration = 0) {
    if (code >= 54 && code <= 57) {
        unsigned physical = 61 + (code - 54);
        bool taken = panelEvent(physical, shift ? OP1F_DOWN_SHIFT : OP1F_DOWN, shift);
        dice::frameMs += duration;
        if (taken)
            assert(panelEvent(physical, OP1F_UP, shift));
    }
    Op1fInput e{40, shift ? OP1F_DOWN_SHIFT : OP1F_DOWN, code, 0, 7, 0, shift, 1};
    assert(knob(&e));
    e.what = OP1F_UP;
    assert(knob(&e));
}
static void push(unsigned i, bool shift = false) {
    button(54 + controlKnob(i,shift,true), shift,
           !shift && dice::pageId==dice::LoopPage && i>=2 ? 2001 : 0);
}
static void tab(unsigned i, bool shift = false) { button(5 + i, shift); }
static void key(int i, bool down, bool shift = false, int oct = 0) {
    Op1fKey e{32, down ? OP1F_DOWN : OP1F_UP, 0, i, unsigned(i + 53 + oct), down ? 100u : 0u, shift,
              0};
    assert(key_event(&e));
}
static void tap(int i, bool shift = false) {
    key(i, true, shift);
    key(i, false);
}
static void play(int count = 1, bool jump = false, int tempo = 12000) {
    Op1fTick b{32, 0, 0, 0, unsigned(tempo), 0, 0, jump};
    while (count--) {
        tick(&b);
        b.jumped = 0;
    }
}
static void page(const char *name = nullptr, bool shift = false, unsigned hasDisk = 0) {
    // Capture settled pages for the manual. The separate picker fixtures
    // capture exactly what appears while the encoder is turning.
    if(name && std::strncmp(name,"picker-",7)!=0)
        while(dice::pickerFrames) page();
    std::memset(canvas, 0, sizeof canvas);
    Op1fFrame f{40, 0, dice::frameMs, 7, 0, shift, 0, &CARD, hasDisk, canvas};
    draw(&f);
    unsigned painted, refused;
    op1f_paint_take(0, &painted, &refused);
    assert(painted && !refused);
    if (!name)
        return;
    auto path = "build/dice-" + std::string(name) + ".ppm";
    FILE *out = std::fopen(path.c_str(), "wb");
    assert(out);
    const int height = dice::visual ? 224 : 170;
    std::fprintf(out, "P6\n480 %d\n255\n", height);
    for (int y = 0; y < height; ++y)
        for (int x = 0; x < 480; ++x) {
            unsigned v = canvas[(479 - x) * 256 + y];
            std::fputc((v >> 11) * 255 / 31, out);
            std::fputc(((v >> 5) & 63) * 255 / 63, out);
            std::fputc((v & 31) * 255 / 31, out);
        }
    std::fclose(out);
}
using namespace dice;
static void controls() {
    Op1fInput e{40, OP1F_DOWN, 6, 0, 7, 0, 0, 1};
    for (int s : {0, 2, 3, 5}) {
        visible(0, s);
        assert(!knob(&e));
    }
    visible(0, 1);
    e.mine = 0;
    assert(!knob(&e));
    e.mine = 1;
    e.mode = 0;
    assert(!knob(&e));
    e.mode = 7;
    e.key = 5;
    assert(!knob(&e));
    for (int i = 1; i <= 4; ++i) {
        tab(i);
        assert(pageId == i - 1);
        tab(i, true);
        assert(pageId == i + 3);
        tab(i, true);
        assert(pageId == i - 1);
    }
    tab(2);
    auto &p = song().p;
    turn(1, 1);
    assert(p.length == 10);
    turn(1, -1);
    assert(p.length == 8);
    tab(3, true);
    turn(3, 1);
    tab(2);
    turn(1, 1);
    assert(p.length == 9);
    turn(1, -1);
    tab(3, true);
    turn(3, -1);
    tab(2);
    push(2);
    push(3);
    assert(p.follow[0] == Locked && p.follow[1] == Locked);
    push(2);
    push(3);
    assert(p.follow[0] == Follow && p.follow[1] == Follow);
    key(7, true);
    key(11, true);
    key(11, false, false, 12);
    assert(root() == 60);
    tap(14, true);
    assert(p.transpose == 7 && root() == 60);
    push(2, true);
    assert(!p.transpose);
    turn(2, -100, true);
    assert(p.transpose == -24);
    turn(2, 200, true);
    assert(p.transpose == 24);
    push(2, true);
    Op1fKey midi{32, OP1F_DOWN, 0, -53, 0, 94, 0, 1};
    assert(key_event(&midi) && root() == 0);
    midi.what = OP1F_UP;
    assert(key_event(&midi) && root() == 60);
    play(480);
    push(1);
    key(7, false);
    play(120);
    assert(latch && wasPlaying);
    page("normal");
    tab(3);
    page("notes");
    tab(2);
    page("shift", true);
    push(1);
    play();
    quiet();
    for (int i = 0; i < 5; i++) {
        tab(1);
        push(3);
        assert(preview == (i + 1) % 5);
    }
}
static void screens() {
    auto &p = song().p;
    tab(1);
    turn(3, 2);
    assert(p.model == 2);
    tab(4, true);
    turn(1, Kit1 - p.out[0].sound);
    push(2);
    assert(assignPad);
    const int pad = p.out[1].pad;
    push(0);
    assert(part == 1 && !assignPad);
    key(7, true);
    assert(top && p.out[1].pad == pad);
    key(7, false);
    turn(0, -1);
    for (int i = 0; i < 3; i++) {
        if (i)
            turn(0, 1);
        turn(1, Kit1 - p.out[i].sound);
        int before = p.out[i].pad;
        turn(2, 23);
        assert(p.out[i].pad == before);
        push(2);
        assert(assignPad);
        tap(i == 0 ? 0 : i == 1 ? 6 : 3);
        assert(!assignPad && !top);
        turn(3, i == 1 ? -28 : i == 2 ? -9 : 5);
    }
    turn(0, -1);
    page();
    assert(joined);
    key(7, true);
    play(520, true);
    assert(starts[9] > 4);
    page("route");
    tab(1);
    page("rhythm");
    turn(3, 2);
    turn(2, 29);
    page("ratios");
    turn(2, -29);
    turn(3, -2);
    tab(1, true);
    turn(3, 40);
    page("timing");
    tab(3);
    push(0);
    page("scales");
    tab(3, true);
    page("input");
    tab(4);
    push(0);
    turn(2, 28);
    page("send");
    tab(4);
    turn(0, 5);
    play(950);
    page("motion");
    push(3);
    assert(p.depth == 0);
    tap(14, true);
    assert(p.transpose == 7);
    play(50);
    assert(last[9] == 53 || last[9] == 59 || last[9] == 56);
    key(7, false);
    play();
    quiet();
    push(2, true);
    for (int i = 0; i < 3; ++i)
        p.out[i].sound = Synth1 + i;
    key(7, true);
    play(600, true);
    assert(starts[2] && starts[3] && starts[0]);
    tab(4, true);
    page("synths");
    tab(2);
    page("trio");
    reject = true;
    play(200);
    assert(warningFrames && warning == 1);
    reject = false;
    lostOne = true;
    page();
    assert(extraFailures == 1);
    warningFrames = 0;
    p.out[0].sound = Kit1;
    play(100);
    key(7, false);
    play();
    quiet();
    for (auto &r : p.out) {
        r.sound = Current;
        r.octave = 0;
    }
    p.spread = 0;
    key(7, true);
    play(60, true);
    assert(last[0] == 60);
    tap(14, true);
    play(60);
    assert(last[0] == 67);
    key(7, false);
    play();
    quiet();
    p.spread = 55;
    p.steps = 7;
    key(7, true);
    play(300);
    assert(bends);
    key(7, false);
    play();
    quiet();
    p.init();
}

static void checkQuantizer(const Tuning &t) {
    for (int level = 1; level <= 7; ++level) {
        int steps = 50 + (100 * level + 7) / 14;
        int threshold = thresholdFor(t, level);
        for (int cents = -8400; cents <= 8400; ++cents) {
            // Original octave wrap and nearest degree, preferring upward ties.
            int pc = (cents % 1200 + 1200) % 1200;
            int best = 1300;
            for (int i = 0; i < t.count; ++i) {
                if (t.weight[i] < threshold)
                    continue;
                int d = t.cents[i] - pc;
                if (d > 600)
                    d -= 1200;
                else if (d < -600)
                    d += 1200;
                if (ab(d) < ab(best) || (d > 0 && ab(d) == ab(best)))
                    best = d;
            }
            int prior = level;
            assert(quantize(cents, t, steps, prior) == cents + best && prior == level);
        }
    }
}

static void scaleTests() {
    Tuning t{};
    for (unsigned mask = 1; mask < 4096; ++mask) {
        keyboard(t, mask);
        assert(validScale(t) && keyMask(t) == mask);
        for (int pc = 0; pc < 12; pc++) {
            copyTo(draft, t);
            flipNote(pc);
            assert(keyMask(draft) == (mask ^ (1u << pc)));
        }
    }
    for (auto &a : originals) {
        assert(validScale(a));
        checkQuantizer(a);
    }
    checkQuantizer(t); // All twelve notes.
    for (int key = 0; key < 12; ++key) {
        Tuning single{};
        keyboard(single, 1u << key);
        checkQuantizer(single);
    }
    checkQuantizer({4, {0, 1, 601, 1199}, {255, 128, 64, 255}});
    unsigned old[10] = {0x44494301u, pcs(0, 4, 7)};
    old[9] = check(old);
    auto b = (unsigned char *)old;
    disk["scales.bin"] = {b, b + sizeof old};
    loaded = false;
    busy = true;
    page();
    assert(!loaded);
    busy = false;
    page();
    assert(used == 1 && keyMask(custom[0]) == old[1]);
    tab(3);
    turn(0, factoryCount + 3, true);
    assert(song().p.scale == factoryCount + 3);
    push(3);
    assert(pageId == EditorPage);
    tap(7);
    tap(7);
    assert(draft.cents[1] == 153);
    push(0);
    push(3);
    assert(message == Empty && !job);
    tap(7);
    tap(10);
    tap(14);
    tap(17);
    page("editor");
    push(3);
    page(nullptr, false, 1);
    assert(!job && message == DiskMode);
    push(3);
    failWrite = true;
    page();
    assert(used == 1 && message == WriteError);
    failWrite = false;
    push(3);
    page();
    assert(used == 2 && keyMask(custom[1]) == pcs(0, 3, 7, 10));
    turn(3, 1, true);
    push(3, true);
    assert(pageId == LearnPage);
    tap(7);
    push(3);
    assert(!job && message == ShortTake);
    for (int k : {7, 10, 7, 14, 14, 17, 7})
        tap(k);
    assert(draft.count == 4 && draft.weight[0] == 255 && draft.weight[2] == 127);
    page("learn");
    push(3);
    assert(confirm && !job);
    push(3);
    page();
    assert(used == 2 && song().p.scale == builtins + 1);
    loaded = false;
    used = 0;
    page();
    assert(used == 2 && custom[1].weight[2] == 127);
    disk["scales3.bin"][9] ^= 32;
    loaded = false;
    page();
    assert(damaged);
    push(3);
    push(3);
    if (confirm)
        push(3);
    page();
    assert(message == LockedFile && !job);
    push(2);
    disk["scales3.bin"][9] ^= 32;
    loaded = false;
    page();
    assert(!damaged);
    turn(3, -1, true);
    song().p.init();
    screen(LoopPage);
}
static void memoryTests() {
    tab(2, true);
    assert(!probes && !patternReads);
    page();
    assert(probes == 1 && !patternReads);
    push(3);
    assert(message == Missing && !job);
    song().p.out[1].sound = Kit1 + 3;
    song().p.out[1].pad = 8;
    song().p.transpose = 3;
    turn(1, 1);
    push(3);
    page();
    assert(available == 1 && job == Idle && message == Saved);
    assert(savedPattern());
    tab(2);
    assert(!patternReads);
    unsigned t = song().eg.t.words[1];
    tab(2, true);
    page("memory");
    push(3);
    assert(confirm && !job);
    push(0);
    song().p.transpose = 7;
    tab(2, true);
    turn(1, -1);
    disk["loop1.bin"][5] ^= 8;
    push(3);
    page();
    assert(message == Invalid && song().p.transpose == 7);
    disk["loop1.bin"][5] ^= 8;
    push(3);
    page();
    assert(job == Idle && song().p.transpose == 3 && song().p.out[1].pad == 8 &&
           song().eg.t.words[1] == t);
    key(7, true);
    play(4, true);
    int was = live;
    tab(2, true);
    push(3);
    page();
    assert(job == Recall);
    play();
    assert(live == was);
    play(30);
    assert(live != was && job == Idle);
    // A slow/stopped clock must not leave the controls locked indefinitely.
    tab(2, true);
    push(3);
    page();
    assert(job == Recall);
    push(0);
    assert(job == Idle && live != was && message == Cancelled);
    // Release while waiting to load, with no further clock pulse.
    tab(2, true);
    push(3);
    page();
    assert(job == Recall);
    key(7, false);
    page();
    assert(job == Idle && live == was);
    quiet();
    key(7, true);
    tab(2, true);
    turn(1, 3);
    push(3);
    assert(confirm);
    push(3);
    assert(newGroups == 3);
    play();
    assert(!newGroups);
    key(7, false);
    play();
    quiet();
    // Tap Save before even the first directory probe on a new session.
    auto prior = disk["loop1.bin"];
    checkedSlots = available = 0;
    tab(2, true);
    turn(1, Store - command);
    push(3);
    busy = true;
    page();
    assert(job == SavePattern);
    busy = false;
    page();
    assert(!job && confirm && disk["loop1.bin"] == prior);
    push(0);
    tab(2, true);
    int count = patternReads;
    for (int k = 0; k < 8; ++k)
        page();
    assert(checkedSlots == 255 && patternReads == count);
    push(0);
}
static void deterministic() {
    Patch p;
    p.init();
    Engine eg;
    dice::TickClock clockState{};
    eg.init(27);
    FrameEvents e;
    p.rate = 8;
    p.deja = 50;
    p.follow[0] = Locked;
    p.follow[1] = Locked;
    for (int length = 1; length <= 16; ++length) {
        p.length = length;
        eg.restart(p, 3, true);
        int mask[16], pitch[16];
        for (int k = 0; k < 24 * 3 * length; k++) {
            eg.process(p, p.tuning, clockState, 12000, 100, 0, e);
            assert(e.master == (k % 24 == 0));
            if (!e.master)
                continue;
            int step = k / 24 % length;
            if (k < 24 * length)
                pitch[step] = e.pitch[1];
            else
                assert(pitch[step] == e.pitch[1]);
            if (k < 48 * length)
                mask[step] = e.mask;
            else
                assert(mask[step] == e.mask);
        }
    }
    eg.init(27);
    p.init();
    p.source = 1;
    p.deja = 0;
    p.steps = 50;
    p.xClock = 2;
    for (int i = 0; i < 3 * 24; i++) {
        eg.process(p, p.tuning, clockState, 12000, 100, 100 * (i / 24 + 1), e);
        if (i == 48)
            assert(e.pitch[0] == 300 && e.pitch[1] == 200 && e.pitch[2] == 100);
    }
    // Independent note clock restarts with an X reset only.
    p.xClock = 4;
    eg.restart(p, 1, false);
    eg.process(p, p.tuning, clockState, 12000, 100, 0, e);
    int wait = eg.externalWait;
    eg.restart(p, 1, false);
    assert(eg.externalWait == wait);
    eg.restart(p, 2, false);
    assert(!eg.externalWait);
}
template <unsigned D, unsigned Drop, unsigned Max> static void exactDivision() {
    for (unsigned n = 0; n <= Max; ++n)
        assert((boundedQuotient<D, Drop, Max>(n) == n / D));
}
static void arithmetic() {
    exactDivision<100, 2, 240000>();
    exactDivision<1000, 8, 16384000>();
    exactDivision<100000, 12, 100050000>();
    exactDivision<18, 2, 3 * unity>();
    exactDivision<200, 7, 65535 * 100 + 100>();
    for (unsigned bias = 0; bias <= 100; ++bias)
        assert(unsigned(probabilityCut(bias)) == bias * 16777216u / 100u);
    for (int n = -600000; n <= 600000; ++n)
        assert(modulationPercent(n) == n / 6000);
    TickClock c{};
    for (unsigned tempo = 1000; tempo <= 99900; ++tempo) {
        unsigned multiple = (184320000u / tempo) * tempo;
        for (unsigned n : {0u, tempo - 1, tempo, multiple - 1, multiple, 184320000u})
            assert(unsigned(c.rateStep(n, tempo)) == n / tempo);
    }
    for (int n = 0; n <= 43690; ++n)
        assert(hundreds(n) == n / 100);
    for (int n = 0; n <= 32768; ++n)
        assert(gateWidth90(n) == n * 90 / 100);
    for (int n = 0; n <= 10; ++n)
        assert(tenths(n) == n * 32768 / 10);
    for (int n = 0; n <= 100; ++n) {
        assert(frac(n) == (n * 32768 + 50) / 100);
        int oldIndex = n * 8 / 100;
        assert((tablePosition(n) >> 15) == oldIndex);
        assert((tablePosition(n) & 32767) == frac(n * 8 - oldIndex * 100));
        int expected = n < 47 ? (n * 50 + 23) / 47 : n > 53 ? 50 + ((n - 53) * 50 + 23) / 47 : 50;
        assert(repeatControl(n) == expected);
    }
    for (unsigned d = 1; d <= 17; ++d)
        for (unsigned n = 0; n <= 65536; ++n)
            assert(shortQuotient(n, d) == n / d);
    unsigned r = 27;
    for (unsigned d : {1u, 2u, 3u, 9u, 10u, 18u, 47u, 100u, 200u, 255u, 1000u, 6000u, 100000u}) {
        for (unsigned n : {0u, 1u, d - 1, d, d + 1, ~0u - 1, ~0u})
            assert(fixedQuotient(n, d) == n / d);
        for (int i = 0; i < 65536; i++) {
            unsigned n = advance(r);
            assert(fixedQuotient(n, d) == n / d);
        }
    }
}
static void clockGrid() {
    Patch p;
    p.init();
    FrameEvents e;
    Engine eg;
    TickClock c{};
    int count = 0;
    for (int range = 0; range < 3; ++range) {
        p.range = range;
        p.freeRate = 0;
        for (int rate = 0; rate < 9; ++rate) {
            p.rate = rate;
            eg.init(27);
            int gap = (4 * unity / increments[rate]) >> (2 * range);
            for (int i = 0; i <= 2 * gap; ++i) {
                eg.process(p, p.tuning, c, i % 2 ? 12345 : 12000, 100, 0, e);
                assert(e.master == (i % gap == 0));
                if (e.master)
                    assert(e.gate[1] == (gap + 1) / 2);
            }
        }
        p.freeRate = 1;
        for (int host : {4000, 8673, 12000, 12300, 16729, 30000})
            for (int bpm : {20, 60, 127, 215, 300}) {
                p.freeBpm = bpm;
                eg.init(27);
                // An independent rational reference in host ticks. No phase rounding.
                long long interval = (384 >> (2 * range)) * host;
                int hits = 0;
                for (int t = 0; t <= 60 * 96 * host / 6000; ++t) {
                    eg.process(p, p.tuning, c, host, 100, 0, e);
                    hits += e.master;
                    assert(hits == 1 + 100LL * t * bpm / interval);
                    assert(!eg.drift);
                    if (e.master)
                        assert(e.gate[1] == (int((interval + 50 * bpm) / (100 * bpm)) + 1) / 2);
                    ++count;
                }
            }
    }
    std::printf("Dice: 27 Field rates and 90 Free settings (%d ticks) match the clock grid.\n",
                count);
}
static void liveClock() {
    run_event(0, 1);
    Song &s = song();
    s.eg.init(27);
    Patch &p = s.p;
    p.init();
    p.out[0].sound = Off;
    p.out[1].sound = Current;
    key(7, true);
    tab(1, true);
    turn(0, 1);
    turn(1, -10); // x1 to /4
    tab(1);
    turn(0, -60);
    int before = starts[0];
    play(118080, true, 12300);
    assert(starts[0] == before + 150);
    play(1, false, 12300);
    assert(starts[0] == before + 151);
    // Rate, Range and Field tempo all respond in the middle of a long step.
    turn(1, 1);
    play(1, true, 12000);
    assert(s.eg.step == 96);
    play(1, false, 9000);
    assert(s.eg.step == 128);
    tab(1, true);
    turn(1, 10); // /4 back to x1
    play(1, false, 9000);
    assert(s.eg.step == 512);
    turn(0, -1);
    tab(1);
    turn(0, -8);
    play(1, true);
    assert(s.eg.step == 192);
    turn(0, 8);
    play();
    assert(s.eg.step == 3072);
    push(1);
    p.mod = Timing;
    p.depth = 0;
    turn(0, -2);
    play();
    assert(s.eg.step == 1536);
    turn(0, 2);
    tab(4);
    turn(0, -11);
    play(1, true);
    assert(s.eg.remainingY == 63);
    turn(0, -1); // Already at the stop, don't restart Y.
    assert(s.eg.remainingY == 63);
    turn(0, 11);
    unsigned priorY = s.eg.y.head;
    play(24);
    assert(s.eg.remainingY == 0 && s.eg.y.head != priorY);
    push(0);
    turn(3, -11);
    play(24);
    assert(s.eg.remainingY == 63);
    turn(3, 11);
    play(24);
    assert(s.eg.remainingY == 0);
    tab(3, true);
    turn(0, 1);
    key(14, true);
    assert(p.source && played == 67);
    turn(0, -1);
    assert(!p.source && p.root == 67);
    key(14, false);
    assert(p.root == 60);
    key(7, false);
    quiet();
}
static void cueRatios() {
    // Save at each possible offset of a sixteenth. The next 24 rhythm
    // masks must match uninterrupted playback, including subdivided hits.
    for (int model : {1, 4})
        for (int bias = 0; bias <= 100; ++bias) {
            Patch p;
            p.init();
            p.model = model;
            p.tBias = bias;
            // All X lanes draw on t2, so skipping the rest of a subdivision
            // can't change the random word used for the next group.
            p.xClock = 2;
            Engine eg;
            eg.init(27);
            TickClock c{};
            FrameEvents e;
            for (int i = 0; i < 48; ++i)
                eg.process(p, p.tuning, c, 12000, 100, 0, e);
            Engine reference = eg;
            TickClock base = c;
            int expected[24];
            for (int i = 0; i < 48; ++i) {
                reference.process(p, p.tuning, base, 12000, 100, 0, e);
                if (i >= 24)
                    expected[i - 24] = e.mask;
            }
            for (int i = 0; i < 24; ++i) {
                eg.process(p, p.tuning, c, 12000, 100, 0, e);
                Engine loaded = eg;
                TickClock fresh{};
                cuePattern(loaded);
                for (int t = 0; t < 24; ++t) {
                    loaded.process(p, p.tuning, fresh, 12000, 100, 0, e);
                    assert(e.mask == expected[t]);
                }
            }
        }
}
static void liveRecall() {
    run_event(0, 1);
    auto &s = song();
    s.eg.init(27);
    s.p.init();
    s.p.model = 4;
    s.p.tBias = 50;
    s.p.xClock = 6; // Both t2 and the separate X clock play sixteenths.
    s.p.out[1].sound = Kit1;
    s.p.out[2].sound = Synth1 + 1;
    key(7, true);
    play(12, true);
    assert(s.eg.phase == unity / 2 && s.eg.externalWait == 12);
    tab(2, true);
    turn(0, 7 - slot);
    turn(1, Store - command);
    push(3);
    page();
    assert(message == Saved && !job);
    tab(2);
    int before[] = {starts[0], starts[9], starts[2]};
    unsigned saved = s.eg.rng;
    tab(2, true);
    turn(1, Select - command);
    push(3);
    page();
    assert(job == Recall && pendingSong().eg.rng == saved);
    play(12);
    assert(job == Recall && starts[9] == before[1]);
    play();
    assert(!job && message == Recalled && song().eg.externalWait == 23);
    assert(song().eg.lastPeriod[1] == 24);
    assert(starts[0] == before[0] + 1 && starts[9] == before[1] + 1 && starts[2] == before[2] + 1);
    play(23);
    assert(starts[9] == before[1] + 1);
    play();
    assert(starts[9] == before[1] + 2);
    key(7, false);
    quiet();
    tab(2, true);
    push(3);
    page();
    assert(!job && !wasPlaying && message == Recalled);
    key(7, true);
    play();
    assert(starts[9] == before[1] + 3);
    key(7, false);
    quiet();
    run_event(0, 0);
}
static void pausedClock() {
    run_event(0, 1);
    Song &s = song();
    s.eg.init(27);
    auto &p = s.p;
    p.init();
    p.model = 4;
    p.tBias = 50;
    p.out[1].sound = Kit1;
    p.out[2].sound = Synth1 + 1;
    page();
    key(7, true);
    play(1, true);
    assert(voices[0].left && voices[1].left && voices[2].left);
    tap(14, true);
    assert(voices[0].left && voices[1].left && voices[2].left);
    int stops = extraStops;
    key(7, false);
    quiet();
    assert(extraStops == stops + 1);
    play(100);
    assert(extraStops == stops + 1);
    tab(2);
    push(1);
    play(1, true);
    assert(voices[0].left);
    push(1);
    quiet();
    key(7, true);
    play(1, true);
    overflowLoss = true;
    page();
    play();
    assert(voices[0].left && !voices[1].left && !voices[2].left);
    play(1, true);
    tab(4, true);
    turn(0, 1 - part);
    int old = p.out[1].pad;
    turn(2, 1);
    assert(p.out[1].pad == old && active[9][53 + old]);
    push(2);
    tap(old + 1);
    assert(!active[9][53 + old] && voices[0].left && voices[2].left);
    play(1, true);
    assert(active[9][53 + old + 1]);
    push(2);
    tap(23);
    assert(!voices[1].left && voices[0].left && voices[2].left);
    turn(0, -1);
    turn(3, -100);
    assert(!voices[0].left && voices[2].left);
    key(7, false);
    quiet();
    // Simulate the final key-up arriving while Open Field accepts a note.
    p.out[0].level = 90;
    key(7, true);
    interruptOnStart = []() { key(7, false); };
    play(1, true);
    assert(!interruptOnStart && !wasPlaying && !masked);
    quiet();
    run_event(0, 0);
    run_event(0, 1);
}
static void loadGuard() {
    run_event(0, 1);
    auto &s = song();
    s.eg.init(27);
    s.p.init();
    s.p.model = 4;
    s.p.tBias = 50;
    s.p.out[1].sound = Kit1;
    s.p.out[2].sound = Synth1 + 1;
    key(7, true);
    play(1, true);
    assert(voices[0].left && voices[1].left && voices[2].left);
    state.load = 231; // Host has already reserved the last available space.
    state.room = 0;
    int current = starts[0], second = starts[9], third = starts[2];
    play(24);
    assert(starts[0] == current + 1 && starts[9] == second && starts[2] == third && warning == 3);
    assert(!voices[1].left && !voices[2].left);
    state.load = 126;
    state.room = 1;
    play(24);
    assert(starts[9] == second + 1 && starts[2] == third + 1);
    fullReleaseQueue = true;
    play(13);
    assert(!fullReleaseQueue && !voices[1].left && !voices[2].left);
    play(11);
    assert(starts[9] == second + 2 && starts[2] == third + 2);
    key(7, false);
    quiet();
    warningFrames = 0;
    run_event(0, 0);
}
static void sendTests() {
    run_event(0, 1);
    auto &s = song();
    s.eg.init(27);
    auto &p = s.p;
    p.init();
    p.out[0].sound = Off;
    p.out[1].sound = Current;
    tab(4);
    push(0);
    assert(pageId == SendPage);
    turn(1, SynthGrey - p.mod);
    turn(2, 25);
    turn(3, 10 - p.divider);
    page("send-ready");
    assert(!links && !linked && p.mod == SynthGrey);
    push(0);
    page("send-link");
    assert(!links && linkQuestion == 0);
    turn(0, 1);
    assert(linkQuestion < 0);
    push(0);
    push(0);
    state.live = 1;
    page();
    assert(!links && !linkJob);
    state.live = 0;
    page();
    push(0);
    push(0);
    layerError = OP1F_NOT_NOW;
    page();
    assert(linkJob && !links);
    layerError = -5;
    page();
    assert(!linkJob && !links && message == LinkFailed);
    layerError = 0;
    turn(0, -1);
    push(0);
    push(0);
    page();
    assert(links == 1 && linked == 1 && hasLink());
    key(7, true);
    play(1, true);
    Op1fWaveBlock b{};
    b.bytes = sizeof(b);
    b.engine_count = 8;
    b.effect_count = 4;
    b.on = 1;
    for (int i = 0; i < 8; ++i) {
        b.engine_high[i] = 100;
        b.engine_values[i] = 50;
        if (i < 4) {
            b.effect_low[i] = -100;
            b.effect_high[i] = 100;
        }
    }
    auto clean = b;
    s.eg.volt[3].value = 6000;
    dice_wave(&b);
    assert(b.engine_values[2] == 63);
    page("send-synth");
    for (int src = 0; src < 4; ++src) {
        p.modSource = src;
        p.xRange = 2;
        for (int i = 0; i < 4; ++i)
            s.eg.volt[i].value = i == int(src ? src - 1 : 3) ? 6000 : 0;
        for (int dest = SynthOchre; dest <= FxOrange; ++dest)
            for (int depth : {-100, -50, 0, 25, 50, 100}) {
                p.mod = dest;
                p.depth = depth;
                auto test = clean;
                auto expected = clean;
                if (dest >= FxBlue)
                    expected.effect_values[dest - FxBlue] = depth;
                else
                    expected.engine_values[dest - SynthOchre + 1] +=
                        depth < 0 ? (depth - 1) / 2 : (depth + 1) / 2;
                dice_wave(&test);
                assert(!memcmp(&test, &expected, sizeof(test)));
            }
    }
    p.depth = 25;
    page("send-fx");
    auto bypass = [](Op1fWaveBlock test) {
        auto old = test;
        dice_wave(&test);
        assert(!memcmp(&old, &test, sizeof(old)));
    };
    b = clean;
    b.on = 0;
    bypass(b);
    b = clean;
    b.effect_count = 3;
    bypass(b);
    p.mod = SynthGrey;
    b = clean;
    b.engine_count = 0;
    bypass(b);
    page("send-stock");
    b = clean;
    b.place = 1;
    bypass(b);
    b.place = 8;
    bypass(b);
    b = clean;
    b.bytes = sizeof(b) - 4;
    bypass(b);
    key(7, false);
    bypass(clean);
    quiet();
    push(0);
    page();
    assert(!linked && unlinks == 1);
    p.mod = CurrentPitch;
    p.modSource = 0;
    p.depth = 15;
    turn(3, 11 - p.divider);
    page("send-pitch");
    key(7, true);
    play(1, true);
    int dry = s.eg.volt[1].value - voices[1].basePitch;
    s.eg.volt[3].value = 6000;
    s.eg.volt[3].increment = 0;
    play();
    assert(voices[1].bend == dry + 15);
    // An external clock may not tick again. Mute and changing destination
    // must remove only the Send bend while the underlying note is held.
    int oldBends = bends;
    push(2);
    assert(voices[1].bend == dry && bends == oldBends + 1);
    turn(2, -15);
    assert(voices[1].bend == dry - 15);
    turn(1, SynthGrey - CurrentPitch);
    assert(voices[1].bend == dry && !linked);
    turn(1, CurrentPitch - SynthGrey);
    assert(voices[1].bend == dry - 15);
    tab(4);
    push(3);
    assert(voices[1].bend == dry);
    play();
    assert(!p.depth && voices[1].bend == dry);
    // If the host declines a bend the next tick should try again.
    push(0);
    declineBend = true;
    turn(2, 15);
    assert(!declineBend && voices[1].bend == dry);
    play();
    assert(voices[1].bend == dry + 15);
    // An edit inside a note-on must land after that note has been registered.
    interruptOnStart = []() { push(2); };
    play(1, true);
    assert(!interruptOnStart && !pendingOutput && !p.depth && voices[1].left);
    assert(voices[1].bend == s.eg.volt[1].value - voices[1].basePitch);
    key(7, false);
    quiet();
    for (int amount = -100; amount <= 100; ++amount)
        for (int span : {1, 2, 8, 100, 1023, 32767, 65535})
            for (int base : {0, span / 2, span}) {
                int current = base - 2000;
                moveKnob(current, -2000, span - 2000, amount);
                int d = (span * ab(amount) + 100) / 200;
                assert(current == limit(base + (amount < 0 ? -d : d), 0, span) - 2000);
            }
    int high = INT_MAX - 1, low = INT_MIN + 1, outside = INT_MIN;
    moveKnob(high, INT_MAX - 100, INT_MAX, 100);
    moveKnob(low, INT_MIN, INT_MIN + 100, -100);
    moveKnob(outside, INT_MAX - 100, INT_MAX, 100);
    assert(high == INT_MAX && low == INT_MIN && outside == INT_MIN);
    run_event(0, 0);
    assert(!linkJob && !linked && !masked);
}
static void diskReturn() {
    run_event(0, 1);
    tab(2, true);
    turn(0, 6 - slot);
    turn(1, Store - command);
    page();
    assert(!(available & (1u << slot)) && (checkedSlots & (1u << slot)));
    // The Field can leave the Dice page while the disk is mounted.
    Op1fFrame diskMode{40};
    diskMode.disk = 1;
    draw(&diskMode);
    disk["loop7.bin"] = disk["loop1.bin"];
    const auto prior = disk.at("loop7.bin");
    song().p.transpose = 17;
    push(3);
    page();
    assert(confirm && !job && disk.at("loop7.bin") == prior);
    // A pending replacement must not survive a subsequent disk session.
    draw(&diskMode);
    assert(!confirm);
    disk.erase("loop7.bin");
    tab(2);
    tab(2, true);
    page();
    assert(!(available & (1u << 6)));
    tab(2);
    run_event(0, 0);
}
#include "dice_legacy.inc"
static void trioStarts() {
    // Load the exact old choices from a previous version, with no
    // factory page or shortcut. Test all 96 offsets and releases.
    const auto saved = disk;
    recallLegacy();
    assert(!job && message == Recalled && joined);
    assert(song().eg.first && !wasPlaying && !latch && !linked);
    const int phrase[4][3] = {{63,48,72}, {67,43,79}, {65,51,70}, {58,51,72}};
    auto chord = [&](int beat) {
        assert(song().eg.t.index == beat);
        for (int i = 0; i < parts; ++i) {
            assert(song().eg.x[i].index == beat);
            assert(voices[i].left == 48 && voices[i].note == phrase[beat][i]);
            assert(voices[i].sound == trioParts[i].sound);
        }
    };
    key(7, true);
    push(1);
    key(7, false);
    play();
    chord(0);
    for (int i = 1; i <= 3; ++i) {
        play(96);
        chord(i);
    }
    assert(starts[0] == 4 && starts[2] == 4 && starts[3] == 4);
    tab(2, true);
    turn(1, Restart - command);
    turn(2, 3 - group);
    push(3);
    play();
    chord(0);
    play(1, true);
    chord(0);
    push(1);
    quiet();
    play(8 * 96);
    push(1);
    play();
    chord(0);
    push(1);
    quiet();

    // A memory can be in C even though the last physical key was G.
    recallLegacy();
    tab(2, true);
    turn(1, Store - command);
    push(3);
    page();
    assert(message == Saved);
    tab(2);
    tap(14);
    tab(2, true);
    turn(1, Select - command);
    push(3);
    page();
    assert(message == Recalled && song().p.root == 60 && played == 67);
    push(1);
    play();
    chord(0);
    // Ask for Trio at each possible position inside the quarter note.
    // Every load should come in on the next beat with the first chord.
    for (int offset = 1; offset <= 96; ++offset) {
        play(offset - 1);
        recallLegacy();
        play(96 - offset);
        assert(job == Recall);
        play();
        assert(job == Idle && song().eg.t.index == 0 && song().eg.phase == unity / 96 &&
               latch && song().p.root == 60);
        chord(0);
    }
    push(1);
    quiet();
    // The host can change slots before the next display frame. Never send
    // an extra to the live slot, and never change the link prompt from tick.
    for (int slotIndex : {1, 2}) {
        recallLegacy();
        assert(song().eg.first && liveSlot == 0);
        state.live = slotIndex;
        push(1);
        play();
        assert(liveSlot == 0 && voices[slotIndex].sound == Current);
        assert(voices[slotIndex].left && voices[0].left);
        state.live = 0;
        play();
        assert(!voices[slotIndex].left);
        play(95);
        chord(1);
        push(1);
        quiet();
    }
    recallLegacy();
    push(1);
    state.room = 0;
    play();
    assert(voices[0].left && !voices[1].left && !voices[2].left);
    state.room = 1;
    play(96);
    chord(1);
    // An immediate release during a three-way attack must also stop the
    // notes that made it to the host before the interrupt.
    interruptOnStart = []() { push(1); };
    play(96);
    assert(!latch && !wasPlaying && !interruptOnStart);
    quiet();
    disk = saved;
    checkedSlots = available = warningFrames = 0;
    run_event(0, 0);
    std::puts("Trio: cold load, 96 recall timings, restart, HOLD, slot changes and releases passed.");
}
static void stress() {
    auto &s = song();
    auto &p = s.p;
    s.eg.init(42);
    p.init();
    for (int i = 0; i < 3; i++)
        p.out[i].sound = i ? Kit1 + i : Current;
    key(7, true);
    unsigned r = 27;
    for (int m = 0; m < modelCount; ++m)
        for (int k = 0; k < 800; ++k) {
            p.model = m;
            p.jitter = advance(r) % 101;
            p.width = advance(r) % 101;
            p.variation = advance(r) % 101;
            p.rate = k % 9;
            p.range = k % rangeCount;
            p.freeRate = (k >> 1) & 1;
            p.freeBpm = 20 + advance(r) % 281;
            p.spread = advance(r) % 101;
            p.xBias = advance(r) % 101;
            p.tBias = advance(r) % 101;
            p.mode = advance(r) % 3;
            p.steps = advance(r) % 101;
            p.source = k % 2;
            p.deja = advance(r) % 101;
            p.xClock = advance(r) % 8;
            p.xRange = advance(r) % 3;
            p.divider = advance(r) % 12;
            p.length = 1 + advance(r) % 16;
            p.mod = advance(r) % ModCount;
            p.modSource = advance(r) % 4;
            p.depth = int(advance(r) % 201) - 100;
            p.ySteps = advance(r) % 101;
            choose(p, k % (builtins + used));
            play(64, k % 101 == 0, 1000 + advance(r) % 98000);
            assert(validSong(s));
            if (k % 200 == 0)
                page();
        }
    run_event(0, 0);
    quiet();
    run_event(0, 0);
    quiet();
    assert(!latch && !top);
}
// Exercise the input and display callbacks as a player would, between groups
// of ticks. Include stopped clocks, simultaneous MIDI and panel keys, drum
// assignments, disk mode, changing the current slot, and busy or full hosts.
static void liveControls(bool kit=false) {
    unsigned seed = 0x19670505;
    auto pick = [&](int n) { return int((advance(seed) >> 8) % n); };
    int ticks = 0, frames = 0, restarts = 0;
    Op1fWaveBlock b{};
    b.bytes = sizeof b;
    b.engine_count = 8;
    b.effect_count = 4;
    for (int i = 0; i < 8; ++i) {
        b.engine_high[i] = 100;
        if (i < 4) {
            b.effect_high[i] = 32767;
            b.effect_low[i] = -32768;
        }
    }
    if(kit) {
        visible(1,1);
        state.live=8;
        expectKit=true;
    }
    run_event(kit, 1);
    if(!kit) song().p.init();
    song().eg.init(27);
    page();
    for (int i = 0; i < 250000; ++i) {
        switch (pick(20)) {
        case 0: case 1: case 2: case 3: {
            int knob = pick(4), steps = pick(21) - 10;
            turn(knob, steps, !pick(9));
            break;
        }
        case 4: case 5: {
            int screen = pick(4) + 1;
            tab(screen, pick(2));
            break;
        }
        case 6: case 7: {
            int knob = pick(4);
            push(knob, !pick(6));
            break;
        }
        case 8: case 9: {
            int k = pick(24), pressed = pick(2), shift = !pick(5);
            int oct=(pick(9) - 4) * 12;
            Op1fKey ev{32,pressed ? OP1F_DOWN : OP1F_UP,unsigned(kit),k,
                       unsigned(53+k+oct),pressed ? 100u : 0u,unsigned(shift),0};
            assert(key_event(&ev));
            break;
        }
        case 10: case 11: {
            int n = pick(128);
            Op1fKey ev{32, pick(2) ? OP1F_DOWN : OP1F_UP, unsigned(kit), n - 53, unsigned(n),
                       unsigned(pick(127)) + 1, 0, OP1F_FROM_MIDI};
            if (ev.what == OP1F_UP)
                ev.velocity = 0;
            assert(key_event(&ev));
            break;
        }
        case 12:
            state.live = (kit ? 8 : 0) + pick(8);
            page();
            ++frames;
            break;
        case 13: {
            state.room = pick(5) != 0;
            busy = !pick(5);
            failWrite = !pick(8);
            bool shift = !pick(10);
            page(nullptr, shift, !pick(100));
            ++frames;
            break;
        }
        case 14:
            if (!pick(5)) {
                run_event(kit, 0);
                quiet();
                run_event(kit, 1);
                ++restarts;
            }
            break;
        case 15:
            tab(4);
            push(0);
            turn(0, pick(4) - song().p.modSource);
            turn(1, pick(ModCount) - song().p.mod);
            turn(2, pick(201) - 100 - song().p.depth);
            break;
        }
        int pulses = pick(13);
        bool jumped = !pick(100);
        Op1fTick t{32,unsigned(kit),0,0,unsigned(1000 + pick(98900)),0,0,jumped};
        ticks += pulses;
        while(pulses--) { tick(&t); t.jumped=0; }
        assert(validSong(song(),kit));
        b.place = state.live;
        b.on = pick(2);
        for (int k = 0; k < 8; ++k) {
            b.engine_values[k] = 50;
            if (k < 4)
                b.effect_values[k] = 0;
        }
        dice_wave(&b);
        for (int k = 0; k < 8; ++k) {
            assert(b.engine_values[k] >= 0 && b.engine_values[k] <= 100);
            if (kit || !k || k > 3)
                assert(b.engine_values[k] == 50);
            if (k < 4) {
                assert(b.effect_values[k] >= -32768 && b.effect_values[k] <= 32767);
                assert(b.on || !b.effect_values[k]);
            }
        }
    }
    run_event(kit, 0);
    quiet();
    if(kit) assert(!joins && !bends && !extraStops);
    std::printf("Dice %s: 250000 live control steps, %d ticks, %d frames, %d restarts, "
                "all notes released.\n",kit ? "Drum" : "Synth", ticks, frames, restarts);
}
#include "dice_views.inc"
#include "dice_panel.inc"
#include "dice_shared.inc"
#include "dice_stock.inc"
#include "dice_v14.inc"
#include "dice_holds.inc"
#include "dice_patches.inc"
#include "dice_sessions.inc"
#include "dice_drums.inc"
#include "dice_playback.inc"
#include "dice_quick.inc"
#include "dice_steps.inc"
#include "dice_roll.inc"
#include "dice_three.inc"
int main(int argc, char **argv) {
    // Capture the factory display for the manual. The view test starts in
    // Classic and exercises both settings, including changes during play.
    displayOption = !(argc == 2 && !std::strcmp(argv[1], "--views")) &&
                    !std::getenv("DICE_CLASSIC");
    Op1fFrame hidden{40};
    draw(&hidden);
    assert(!reads && !joins && !booted);
    visible(0, 1);
    run_event(0, 1);
    if (argc == 2 && (!std::strcmp(argv[1], "--roll-kit") || !std::strcmp(argv[1], "--roll-synth"))) {
        rollTest(!std::strcmp(argv[1], "--roll-kit"));
        return 0;
    }
    if (argc == 2 && !std::strcmp(argv[1], "--three-y")) {
        threeY();
        return 0;
    }
    if (argc == 2 && !std::strcmp(argv[1], "--steps")) {
        stepModes();
        return 0;
    }
    if (argc == 3 && !std::strcmp(argv[1], "--session")) {
        guideSession(argv[2]);
        return 0;
    }
    if (argc == 2 && (!std::strcmp(argv[1], "--quick-kit") || !std::strcmp(argv[1], "--quick-synth"))) {
        quickRecall(!std::strcmp(argv[1], "--quick-kit"));
        return 0;
    }
    if (argc == 2 && (!std::strcmp(argv[1], "--switch-kit") || !std::strcmp(argv[1], "--switch-synth"))) {
        bool drum=!std::strcmp(argv[1], "--switch-kit");
        switchTiming(drum);
        liveFileChanges(drum);
        comparePlaybackPaths(drum);
        return 0;
    }
    if (argc == 2 && !std::strcmp(argv[1], "--first-kit")) {
        firstKit();
        return 0;
    }
    if (argc == 2 && !std::strcmp(argv[1], "--live-kit")) {
        liveControls(true);
        return 0;
    }
    if (argc == 2 && (!std::strcmp(argv[1], "--field-recall") || !std::strcmp(argv[1], "--field-recall-slow"))) {
        fieldRecall(!std::strcmp(argv[1], "--field-recall") ? 10 : 6);
        return 0;
    }
    if (argc == 2 && !std::strcmp(argv[1], "--kit-transport")) {
        drumTransport();
        synthShortcuts();
        return 0;
    }
    if (argc == 2 && !std::strcmp(argv[1], "--drums")) {
        drumTests();
        return 0;
    }
    if (argc == 2 && !std::strcmp(argv[1], "--holds")) {
        holdTests();
        return 0;
    }
    if (argc == 3 && !std::strcmp(argv[1], "--patch")) {
        guidePatch(argv[2]);
        return 0;
    }
    if (argc == 2 && !std::strcmp(argv[1], "--timing")) {
        timingTests();
        return 0;
    }
    if (argc == 2 && !std::strcmp(argv[1], "--beat")) {
        beatTests();
        return 0;
    }
    if (argc == 2 && !std::strcmp(argv[1], "--notice")) {
        noticeTests();
        return 0;
    }
    if (argc == 2 && !std::strcmp(argv[1], "--bias")) {
        biasTests();
        return 0;
    }
    if (argc == 2 && !std::strcmp(argv[1], "--keys")) {
        checkKeys();
        return 0;
    }
    if (argc == 2 && !std::strcmp(argv[1], "--shared-keys")) {
        sharedKeys();
        return 0;
    }
    if (argc == 2 && !std::strcmp(argv[1], "--keys-card")) {
        sharedCard();
        return 0;
    }
    if (argc == 2 && !std::strcmp(argv[1], "--first-loop")) {
        firstLoop();
        return 0;
    }
    if (argc == 2 && !std::strcmp(argv[1], "--stock")) {
        stockTests();
        return 0;
    }
    if (argc == 2 && !std::strcmp(argv[1], "--stock-keys")) {
        stockTests(true);
        return 0;
    }
    if (argc == 2 && !std::strcmp(argv[1], "--shared")) {
        sharedTests();
        return 0;
    }
    if (argc == 2 && !std::strcmp(argv[1], "--panel")) {
        checkPanel();
        return 0;
    }
    if (argc == 2 && !std::strcmp(argv[1], "--views")) {
        viewTests();
        return 0;
    }
    if (argc == 2 && !std::strcmp(argv[1], "--trio-cold")) {
        trioStarts();
        return 0;
    }
    draw(&hidden);
    assert(!reads && !joins);
    page("start");
    song().p.out[0].sound = Synth1;
    song().p.out[1].sound = Kit1;
    song().p.out[1].level = 0;
    page();
    assert(!joins && !joined && destinationFor(0, song().p) == Current);
    song().p.init();
    controls();
    screens();
    scaleTests();
    memoryTests();
    deterministic();
    arithmetic();
    pausedClock();
    clockGrid();
    liveClock();
    cueRatios();
    liveRecall();
    loadGuard();
    sendTests();
    diskReturn();
    stress();
    liveControls();
    std::printf("Dice panel: controls, 4095 scales, hold, 3 parts, storage, Send and load, 1843200 "
                "stress ticks "
                "passed (%zu-byte pattern).\n",
                sizeof(PatternFile));
    return 0;
}

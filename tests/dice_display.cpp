// Blackfin simulator. Exercise Open Field's real rasterizer. The two canvases
// and the display callbacks are host stand-ins. No disk, device or audio.
#define measure unusedTickBenchmark
#include "dice_cpu.cpp"
#undef measure
static unsigned short lcd[2][480 * 256];
static Op1fFrameHeld frame;
static Op1fExtraState host;
static unsigned hold, links = 1;
static dice::PatternFile savedFile;
static bool supplyPattern;
extern "C" {
unsigned op1f_cards_calling() asm("op1f_cards_calling");
void *op1f_cards_canvas() asm("op1f_cards_canvas");
unsigned op1f_cards_calling() { return 1; }
void *op1f_cards_canvas() { return frame.frame.canvas; }
int op1f_page_hold(const Op1fCard *, unsigned) {
    hold = 1;
    return 1;
}
int op1f_page_stand_in(const Op1fCard *, unsigned, void *) { return 1; }
int op1f_extra_join(const Op1fCard *) { return 0; }
const volatile Op1fExtraState *op1f_extra_state() { return &host; }
unsigned op1f_riding(const Op1fCard *, unsigned) { return links; }
int op1f_layer_start(const Op1fCard *, unsigned, unsigned) { return 0; }
int op1f_layer_end(const Op1fCard *, unsigned, unsigned) { return 0; }
int op1f_read(const Op1fCard *, unsigned, const char *, void *dest, unsigned size) {
    if (!supplyPattern || size != sizeof(savedFile)) return OP1F_NO_FILE;
    dice::copyTo(*static_cast<dice::PatternFile *>(dest),savedFile);
    return size;
}
int op1f_write(const Op1fCard *, unsigned, const char *, const void *, unsigned) { return 0; }
void measure() {
    using namespace dice;
    frame.frame.bytes = sizeof(frame);
    frame.frame.page = &CARD;
    visible(0, 1);
    init();
    makeTrio(song());
    host.room = 1;
    info = &host;
    latch = joined = loaded = true;
    static Op1fTick b;
    b.bytes = sizeof(b);
    b.tempo = 12000;
    b.us = 5208;
    for (int k = 0; k < 768; ++k)
        tick(&b);
    static Op1fWaveBlock block;
    block.bytes = sizeof(block);
    block.on = 1;
    block.engine_count = 8;
    block.engine_high[2] = 100;
    for (int view = 0; view <= 16; ++view) {
        screen(view == 12 ? TimingPage : view == 13 ? LoopPage : view >= 14 ? SendPage : view);
        if (view == 12)
            song().p.model = tModes * 3;
        if (view == 13)
            song().p.model = 4;
        if (view == 14) {
            links = 0;
            linkQuestion = 0;
            linkFrames = 140;
        }
#ifdef DICE_LISTS
        if (view == 15) {
            pickerKnob = 1;
            pickerFrames = 54;
        }
#endif
        if (view == 16) {
            links = 1;
            host.live = 0;
        }
        frame.frame.shift = view == 13;
        if (editing())
            copyTo(draft, song().p.tuning);
        unsigned sum = 0, high = 0;
        for (unsigned i = 0; i < 66; ++i) {
            frame.picture = i & 1;
            frame.held = i >= 2 && hold;
            hold = 0;
            frame.frame.canvas = lcd[i & 1];
            frame.frame.ms += 16;
            if (view == 16) {
                song().eg.volt[3].value = int(i < 49 ? i : i - 49) * 250 - 6000;
                block.engine_values[2] = 50;
                dice_wave(&block);
            }
            // On a new popup, the retained picture has to be cleared.
            if (i == 0 && view >= 14)
                frame.held = hold = 1;
            unsigned n = stamp();
            draw(&frame.frame);
            n = stamp() - n;
            if (!i)
                results[view * 4] = n;
            if (i >= 2) {
                sum += n;
                if (n > high)
                    high = n;
            }
            if (i == 2)
                results[view * 4 + 1] = n;
            for (int j = 0; j < 3; ++j)
                tick(&b);
        }
        results[view * 4 + 2] = sum / 64;
        results[view * 4 + 3] = high;
    }
    // Time each side of a cue change while three parts share the live synth.
    // The UI gets 16 ms frames, plus a chord edit well before the threshold.
    frame.frame.mode = 7;
    frame.frame.shift = 0;
    joined = false;
    host.room = host.live = 0;
    booted = true;
    static Op1fInput e;
    e.bytes = sizeof(e);
    e.mode = 7;
    e.mine = 1;
    static Op1fKey key;
    key.bytes = sizeof(key);
    key.from = OP1F_FROM_KEYS;
    key.velocity = 100;
    for (int test = 0; test < 3; ++test) {
        releaseKeys();
        initSong(song(), 317u);
        screen(test ? LoopPage : RhythmPage);
        Patch &p = song().p;
        p.follow[0] = p.follow[1] = Fresh;
        p.model = 1;
        p.source = 1;
        p.mod = CurrentPitch;
        p.depth = 50;
        p.divider = 11;
        for (int j = 0; j < 3; ++j) {
            p.out[j].sound = Current;
            key.what = OP1F_DOWN;
            key.note = j == 0 ? 60 : j == 1 ? 64 : 67;
            key.key = key.note - 53;
            key_event(&key);
        }
        unsigned *r = results + 68 + test * 8;
        e.key = test == 1 ? 61 : 64;
        for (int i = 0; i < 136; ++i) {
            frame.picture = i & 1;
            frame.held = i >= 2 && hold;
            hold = 0;
            frame.frame.canvas = lcd[i & 1];
            if (i == 4 || i == 132) {
                e.what = i == 4 ? OP1F_DOWN : OP1F_UP;
                knob(&e);
                if (i == 132)
                    pressKey(e.key - 7);
            }
            if (i == 30 || i == 40) {
                key.what = i == 30 ? OP1F_DOWN : OP1F_UP;
                key.note = 62;
                key.key = 9;
                key_event(&key);
            }
            frame.frame.ms += 16;
            unsigned start = stamp();
            draw(&frame.frame);
            unsigned cost = stamp() - start;
            int slot = i < 2 ? 0 : i == 4 || i == 5 ? 1 :
                       i == 30 || i == 31 || i == 40 || i == 41 ? 2 :
                       i == 128 || i == 129 ? 3 : i == 132 || i == 133 ? 4 : 5;
            if (cost > r[slot])
                r[slot] = cost;
            for (int j = 0; j < 3; ++j)
                tick(&b);
        }
        r[6] = test ? p.follow[test - 1] == Locked : p.model == 4;
    }
    run_event(0,0);
    visible(1,1);
    host.live = 12;
    b.host = 1;
    run_event(1,1);
    latch = true;
    song().p.out[0].expression() = Fixed;
    song().p.out[1].expression() = AltPad;
    const int views[] = {NotesPage, RoutePage, LoopPage, InputPage, RoutePage};
    for (int k = 0; k < 5; ++k) {
        screen(views[k]);
        frame.frame.shift = k == 4;
        unsigned *r = results + 96 + k*3;
        for (int i=0;i<130;++i) {
            frame.picture = i&1;
            frame.held = i>=2 && hold;
            hold=0;
            frame.frame.canvas = lcd[i&1];
            frame.frame.ms += 16;
            unsigned start = stamp();
            draw(&frame.frame);
            unsigned cost = stamp()-start;
            if (i<2) { if (cost>r[0]) r[0]=cost; }
            else {
                r[1]+=cost;
                if (cost>r[2]) r[2]=cost;
            }
            for(int j=0;j<3;j++) tick(&b);
        }
        r[1] >>= 7;
    }
    // Full Shift page, then a moving Load knob on alternating canvases.
    // Use the real knob callback with Hold, three parts and Y running.
    for (int kit=1;kit>=0;--kit) {
        if (!kit) {
            run_event(1,0);
            visible(0,1); host.live=0; b.host=0; run_event(0,1);
        }
        latch=true;
        screen(LoopPage);
        Patch &patch=song().p;
        if (!kit) for (auto &v:patch.out) v.sound=Current;
        patch.mod=kit?Velocity:CurrentPitch;
        patch.depth=50; patch.modSource=0; patch.ySteps=0; patch.divider=10;
        frame.frame.shift=1;
        Op1fInput turn{};
        turn.bytes=sizeof(turn); turn.mode=7; turn.what=OP1F_TURN;
        turn.key=1; turn.mine=1; turn.shift=1;
        slot=0;
        unsigned *row=results+112+4*kit;
        for(int i=0;i<30;++i) {
            frame.picture=i&1; frame.held=i>=2 && hold; hold=0;
            frame.frame.canvas=lcd[i&1];
            frame.frame.ms+=16;
            if(i>=2) {
                turn.turn=((i-2)/7)&1 ? -1024 : 1024;
                unsigned start=stamp();
                if (!knob(&turn)) ++row[3];
                unsigned work=stamp()-start;
                if (work>row[2]) row[2]=work;
            }
            unsigned start=stamp();
            draw(&frame.frame);
            unsigned work=stamp()-start;
            if(i>=2) {
                row[0]+=work;
                if(work>row[1]) row[1]=work;
            }
            for(int j=0;j<3;++j) tick(&b);
            if(!latch || !wasPlaying || job) ++row[3];
        }
        if(slot) ++row[3];
        // Time shortcut, mock disk transfer, validation and staging on the
        // frame callback, separately from drawing and from the music tick.
        savedFile.sig=patternSignature();
        copyTo(savedFile.data,song());
        savedFile.sum=digest(&savedFile,sizeof(savedFile)-4);
        supplyPattern=true;
        unsigned *quick=results+120+4*kit;
        for(int n=0;n<32;++n) {
            unsigned started=stamp();
            pressKey(55,true);
            unsigned press=stamp()-started;
            if (press>quick[0]) quick[0]=press;
            if(job!=ReadPattern) ++quick[3];
            started=stamp();
            storage(&frame.frame);
            unsigned work=stamp()-started;
            if (work>quick[1]) quick[1]=work;
            quick[2]+=work;
            if(job!=Recall) ++quick[3];
            for(int j=0;j<1000 && job;++j) tick(&b);
            if(job || !latch || !wasPlaying || message!=Recalled) ++quick[3];
        }
        supplyPattern=false;
        // A rolling history and two separately retained screens. Include
        // the wrap, all three parts, hands-free playback and continuous Y.
        frame.frame.shift=0;
        screen(LoopPage);
        pageKey(LoopPage,false);
        unsigned *stats=results+128+kit*8;
        for (int i=0;i<3;++i) {
            auto &r=song().p.out[i];
            r.level=80;
            if (kit) {r.pad=i; r.expression()=Accent;}
            else r.sound=Current;
        }
        song().p.rate=8;
        for (int n=0;n<1024;++n) {
            for(int j=0;j<3;++j) tick(&b);
            frame.picture=n&1;
            frame.held=n>=2 && hold && n!=516;
            frame.frame.canvas=lcd[n&1];
            frame.frame.ms+=16;
            hold=0;
            unsigned start=stamp();
            draw(&frame.frame);
            unsigned cycles=stamp()-start;
            if (!rollOpen || !latch || !wasPlaying) ++stats[4];
            if (!frame.held) {
                if (cycles>stats[0]) stats[0]=cycles;
            } else {
                stats[1]+=cycles;
                if (cycles>stats[2]) stats[2]=cycles;
                ++stats[3];
            }
        }
    }
}
}

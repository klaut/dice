// Reference from v18. Check all semitone subsets, weighted and microtonal scales.
static int originalQuantize(int cents, const Tuning &t, int steps, int &level, bool kit = false) {
    level = pitchLevel(steps, level);
    if (!level || !t.count)
        return cents;
    // Drum Y only uses the equally weighted twelve-tone keyboard. This
    // rounds half steps upward just like the search, even below zero.
    if (kit)
        return hundreds(cents + 6050) * 100 - 6000;
    int threshold = thresholdFor(t, level);
    // The widest played input with Bias is +/-8400 cents. Shift by eight
    // octaves before taking the remainder. 1748/2^17 gives the exact floor
    // of division by 75 over the resulting range of 16-cent units.
    unsigned n = unsigned(cents + 9600);
    int pc = int(n - (((n >> 4) * 1748u) >> 17) * 1200u);
    int best = 0, score = -1;
    for (int i = 0; i < t.count; ++i) {
        int d = t.cents[i] - pc;
        // A quarter-cent offset breaks ties upward. Ineligible notes
        // score below every possible match, even at half an octave.
        int proximity = ab(ab(4 * d - 1) - 2400);
        int candidate = t.weight[i] >= threshold ? proximity : -1;
        best = candidate > score ? d : best;
        score = candidate > score ? candidate : score;
    }
    return cents + (best > 600 ? best - 1200 : best < -600 ? best + 1200 : best);
}

static void checkScale(const Tuning &t, int steps) {
    assert(validScale(t));
    for (int pc=0; pc<1200; ++pc) {
        int prior=0, now=0;
        int cents=pc - ((pc % 7) * 1200);
        assert(originalQuantize(cents,t,steps,prior)==quantize(cents,t,steps,now));
        assert(prior==now);
    }
}
static void compareScales() {
    Tuning t{};
    for(unsigned m=1;m<4096;++m) {
        keyboard(t,m);
        checkScale(t,75);
    }
    for(const Tuning &original:originals)
        for(int step=50;step<=100;++step) checkScale(original,step);
    for(int note=0; note<12; ++note) {
        keyboard(t,4095);
        for (int i=0;i<12;++i) t.weight[i]=i==note?255:1+i*20;
        for(int step=50;step<=100;++step) checkScale(t,step);
    }
    puts("Scale search matched v18 for 4,095 keyboard scales, six MI tunings and 12 weighted scales.");
}
// Test on the actual three X curves, before Y bends the output notes.
static void stepModes() {
    compareScales();
    page();
    tab(3, true);
    auto &p = song().p;
    assert(pageId == InputPage && !p.source && !p.mode && !p.sharedSteps);
    rawTurn(1, 1);
    rawTurn(3, 1);
    assert(p.mode == 1 && p.extended);
    page("steps-original");
    button(55);
    assert(p.mode == 1 && p.sharedSteps && p.extended);
    page("steps-shared");
    rawTurn(0, 1); // Keys has always used the same Steps for all three parts.
    button(55);
    assert(p.source && p.sharedSteps);
    rawTurn(0, -1);
    assert(!p.source && p.sharedSteps && p.mode == 1);
    p.steps = 75;
    p.mod = CurrentPitch;
    p.depth = 50;
    p.ySteps = 0;
    p.divider = 10;
    p.rate = 8;
    p.range = 2;
    for (auto &r : p.out) r.sound = Current;
    tab(2, true); page(); rawTurn(1, Store-command); button(57); page();
    assert(message == Saved && disk.at("loop1.bin").size()==896);
    tab(3, true); button(55);
    assert(!p.sharedSteps && p.mode == 1);
    key(7,true); play(40); tab(2); button(56); key(7,false); play(30);
    tab(3,true);
    button(55,true); // Shift+ochre still loads from Input.
    page(); assert(job == Recall && !p.sharedSteps);
    play(64);
    auto &restored = song().p;
    assert(!job && latch && wasPlaying && restored.sharedSteps && restored.extended);
    assert(restored.mode == 1 && restored.depth == 50 && restored.mod == CurrentPitch);
    play(500); assert(bends);
    tab(2); button(56); play(80); quiet();
    Song bad = song();
    bad.p.sharedSteps = 2;
    assert(!validSong(bad));
    // Compare to the effective per-part Steps values. The reference keeps
    // the same X mode, clocks, Spread and Bias on each part and draw.
    unsigned cases = 0;
    for (int mode=0;mode<3;++mode) for(int clock=0;clock<8;++clock)
    for (int keys=0;keys<2;++keys) for (int share=0;share<2;++share)
    for (int step : {0,25,50,75,100}) {
        Patch patch = restored;
        patch.mode=mode; patch.xClock=clock; patch.source=keys;
        patch.sharedSteps=share; patch.steps=step;
        patch.spread=68; patch.xBias=71;
        Engine engine{}; engine.init(7653);
        TickClock time{}; FrameEvents e{};
        unsigned hits[3]={};
        for(int j=0;j<1024;++j) {
            engine.process(patch,patch.tuning,time,12000,100,0,e);
            for(int i=0;i<3;++i) if(!engine.elapsed[i]) {
                ++hits[i];
                int expected=step;
                if (!keys && !share && mode==1 && i!=1) expected=100-step;
                if (!keys && !share && mode==2 && i<2) expected=i?50:100-step;
                const Curve &x=engine.volt[i];
                if (expected>=50) assert(x.phase==32768 && x.value==x.target);
                else assert(x.phase<32768);
                if (expected>50) assert(x.level==pitchLevel(expected,x.level));
            }
        }
        for (auto h:hits) assert(h>1);
        ++cases;
    }
    printf("Steps: %u cases, 8 X clocks, Random and Keys, original and shared, live recall with Hold and Y.\n",cases);
}

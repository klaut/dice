// Same card, host and counters as the playback benchmark. Only tick() is timed.
// For the v18 comparison compile this file alongside the previous sources,
// defining DICE_BEFORE_SHARED to leave the spare half-word at its old zero.
#define measure playbackBenchmark
#include "dice_cpu.cpp"
#undef measure
extern "C" void measure() {
    using namespace dice;
    Op1fTick b{};
    b.bytes=sizeof b;
    b.tempo=12000;
    b.us=5208;
    init();
    for (int rhythm=0;rhythm<6;++rhythm) for (int test=0;test<6;++test) {
        int k = rhythm * 6 + test;
        Song &s=song();
        s.p.init();
        s.eg.init(257);
        Patch &p=s.p;
        p.mode=test >> 1;
#ifndef DICE_BEFORE_SHARED
        p.sharedSteps=k%2;
#endif
        p.model=rhythm;
        p.xClock=2;
        p.steps=75;
        p.spread=65;
        p.xBias=62;
        p.mod=CurrentPitch;
        p.depth=50;
        p.ySteps=0;
        p.divider=11;
        p.width=95;
        p.rate=8;
        p.range=2;
        for (auto &o:p.out) o.sound=Current;
        copyTo(p.tuning,originals[0]);
        latch=true;
        unsigned peak=0,total=0;
        for(int j=0;j<4096;++j){
            unsigned before=stamp();
            tick(&b);
            unsigned t=stamp()-before;
            if(t>peak) peak=t;
            total+=t;
        }
        results[3*k]=total/4096;
        results[3*k+1]=peak;
        results[3*k+2]=digest(&s.eg,sizeof(s.eg));
        latch=false;
        tick(&b);
    }
}

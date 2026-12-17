// Exercise live switches separately from the continuous-play benchmarks.
// Timing starts after file I/O and separates display work from music ticks.
#define measure continuousBench
#include "dice_cpu.cpp"
#undef measure
static void recordPeak(unsigned &peak, unsigned started) {
    unsigned elapsed = stamp() - started;
    if (elapsed > peak) peak = elapsed;
}
extern "C" void measure() {
    using namespace dice;
    static Op1fTick b;
    static Song source;
    b.bytes=sizeof(b); b.tempo=12000; b.us=5208;
    init();
    for (int kit=0;kit<=1;kit++) {
        b.host=kit;
        run_event(kit,1);
        copyTo(source,song());
        for (int mode=0;mode<tModes+beatCount;++mode) {
            unsigned *row = results + (kit*11+mode)*7;
            for(int k=0;k<4;++k) {
                run_event(kit,0);
                copyTo(song(),source);
                Song &s=song();
                Patch &p=s.p;
                p.model=mode<tModes ? mode : (mode-tModes+1)*tModes;
                p.length=15; p.follow[0]=p.follow[1]=Locked;
                p.tBias=k==1?89:50; p.rate=6; p.depth=45;
                p.divider=k==1 ? 11 : 6;
                p.mod=k==1 ? FxGrey : (kit ? Velocity : CurrentPitch);
                p.source=!kit && (k&1);
                p.modSource=0;
                p.ySteps=k==1?84:0;
                p.xClock=k==2?2:k==3?7:0;
                for(int i=0;i<3;++i) {
                    p.out[i].level=80;
                    if(kit) p.out[i].expression()=i==0?Fixed:i==1?AltPad:Accent;
                    else {p.out[i].sound=Current;p.out[i].octave=i-1;}
                }
                for (int i=0;i<(kit?1:3);++i) {
                    int key=7+i*3;
                    Op1fKey down{32, OP1F_DOWN, unsigned(kit),key,unsigned(53+key),100,0,0};
                    key_event(&down);
                }
                for(int edge=0;edge<64;++edge) {
                    if(!(edge&7)) { requestOutput(StopOutput); restartGroups=3; }
                    unsigned start=stamp();
                    tick(&b);
                    recordPeak(row[!(edge&7)?0:1],start);
                    if (job || !wasPlaying) ++row[5];
                    if (kit && drumPulses!=unsigned((edge&7)+1)) ++row[5];
                    // Give cue preparation a long elapsed count, including
                    // many complete loops. Keep the actual song clock intact.
                    if(kit && edge==0) {
                        copyTo(pendingSong(),song());
                        start=stamp();
                        cueDrum(pendingSong(),500003u);
                        recordPeak(row[3],start);
                    }
                    if ((edge&7)!=7) {
                        copyTo(pendingSong(),song());
                        job=ReadPattern;
                        start=stamp();
                        queuePattern(pendingSong(),ReadPattern);
                        recordPeak(row[2],start);
                    }
                    for(int j=1;j<48;++j) {
                        start=stamp();
                        tick(&b);
                        row[4]+=stamp()-start;
                        ++row[6];
                    }
                }
                run_event(kit,0);
                if (wasPlaying || voices[0].left || voices[1].left || voices[2].left) ++row[5];
            }
        }
    }
}

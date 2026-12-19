// Render to the two alternating SDK pictures. Compare every retained
// picture with a clean redraw, including partial updates and T-key exits.
static void rollTest(bool kit) {
    state.live=kit?8:0;
    state.room=0;
    if(kit){visible(1,1);expectKit=true;}
    page();
    auto &p=song().p;
    assert(pageId==LoopPage && !rollOpen);
    for(int i=0;i<3;++i) {
        auto &r=p.out[i];
        r.level=90;
        if(kit) {r.pad=i; r.expression()=Accent;}
        else {r.sound=Current; r.octave=i-1;}
    }
    p.model=kit?tModes+4:tModes+2;
    p.rate=6;
    p.depth=46;
    p.mod=kit?Velocity:CurrentPitch;
    p.modSource=0;
    p.divider=10;
    p.ySteps=50;
    p.width=kit?48:72;
    static unsigned short images[2][480 * 256];
    unsigned n=0;
    auto frame=[&](bool shift=false) {
        unsigned side=n&1;
        bool held=n>=2 && n%79!=0;
        if(held) std::memcpy(canvas,images[side],sizeof canvas);
        else std::memset(canvas,0,sizeof canvas);
        Op1fFrameHeld fh{{sizeof(fh),n,n*16,7,0,shift,0,&CARD,0,canvas},held,side};
        draw(&fh.frame);
        unsigned painted,refused;
        op1f_paint_take(0,&painted,&refused);
        assert(!refused);
        std::memcpy(images[side],canvas,sizeof canvas);
        std::memset(canvas,0,sizeof canvas);
        fh.held=0;
        paintPage(&fh.frame);
        op1f_paint_take(0,&painted,&refused);
        assert(painted && !refused);
        for(int x=0;x<480;x++) for(int y=0;y<256;y++) {
            int at=(479-x)*256+y;
            if(images[side][at]!=canvas[at] || (y >= (visual ? 224 : 170) && canvas[at])) {
                std::fprintf(stderr,"roll picture %u, kit %d page %d roll %d at (%d,%d)\n",
                             n,kit,int(pageId),int(rollOpen),x,y);
                std::abort();
            }
        }
        ++n;
    };
    auto down=[&](bool on){if(kit)kitKey(7,on);else key(7,on);};
    auto advance=[&](int t){if(kit)kitPlay(t);else play(t);};
    // Opening and closing the overlay cannot touch saved engine state.
    auto before=digest(&song(),sizeof(Song));
    tab(2); assert(rollOpen); frame();frame();
    tab(2); assert(!rollOpen); frame();frame();
    assert(digest(&song(),sizeof(Song))==before);
    down(true);button(56);down(false);
    assert(latch);
    // Open halfway through a phrase, with previous notes already visible.
    for(int i=0;i<64;++i){advance(3);frame();}
    assert(roll.count==32);
    tab(2);assert(rollOpen);
    int hits[3]={};
    for(int i=0;i<1200;++i) {
        if(i==150) p.rate=8;
        if(i==480) p.range=2;
        if(i==730) {p.rate=6; p.range=1;}
        if(i==800) p.out[2].level=0;
        if(i==920) p.out[2].level=90;
        if(i==1070) advance(128);
        int ticks=(i%6)+1;
        for(int j=0;j<ticks;++j) {
            advance(1);
            unsigned src=trace.pending[(trace.time-1)&(RollInput::capacity-1)];
            for(int lane=0;lane<3;++lane) {
                unsigned v=(src>>(8*lane))&255;
                if(!kit) {
                    const auto &a=voices[lane];
                    assert(v==(a.left?unsigned(a.note+1):0));
                    if(!(src & (1u<<(24+lane)))) continue;
                }
                if(lane==2 && !p.out[2].level) assert(!v);
                if(!v) continue;
                ++hits[lane];
                const auto &a=voices[lane];
                assert(a.left && (v&255)>0 && (v&255)<=128);
                if(kit) assert((v&255)==unsigned(attackVelocity[0][a.note]));
                else assert((v&255)==unsigned(a.note+1));
            }
        }
        bool shift=i%120>=113;
        frame(shift);
        assert(rollOpen && latch && wasPlaying);
        assert(roll.count==(trace.time+5)/6);
        if(!kit) {
            for(int lane=0;lane<3;++lane) {
                const auto &a=voices[lane];
                assert(((roll.live>>(8*lane))&255)==(a.left?unsigned(a.note+1):0));
            }
        }
        if(i==142) page(kit?"roll-drum":"roll-synth");
        if(i==160) {tab(1);frame();frame();tab(2);assert(!rollOpen);tab(2);}
    }
    for(int total:hits) assert(total>0);
    // A shorter display gap must not discard the history we already had.
    unsigned previous=roll.count-1;
    while(!roll.marks[previous&127]) {assert(previous>roll.count-128);--previous;}
    unsigned mark=roll.marks[previous&127];
    advance(93);
    frame(); frame();
    assert(roll.count==(trace.time+5)/6 && roll.marks[previous&127]==mark);
    // Leave the screen hidden for more than a whole pass, returning
    // partway through a column. The cursor must still mark the same beat.
    advance(817);
    frame(); frame();
    assert(roll.count==(trace.time+5)/6);
    unsigned oldest=(trace.time-RollInput::capacity)/6;
    for(unsigned col=roll.count-128;col<oldest;++col) assert(!roll.marks[col&127]);
    // Grey operates Hold in place. Stopping freezes the trace. Drum
    // restart and a position jump must not leave old notes in the grid.
    button(56); assert(rollOpen && !latch);
    advance(1); frame(); frame();
    assert(!wasPlaying);
    auto count=roll.count;
    advance(48);frame();assert(roll.count==count);
    down(true);advance(1);frame();assert(roll.count==1);
    button(56);down(false);
    assert(latch && rollOpen);
    rawTurn(2,1); assert(!rollOpen); frame();
    tab(2);button(54,false,2010);assert(!rollOpen && p.follow[0]==Locked);
    tab(2);button(57,false,2010);assert(!rollOpen && p.follow[1]==Locked);
    tab(2);frame(true);frame(false);assert(rollOpen);
    tab(2,true);assert(!rollOpen && pageId==MemoryPage); frame();
    tab(2);assert(pageId==LoopPage && !rollOpen);
    for(int i:{1,3,4}){tab(2);assert(rollOpen);tab(i);frame();frame();tab(2);assert(!rollOpen);}
    button(56);advance(1);quiet();
    std::printf("Roll %s: %u paired frames, %d/%d/%d hits, Hold, long presses, Memory and tabs passed.\n",
                kit?"Drum":"Synth",n,hits[0],hits[1],hits[2]);
}

// Drive the physical controls through the SDK, including host changes and
// staggered note-offs. A kit note must reach the live host, never an extra.
static void kitKey(int k, bool down) {
    Op1fKey e{32, down ? OP1F_DOWN : OP1F_UP, 1, k, unsigned(53+k), down ? 100u : 0u, 0, 0};
    assert(key_event(&e));
}
static void kitTap(int k) { kitKey(k,true); kitKey(k,false); }
static void kitPlay(int n=1) {
    Op1fTick b{32,1,0,0,12000,5208,0,0};
    while (n--) tick(&b);
}
// Follow the Drum Quick Start from the default panel on a clean boot.
static void firstKit() {
    state.live=8; state.room=0; visible(1,1); expectKit=true;
    page(); tab(2);
    Patch &p=song().p;
    tab(4,true);
    for(int i=0;i<3;++i) {
        if(i) rawTurn(0,1);
        assert(part==i && p.out[i].expression()==Accent);
        button(56); kitTap(i==2 ? 4 : i);
    }
    page("kit-play-assign");
    tab(2); kitKey(9,true); button(56); kitKey(9,false); kitPlay(96);
    assert(latch && wasPlaying && !top);
    page("kit-play-hold");
    tab(3); rawTurn(0,25); rawTurn(1,-30); kitPlay(768);
    rawTurn(1,60); kitPlay(768); button(55);
    assert(p.spread==75 && p.xBias==50);
    page("kit-play-accent");
    tab(2); rawTurn(2,3); button(55); button(54); button(57);
    assert(p.length==8 && p.deja==50 && p.follow[0]==Follow && p.follow[1]==Follow);
    page("kit-play-repeat");
    tab(4); rawTurn(3,5); button(54); rawTurn(2,25);
    assert(p.divider==11 && p.mod==Velocity && !p.modSource && p.depth==25);
    kitPlay(576); page("kit-play-y");
    button(56); assert(!p.depth);
    tab(2); button(56); quiet();
    tab(2,true); page(); rawTurn(1,1); page("kit-play-save");
    button(57); page("kit-play-saved");
    assert(message==Saved && disk.count("drum1.bin") && !disk.count("loop1.bin"));
    tab(2); rawTurn(2,1); assert(p.length!=8);
    tab(2,true); page(); rawTurn(1,-1); button(57); page();
    assert(message==Recalled && song().p.length==8 && song().p.out[2].pad==4);
    kitKey(9,true); kitPlay(768); kitKey(9,false);
    quiet(); assert(!joins && !bends && !links);
    printf("Drum Quick Start passed from key assignment through Y and memory recall.\n");
}
// Record the real SDK note calls, including accent strength, in tick order.
// The Blackfin benchmark deliberately keeps these stand-ins empty.
static void kitStreams() {
    const Patch initial = song().p;
    Op1fWaveBlock w{};
    w.bytes=sizeof w;
    w.on=1;
    w.effect_count=4;
    for (int &v : w.effect_high) v=100;
    kitTrace=2166136261u;
    int count=0, moving=0, before=starts[0];
    for(int bank=0;bank<11;++bank) for(int dest=Velocity;dest<ModCount;++dest) {
        if(dest>=CurrentPitch && dest<FxBlue) continue;
        run_event(1,0);
        w.place=state.live=8+(count%8);
        Patch &p=song().p;
        p=initial;
        song().eg.init(7711+bank);
        p.model=bank<6?bank:(bank-5)*tModes;
        p.range=2; p.rate=8; p.xClock=count%8; p.mode=count%3;
        p.modSource=0; p.mod=dest; p.depth=count%2 ? 100 : -100;
        p.divider=11; p.ySpread=81; p.yBias=42;
        p.width=91; p.jitter=22; p.variation=61;
        p.follow[0]=p.follow[1]=Follow;
        p.deja=38;
        for(int i=0;i<3;++i) {
            Route &a=p.out[i];
            a.expression()=(i+bank)%4;
            a.pad=(i==2 && count%3==0)?0:i;
            a.padB()=23-i;
            a.level=60+i*20;
        }
        kitKey(0,true);
        for(int j=0;j<2048;++j) {
            if(!(j%64)) {
                p.ySteps=(j*11)%101; p.steps=(j*17)%101;
                p.tBias=(j*3)%101;
            }
            kitPlay();
            for(int &v : w.effect_values) v=50;
            dice_wave(&w);
            for(int i=0;i<4;++i) {
                int v=w.effect_values[i];
                if(v!=50) { assert(dest==FxBlue+i && v>=0 && v<=100); ++moving; }
                traceWord(v);
            }
            traceWord(song().eg.volt[3].value);
        }
        kitKey(0,false);
        quiet();
        assert(validSong(song(),true) && !joins && !bends);
        ++count;
    }
    assert(moving && count==143 && kitTrace==0x3da08119u);
    printf("Kit Y: %d setups, %d hits, %d FX moves, note/velocity/tuning/release/FX trace %08x.\n",count,starts[0]-before,moving,kitTrace);
}
// Synth STOP may arrive after Drum has taken over the display. The
// live slot belongs to Drum now, but our extra notes are still ours.
static void lateSynthStop() {
    run_event(1,0);
    state.room=3; state.live=0; expectKit=false;
    visible(0,1); page();
    Patch &p=song().p;
    for(int i=0;i<3;++i) { p.out[i].sound=Synth1+1+i; p.out[i].level=90; }
    page();
    assert(joined);
    key(7,true); play(1,true);
    assert(voices[1].left && starts[3]>ends[3]);
    int stops=extraStops;
    visible(1,1); state.live=8; expectKit=true;
    page();
    assert(instrument && extraStops==stops+1);
    quiet();
    kitKey(0,true); kitPlay();
    run_event(0,0);
    assert(top && wasPlaying);
    // Old failure records must not flag a working kit as overloaded.
    int prior=extraFailures;
    lostOne=overflowLoss=true; page();
    assert(!lostOne && !overflowLoss && !extrasEnded && !warningFrames && extraFailures==prior);
    kitKey(0,false); quiet();
    visible(0,1); state.live=0; expectKit=false; page();
    overflowLoss=true; page();
    assert(extrasEnded && warningFrames);
    visible(1,1); state.live=8; expectKit=true; page();
    assert(!extrasEnded && !warningFrames);
}
static void drumTests() {
    page();
    state.room = 0;
    song().p.transpose = 7;
    tab(2,true); rawTurn(1,1); button(57); page();
    assert(message == Saved && disk.count("loop1.bin"));
    auto synth = disk["loop1.bin"];
    key(4,true); play(2);
    run_event(0,0); quiet();
    visible(1,1); state.live = 8;
    expectKit = true;
    // The screen or first tick can arrive without RUN_ON.
    page("kit-loop");
    assert(instrument && !latch && !top && !joins && !checkedSlots);
    auto &p = song().p;
    assert(validSong(song(),true) && !validSong(song()));
    assert(p.drums() && p.model == tModes && !p.source && p.xRange == 1);
    for(int i=0;i<3;i++) assert(p.out[i].expression()==Accent && p.out[i].pad==i);
    tab(1); page("kit-rhythm");
    tab(3); page("kit-x");
    tab(4,true); page("kit-first");
    // All four actions use grey followed by a key. The first tap of a
    // pair is provisional. Cancel must leave both original pads intact.
    for (int mode : {Fixed, Accent, Tune, AltPad}) {
        auto &r = p.out[0];
        auto before = r;
        rawTurn(1, mode - r.expression());
        rawTurn(2, 23);
        assert(r.pad == before.pad);
        button(56);
        rawTurn(2, -23);
        assert(assignPad && !assignB);
        kitTap(23);
        if (mode == AltPad) {
            assert(assignPad && assignB && r.pad == before.pad);
            button(56);
            assert(!assignPad && r.pad == before.pad && r.padB() == before.padB());
            button(56);
            kitTap(23);
            rawTurn(2, -1);
            rawTurn(3, 1, true);
            assert(assignPad && assignB && r.pad == before.pad);
            kitTap(22);
            assert(r.padB() == 22);
        }
        assert(!assignPad && !top && r.pad == 23);
        r = before;
    }
    rawTurn(1,-1); button(56); kitTap(0); // Fixed kick
    assert(!assignPad && !top);
    rawTurn(0,1); rawTurn(1,2); page("picker-kit");
    button(56); page("kit-assign-a");
    assert(assignPad && !assignB);
    kitTap(1); page("kit-assign-b");
    assert(assignPad && assignB && !top);
    kitTap(6);
    assert(!assignPad && p.out[1].padB()==6 && !top);
    rawTurn(0,1); button(56); kitTap(4);
    rawTurn(0,-1);
    page("kit-routes"); page("kit-shift",true);
    rawTurn(3,17,true); assert(p.out[1].padB()==6);
    button(57,true); kitTap(23); assert(p.out[1].padB()==23);
    button(57,true); kitTap(6); assert(p.out[1].padB()==6);
    button(56); kitTap(20); button(54);
    assert(!assignPad && part==2 && p.out[1].pad==1 && p.out[1].padB()==6);
    tab(3); page("kit-mixed");
    rawTurn(0,50); rawTurn(1,-50); rawTurn(2,-50); rawTurn(3,1);
    assert(p.spread==100 && !p.xBias && !p.steps && p.xRange==2);
    button(55); button(56); button(57);
    assert(p.xBias==50 && p.steps==50 && p.xRange==0);
    rawTurn(3,1); rawTurn(0,-50);
    button(54); assert(pageId==RoutePage);
    tab(3,true); page("kit-input"); button(54); assert(pageId==RoutePage);
    tab(2); kitKey(3,true); button(56); kitKey(3,false);
    kitPlay(1); assert(active[0][53] && attackVelocity[0][53]==80);
    bool hatA=false,hatB=false,soft=false,loud=false;
    for(int j=0;j<8192;j++){
        kitPlay();
        if(active[0][53]) assert(attackVelocity[0][53]==80);
        hatA |= active[0][54]; hatB |= active[0][59];
        if(active[0][57]){
            soft |= attackVelocity[0][57]<80;
            loud |= attackVelocity[0][57]>80;
        }
    }
    assert(hatA && hatB && soft && loud && !joins && !bends);
    rawTurn(2,3); assert(p.length==8);
    assert(panelEvent(61,OP1F_DOWN) && panelEvent(64,OP1F_DOWN));
    frameMs+=2010;
    assert(!std::strcmp(pressCaption(LoopPage,p),"Release both to lock"));
    assert(panelEvent(61,OP1F_UP) && panelEvent(64,OP1F_UP));
    assert(panelEvent(57,OP1F_DOWN) && panelEvent(54,OP1F_DOWN));
    assert(p.follow[0]==Locked && p.follow[1]==Locked);
    page("kit-locked");
    button(56); quiet();
    tab(4,true); rawTurn(1,1); assert(p.out[2].expression()==Tune);
    tab(4); button(54); rawTurn(1,99);
    assert(p.mod==FxOrange); rawTurn(1,-4); assert(p.mod==Stair);
    rawTurn(1,1); assert(p.mod==FxBlue);
    rawTurn(2,42); page("kit-send");
    button(54); assert(linkQuestion==8); button(54); page();
    assert(hasLink() && linked==256 && links==1);
    Op1fWaveBlock w{}; w.bytes=sizeof w; w.place=8; w.on=1;
    w.effect_count=4; w.effect_high[0]=100;
    kitKey(11,true);
    int moves=0;
    for(int j=0;j<8192;j++){
        kitPlay(); w.effect_values[0]=50; dice_wave(&w);
        moves+=w.effect_values[0]!=50;
    }
    assert(moves && tuned && !joins && !bends);
    kitKey(11,false); quiet();
    button(54); page(); assert(!linked && unlinks==1);
    // Save and recall using exactly the same number as the Synth preset.
    tab(2,true); page(); assert(!available);
    rawTurn(1,1); button(57); page("kit-saved");
    assert(message==Saved && available==1 && disk.count("drum1.bin"));
    auto kit = disk["drum1.bin"]; assert(kit.size()==896 && synth==disk["loop1.bin"]);
    rawTurn(1,-1); p.out[1].padB()=22;
    disk["drum1.bin"]=synth; button(57); page();
    assert(message==Invalid && p.out[1].padB()==22);
    disk["drum1.bin"]=kit; button(57); page();
    assert(pageId==LoopPage && message==Recalled && song().p.out[1].padB()==6);
    Song bad=song();
    bad.p.out[2].padB()=24; assert(!validSong(bad,true));
    bad=song(); bad.p.out[0].expression()=4; assert(!validSong(bad,true));
    bad=song(); bad.p.mod=SynthGrey; assert(!validSong(bad,true));
    bad=song(); bad.p.source=1; assert(!validSong(bad,true));
    bad=song(); bad.p.tuning.cents[1]=102; assert(!validSong(bad,true));
    bad=song(); bad.p.tuning.weight[3]=192; assert(!validSong(bad,true));
    // On-beat recall, release, repeated STOP, stale up, no RUN_ON.
    kitKey(3,true); kitPlay(3); tab(2,true); button(57); page();
    assert(job==Recall); kitPlay(100); assert(job==Idle);
    run_event(1,0); run_event(1,0); quiet();
    visible(0,1); expectKit=false; state.live=0;
    play();
    assert(!instrument && !latch && !top && song().p.transpose==7 && !checkedSlots);
    key(3,true); play();
    Op1fKey stale{32,OP1F_UP,1,3,56,0,0,0};
    key_event(&stale); run_event(1,0);
    assert(top && !instrument);
    key(3,false); quiet();
    tab(2,true); page(); assert(available==1);
    button(57); page(); assert(message==Recalled && song().p.transpose==7);
    visible(1,1); expectKit=true; state.live=15;
    run_event(1,1); page();
    assert(song().p.out[1].padB()==6 && song().p.out[2].expression()==Tune);
    // Force simultaneous and staggered hits of the same pad.
    Patch &d=song().p;
    for(auto &o:d.out){ o.pad=23; o.expression()=Fixed; }
    FrameEvents hit{7,{32,32,32},{70,80,90},{0,0,0}};
    int prev=starts[0]; drumSound(d,hit);
    assert(starts[0]==prev+1 && active[0][76] && attackVelocity[0][76]==70);
    hit.mask=4; drumSound(d,hit);
    assert(starts[0]==prev+2 && active[0][76] && attackVelocity[0][76]==90);
    silence(); quiet();
    for (int v=-6000; v<=6000; ++v) {
        for (int range=0; range<3; ++range) for (bool tune:{true,false}) {
            int span=tune?(range==0?2:range==1?5:7):(range==0?16:range==1?32:56);
            assert(drumDelta(v,range,tune)==(v<0?-1:1)*((ab(v)*span+3000)/6000));
        }
        for(int level=0;level<8;++level) {
            int ref=level, actual=level;
            int st=level ? 50+(level*100+7)/14 : 50;
            assert(quantize(v,d.tuning,st,actual,true)==quantize(v,d.tuning,st,ref) && actual==ref);
        }
        for(int st=0;st<=100;++st){
            int x=expressionValue(v,-v,st);
            assert(ab(x)<=6000 && (st!=50 || x==v));
        }
    }
    int ticks=0;
    for(int m=0;m<11;m++) for(int c=0;c<8;c++) for(int k=0;k<4;k++){
        d.model=m<6?m:(m-5)*tModes;
        d.xClock=c; d.mode=c%3; d.xRange=k%3; d.steps=33*k;
        d.mod=c<4?Velocity:PitchBias; d.depth=77; d.modSource=k;
        d.rate=8; d.range=2; d.follow[0]=d.follow[1]=Fresh;
        for(int i=0;i<3;i++){
            auto &r=d.out[i]; r.expression()=(i+k)%4;
            r.pad=(i+c)%24; r.padB()=(i+2)%24;
        }
        run_event(1,0); kitKey(0,true); kitPlay(1536); ticks+=1536;
        kitKey(0,false); quiet(); assert(validSong(song(),true));
    }
    // Move between all eight live kits and synth slots while the
    // assignment or link prompt is up. Never apply a late key to a new host.
    for (int i=0; i<8; ++i) {
        state.live=8+i;
        visible(1,1); run_event(1,1); page();
        assert(song().p.drums());
        tab(4,true); rawTurn(0,-3); rawTurn(1,4);
        button(56); kitTap(5); assert(assignPad && assignB);
        tab(4); assert(!assignPad);
        button(54); rawTurn(1,99); page();
        button(54); assert(linkQuestion==8+i);
        button(54); page(); assert(hasLink());
        Op1fKey midi{32,OP1F_DOWN,1,74,127,122,0,OP1F_FROM_MIDI};
        assert(key_event(&midi)); kitPlay(48);
        button(54); page(); assert(!linked);
        run_event(1,0); quiet();
        visible(0,1); state.live=i; expectKit=false; page();
        assert(!song().p.drums() && song().p.transpose==7 && !assignPad && !hasLink());
        midi.what=OP1F_UP; key_event(&midi);
        assert(!instrument && !top);
        key(5,true); play(60); key(5,false); quiet();
        run_event(0,0); expectKit=true;
    }
    visible(1,1);state.live=9; page();
    // Rejected first attack and a stop arriving inside the SDK note call.
    declineStart=true;
    kitKey(0,true); kitPlay(48); kitKey(0,false); quiet();
    interruptOnStart=[](){kitKey(1,false);};
    kitKey(1,true);kitPlay(96); quiet();
    assert(!interruptOnStart && !pendingOutput && !wasPlaying);
    assert(!joins && !bends && !extraStops);
    kitStreams();
    lateSynthStop();
    printf("Drum: 11 rhythms, 8 clocks, 4 X modes, %d stress ticks, live FX, pad collisions, locks, two banks, host changes and releases passed. No extras.\n",ticks);
}

// Compare the first pulse of a live recall to a second kit that has played
// uninterrupted from step 1. Neither the stored position nor a previous
// song's kick/snare density may shift the saved X choices.
static void drumSeekTests() {
    // Validate the exact loop remainder across every supported length.
    unsigned seed=1234;
    for(unsigned length=1;length<=16;++length) {
        for(unsigned i=0;i<8192;++i) {
            unsigned n=i<128?i:i<256?~0u-(i-128):advance(seed);
            assert(wrapPosition(n,length)==n%length);
        }
    }
    int checks = 0;
    for (int mode=0; mode<tModes+beatCount; ++mode)
    for (int length : {1, 5, 8, 13, 16})
    for (int bias : {12, 30, 48, 65, 93})
    for (int clock=0; clock<=3; ++clock) {
        Song model=song();
        Patch &p=model.p;
        p.model=mode<tModes ? mode : (mode-tModes+1)*tModes;
        p.tBias=bias; p.length=length; p.xClock=clock;
        p.mod=Velocity; p.depth=25; p.divider=11;
        p.follow[0]=p.follow[1]=Locked;
        model.eg.init(7711+mode+length);
        model.eg.restart(p,3,false);
        TickClock c{};
        FrameEvents e;
        for(int step=0;step<=133;++step) {
            if (step<18 || step==35 || step==71 || step==133) {
                Song incoming=model;
                // Deliberately give every saved cursor an unrelated offset.
                incoming.eg.t.index=7;
                incoming.eg.rhythm.drumStep=4;
                for(auto &x: incoming.eg.x) x.index=7;
                unsigned rng=incoming.eg.rng;
                cueDrum(incoming, step);
                assert(validSong(incoming,true) && incoming.eg.rng==rng);
                TickClock fresh{};
                FrameEvents f;
                incoming.eg.process(p,p.tuning,fresh,12000,100,0,f);
                model.eg.process(p,p.tuning,c,12000,100,0,e);
                assert(e.master && f.master);
                bool same=e.mask==f.mask && model.eg.t.index==incoming.eg.t.index;
                for(int i=0;i<3;++i) {
                    if (!clock || !i) same &= model.eg.x[i].index==incoming.eg.x[i].index;
                    if (e.mask & (1<<i)) same &= e.pitch[i]==f.pitch[i];
                }
                if(!same) {
                    fprintf(stderr,"recall mismatch mode %d, loop %d, bias %d, X clock %d, after %d pulses. Masks %d %d, X1 %d %d, X3 %d %d\n",
                            mode,length,bias,clock,step,e.mask,f.mask,model.eg.x[0].index,incoming.eg.x[0].index,
                            model.eg.x[2].index,incoming.eg.x[2].index);
                    assert(same);
                }
                ++checks;
            } else model.eg.process(p,p.tuning,c,12000,100,0,e);
            for(int k=1;k<48;++k) model.eg.process(p,p.tuning,c,12000,100,0,e);
        }
        // Time spent cueing is bounded even for a very long session.
        cueDrum(model, ~0u);
        assert(validSong(model,true));
    }
    printf("Drum recall matched continuous play at %d positions in 11 rhythms.\n",checks);
}

// A Drum transport starts with the first key, not each key in a chord.
// Use the physical knobs, the real file reader and the host note calls.
static void drumTransport() {
    state.live=8; state.room=0; visible(1,1); expectKit=true;
    page(); tab(2);
    drumSeekTests();
    auto &p=song().p;
    assert(p.drums() && p.model==tModes);
    rawTurn(0,1,true); rawTurn(1,1,true);
    assert(part==1 && slot==1 && !job && pageId==LoopPage);
    Route beforeShift = p.out[1];
    rawTurn(2,3,true); rawTurn(3,5,true);
    assert(p.out[1].pad==beforeShift.pad && p.out[1].padB()==beforeShift.padB() && !job);
    button(54,true);
    assert(pageId==RoutePage && part==1);
    button(56,true); kitTap(1); assert(p.out[1].pad==1 && !top);
    button(57,true); kitTap(6); assert(p.out[1].padB()==6 && !top);
    tab(2);
    p.length=8; p.follow[0]=p.follow[1]=Locked;
    p.mod=Velocity; p.modSource=0; p.depth=25; p.divider=11;
    // Backbeat. A fast re-press must work even with zero intervening ticks.
    for(int gap : {0,1,47,4800}) {
        int before=starts[0];
        kitKey(9,true); kitPlay();
        assert(starts[0]==before+2 && active[0][53] && active[0][54]);
        assert(song().eg.t.index==0 && song().eg.x[1].index==0);
        kitPlay(11); kitKey(10,true); kitKey(9,false); kitPlay(36);
        assert(starts[0]==before+2); // No retrigger during overlap.
        kitPlay(); assert(active[0][54] && !active[0][53] && !active[0][55]);
        kitKey(10,false); quiet(); if(gap) kitPlay(gap);
    }
    // Save Offbeat during step 1. Its saved next step is 2, not 4.
    p.model=2*tModes;
    kitKey(4,true); kitPlay(6); kitKey(4,false);
    tab(2,true); page(); assert(command==Select && pageId==MemoryPage && !job);
    rawTurn(1,1); button(57); page();
    assert(message==Saved && disk.count("drum2.bin"));
    tab(2); p.model=tModes;
    kitKey(0,true); kitPlay(10); button(56); kitKey(0,false);
    assert(latch && wasPlaying && !top);
    kitPlay(87); // Step 3, Backbeat snare and hat.
    assert(active[0][54] && active[0][55] && !active[0][53]);
    kitTap(9); // Hold must not restart the beat.
    int before=starts[0];
    int beforeLoad=patternReads;
    button(55,true);
    assert(command==Select && slot==1 && job==ReadPattern && patternReads==beforeLoad);
    page(); assert(job==Recall && patternReads==beforeLoad+1);
    kitPlay(47); assert(job==Recall && starts[0]==before);
    kitPlay();
    assert(job==Idle && latch && song().p.model==2*tModes && song().p.depth==25);
    assert(song().eg.rhythm.drumStep==4 && song().eg.t.index==3);
    assert(active[0][54] && active[0][55] && !active[0][53] && starts[0]==before+2);
    assert(song().eg.x[0].index==1 && song().eg.x[1].index==3 && song().eg.x[2].index==1);
    kitPlay(48);
    assert(active[0][53] && active[0][54] && !active[0][55]);
    tab(2); button(56); quiet();
    // A stopped load and a queued load followed by a stop both start at 1.
    for(int queued=0;queued<2;queued++) {
        if(queued) { kitKey(3,true); kitPlay(72); }
        button(55,true); page();
        if(queued) { assert(job==Recall); kitKey(3,false); }
        kitKey(2,true); kitPlay();
        assert(!job && song().eg.rhythm.drumStep==1 && active[0][53] && active[0][54]);
        kitKey(2,false); quiet();
    }
    // An interrupt during preparation moves from step 2 to 3. The next
    // frame must position the existing staged pattern for 4, never for 3.
    kitKey(2,true); kitPlay(96);
    pendingSong()=song(); job=ReadPattern;
    interruptBeforeMask=[](){ kitPlay(); };
    queuePattern(pendingSong(),ReadPattern);
    assert(job==PrepareDrum && drumPulses==3);
    int beforeRead=reads;
    page(); assert(job==Recall && reads==beforeRead);
    kitPlay(48);
    assert(job==Idle && song().eg.rhythm.drumStep==4 && active[0][55]);
    kitKey(2,false); quiet();
    assert(!joins && !bends);
    puts("Drum restart, legato, Hold, Shift, locked hits, Y and live step 3 to 4 passed.");
}

// The shortcuts change with the host. Follow the Synth Quick Start after
// returning from a kit, including the differences between Edit and Learn.
static void synthShortcuts() {
    run_event(1,0); expectKit=false; state.live=0; visible(0,1); page(); tab(2);
    Patch &p=song().p;
    assert(!instrument && !p.drums());
    int current=p.scale;
    rawTurn(0,-1,true); assert(p.scale==current-1);
    button(54,true); assert(pageId==ScalePage);
    button(54); assert(pageId==NotesPage);
    rawTurn(1,2,true);
    assert(slot==2 && !job && pageId==NotesPage);
    button(55,true); assert(pageId==MemoryPage && command==Select && job==ReadPattern);
    page(); assert(!job && message==Missing && song().p.scale==current-1);
    int beforeLoad=patternReads;
    button(55,true); assert(!job && message==Missing && patternReads==beforeLoad);
    tab(2); rawTurn(2,7,true); assert(p.transpose==7);
    button(56,true); assert(!p.transpose);
    key(7,true); tap(14,true); assert(p.transpose==7);
    key(7,false); button(56,true); assert(!p.transpose);
    rawTurn(3,1,true); button(57,true);
    assert(pageId==LearnPage && !draft.count);
    button(56); rawTurn(3,-1,true); button(57,true);
    assert(pageId==EditorPage && draft.count==p.tuning.count);
    button(56); quiet();
    puts("Synth Shift: Scale, Memory, Transpose, keyboard, Edit and Learn passed.");
}

// Reproduce the Cherry test with a saved Backbeat and an unsaved Offbeat.
// Compare the slow Y ramp against the same kit with no load on every tick.
static void fieldRecall(int divider) {
    state.live=8; state.room=0; expectKit=true; visible(1,1); page();
    Patch &p=song().p;
    p.rate=2; p.range=1; p.jitter=0; p.tBias=50; p.xClock=0;
    p.ySpread=70; p.yBias=50; p.ySteps=0; p.divider=divider;
    p.mod=Velocity; p.modSource=0; p.depth=50;
    p.out[0].expression()=Fixed; p.out[1].expression()=AltPad;
    p.out[1].padB()=6; p.out[2].expression()=Accent;
    assert(p.model==tModes && !slot);
    tab(2,true); page(); rawTurn(1,Store-command); button(57); page();
    assert(message==Saved && disk.count("drum1.bin"));
    const auto original=disk.at("drum1.bin");
    tab(1,true); button(54); assert(p.model==2*tModes);
    // Picking a different number never reads a pattern or changes the beat.
    int before=patternReads;
    rawTurn(1,1,true); page(nullptr,true);
    assert(slot==1 && !job && patternReads==before && p.model==2*tModes);
    rawTurn(1,-1,true); tab(2);
    Song ref=song(); ref.eg.restart(ref.p,3,false);
    TickClock clock{}; FrameEvents ev;
    kitKey(3,true); int changes=0, steps=0;
    // /8 is the original test. /2 starts a fresh sweep at step 3.
    // Compare through the end of the sweep. The next random target
    // belongs to the loaded song and can differ from the reference.
    const int sameTicks=(divider==6 ? 8 : 4)*192;
    for(int tick=0;tick<12*192;++tick) {
        ref.eg.process(ref.p,ref.p.tuning,clock,12000,100,0,ev);
        int previous=song().eg.volt[3].value;
        kitPlay();
        const auto &eg=song().eg;
        if(tick<sameTicks)
            assert(ref.eg.volt[3].value==eg.volt[3].value && ref.eg.remainingY==eg.remainingY);
        if(tick==4*192 && divider==10) assert(changes);
        if(steps>=4 && previous!=eg.volt[3].value) ++changes;
        if(!ev.master) continue;
        ++steps;
        assert(drumPulses==unsigned(steps));
        if(steps==1) {
            button(56); kitKey(3,false); page(); assert(latch && !top);
        }
        if(steps==3) {
            assert(active[0][53] && !active[0][55]);
            button(55,true); page(nullptr,true);
            assert(job==Recall && patternReads==before+1);
            button(55,true); page();
            assert(job==Recall && patternReads==before+1);
        }
        if(steps==4 || steps==5) {
            assert(latch && !job && song().p.model==tModes && song().p.depth==50);
            assert(eg.rhythm.drumStep==steps && (active[0][54]!=active[0][59]));
            assert(!active[0][55] && active[0][53]==(steps==5));
        }
    }
    assert(steps==12 && changes && pageId==LoopPage);
    tab(4); button(54); assert(pageId==SendPage && song().p.mod==Velocity);
    tab(2); button(56); quiet();
    // The shortcut must not confirm an overwrite or store any edits.
    tab(2,true); page(); rawTurn(1,Store-command); button(57);
    assert(confirm && !job); song().p.depth=3;
    button(55,true); page();
    assert(!confirm && !job && message==Recalled && song().p.depth==50);
    assert(disk.at("drum1.bin")==original && !joins);
    printf("Cherry: Shift + ochre after 3, hat alone on 4, kick and hat on 5, /%d Y matched %d ticks.\n", divisions[divider], sameTicks);
}

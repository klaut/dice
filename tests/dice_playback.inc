// Simulate storing and loading with no spare slots. Compare the Field
// clock to a second sequencer which never changes memories.
static void loadDuringPlay(const Song &s) {
    assert(!job && wasPlaying);
    pendingSong()=s;
    job=ReadPattern;
    queuePattern(pendingSong(),ReadPattern);
    assert(job==Recall);
}
static void switchTiming(bool drum) {
    state.room=0; state.live=drum?8:0; expectKit=drum;
    visible(drum,1); run_event(drum,1); page();
    Song initial=song();
    int misses=0, yMisses=0, switches=0, firstGap=0;
    for(int range : {1,23,24,26,33,36,37,38,9})
    for(int free : {0,1})
    for(int source=0;source<(drum?1:2);++source) {
        run_event(drum,0); song()=initial;
        Patch &p=song().p;
        p.rate=6; p.freeRate=free; p.freeBpm=137; p.range=range;
        p.jitter=0; p.model=tModes; p.source=source;
        p.mod=drum?Velocity:CurrentPitch; p.depth=55;
        p.ySteps=0; p.divider=6; p.follow[0]=p.follow[1]=Locked;
        if(!drum) for(int i=0;i<3;++i) {
            p.out[i].sound=Current; p.out[i].octave=i-1; p.out[i].level=80;
        }
        Song memory=song();
        memory.p.model=2*tModes;
        Song reference=song(); reference.eg.restart(reference.p,3,false);
        TickClock clock{};
        FrameEvents e;
        if(drum) kitKey(7,true); else for(int n:{7,11,14}) key(n,true);
        int count=0, errors=0;
        for(int i=0;count<27 && i<30000;++i) {
            const bool edge=song().eg.first || song().eg.phase>=unity;
            reference.eg.process(reference.p,reference.p.tuning,clock,12000,100,0,e);
            if(drum) kitPlay(); else play();
            if(bool(e.master)!=edge) {
                if (!firstGap) firstGap=i;
                ++errors;
            }
            if(edge) {
                ++count;
                assert(count==1 || job==Idle);
                if(drum && count<=8 && (reference.eg.volt[3].value!=song().eg.volt[3].value ||
                    reference.eg.remainingY!=song().eg.remainingY)) ++yMisses;
                if(count<27) {
                    memory.p.model=(count&1)?2*tModes:tModes;
                    loadDuringPlay(memory); ++switches;
                }
            }
        }
        assert(count==27 && !job);
        misses+=errors>0;
        if(drum) kitKey(7,false); else for(int n:{7,11,14}) key(n,false);
        quiet(); assert(!wasPlaying && !joins && !writingOutput);
    }
    if(misses || yMisses)
        fprintf(stderr,"%d clocks drifted, first divergence tick %d, %d early Y changes.\n",
                misses,firstGap,yMisses);
    assert(!misses && !yMisses);
    printf("%s: %d live recalls stayed in time with uninterrupted playback.\n",drum?"Drum":"Synth",switches);
}

// Load real files into a held chord or kit, including while the read
// temporarily reports busy. Check the host notes and the linked FX callback.
static void liveFileChanges(bool drum) {
    run_event(drum,0);
    state.live=drum?8:0; visible(drum,1); page();
    Song base=song();
    int moves=0, yMoves=0, loads=0;
    for (int generator=0;generator<tModes+beatCount;++generator)
    for (int clock=0;clock<8;++clock)
    for (int fx=0;fx<2;++fx) {
        run_event(drum,0); song()=base;
        auto &p=song().p;
        song().eg.init(1453+clock*31+generator);
        p.rate=6; p.range=1; p.freeRate=0; p.jitter=0;
        p.source=!drum && ((generator+clock)&1);
        p.model=generator<tModes?generator:(generator-tModes+1)*tModes;
        p.mod=fx?FxGrey:(drum?Velocity:CurrentPitch);
        p.modSource=0; p.depth=60; p.divider=11; p.ySteps=(clock&1)?0:72;
        p.xClock=clock; p.width=100; p.tBias=50; p.xBias=50;
        p.follow[0]=Locked;
        p.follow[1]=p.source?Fresh:Locked;
        for(int i=0;i<3;++i) {
            p.out[i].level=80;
            if(drum) p.out[i].expression()=i==0?Fixed:i==1?AltPad:Accent;
            else {p.out[i].sound=Current; p.out[i].octave=generator&1?i-1:0;}
        }
        auto keys=[drum](bool down) {
            if (drum) kitKey(3,down);
            else for(int n:{9,13,16}) key(n,down);
        };
        auto advanceHost=[drum](int count) { if(drum) kitPlay(count); else play(count); };
        tab(2); keys(true); button(56); keys(false);
        assert(latch && !top);
        advanceHost(71);
        tab(2,true); page();
        rawTurn(1,Store-command); button(57);
        if(confirm) button(57);
        page();
        assert(!job && message==Saved);
        int oldModel=p.model;
        p.model=oldModel==tModes?2*tModes:tModes;
        p.depth=12;
        int readsBefore=patternReads;
        button(55,true);
        assert(command==Select && job==ReadPattern && patternReads==readsBefore);
        busy=true; page(); busy=false;
        assert(job==ReadPattern && wasPlaying);
        advanceHost(49); page();
        assert(job==Recall);
        if (clock==1) {
            button(54); assert(!job && song().p.depth==12);
            button(55,true); page();
            assert(job==Recall);
        }
        advanceHost(24); assert(job==Recall && song().p.depth==12);
        advanceHost(1); assert(!job && message==Recalled && latch && wasPlaying);
        assert(song().p.depth==60 && song().p.model==oldModel);
        ++loads;
        Op1fWaveBlock wave{}; wave.bytes=sizeof(wave); wave.place=state.live;
        wave.on=1; wave.effect_count=4; wave.effect_high[2]=100;
        for(int j=0;j<384;++j) {
            int y=song().eg.volt[3].value;
            advanceHost(1);
            if (y!=song().eg.volt[3].value) ++yMoves;
            wave.effect_values[2]=50;
            dice_wave(&wave);
            assert(wave.effect_values[2]>=0 && wave.effect_values[2]<=100);
            if(wave.effect_values[2]!=50) { assert(fx); ++moves; }
            if(song().p.source)
                for(const auto &v:voices) if(v.left) {
                    int note=(v.note-60+120)%12;
                    assert(note==2 || note==6 || note==9);
                }
        }
        tab(2); button(56); quiet();
        wave.effect_values[2]=50; dice_wave(&wave);
        assert(wave.effect_values[2]==50 && !wasPlaying && !writingOutput && !pendingOutput);
        assert(!joins && !joined && validSong(song(),drum));
    }
    assert(moves && yMoves && loads==176);
    printf("%s: %d live file loads under Hold, %d Y changes, %d FX movements, all notes released.\n",
           drum?"Drum":"Synth",loads,yMoves,moves);
}

// The detailed event dump always uses the full clock arithmetic. Compare
// the lean live callback against it, including after edits and jump resets.
static void comparePlaybackPaths(bool drum) {
    int ticks=0;
    for(int m=0;m<tModes+beatCount;++m)
    for(int xClock=0;xClock<8;++xClock) {
        Patch p=song().p;
        p.source=!drum && (xClock&1);
        p.model=m<tModes?m:(m-tModes+1)*tModes;
        p.rate=8; p.range=2; p.freeRate=0; p.xClock=xClock;
        p.jitter=0; p.depth=45; p.divider=11;
        p.mod=drum?Velocity:CurrentPitch;
        Engine full{}; full.init(m*77+xClock+19);
        Engine live=full;
        TickClock c{}, d{};
        for(int j=0;j<4096;++j) {
            if(j==70) p.tBias=30;
            if(j==158) p.tBias=50;
            if(j==306) p.jitter=88;
            if(j==403) p.jitter=0;
            if(j>=512 && !(j&127)) {
                p.xClock=(p.xClock+1)&7;
                p.range=(j>>7)%rangeCount;
                p.freeRate=(j>>8)&1;
                p.mod=(j&512)?Rate:Timing;
                p.ySteps=(j>>5)%101;
            }
            if(j%313==0) { full.restart(p,3,false); live.restart(p,3,false); }
            int tempo=12000+71*(j>>8);
            FrameEvents a{}, b{};
            full.process<true>(p,p.tuning,c,tempo,90,100,a);
            live.process<false>(p,p.tuning,d,tempo,90,100,b);
            assert(!std::memcmp(&live,&full,sizeof(live)) && !std::memcmp(&c,&d,sizeof(c)));
            assert(a.master==b.master && a.mask==b.mask);
            for(int i=0;i<3;++i) {
                if (!drum || a.mask) assert(a.pitch[i]==b.pitch[i]);
                if(a.mask&(1<<i)) assert(a.velocity[i]==b.velocity[i] && a.gate[i]==b.gate[i]);
            }
            ++ticks;
        }
    }
    printf("%s: %d ticks matched full clock, note, expression and Y processing.\n",drum?"Drum":"Synth",ticks);
}

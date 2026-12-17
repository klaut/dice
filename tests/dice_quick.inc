// Use physical panel events and the frame's file callbacks. The two banks use
// different data even at the same slot number. No kit or synth audio is mocked
// here, only the host note queues, disk and clock.
static void quickRecall(bool drum) {
    state.live=drum?8:0; state.room=1; expectKit=drum;
    visible(drum,1); run_event(drum,1); page(); tab(2);
    auto advanceTime=[drum](int n){if(drum) kitPlay(n); else play(n);};
    auto &p=song().p;
    if(drum) {
        tab(3,true); button(55);
        assert(!p.sharedSteps && pageId==InputPage);
        Song invalid=song(); invalid.p.sharedSteps=1; assert(!validSong(invalid,true));
        tab(2);
    }
    p.rate=6; p.model=drum?tModes:4; p.width=100; p.tBias=50;
    p.source=!drum; p.mod=drum?Velocity:CurrentPitch;
    p.depth=50; p.modSource=0; p.divider=10; p.ySteps=0; p.ySpread=70;
    for (int i=0;i<3;++i) {
        p.out[i].level=80;
        if (!drum) {p.out[i].sound=Current;p.out[i].octave=i-1;}
    }
    auto saveSlot=[](int n) {
        tab(2,true); page(); rawTurn(0,n-slot); page();
        rawTurn(1,Store-command); button(57); page(); assert(message==Saved);
        tab(2);
    };
    saveSlot(0);
    p.depth=25; saveSlot(1);
    const auto originals=disk;
    p.depth=10;
    if(drum) kitKey(4,true); else for(int k:{9,13,16}) key(k,true);
    button(56);
    if(drum) kitKey(4,false); else for(int k:{9,13,16}) key(k,false);
    advanceTime(70); assert(latch && !top && wasPlaying);
    // Cancel a busy read with the clock stopped. It must not finish later.
    rawTurn(1,-1,true); button(55,true); busy=true; page(); busy=false;
    assert(job==ReadPattern);
    button(54); assert(!job && message==Cancelled && pageId==LoopPage);
    page(); advanceTime(48);
    assert(latch && wasPlaying && song().p.depth==10);
    // A different memory is selected while the first disk read is in flight.
    // The returning data must not complete the newer request.
    button(55,true);
    onPatternRead=[](){button(54);rawTurn(1,1,true);button(55,true);};
    page(); assert(job==ReadPattern && slot==1);
    page(); assert(job==Recall);
    advanceTime(48); assert(!job && song().p.depth==25 && latch);
    // A damaged or missing file must leave Y and the running song alone.
    auto &file=disk.at(patternName(1)); file[10]^=1;
    button(55,true); page(); assert(message==Invalid && !job && latch);
    file[10]^=1;
    rawTurn(1,6,true); button(55,true); page();
    assert(!job && message==Missing && song().p.depth==25 && wasPlaying);
    tab(2); rawTurn(1,-7,true);
    int movements=0;
    for (int n=0;n<64;++n) {
        if (n) rawTurn(1,(n&1)?1:-1,true);
        // Alternate quick loads from both T2 views while Y and Hold run.
        bool fromRoll = n & 1;
        if(rollOpen!=fromRoll) tab(2);
        assert(pageId==LoopPage && rollOpen==fromRoll);
        int target=n&1, before=patternReads;
        button(55,true); page(nullptr,true);
        assert(job==Recall && slot==target && patternReads==before+1);
        // Two presses ahead of a very slow edge can't enqueue a second load.
        button(55,true); page();
        assert(job==Recall && patternReads==before+1);
        for(int i=0;i<60;++i) {
            auto y=song().eg.volt[3].value; advanceTime(1);
            movements+=y!=song().eg.volt[3].value;
        }
        assert(!job && latch && !top && wasPlaying && song().p.depth==(target?25:50));
        assert(rollOpen==fromRoll);
        page();
        assert(roll.read==trace.time && roll.count==(trace.time+5)/6);
        if (!drum) assert(keyPool.count==3);
        assert(!joins && !joined && disk==originals);
    }
    assert(movements && (drum || bends));
    // A tape start or rewind can coincide with the queued change.
    // The jump wins over the old phase without clearing a held chord.
    rawTurn(1,-1,true); button(55,true); page(); assert(job==Recall);
    Op1fTick jump{32,unsigned(drum),0,0,12000,5208,0,1};
    tick(&jump);
    assert(!job && latch && wasPlaying && song().p.depth==50 && !joins);
    if(drum) {
        assert(drumPulses==1 && active[0][53] && active[0][54]);
        // If a tick crosses the cue while the display is preparing it,
        // cancellation must also work in the short retry window.
        advanceTime(47);
        pendingSong()=song(); job=ReadPattern; screen(MemoryPage);
        interruptBeforeMask=[](){kitPlay();};
        queuePattern(pendingSong(),ReadPattern); assert(job==PrepareDrum);
        button(54); page(); assert(!job && message==Cancelled && latch);
    } else {
        assert(keyPool.count==3);
        // Recreate a part on Synth 5, followed by a return to Current on
        // all three parts. No further note calls may reach the extra slot.
        song().p.out[1].sound=Synth1+4;
        page(); advanceTime(48);
        assert(joins==1 && starts[5]>0);
        button(55,true); page(); advanceTime(48);
        int attacks=starts[5];
        assert(!job && latch && wasPlaying && song().p.out[1].sound==Current);
        advanceTime(384);
        assert(starts[5]==attacks && starts[5]==ends[5]);
    }
    tab(2); button(56); quiet();
    assert(!latch && !wasPlaying && disk==originals);
    // Change instruments before a read returns. A file from the
    // abandoned request must never overwrite either host's live pattern.
    button(55,true);
    onPatternRead=[](){
        unsigned next=!instrument;
        run_event(instrument,0); state.live=next?8:0; visible(next,1); run_event(next,1);
    };
    page(); assert(instrument!=unsigned(drum) && !job && song().p.drums()!=drum);
    run_event(!drum,0); state.live=drum?8:0; visible(drum,1); run_event(drum,1);
    assert(!job && song().p.depth==50 && song().p.drums()==drum && disk==originals);
    quiet();
    printf("%s: busy and interrupted reads, bad and empty files, 64 held changes with Y, tape jump, bank switch, clean stop%s.\n",
           drum?"Drum":"Synth",drum?"":", slot 5 released");
}

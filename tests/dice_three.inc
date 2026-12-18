// Three simultaneous C4s go to different slots. Observe the actual host
// attacks, even when the last attack of the tick has the same pitch.
static void threeY() {
    state.live=5; state.room=1; page(); tab(2);
    auto &p=song().p;
    p.model=4; p.tBias=50; p.rate=6; p.source=1; p.xClock=2;
    p.ySteps=50; p.ySpread=80; p.depth=34; p.mod=Velocity; p.divider=10;
    p.out[0]={Current,0,0,89};
    p.out[1]={Synth1+7,0,1,56};
    p.out[2]={Synth1,0,2,74};
    auto save=[](int n) {
        tab(2,true); page(); rawTurn(0,n-slot); page();
        rawTurn(1,Store-command); button(57); page(); assert(message==Saved);
        tab(2);
    };
    save(0);
    p.out[0].sound=Synth1+5; // Named alias of the live slot.
    p.out[1].sound=Synth1;
    p.out[2].sound=Synth1+7;
    save(1);
    key(7,true); button(56); key(7,false);
    bool varied=false;
    for(int pulse=0;pulse<64;++pulse) {
        bool swap=pulse && pulse%16==0;
        if(swap) {
            rawTurn(1,1-2*slot,true); button(55,true); page();
            assert(job==Recall);
        }
        std::memset(attackVelocity,0,sizeof attackVelocity);
        // Synth recalls the saved Y phase. Its very first attack already
        // belongs to the incoming patch.
        const auto &next=swap?pendingSong():song();
        int offset=next.eg.modulation(next.p);
        play(1,false,10000);
        assert(latch && wasPlaying && !job);
        assert(song().p.out[1].sound==(slot==1?Synth1:Synth1+7));
        assert(attackVelocity[0][60]==mi::limit(89+offset,1,127));
        assert(attackVelocity[slot==1?1:8][60]==mi::limit(56+offset,1,127));
        assert(attackVelocity[slot==1?8:1][60]==mi::limit(74+offset,1,127));
        varied |= offset!=0;
        play(47,false,10000);
    }
    assert(varied && starts[0]==64 && starts[1]==64 && starts[8]==64);
    song().p.mod=CurrentPitch; song().p.ySteps=0;
    int before=bends;
    play(48*32,false,10000);
    assert(bends>before);
    song().p.mod=SynthGrey;
    bool linked=false;
    for(int i=0;i<32;++i) {
        play(48,false,10000);
        for(int place:{5,0,7}) {
            Op1fWaveBlock w{};
            w.place=place; w.bytes=sizeof w; w.engine_count=8;
            w.engine_values[2]=50; w.engine_high[2]=100;
            dice_wave(&w);
            if(place==5) linked |= w.engine_values[2]!=50;
            else assert(w.engine_values[2]==50);
        }
    }
    assert(linked && starts[0]==128 && starts[1]==128 && starts[8]==128);
    state.room=0;
    play(48,false,10000);
    assert(starts[0]==129 && starts[1]==128 && starts[8]==128);
    state.room=1;
    play(48,false,10000);
    assert(starts[0]==130 && starts[1]==129 && starts[8]==129);
    tab(2); button(56); quiet();
    std::puts("Three synths on C4: independent velocities, Y, live recall, HOLD and recovery passed");
}

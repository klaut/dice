// These are physical encoder indices, no translation through the v10 helpers.
// Follow the illustrated first loop from a fresh pattern with only the live slot.
static void firstLoop() {
    state.room = 0;
    page();
    // The default is already Loop. A second T2 press would show Roll.
    assert(pageId == LoopPage && !rollOpen);
    key(7, true);
    play(768);
    assert(starts[0] > 0 && !latch);
    button(56);
    key(7, false);
    int before = starts[0];
    play(768);
    assert(latch && !top && wasPlaying && starts[0] > before);
    assert(pageId == LoopPage && !rollOpen);
    page("first-hold");
    tab(3);
    rawTurn(3, -2);
    rawTurn(2, 25);
    play(384);
    page("first-melody");
    tab(1);
    rawTurn(0, 2);
    rawTurn(1, -25);
    play(768);
    page("first-rhythm");
    tab(2);
    rawTurn(2, -1);
    button(54);
    play(768);
    assert(song().p.follow[0] == Follow && song().p.follow[1] == Fresh);
    page("first-beat");
    button(57);
    play(768);
    page("first-repeat");
    auto checkSettings = [] {
        const auto &p = song().p;
        assert(p.rate == 6 && !p.model && p.tBias == 25 && p.xRange == 0 && p.steps == 75);
        assert(p.length == 4 && p.deja == 50 && p.follow[0] == Follow && p.follow[1] == Follow);
        assert(p.out[0].sound == Current && !p.out[1].sound && !p.out[2].sound);
    };
    checkSettings();
    button(56);
    play(96);
    assert(!latch && !wasPlaying);
    quiet();
    tab(2, true);
    page();
    page("first-empty");
    button(55);
    page("first-save");
    assert(command == Store && !(available & 1));
    button(57);
    page("first-saved");
    assert(savedPattern() && available == 1);
    tab(2);
    assert(!savedPattern() && pageId == LoopPage);
    rawTurn(2, 1);
    assert(song().p.length != 4);
    tab(2, true);
    page("first-check");
    assert(command == Store && slot == 0 && available == 1 && job == Idle);
    rawTurn(1, -1);
    page("first-load");
    button(57);
    page("first-loaded");
    assert(message == Recalled);
    checkSettings();
    before = starts[0];
    key(7, true);
    play(768);
    key(7, false);
    assert(starts[0] > before && !latch && !joins && !links);
    quiet();
    // A failed write may never look like a successful save. Try all eight
    // numbers and make sure a stray click cannot replace the file.
    tab(2, true);
    rawTurn(1, Store - command);
    for (int i = 0; i < 8; ++i) {
        rawTurn(0, i - slot);
        assert(!savedPattern());
        page();
        button(57);
        if (i == 0) {
            assert(confirm);
            button(57);
        }
        failWrite = true;
        auto prior = disk;
        page();
        assert(!job && !confirm && !savedPattern() && message == WriteError && disk == prior);
        failWrite = false;
        button(57);
        if (i == 0) {
            assert(confirm && !job && disk == prior);
            button(57);
        }
        page();
        assert(savedPattern() && slot == i && !confirm && !job);
        if (i == 2)
            page("saved-three");
        prior = disk;
        play(96);
        page();
        button(57);
        assert(!savedPattern() && !confirm && !job && disk == prior);
    }
    assert(available == 255);
    puts("First loop: Hold, melody, rhythm, repeat, stop, save and recall on one sound passed.");
}

static void checkKeys() {
    page();
    auto &p = song().p;
    auto midi = [](int n, bool on) {
        Op1fKey e{32, on ? OP1F_DOWN : OP1F_UP, 0, n - 53, unsigned(n),
                  on ? 100u : 0u, 0, OP1F_FROM_MIDI};
        assert(key_event(&e));
    };
    // Verify the guide's example with the stock Main-only routing, including
    // repeated or simultaneous keyboard and MIDI events at the same pitch.
    tab(3, true);
    rawTurn(0, 1);
    assert(p.source && p.steps == 50 && p.xBias == 50 && p.follow[1] == Fresh);
    auto listen = [](int steps, unsigned expected) {
        unsigned heard = 0;
        for (int i = 0; i < steps; ++i) {
            int before = starts[0];
            play(96);
            if (starts[0] != before) {
                assert(last[0] >= 60 && last[0] < 72);
                heard |= 1u << (last[0] - 60);
            }
        }
        assert(heard == expected && !joins);
    };
    key(7, true);
    listen(32, pcs(0));
    key(11, true);
    key(14, true);
    midi(64, true);
    midi(64, true);
    assert(keyPool.count == 3);
    page("keys-input");
    listen(128, pcs(0,4,7));
    key(11, false);
    listen(128, pcs(0,4,7));
    midi(64, false);
    listen(96, pcs(0,7));
    key(11, true);
    tab(2);
    button(56);
    key(7, false);
    key(14, false);
    key(11, false);
    assert(latch && !top && !keyPool.held && keyPool.count == 3);
    tab(3, true);
    page("keys-hold");
    listen(128, pcs(0,4,7));
    midi(62, true);
    midi(65, true);
    midi(65, false);
    midi(62, false);
    listen(96, pcs(2,5));
    tab(2);
    button(56);
    assert(!keyPool.count && !wasPlaying);
    quiet();

    // A repeat stores the chosen notes, not indices into the current chord.
    tab(1);
    rawTurn(3, 4);
    assert(p.model == 4 && p.tBias == 50);
    tab(2);
    key(7, true);
    key(11, true);
    key(14, true);
    int loop[5];
    for (auto &n : loop) {
        play(96);
        n = last[0];
        assert(n == 60 || n == 64 || n == 67);
    }
    button(57);
    assert(p.follow[1] == Follow && p.deja == 50);
    key(9, true);
    for (int k : {7,11,14}) key(k, false);
    for (int i=0; i<30; ++i) {
        play(96);
        assert(last[0] == loop[i%5]);
    }
    button(57);
    listen(16, pcs(2));
    key(9, false);
    quiet();

    // A shared X clock takes one pick. Together passes that same pitch
    // down the line one step at a time, even when the input is a chord.
    tab(3, true);
    rawTurn(2, 2);
    assert(p.xClock == 2 && p.mode == 0);
    for (int k : {7, 11, 14}) key(k, true);
    int previous = 0, older = 0;
    for (int i = 0; i < 64; ++i) {
        play(96);
        const auto &v = song().eg.volt;
        assert(v[0].value == 0 || v[0].value == 400 || v[0].value == 700);
        if (i) assert(v[1].value == previous);
        if (i > 1) assert(v[2].value == older);
        older = previous;
        previous = v[0].value;
    }
    for (int k : {7, 11, 14}) key(k, false);
    rawTurn(2, -2);
    quiet();

    // Scale selection is independent of Keys. No Custom yet, so continuing
    // clockwise in Marbles must leave the scale unchanged.
    rawTurn(0,-1);
    tab(3);
    button(54);
    assert(pageId == ScalePage && !p.source && !used);
    rawTurn(1,-1);
    assert(!p.scale);
    rawTurn(0,2);
    rawTurn(1,-1);
    assert(p.scale == 2);
    rawTurn(1,1);
    rawTurn(1,1);
    assert(p.scale == factoryCount);
    rawTurn(3,1);
    page("keys-scale");
    button(57);
    assert(pageId == LearnPage);
    for (int k : {7,10,14,17,7,14,7,7}) tap(k);
    assert(!keyPool.count && draft.count == 4 && learned == 8);
    page("keys-learn");
    button(57);
    page();
    assert(pageId == NotesPage && p.scale == builtins && used == 1);
    button(54);
    rawTurn(1,-1);
    assert(p.scale == factoryCount);
    rawTurn(1,1);
    assert(p.scale == builtins);
    page("keys-custom");
    button(54);
    assert(pageId == NotesPage);
    auto allowed = [](const Tuning &t, int steps) {
        unsigned mask = 0;
        int level = 0;
        for (int k=0; k<12; ++k)
            mask |= 1u << (((quantize(k*100,t,steps,level) + 1200)/100)%12);
        return mask;
    };
    assert(allowed(p.tuning,65)==pcs(0,3,7,10) && allowed(p.tuning,100)==pcs(0));
    assert(allowed(originals[0],75)==scales[2].mask && allowed(originals[0],100)==pcs(0));
    assert(allowed(originals[2],75)==pcs(0,2,5,7,9));

    // Cover all MIDI notes, duplicate sources, arbitrary release order and
    // a stop with unreleased keys. No traversal of the key list on a tick.
    tab(3,true);
    rawTurn(0,1);
    for (int n=0; n<128; ++n) midi(n,true);
    for (int i=0; i<24; ++i) key(i,true);
    assert(keyPool.count==128);
    for (int i=0; i<128; ++i) midi((i*37)&127,false);
    assert(keyPool.count==24);
    for (int i=0; i<24; ++i) key(i,false);
    assert(!keyPool.count);
    midi(127,true);
    play(96);
    assert(last[0]==127 && validSong(song()));
    run_event(0,0);
    assert(!keyPool.count && !keyPool.held && !top);
    quiet();
    puts("Keys: chords, MIDI, Hold, loop, release, scale groups and Learn passed.");
}

static void checkPanel() {
    state.live = 0;
    state.room = 0;
    page();
    auto &p = song().p;
    assert(p.tBias == 50 && p.jitter == 0 && p.rate == 4 && p.freeBpm == 120 && !p.model);
    assert(p.deja == 50 && p.length == 5 && p.follow[0] == Fresh && p.follow[1] == Fresh);
    assert(p.spread == 50 && p.xBias == 50 && p.steps == 50 && p.xRange == 2 &&
           p.scale == factoryCount);
    assert(p.divider == 6 && p.yBias == 50 && p.ySpread == 50 && !p.ySteps && !p.depth);
    page("default-loop");
    tab(3);
    page("default-melody");
    tab(4);
    page("default-motion");
    tab(1);
    page("default-rhythm");
    page("default-shift", true);
    auto hold = [](unsigned k, bool down) {
        Op1fInput e{40, down ? OP1F_DOWN : OP1F_UP, 61 + k, 0, 7, 0, 0, 1};
        assert(knob(&e));
    };
    tab(1);
    int old = p.tBias;
    rawTurn(1, 7);
    rawTurn(2, 17);
    assert(p.tBias == old + 7 && p.jitter == 17 && pickerKnob < 0);
    int width = p.width, variation = p.variation;
    hold(3, true);
    rawTurn(1, -10);
    rawTurn(2, 8);
    page("panel-gates");
    hold(3, false);
    assert(!p.model && p.width == width - 10 && p.variation == variation + 8);
    assert(p.tBias == old + 7 && p.jitter == 17 && !modeHeld);
    button(57);
    assert(p.model == 1);
    button(57, false, 2001);
    assert(p.model == 4);
    button(57);
    assert(p.model == 1);
    rawTurn(3, -1);
    assert(!p.model && pickerKnob < 0);
    page("panel-rhythm");
    hold(3, true);
    tab(2);
    hold(3, false);
    assert(!modeHeld && !p.model && !preview);
    button(54);
    assert(p.follow[0] == Follow && p.follow[1] == Fresh);
    button(57, false, 2001);
    assert(p.follow[0] == Follow && p.follow[1] == Locked);
    button(57);
    assert(p.follow[1] == Follow);
    button(55);
    rawTurn(2, -1);
    assert(p.deja == 50 && p.length == 4);
    button(56);
    assert(latch);
    button(56);
    assert(!latch);
    tab(3);
    auto bias = p.xBias, step = p.steps, range = p.xRange;
    rawTurn(1, -7);
    rawTurn(2, -15);
    button(57);
    assert(p.xBias == bias - 7 && p.steps == step - 15 && p.xRange == (range + 1) % 3);
    assert(!pickerFrames);
    page("panel-melody");
    tab(4);
    bias = p.yBias;
    step = p.ySteps;
    rawTurn(1, 4);
    rawTurn(2, 10);
    assert(p.yBias == bias + 4 && p.ySteps == step + 10 && !pickerFrames);
    p.mod = SynthGrey;
    p.depth = 35;
    page("panel-motion");
    button(54);
    assert(pickerKnob == 1 && pageId == SendPage && !hasLink() && !linkJob);
    page("picker-y");
    assert(!linked && !linkJob);
    // A cancelled Share leaves every route and note intact.
    tab(4, true);
    Patch before = p;
    button(56);
    assert(confirm);
    page("panel-share");
    tab(4);
    assert(!confirm && !std::memcmp(&before, &p, sizeof(p)));
    tab(4, true);
    button(56);
    button(56);
    for (int i = 0; i < 3; i++) {
        assert(p.out[i].sound == Current);
        before.out[i].sound = Current;
    }
    assert(!std::memcmp(&before, &p, sizeof(p)) && !joined && !joins);
    page("panel-shared");
    // A fresh cold setup. Play the real four-beat pattern on one synth,
    // with no host capacity for extra slots. An explicit live slot aliases
    // the same instrument as Current, even if the keyboard slot changes.
    makeTrio(song());
    for (auto &r : p.out)
        r.sound = Current;
    for (int slotIndex = 0; slotIndex < 8; ++slotIndex) {
        state.live = slotIndex;
        p.out[1].sound = Synth1 + slotIndex;
        page();
        assert(!joined && !joins && destinationFor(1, p) == Current);
        int prior = starts[0];
        key(7, true);
        play(384, true);
        key(7, false);
        quiet();
        assert(starts[0] - prior == 12 && !joins && !linked);
        for (int i = 1; i < 17; i++)
            assert(!starts[i]);
        p.out[1].sound = Current;
    }
    tab(2);
    key(7, true);
    play(96);
    page("panel-loop");
    page("panel-shift", true);
    key(7, false);
    quiet();
    // All three hit the same pitch. Do not retrigger over a held unison
    // or send two note-offs. No background slot or extra host memory needed.
    for (auto &o : p.out)
        o.octave = 0;
    p.spread = 0;
    p.xBias = 50;
    p.mode = 0;
    int prior = starts[0];
    key(7, true);
    play(1, true);
    key(7, false);
    quiet();
    assert(starts[0] == prior + 1 && !joins);
    puts("Panel: physical t, Loop, X, Y, held Mode, chooser, Share, 8 live slots, 96 attacks and "
         "same-note release passed. No extra joins.");
}

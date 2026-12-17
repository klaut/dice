// The one-synth listening card, using physical controls from a cold start.
static void sharedCard() {
    page();
    const auto &p = song().p;
    auto chord = [](bool down) {
        for (int k : {9, 13, 16}) key(k, down);
    };
    state.room = 0;
    tab(4, true);
    button(56);
    button(56);
    rawTurn(0, 1);
    rawTurn(2, -1);
    assert(p.out[1].octave == -1 && p.out[2].octave == 1);
    tab(1);
    rawTurn(3, 4);
    tab(2);
    rawTurn(3, -2);
    tab(3);
    assert(p.steps == 50 && p.xBias == 50);
    tab(3, true);
    rawTurn(0, 1);
    chord(true);
    play(384);
    key(13, false);
    for (int beat = 0; beat < 8; ++beat) {
        play();
        for (int i = 0; i < 3; ++i) {
            int n = voices[i].note - p.out[i].octave * 12;
            assert(voices[i].left && (n == 62 || n == 69));
        }
        play(95);
    }
    key(9, false);
    key(16, false);
    quiet();
    tab(4);
    rawTurn(0, 20);
    rawTurn(3, 5);
    button(54);
    rawTurn(1, CurrentPitch - Velocity);
    rawTurn(2, 50);
    assert(!p.modSource && p.mod == CurrentPitch && p.depth == 50 && p.divider == 11);
    int priorBends = bends;
    chord(true);
    play(416);
    assert(bends > priorBends && !joins);
    page("keys-bend");
    button(56);
    for (const auto &v : voices)
        assert(v.left && !v.bend);
    rawTurn(2, 50);
    tab(2);
    button(56);
    chord(false);
    play(384);
    assert(latch && keyPool.count == 3 && !top);
    page("keys-loop");
    for (int k : {7, 11, 14}) key(k, true);
    for (int k : {11, 14, 7}) key(k, false);
    play(384);
    for (int i = 0; i < 3; ++i) {
        int n = voices[i].note - p.out[i].octave * 12;
        assert(voices[i].left && (n == 60 || n == 64 || n == 67));
    }
    button(56);
    quiet();
    assert(!latch && !wasPlaying && !joins);
    // Step 8. Seven is Beat 5, Ratios is Mode 5. Keep the chord down
    // while leaving the beat and selecting Ratios with the orange dial.
    assert(p.model == 4);
    chord(true);
    tab(1, true);
    priorBends = bends;
    for (int bank = 1; bank <= beatCount; ++bank) {
        button(54);
        assert(beatBank(p.model) == bank && baseMode(p.model) == 4);
        play(384);
    }
    tab(1);
    rawTurn(1, -100);
    play(384);
    rawTurn(1, 100);
    play(384);
    button(55);
    assert(p.tBias == 50 && beatBank(p.model) == 5);
    page("beat-seven");
    rawTurn(3, 1);
    assert(p.model == 5);
    rawTurn(3, -1);
    assert(p.model == 4 && p.mod == CurrentPitch && p.depth == 50 && bends > priorBends);
    play(192);
    chord(false);
    quiet();
    assert(!wasPlaying && !joins);
    // Use the same patch for the physical hold card. Run the clock while
    // the keys and knobs are held and verify that Y keeps bending notes.
    rawTurn(3, -3);
    assert(p.model == 1);
    auto holdWithKeys = [&]() {
        int startBends = bends;
        for (int j = 0; j < 128; ++j) {
            play(3);
            frameMs += 16;
            page();
            for (const auto &v : voices)
                if (v.left)
                    assert(v.sound == Current && active[0][v.note]);
        }
        assert(wasPlaying && bends > startBends && !joins);
    };
    chord(true);
    assert(panelEvent(64, OP1F_DOWN));
    holdWithKeys();
    assert(p.model == 1 && !std::strcmp(pressCaption(RhythmPage, p), "Release for ratios"));
    assert(panelEvent(64, OP1F_UP));
    assert(p.model == 4);
    tab(2);
    rawTurn(0, -100);
    rawTurn(3, -100);
    assert(panelEvent(61, OP1F_DOWN));
    assert(panelEvent(64, OP1F_DOWN));
    holdWithKeys();
    assert(p.follow[0] == Fresh && p.follow[1] == Fresh);
    assert(!std::strcmp(pressCaption(LoopPage, p), "Release both to lock"));
    assert(panelEvent(61, OP1F_UP));
    play(3);
    assert(panelEvent(64, OP1F_UP));
    assert(p.follow[0] == Locked && p.follow[1] == Locked);
    play(192);
    chord(false);
    quiet();
    assert(!wasPlaying && !joins && !heldButtons);
    puts("Live holds: three shared Keys parts, Y pitch, Ratios and simultaneous Loop locks passed.");
    puts("One synth: Keys, Y bend, Hold, chord change, five beats and orange dial to Ratios passed.");
}

// Deliberately exclude middle C. A C-major test alone cannot distinguish
// a real choice from the empty pitch previously used by the X delays.
static void sharedKeys() {
    page();
    auto &s = song();
    auto &p = s.p;
    state.room = 0;
    tab(4, true);
    button(56);
    button(56);
    for (auto &route : p.out) {
        assert(route.sound == Current);
        route.octave = 0;
    }
    tab(3, true);
    rawTurn(0, 1);
    assert(p.source && p.follow[1] == Fresh);
    p.divider = 11;
    p.mod = CurrentPitch;
    p.depth = 70;
    auto chord = [](bool down) {
        for (int k : {9, 13, 16}) key(k, down);
    };
    auto check = [] {
        for (const auto &a : voices)
            if (a.left) {
                assert(a.sound == Current && active[0][a.note]);
                assert(a.note == 62 || a.note == 66 || a.note == 69);
            }
    };
    // Include clocks that can start with no X edge, fast retriggers,
    // three-way unisons, long overlapping gates and a mid-note jump.
    for (int rhythm = 0; rhythm < tModes + beatCount; ++rhythm)
        for (int clock = 0; clock < 8; ++clock)
            for (int mode = 0; mode < 3; ++mode) {
                s.eg.init(317 + rhythm * 24 + clock * 3 + mode);
                p.xClock = clock;
                p.mode = mode;
                p.model = rhythm < tModes ? rhythm : (rhythm - tModes + 1) * tModes;
                p.tBias = rhythm < tModes ? 50 : 90;
                p.width = 97;
                p.jitter = mode ? 80 : 0;
                p.rate = 8;
                p.range = 2;
                chord(true);
                for (int i = 0; i < 1024; ++i) {
                    if (i == 64 || i == 507) key(13, false);
                    if (i == 193 || i == 923) key(13, true);
                    play(1, i == 0 || i == 601);
                    check();
                }
                chord(false);
                quiet();
                assert(!joined && !joins && !writingOutput && !pendingOutput);
            }
    // After a short rest, Pulse may strike before Answer clocks X again.
    // No note from the previous chord should return in fresh Keys.
    p.xClock = 3;
    p.mode = p.jitter = 0;
    p.rate = 4;
    p.range = 1;
    p.tBias = 50;
    for (int bank = 1; bank <= beatCount; ++bank) {
        p.model = bank * tModes;
        key(9, true);
        play(1, true);
        assert(voices[1].left && voices[1].note == 62);
        key(9, false);
        quiet();
        play(3);
        key(13, true);
        play(96);
        assert(voices[1].left && voices[1].note == 66);
        key(13, false);
        quiet();
    }
    // Cross from a repeating Random loop to Keys and back. Preserve the
    // original random words and the timing of the delayed outputs.
    run_event(0, 1);
    s.eg.init(44);
    p.source = 0;
    p.jitter = p.mode = 0;
    p.rate = p.model = 4;
    p.xClock = 2;
    p.range = 1;
    p.follow[1] = Locked;
    chord(true);
    play(96 * p.length);
    Memory original = s.eg.x[0];
    tab(3, true);
    rawTurn(0, 1);
    int notes[16] = {};
    for (int i = 0; i < p.length; ++i) {
        play(1);
        check();
        notes[i] = voices[0].note;
        play(95);
    }
    tab(2);
    button(56);
    chord(false);
    for (int i = 0; i < 3 * p.length; ++i) {
        play(1);
        check();
        assert(voices[0].note == notes[i % p.length]);
        play(95);
    }
    assert(!std::memcmp(&s.eg.x[0], &original, sizeof original));
    // A single D replaces the latched chord. Shift+A is seven semitones
    // above D even after releasing it. The same root survives Random.
    tap(9);
    tap(16, true);
    assert(p.transpose == 7);
    button(56, true);
    tab(3, true);
    rawTurn(0, -1);
    assert(!p.source && p.root == 62 && !p.transpose);
    tab(2);
    button(56);
    quiet();
    assert(!joined && !joins && !top && !latch);
    puts("Shared Keys: 270336 ticks across 11 rhythms, 8 clocks and 3 X modes, short rests, Hold and Y pitch passed.");
}

// Shared polyphony, including when a key-up or a solo interrupts playback.
static void sharedTests() {
    state.room = 0;
    state.live = 4;
    page();
    auto &s = song();
    auto &p = s.p;
    tab(4, true);
    button(56);
    button(56);
    page();
    for (const auto &o : p.out)
        assert(o.sound == Current);
    assert(!joined && !joins);
    // Force three gates onto C at different lengths. Open Field accepts
    // a note number once, so none of the shorter gates may cut off C.
    for (auto &o : p.out)
        o.octave = 0;
    p.mod = CurrentPitch;
    p.depth = 30;
    wasPlaying = true;
    FrameEvents hit{};
    hit.mask = 7;
    for (int i = 0; i < 3; ++i) {
        hit.gate[i] = 2 + 3 * i;
        hit.velocity[i] = 100;
    }
    FrameEvents gap{};
    sound(p, hit);
    assert(starts[0] == 1 && active[0][60]);
    for (int t = 1; t <= 8; ++t) {
        s.eg.volt[3].value = t * 600;
        sound(p, gap);
        assert(active[0][60] == (t < 8));
    }
    quiet();
    assert(ends[0] == 1 && bends == 7);
    // Pulse starts one tick after Main. Switching to a solo of
    // Pulse, and then muting Pulse, must work with the clock stopped.
    hit.mask = 1;
    sound(p, hit);
    hit.mask = 2;
    sound(p, hit);
    rawTurn(0, 1);
    button(55);
    assert(active[0][60] && starts[0] == 2 && ends[0] == 1);
    rawTurn(3, -100);
    quiet();
    assert(!active[0][60] && !joins);
    rawTurn(3, 90);
    tab(4);
    silence();
    // Test a changing union of gates against a separate model of which
    // keys should still be down. Force frequent collisions and handoffs
    // in both directions, with Y and three distinct X curves.
    int left[3] = {}, notes[3] = {};
    unsigned random = 0x51c0ffee;
    auto any = [&](int n) {
        for (int i = 0; i < 3; ++i)
            if (left[i] && notes[i] == n)
                return true;
        return false;
    };
    for (int t = 0; t < 65536; ++t) {
        wasPlaying = true;
        hit.mask = advance(random) >> 29;
        s.eg.volt[3].value = int(advance(random) % 12001) - 6000;
        for (int i = 0; i < 3; ++i) {
            if (left[i])
                --left[i];
            if (hit.mask & (1 << i)) {
                left[i] = hit.gate[i] = 1 + int(advance(random) % 19);
                notes[i] = 60 + int(advance(random) % 3);
            }
            hit.pitch[i] = s.eg.volt[i].value = (notes[i] - 60) * 100 + 7 * i;
        }
        assert(takeOutput(0));
        sound(p, hit);
        returnOutput(0);
        for (int n = 60; n < 63; ++n) {
            assert(active[0][n] == any(n));
            int drivers = 0;
            for (const auto &v : voices)
                if (v.left && v.note == n && (!v.owner || v.owner == &v)) {
                    ++drivers;
                    int i = int(&v - voices);
                    assert(v.bend == 7 * i + s.eg.modulation(p));
                }
            assert(drivers == int(any(n)));
        }
        for (int i = 0; i < 3; ++i) {
            assert(left[i] == voices[i].left);
            assert(left[i] || !voices[i].owner);
        }
        if (!(t % 503)) {
            requestOutput(StopOutput);
            for (int &duration : left)
                duration = 0;
            quiet();
        }
    }
    requestOutput(StopOutput);
    quiet();
    assert(!joins && !pendingOutput && !writingOutput);
    puts("Share: 65,536 overlapping gate checks with Y pitch, solo, handoffs and stops passed.");
}

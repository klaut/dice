// Physical controls and independent pulse arithmetic for Dice 14.
static void timingTests() {
    page();
    tab(1, true);
    rawTurn(1, -100);
    // xN = N events per base period, /N = N base periods per event.
    const char *expected[] = {
        "/64", "/48", "/32", "/24", "/16", "/15", "/14", "/13", "/12", "/11",
        "/10", "/9", "/8", "/7", "/6", "/5", "/4", "/3", "/2.3", "/2",
        "4:7", "3:5", "2:3", "3:4", "4:5", "7:8", "x1", "8:7", "5:4",
        "4:3", "3:2", "5:3", "7:4", "x2", "x2.3", "5:2", "x3", "7:2", "x4"
    };
    static_assert(sizeof(expected) / sizeof(*expected) == rangeCount);
    bool seen[rangeCount]{};
    int count = 0;
    for (int i = 0; i < rangeCount; ++i) {
        if (i)
            rawTurn(1, 1);
        auto &p = song().p;
        assert(validSong(song()) && !seen[p.range]);
        seen[p.range] = true;
        Choices list = choices(p, TimingPage, 1);
        assert(list.index == i && list.count == rangeCount);
        assert(!std::strcmp(list.names[i], expected[i]));
        int m = 1, d = 1;
        const char *label = expected[i];
        if (std::strchr(label, '.')) {
            m = label[0] == 'x' ? 23 : 10;
            d = label[0] == 'x' ? 10 : 23;
        } else if (*label == 'x')
            m = std::atoi(label + 1);
        else if (*label == '/')
            d = std::atoi(label + 1);
        else
            assert(std::sscanf(label, "%d:%d", &m, &d) == 2);
        if (m == 2 && d == 3)
            page("picker-range");
        if (m == 10 && d == 23) {
            tab(1);
            page("rate-decimal");
            tab(1, true);
        }
        auto check = [&](int host, int rate, int free, int pulses) {
            int ticks[] = {384, 288, 192, 144, 96, 64, 48, 32, 24};
            long long length = free ? 96LL * host * d : ticks[rate] * d;
            int speed = free ? 100 * free * m : m;
            Patch conf = p;
            conf.model = 4;
            conf.tBias = 50;
            conf.rate = rate;
            conf.freeRate = !!free;
            conf.freeBpm = free ? free : 120;
            Engine eg;
            eg.init(42);
            FrameEvents e{};
            TickClock c{};
            int hits = 0;
            for (int n = 0; n <= (pulses * length + speed - 1) / speed; ++n) {
                eg.process(conf, conf.tuning, c, host, 100, 0, e);
                hits += e.master;
                assert(hits == 1 + (long long)n * speed / length && !eg.drift);
                assert(e.mask == (e.master ? 7 : 0));
                int period = (length + speed / 2) / speed;
                if (e.master)
                    assert(e.gate[1] == (period + 1) / 2);
                ++count;
            }
        };
        for (int rate = 0; rate < 9; ++rate)
            check(12345, rate, 0, d == 23 || m == 23 ? 46 : 4);
        for (int bpm : {20, 127, 300})
            for (int host : {12000, 12345, 30000})
                check(host, 4, bpm, 3);
        if (d == 64)
            check(99900, 4, 20, 2); // less than one phase unit per host tick
    }
    button(55);
    assert(song().p.range == 1);
    Song broken = song();
    for (int id : {-1, rangeCount}) {
        broken.p.range = id;
        assert(!validSong(broken));
    }
    std::printf("Timing: all %d ranges, %d Field and Free ticks, gates and phase passed.\n", rangeCount, count);
}

static void beatTests() {
    for (int model = 0; model < modelCount; ++model) {
        assert(beatBank(model) == model / tModes);
        assert(baseMode(model) == model % tModes);
    }
    page();
    tab(1);
    rawTurn(3, 4);
    tab(1, true);
    const Patch initial = song().p;
    for (int n = 0; n < beatCount; ++n) {
        button(54);
        const auto &p = song().p;
        assert(beatBank(p.model) == n + 1 && baseMode(p.model) == 4);
        assert(validSong(song()) && p.freeRate == initial.freeRate);
        if (n == 2)
            page("beat-tresillo");
        const auto &b = beats[n];
        int last = 0;
        for (int bias : {0, 25, 50, 70, 100}) {
            Patch q = p;
            q.tBias = bias;
            q.rate = 8;
            Engine eg;
            eg.init(27);
            FrameEvents e{};
            TickClock c{};
            int mask[8]{}, hits = 0;
            for (int t = 0; t < 3 * 24 * b.steps; ++t) {
                eg.process(q, q.tuning, c, 12000, 100, 0, e);
                if (t % 24) {
                    assert(!e.mask);
                    continue;
                }
                int i = (t / 24) % b.steps;
                assert(e.mask & 2);
                if (t < 24 * b.steps)
                    mask[i] = e.mask;
                else
                    assert(mask[i] == e.mask);
                if (bias == 50)
                    assert(e.mask == (2 | ((b.main >> i) & 1) | (((b.answer >> i) & 1) << 2)));
                hits += (e.mask & 1) + ((e.mask >> 2) & 1);
            }
            assert(hits > last);
            last = hits;
        }
    }
    button(54);
    assert(!std::memcmp(&initial, &song().p, sizeof initial));
    button(54);
    tab(1);
    button(57);
    assert(song().p.model == 4);
    rawTurn(0, 2);
    rawTurn(1, 25);
    assert(song().p.rate == 6 && song().p.tBias == 75);
    page("ratios-live");
    tab(1, true);
    button(54);
    tab(1);
    rawTurn(3, 1);
    assert(song().p.model == 5);
    Song broken = song();
    broken.p.model = modelCount;
    assert(!validSong(broken));
    // A click exits a beat to the previous mode. Further clicks on
    // Ratios go to Bursts, Drums, Coin toss, then Bursts again.
    rawTurn(3, -1);
    tab(1, true);
    for (int i = 0; i < beatCount; ++i)
        button(54);
    tab(1);
    assert(beatBank(song().p.model) == 5);
    for (int mode : {4, 1, 2, 0, 1}) {
        button(57);
        assert(song().p.model == mode);
    }
    button(57, false, 2001);
    assert(song().p.model == 4);
    puts("Beats: five patterns, all densities, Pulse, return to original and orange exit passed.");
}

static void noticeTests() {
    page();
    tab(1, true);
    rawTurn(1, -4); // 2:3
    button(54);
    button(54);
    button(54);
    Patch before = song().p;
    tab(2, true);
    page();
    rawTurn(1, Store - command);
    for (int i = 0; i < 8; ++i) {
        rawTurn(0, i - slot);
        rawTurn(2, -10);
        button(56);
        assert(pageId == MemoryPage && !confirm && group == 3);
        page();
        if (!i)
            frameMs = UINT_MAX - 1199;
        button(57);
        page();
        assert(savedPattern() && available & (1u << i));
        frameMs += 2999;
        page();
        assert(savedPattern());
        ++frameMs;
        page();
        assert(message == OK && pageId == MemoryPage && slot == i);
        auto prior = disk;
        button(57);
        page();
        frameMs += 5000;
        page();
        assert(confirm && disk == prior);
        tab(2);
        tab(2, true);
        rawTurn(1, Select - command);
        song().p.range = 1;
        song().p.model = 2;
        button(57);
        page();
        assert(message == Recalled && pageId == LoopPage);
        assert(!std::memcmp(&before, &song().p, sizeof before));
        frameMs += 3000;
        page();
        assert(!message && disk == prior);
        tab(2, true);
        rawTurn(1, Store - command);
    }
    auto saved = disk;
    for (int action : {Restart, Reseed}) {
        rawTurn(1, action - command);
        rawTurn(2, 1 - group);
        button(57);
        if (action == Reseed) {
            frameMs += 9000;
            page();
            assert(confirm);
            button(57);
        }
        page();
        assert(pageId == LoopPage && message == (action == Reseed ? NewChoices : FromStart));
        frameMs += 3000;
        page();
        assert(!message && disk == saved);
        tab(2, true);
    }
    puts("Memory: eight slots, saved beats and ratios, 3000 ms, wrap, prompts and recalls passed.");
}

static void biasTests() {
    page();
    tab(1);
    Patch &p = song().p;
    p.source = 1;
    p.rate = 4;
    p.mod = CurrentPitch;
    p.depth = 20;
    p.divider = 10;
    for (int i = 0; i < 3; ++i) {
        p.out[i].sound = Current;
        p.out[i].octave = i - 1;
    }
    for (int mode = 0; mode < 6; ++mode) {
        rawTurn(3, mode - p.model);
        rawTurn(1, 45 - p.tBias);
        for (int k : {7,11,14}) key(k, true);
        play(1, true);
        auto &eg = song().eg;
        Rhythm &r = eg.rhythm;
        if (mode == 4)
            assert(r.remain == 19);
        for (int value : {100,0,50,45,75,25,50}) {
            play(31);
            int phase = eg.phase, index = eg.t.index, step = r.drumStep;
            unsigned seed = eg.rng;
            if (value == 50)
                button(55);
            else
                rawTurn(1, value - p.tBias);
            assert(p.tBias == value && eg.phase == phase && eg.t.index == index && seed == eg.rng);
            assert(keyPool.count == 3 && wasPlaying && r.drumStep == step);
            if (mode == 4 || mode == 1)
                assert(!r.remain);
            if (mode == 0 && (value == 100 || !value))
                assert(r.pending == (value ? 2 : 1));
            if (mode == 2)
                assert(r.pending == drums[r.drumIndex * 8 + step]);
            play(64);
            assert(eg.phase == unity);
            int prev = r.ratioPair;
            play();
            assert(eg.phase == unity / 96 && keyPool.count == 3 && !eg.first && wasPlaying);
            if (mode == 4) {
                int pair = ratioIndex(value, prev);
                assert(pair == r.ratioPair && r.remain == ratios[5 * pair + 4] - 1);
                assert(r.numerator[0] == ratios[5 * pair] && r.denominator[1] == ratios[5 * pair + 3]);
            }
        }
        for (int k : {14,11,7}) key(k, false);
        quiet();
    }
    assert(!joins);
    puts("Bias: six modes, three held Keys on one synth with Y pitch, next-pulse changes passed.");

    // Keep playing through all five Timing choices. A change of beat or
    // density must not silence Y, move the next Pulse or claim an extra.
    state.room = 0;
    rawTurn(3, 4 - p.model);
    button(55);
    p.divider = 11;
    for (int k : {9, 13, 16}) key(k, true);
    play(1, true);
    for (int bank = 1; bank <= beatCount; ++bank) {
        play(31);
        tab(1, true);
        button(54);
        tab(1);
        assert(beatBank(p.model) == bank && baseMode(p.model) == 4);
        const auto &beat = beats[bank - 1];
        int before = bends;
        for (int i = 0; i < 2 * beat.steps; ++i) {
            if (i) play(31);
            int density = i < beat.steps ? 0 : 100;
            rawTurn(1, density - p.tBias);
            play(64);
            assert(song().eg.phase == unity && keyPool.count == 3 && wasPlaying);
            play();
            int hits = beatMask(beat, i % beat.steps, density);
            assert(bool(voices[0].left) == bool(hits & 1));
            assert(voices[1].left && bool(voices[2].left) == bool(hits & 2));
            assert(!joined && !joins && validSong(song()));
        }
        assert(bends > before);
    }
    button(57);
    button(55);
    play(96);
    assert(p.model == 4 && song().eg.rhythm.previousModel == 4);
    for (int k : {16, 13, 9}) key(k, false);
    quiet();
    assert(!wasPlaying && !joined && !joins);
    puts("One chord: five live beat switches, thin and dense, Y pitch and back to Ratios passed.");

    // The extra-synth guard must not thin shared parts even at maximum load.
    assert(info == &state);
    state.room = 1;
    for (int liveIndex = 0; liveIndex < 8; ++liveIndex) {
        state.live = liveIndex;
        for (int a = Current; a <= Kit1; ++a)
            for (int b = Current; b <= Kit1; ++b) {
                p.out[1].sound = a;
                p.out[2].sound = b;
                bool separate = a != b && a >= Synth1 && b >= Synth1 && a < Kit1 &&
                                b < Kit1 && a != Synth1 + liveIndex && b != Synth1 + liveIndex;
                assert(guardChord(p, twoLimit) == (separate ? 3 : 7));
                assert(guardChord(p, oneLimit) == (separate ? 1 : 7));
                preview = 1;
                assert(guardChord(p, 255) == 7);
                // Try every live slot and alias with the paired audition.
                // Both extremes of the two-extra reserve are strict.
                preview = 3;
                p.out[0].sound = a;
                assert(guardChord(p, 255 - 2*extraUnits, 5) == 5);
                assert(guardChord(p, 256 - 2*extraUnits, 5) == (separate ? 1 : 5));
                assert(guardChord(p, 256 - extraUnits, 5) == (separate ? 0 : 5));
                p.out[0].sound = Current;
                preview = 0;
            }
    }
    // All three placements of the live synth, by slot and by Current.
    // Check two extra attacks on their own, too (Tresillo and similar).
    state.live = 5;
    for (int live = 0; live < 3; ++live) {
        for (int alias : {int(Current), Synth1 + 5}) {
            p.out[0].sound = Synth1;
            p.out[1].sound = Synth1 + 7;
            p.out[2].sound = Synth1 + 2;
            p.out[live].sound = alias;
            int keep = 1 << live;
            int pair = 7 ^ keep;
            int earlier = pair & -pair;
            assert(guardChord(p, twoLimit - 1) == 7);
            assert(guardChord(p, twoLimit) == (keep | earlier));
            assert(guardChord(p, oneLimit) == keep);
            assert(guardChord(p, oneLimit, pair) == earlier);
            assert(guardChord(p, twoLimit, pair) == pair);
            assert(guardChord(p, 255, keep | earlier) == (keep | earlier));
            state.room = 0;
            assert(guardChord(p, 255) == keep);
            assert(guardChord(p, 255, pair) == 0);
            state.room = 1;
        }
    }
    p.out[2].sound = Synth1 + 2;
    assert(guardChord(p, threeLimit-1) == 7);
    assert(guardChord(p, threeLimit) == 3);
    assert(guardChord(p, 256 - 2*extraUnits) == 1);
    p.out[0].level = 0;
    assert(guardChord(p, 255) == 7);
    // Route the same MIDI key to all three separate slots. Reject one
    // burst, then restore headroom. Check real queues and roll markers.
    p.out[0].level = 90;
    p.out[0].sound = Synth1 + 7;
    p.out[1].sound = Synth1 + 5;
    p.out[2].sound = Synth1;
    p.mod = Velocity;
    joined = true;
    auto send = [&](unsigned load, int mask, int expect) {
        state.load = load;
        FrameEvents e{};
        e.mask = mask;
        for (int i=0; i<3; ++i) {
            e.gate[i] = 24;
            e.velocity[i] = 60 + i;
        }
        unsigned hits = sound(p, e);
        assert(e.mask == expect && int(hits >> 24) == expect);
    };
    send(0, 7, 7);
    assert(voices[0].sound == Synth1 + 7 && voices[1].sound == Current && voices[2].sound == Synth1);
    send(twoLimit, 7, 3);
    assert(!voices[2].left && voices[1].left && voices[0].left);
    send(oneLimit, 7, 2);
    assert(!voices[2].left && voices[1].left && !voices[0].left);
    send(0, 7, 7);
    send(oneLimit, 5, 1);
    assert(voices[1].left == 23 && !voices[2].left);

    // T1 blue auditions Main and Answer on two extra synths. The muted
    // live Pulse must neither bypass the reserve nor spend it.
    tab(1);
    for (int i=1; i<=3; ++i) { button(54); assert(preview == i); }
    send(oneLimit, 7, 1);
    assert(voices[0].left && !voices[1].left && !voices[2].left);
    send(twoLimit, 7, 5);
    send(0, 5, 5);
    send(oneLimit, 5, 1);
    // An unassigned Pulse or a different slot must give the same result.
    p.out[1].sound = Off;
    send(oneLimit, 7, 1);
    p.out[1].sound = Synth1+5;
    send(0, 5, 5);
    button(54); button(54); assert(!preview);
    state.room = 0;
    send(255, 7, 2);
    state.room = 1;
    send(0, 7, 7);
    silence();
    quiet();
    puts("Pressure: extra attacks recover, held notes keep time, no hanging gates.");
    puts("Pressure: all eight live slots, shared sounds, three synths, kits and solo passed.");
}

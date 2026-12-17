// The four listening examples start from the normal public panel. Use the
// physical encoder order and read the actual notes after each 1/96 beat tick.
// The guide renders these traces on the desktop. There is no pack dependency.
static void guidePatch(const char *name) {
    state.room = 1;
    page();
    const Patch &p = song().p;
    assert(p.scale == factoryCount && !p.source && p.rate == 4 && p.range == 1);
    assert(!p.mode && !p.xClock && !p.depth && p.out[0].sound == Current);
    assert(p.out[1].sound == Off && p.out[2].sound == Off);
    const auto path = std::string("build/dice-patch-") + name + ".txt";
    FILE *out = std::fopen(path.c_str(), "w");
    assert(out);
    auto record = [&]() {
        play();
        for (int i = 0; i < 3; ++i) {
            auto &v = voices[i];
            int cents = v.left ? v.note * 100 + v.bend : 0;
            std::fprintf(out, "%d%c", cents, i == 2 ? '\n' : ' ');
        }
    };
    if (!std::strcmp(name, "beat")) {
        tab(4, true);
        int pads[] = {0, 6, 3}, levels[] = {90, 55, 80};
        for (int i = 0; i < 3; ++i) {
            rawTurn(0, i - part);
            rawTurn(1, Kit1 - p.out[i].sound);
            button(56);
            tap(pads[i]);
            rawTurn(3, levels[i] - p.out[i].level);
            assert(p.out[i].sound == Kit1 && p.out[i].pad == pads[i] && !assignPad);
        }
        page("patch-beat");
        tab(1);
        rawTurn(0, 2);
        tab(2);
        rawTurn(2, 3);
        assert(p.length == 8 && p.rate == 6 && p.model == 0 && p.tBias == 50);
        key(7, true);
        int hits[8]{};
        for (int t = 0; t < 5 * 384; ++t) {
            if (t == 384) {
                button(54);
                assert(p.follow[0] == Follow && p.follow[1] == Fresh && p.deja == 50);
                page("patch-lock");
            }
            if (t == 3 * 384) {
                tab(1);
                rawTurn(1, -25);
            }
            if (t == 4 * 384)
                button(55);
            record();
            if (t % 48)
                continue;
            assert(voices[1].left);
            int side = !!voices[0].left + 2 * !!voices[2].left;
            if (t) assert(side == 1 || side == 2);
            if (t >= 384 && t < 768)
                hits[t / 48 % 8] = side;
            if (t >= 768 && t < 1152)
                assert(side == hits[t / 48 % 8]);
        }
        assert(joined && starts[9] > 70);
        key(7, false);
    } else if (!std::strcmp(name, "ratios")) {
        tab(4, true);
        rawTurn(0, 2);
        rawTurn(1, 1);
        assert(p.out[2].sound == Current && p.out[2].octave == 1);
        page("patch-two");
        tab(3);
        rawTurn(0, -50);
        tab(1);
        rawTurn(3, 4);
        assert(p.model == 4 && !p.spread && p.xBias == 50 && p.tBias == 50);
        key(7, true);
        const int gap[4][2] = {{96,96}, {192,48}, {48,192}, {96,96}};
        for (int bar = 0; bar < 4; ++bar) {
            if (bar == 1) {
                rawTurn(1, 25);
                page("patch-ratios");
            }
            if (bar == 2) rawTurn(1, -50);
            if (bar == 3) button(55);
            int prev[2]{};
            for (int t = 0; t < 384; ++t) {
                record();
                assert(!voices[1].left);
                for (int j = 0; j < 2; ++j) {
                    auto &v = voices[2*j];
                    assert((v.left && !prev[j]) == (t % gap[bar][j] == 0));
                    if (v.left) assert(v.note == 60 + 12*j && !v.bend);
                    prev[j] = v.left;
                }
            }
        }
        key(7, false);
    } else if (!std::strcmp(name, "steps")) {
        tab(1, true);
        rawTurn(2, 50);
        tab(1);
        rawTurn(3, 4);
        rawTurn(0, 2);
        tab(3);
        rawTurn(3, -2);
        tab(2);
        rawTurn(2, 3);
        assert(p.width == 100 && p.rate == 6 && p.model == 4 && p.length == 8 &&
               p.steps == 50 && p.xRange == 0 && p.spread == 50);
        key(7, true);
        int freePitches[8]{}, bent = 0;
        const int stages[] = {50, 50, 75, 100, 0};
        for (int pass = 0; pass < 5; ++pass) {
            if (pass == 1) {
                button(57);
                assert(p.follow[1] == Follow && p.deja == 50);
                tab(3);
            }
            if (pass >= 2) rawTurn(2, stages[pass] - p.steps);
            if (pass == 1) page("patch-free");
            if (pass == 2) page("patch-scale");
            if (pass == 4) page("patch-slide");
            for (int t = 0; t < 384; ++t) {
                record();
                auto &v = voices[0];
                if (t % 48) continue;
                assert(v.left && !voices[1].left && !voices[2].left);
                int c = v.note * 100 + v.bend;
                if (!pass) {
                    freePitches[t / 48] = c;
                    bent += v.bend != 0;
                }
                if (pass == 1) assert(c == freePitches[t / 48]);
                if (pass == 2) assert(!v.bend && (0xab5 & (1 << (v.note % 12))));
                if (pass == 3) assert(!v.bend && v.note % 12 == 0);
            }
        }
        assert(bent && bends > 10);
        key(7, false);
    } else if (!std::strcmp(name, "round")) {
        tab(4, true);
        button(56);
        button(56);
        rawTurn(0, 1);
        rawTurn(2, -1);
        page("patch-round");
        tab(1);
        rawTurn(3, 4);
        tab(3, true);
        rawTurn(0, 1);
        rawTurn(2, 2);
        assert(p.source && !p.mode && p.xClock == 2 && p.steps == 50 && p.xBias == 50);
        for (int k : {7,11,14}) key(k, true);
        page("patch-keys");
        int prev = 0, older = 0;
        for (int beat = 0; beat < 16; ++beat) {
            if (beat == 8) {
                // Hold maintains the clock while the player replaces the chord.
                tab(2);
                button(56);
                for (int k : {7,11,14}) key(k, false);
                for (int k : {9,12,16}) key(k, true);
            }
            record();
            for (const auto &v : voices) assert(v.left && v.sound == Current && !v.bend);
            int first = voices[0].note;
            if (beat < 8) assert(first == 60 || first == 64 || first == 67);
            else assert(first == 62 || first == 65 || first == 69);
            if (beat) assert(voices[1].note == prev - 12);
            if (beat > 1) assert(voices[2].note == older + 12);
            older = prev;
            prev = first;
            for (int t = 1; t < 96; ++t) record();
        }
        for (int k : {9,12,16}) key(k, false);
        button(56);
        assert(!latch && !joins);
    } else {
        assert(false);
    }
    quiet();
    assert(!std::fclose(out));
    std::printf("Dice listening patch %s passed.\n", name);
}

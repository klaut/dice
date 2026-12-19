// Count real attacks on the current synth while the same key stays down.
static void guideRangeTest() {
    page();
    const auto &p = song().p;
    tab(4);
    button(56);
    tab(3);
    rawTurn(0, -100);
    tab(1);
    rawTurn(0, 4 - p.rate);
    rawTurn(3, 4 - p.model);
    button(55);
    button(56);
    tab(1, true);
    rawTurn(0, -1);
    button(55);
    assert(p.range == 1 && p.rate == 4 && !p.freeRate && !p.jitter && p.tBias == 50);
    key(7, true);
    FILE *file = std::fopen("build/dice-session-range.txt", "w");
    assert(file);
    for (int pass = 0; pass < 3; ++pass) {
        if (pass == 1) {
            rawTurn(1, -4);
            assert(!std::strcmp(ranges[rangePosition(p.range)], "2:3"));
            page("session-range-picker");
            while (pickerFrames) page();
            page("session-range-timing");
        }
        if (pass == 2) button(55);
        int step = pass == 1 ? 144 : 96;
        std::printf("%s, 6 Field beats, attacks at ticks", ranges[rangePosition(p.range)]);
        for (int t = 0; t < 576; ++t) {
            int prior = starts[0];
            play(1, false, 8000);
            if (starts[0] != prior) std::printf(" %d", t);
            assert(starts[0] - prior == int(t % step == 0));
            std::fprintf(file, "%d %d\n", t % 96 == 0, starts[0] - prior);
        }
        std::puts("");
    }
    assert(!std::fclose(file));
    key(7, false);
    quiet();
    // An audible 2-against-3 example on the instrument itself. Keep the
    // global clock at x1. Answer plays two high notes against three on Pulse.
    tab(4, true);
    rawTurn(1, -1);
    rawTurn(0, 1);
    rawTurn(1, 1);
    rawTurn(0, 1);
    rawTurn(1, 1);
    assert(!p.out[0].sound && p.out[1].sound == Current && p.out[2].sound == Current);
    page("session-range-parts");
    tab(1);
    rawTurn(1, -20);
    assert(p.tBias == 30 && p.range == 1 && p.model == 4);
    file = std::fopen("build/dice-session-cross.txt", "w");
    assert(file);
    key(7, true);
    for (int t = 0; t < 1152; ++t) {
        std::memset(attackVelocity, 0, sizeof attackVelocity);
        play(1, false, 8000);
        std::fprintf(file, "%d %d\n", attackVelocity[0][60], attackVelocity[0][72]);
        assert(bool(attackVelocity[0][60]) == (t % 96 == 0));
        assert(bool(attackVelocity[0][72]) == (t % 144 == 0));
    }
    assert(!std::fclose(file));
    std::puts("One synth at x1, Bias 30. Pulse 12 attacks, Answer 8. Both every 288 ticks.");
    key(7, false);
    quiet();
}
// Web controls follow the very same clock as the exported notes. Save the
// ring only on a step change. A glide can move Y between two such steps.
struct WebDisplay {
    FILE *positions, *rings;
    unsigned last = ~0u;
    int ring = -1;

    explicit WebDisplay(const std::string &base) {
        positions = std::fopen(("build/dice-" + base + "-motion.dat").c_str(), "w");
        rings = std::fopen(("build/dice-" + base + "-rings.dat").c_str(), "wb");
        assert(positions && rings);
    }

    void capture() {
        updateVisual();
        const auto &songState = song();
        if (last != pointerCount) {
            last = pointerCount;
            ++ring;
            std::memset(canvas, 0, sizeof canvas);
            liveRing(canvas, songState.p, -1);
            for (int y = 25; y < 125; ++y) {
                unsigned char row[300];
                for (int x = 190; x < 290; ++x) {
                    unsigned v = canvas[(479 - x) * 256 + y];
                    int i = (x - 190) * 3;
                    row[i] = (v >> 11) * 255 / 31;
                    row[i+1] = ((v >> 5) & 63) * 255 / 63;
                    row[i+2] = (v & 31) * 255 / 31;
                }
                auto written = std::fwrite(row, 1, sizeof row, rings);
                assert(written == sizeof row);
            }
        }
        int y = 240 + limit(songState.eg.volt[3].value, -6000, 6000) * 216 / 6000;
        std::fprintf(positions, "%d %d %d\n", ring, pointerIndex, y);
    }

    ~WebDisplay() {
        int a = std::fclose(positions), b = std::fclose(rings);
        assert(!a && !b);
    }
};

// Eight bars per example. Drive the public controls from a fresh panel.
// Save one row per 1/96 beat with sounding cents and actual attack velocities.
static void guideSession(const char *name) {
    if (!std::strcmp(name, "range")) {
        guideRangeTest();
        return;
    }
    const bool separate = !std::strcmp(name, "rain-three");
    if (separate) state.live = 5; // current slot 6, Pulse 8 and Answer 1
    state.room = 1;
    page();
    const Patch &p = song().p;
    const std::string id(name);
    bool rain = separate || id == "rain", seven = id == "seven", five = id == "five", tide = id == "tide";
    assert(rain || seven || five || tide);
    int bpm = rain ? 100 : seven ? 112 : five ? 120 : 80;
    const auto base = "session-" + id;
    WebDisplay display(base);
    auto take = [&](std::string where) { page((base + "-" + where).c_str()); };
    FILE *out = std::fopen(("build/dice-" + base + ".txt").c_str(), "w");
    assert(out);
    assert(!latch && !p.source && p.xBias == 50 && p.deja == 50 && !p.jitter && p.length == 5);
    const int levels[][3] = {{89, 56, 74}, {96, 47, 84}, {90, 58, 75}, {86, 55, 70}};
    int choice = rain ? 0 : seven ? 1 : five ? 2 : 3;
    int pads[] = {0, 6, 3};
    const int routes[] = {Current, Synth1 + 7, Synth1};
    const int octaves[] = {-2,0,1};
    tab(4, true);
    if (!seven) {
        button(56);
        button(56);
    }
    for (int i = 0; i < 3; ++i) {
        rawTurn(0, i - part);
        if (seven) {
            rawTurn(1, Kit1 - p.out[i].sound);
            button(56);
            tap(pads[i]);
            assert(p.out[i].sound == Kit1 && p.out[i].pad == pads[i]);
        } else if (separate) {
            rawTurn(1, routes[i] - p.out[i].sound);
            rawTurn(2, octaves[i] - p.out[i].octave);
            assert(p.out[i].sound == routes[i] && p.out[i].octave == octaves[i]);
        } else {
            rawTurn(2, i - 1 - p.out[i].octave);
            assert(p.out[i].sound == Current && p.out[i].octave == i - 1);
        }
        rawTurn(3, levels[choice][i] - p.out[i].level);
        assert(p.out[i].level == levels[choice][i]);
    }
    take("routes");
    tab(1);
    rawTurn(0, (rain || seven) ? 2 : 0);
    rawTurn(3, five ? 4 : tide ? 3 : 0);
    take("rhythm");
    tab(1, true);
    if (rain || seven)
        for (int k = 0; k < (rain ? 3 : 5); ++k)
            button(54);
    int width = tide ? 86 : five ? 55 : 50;
    rawTurn(2, width - p.width);
    assert(beatBank(p.model) == (rain ? 3 : seven ? 5 : 0));
    assert(p.rate == (rain || seven ? 6 : 4) && p.width == width);
    take("timing");
    tab(3, true);
    if (rain || five) rawTurn(0, 1);
    if (!seven) rawTurn(2, 2);
    assert(p.source == int(rain || five) && p.xClock == (seven ? 0 : 2) && !p.mode);
    take("input");
    tab(3);
    if (tide) {
        button(54);
        rawTurn(0, 1 - p.scale);
        button(54);
        rawTurn(3, -2);
        rawTurn(2, 25);
        assert(p.steps == 75 && !p.xRange && p.scale == 1);
    }
    take("melody");
    tab(4);
    rawTurn(3, (seven ? 11 : tide ? 8 : 10) - p.divider);
    if (!tide) rawTurn(2, 50);
    button(54);
    int target = tide ? CurrentPitch : five ? Duration : Velocity;
    int depth = rain ? 34 : seven ? 46 : five ? 60 : 16;
    rawTurn(1, target - p.mod);
    rawTurn(2, depth - p.depth);
    assert(!p.modSource && p.mod == target && p.depth == depth && p.ySteps == (tide ? 0 : 50));
    take("send");
    tab(4);
    take("motion");
    tab(2);
    if (five) {
        button(57);
        rawTurn(1, -50);
        assert(p.follow[1] == Follow && !p.deja && p.model == 4);
    }
    if (tide) rawTurn(2, 3);
    take("loop");
    // Key 0 is the low F. Octaves below and above this range are supplied by Routing.
    const int chords[][4] = {{62,65,69,72},{58,62,65,69},{55,58,62,65},{57,61,64,67}};
    const int phrase[] = {60, 63, 67, 62, 58};
    const int roots[] = {62, 65, 60, 62};
    int hits[3]{}, distinct[4]{};
    int first[768][3]{};
    for (int tick = 0; tick < 3072; ++tick) {
        int section = tick / 768;
        if (tick % 768 == 0) {
            if (rain) {
                for (int n : chords[section]) key(n - 53, true);
                if (!section) button(56);
                tab(3, true);
            } else if (seven) {
                tab(1);
                int bias[] = {50,70,85,50};
                rawTurn(1, bias[section] - p.tBias);
                if (!section) key(7, true);
                assert(p.tBias == bias[section]);
            } else if (five && section) {
                tab(1);
                int bias[] = {50,75,25,50};
                rawTurn(1, bias[section] - p.tBias);
                assert(p.tBias == bias[section]);
            } else if (tide) {
                if (section == 1) {
                    rawTurn(0, 2);
                    rawTurn(3, 2);
                    assert(p.follow[0] == Locked && p.follow[1] == Locked && p.length == 8);
                }
                key(roots[section] - 53, true);
                if (!section) button(56);
                assert(p.root == roots[section]);
                if (section == 2) tab(3);
                if (section == 3) tab(4);
            }
        }
        if (five && tick < 480 && tick % 96 == 0) {
            int step = tick / 96;
            if (step) key(phrase[step-1] - 53, false);
            key(phrase[step] - 53, true);
            if (!step) button(56);
        }
        if (five && tick == 480) {
            button(55);
            key(phrase[4] - 53, false);
            assert(p.deja == 50 && latch);
        }
        std::memset(attackVelocity, 0, sizeof attackVelocity);
        play(1, false, bpm * 100);
        display.capture();
        if (tick % 768 == 1) take(std::to_string(section));
        if (tick % 768 == 2) {
            if (rain)
                for (int n : chords[section]) key(n - 53, false);
            if (tide) key(roots[section] - 53, false);
        }
        for (int i = 0; i < 3; ++i) {
            const auto &v = voices[i];
            int cents = 0, velocity = 0;
            if (v.left) {
                int expected = separate ? routes[i] : seven ? Kit1 : Current;
                assert(active[expected - Current][v.note]);
                assert(v.sound == expected);
                // Only the live slot receives continuous pitch bends.
                cents = v.note * 100 + (v.sound == Current ? v.bend : 0);
                velocity = attackVelocity[expected - Current][v.note];
                if (seven) assert(v.note == 53 + pads[i]);
                // During a shared unison there is only one physical attack.
                if (v.owner && v.owner != &v) velocity = 0;
            }
            if (velocity) {
                ++hits[i];
                ++distinct[section];
            }
            if (seven && i == 1) assert(bool(velocity) == (tick % 48 == 0));
            if (five && i == 1 && tick % 96 == 0 && tick >= 96)
                assert(v.left && v.note == phrase[(tick / 96 - 1) % 5]);
            if (tide) {
                // The cold start has no previous side gates. Compare complete
                // cycles after the capture as well as the seven settled pulses.
                int &slot = first[tick % 768][i];
                int interval = v.left ? v.note - p.root + 100 : 0;
                if (section && (section > 1 || tick % 768 >= 96)) assert(slot == interval);
                slot = interval;
            }
            std::fprintf(out, "%d %d%c", cents, velocity, i < 2 ? ' ' : '\n');
        }
    }
    if (seven) key(7, false);
    else {
        tab(2);
        button(56);
    }
    quiet();
    assert(!latch && !wasPlaying && !top);
    if (separate) {
        assert(joined && starts[0] == 24 && starts[8] == 64 && starts[1] == 16);
        assert(hits[0] == 24 && hits[1] == 64 && hits[2] == 16);
    }
    for (int count : hits) assert(count > 0);
    for (int count : distinct) assert(count > 0);
    assert(!std::fclose(out));
    std::printf("Session %s, %d bpm, 8 bars, attacks %d/%d/%d, clean stop\n", name, bpm, hits[0], hits[1], hits[2]);
}

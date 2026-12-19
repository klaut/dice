// The base can return either retained frame or a new blank canvas. Alternate
// them in the same order as the Field. Compare the result of *every* step
// with a separate full render of exactly the same state, including popups.
static void viewTests() {
    static unsigned short images[2][480 * 256];
    unsigned n = 0, unchanged = 0;
    auto frame = [&](bool shift = false) {
        unsigned side = n & 1;
        bool held = n >= 2 && n % 37 != 0;
        if (held)
            std::memcpy(canvas, images[side], sizeof canvas);
        else
            std::memset(canvas, 0, sizeof canvas);
        Op1fFrameHeld fh{{sizeof(fh), n, n * 16, 7, 0, shift, 0, &CARD, 0, canvas}, held, side};
        draw(&fh.frame);
        unsigned painted, refused;
        op1f_paint_take(0, &painted, &refused);
        assert(!refused);
        if (!painted)
            ++unchanged;
        assert(held || painted);
        std::memcpy(images[side], canvas, sizeof canvas);
        std::memset(canvas, 0, sizeof canvas);
        fh.held = 0;
        paintPage(&fh.frame); // no second tick, timeout or storage operation
        op1f_paint_take(0, &painted, &refused);
        assert(painted && !refused);
        if (std::memcmp(images[side], canvas, sizeof canvas)) {
            for (int x = 0; x < 480; ++x)
                for (int y = 0; y < 256; ++y) {
                    int j = (479 - x) * 256 + y;
                    if (images[side][j] != canvas[j]) {
                        fprintf(stderr, "Stale picture frame=%u view=%d x=%d y=%d\n", n,
                                int(pageId), x, y);
                        std::abort();
                    }
                }
        }
        for (int x = 0; x < 480; ++x)
            for (int y = visual ? 224 : 170; y < 256; ++y)
                assert(!canvas[x * 256 + y]);
        ++n;
    };
    // Incoming words never change. Compare the rounded movement against
    // the two original integer operations through both clipping endpoints.
    for (int a = -600000; a <= 600000; ++a) {
        int before = unsigned(a * 31) % 101, actual = before, expected = before;
        moveKnob(expected, 0, 100, a / 6000);
        int d = sendTo(actual, 0, 100, a);
        assert(actual == expected && actual == before + d);
        // Full signed FX range, including half steps and the positive rail.
        int fx = 0, amount = a / 6000;
        int step = (ab(amount) * 65535 + 100) / 200;
        assert(sendTo(fx, -32768, 32767, a) == limit(amount < 0 ? -step : step, -32768, 32767));
        assert(fx == limit(amount < 0 ? -step : step, -32768, 32767));
    }
    // Standalone manual shots render into a fresh canvas. Keep them
    // independent of both simulated LCD buffers and the host clock.
    auto shot = [](const char *name) {
        auto prior = pictures[0];
        unsigned time = frameMs;
        // Export the same view as the rest of the guide, then restore
        // the explicit Classic state used by the surrounding test.
        const int oldOption = displayOption;
        const bool oldView = visual;
        displayOption = 1;
        page(name);
        displayOption = oldOption;
        visual = oldView;
        pictures[0] = prior;
        frameMs = time;
    };
    state.live = 0;
    state.room = 1;
    page();
    tab(1, true);
    for (int b = 0; b <= beatCount; ++b) {
        frame();
        frame();
        button(54);
    }
    rawTurn(1, -100);
    for (int i = 0; i < rangeCount; ++i) {
        if (i)
            rawTurn(1, 1);
        frame();
        frame();
        tab(1);
        frame();
        frame();
        tab(1, true);
    }
    recallLegacy();
    assert(!linked && !latch);
    key(7, true);
    play(385);
    for (int n = 0; n < 5; ++n)
        frame();
    tab(4, true);
    const auto patch = song().p;
    // Solo Main, Pulse and Answer without changing the routes. Move between
    // parts, restore all and verify silence on key release with a stopped clock.
    for (int i = 0; i < 3; ++i) {
        turn(0, i - part);
        push(1);
        assert(preview);
        int a[] = {starts[0], starts[2], starts[3]};
        for (int k = 0; k < 4; ++k) {
            play(96);
            frame();
        }
        if (i == 1)
            shot("solo-pulse");
        for (int j = 0; j < 3; ++j) {
            assert(starts[j ? j + 1 : 0] == a[j] + (j == i ? 4 : 0));
            assert(bool(voices[j].left) == (i == j));
        }
        push(1);
        assert(!preview);
        play(96);
        frame();
        assert(voices[0].left && voices[1].left && voices[2].left);
    }
    assert(!std::memcmp(&song().p, &patch, sizeof patch));
    push(1);
    tab(4);
    assert(!preview);
    push(0);
    frame();
    assert(pageId == SendPage && !hasLink());
    push(0);
    frame();
    assert(linkQuestion == 0 && !linked);
    tab(4);
    frame();
    assert(!linked && linkQuestion < 0);
    // Follow the listening card, including key-up between solo and link.
    key(7, false);
    quiet();
    push(0);
    frame();
    push(1);
    frame();
    assert(preview == 1);
    key(7, true);
    play(384);
    key(7, false);
    quiet();
    push(0);
    frame();
    assert(preview == 1 && linkQuestion == 0 && !linked);
    shot("solo-link");
    push(0);
    frame();
    assert(linked == 1 && hasLink() && preview == 1);
    key(7, true);
    Op1fWaveBlock b{};
    b.bytes = sizeof(b);
    b.engine_count = 8;
    b.engine_high[2] = 100;
    b.on = 1;
    auto &p = song().p;
    turn(0, 1);
    turn(2, 15);
    assert(p.modSource == 1 && p.depth == 50);
    int mainStarts = starts[0], bassStarts = starts[2], answerStarts = starts[3];
    for (int k = 0; k < 8; ++k) {
        play(96);
        b.engine_values[2] = 50;
        dice_wave(&b);
        frame();
        assert(sendValue(p, capabilities) == b.engine_values[2] - 50);
        if (last[0] == 67) {
            assert(b.engine_values[2] == 65);
            shot("solo-send");
            b.engine_values[2] = 99;
            dice_wave(&b);
            frame();
            assert(sendValue(p, capabilities) == 1 && b.engine_values[2] == 100);
            turn(2, -100);
            b.engine_values[2] = 50;
            dice_wave(&b);
            frame();
            assert(sendValue(p, capabilities) == -15 && b.engine_values[2] == 35);
            shot("solo-reverse");
            turn(2, 100);
        }
    }
    assert(starts[0] == mainStarts + 8 && starts[2] == bassStarts && starts[3] == answerStarts);
    push(2);
    frame();
    assert(!p.depth && !sendValue(p, capabilities));
    push(1);
    play(96);
    frame();
    assert(!preview && starts[2] == bassStarts + 1 && starts[3] == answerStarts + 1);
    push(0);
    frame();
    assert(!linked);
    turn(1, 1);
    assert(pickerKnob == 1);
    shot("picker-target");
    frame();
    int selected = p.mod;
    for (int i = 0; i < 60; ++i)
        frame();
    assert(pickerKnob < 0 && selected == p.mod);
    tab(1);
    turn(3, -1);
    shot("picker-mode");
    frame();
    push(3);
    frame();
    assert(preview == 1 && pickerKnob < 0);
    tab(2);
    frame();
    assert(!preview);
    for (int v = 1; v <= 8; ++v) {
        tab((v - 1) % 4 + 1, v > 4);
        for (int i = 0; i < 96; ++i) {
            if (i == 54)
                turn(1, 1);
            if (i == 66)
                turn(2, -1);
            if (i == 80)
                turn(3, -1);
            play(3);
            frame(i % 34 < 3);
        }
    }
    key(7, false);
    quiet();
    tab(2, true);
    push(2);
    frame();
    assert(pageId == MemoryPage && !job);
    frame();
    turn(1, Store - command);
    available = checkedSlots = 255;
    push(3);
    frame();
    assert(confirm);
    shot("replace");
    push(3);
    frame();
    assert(savedPattern() && !job && !confirm);
    unsigned idle = unchanged;
    for (int i = 0; i < 300; ++i) {
        frame(i == 100 || i == 101);
        assert(savedPattern() == ((i + 1) * 16 < 3000));
    }
    assert(pageId == MemoryPage && !confirm && !job && unchanged - idle > 275);
    rawTurn(0, slot ? -1 : 1);
    frame();
    assert(!savedPattern());
    tab(2);
    frame();
    assert(!confirm && !job);
    tab(3);
    push(3);
    frame();
    assert(editing());
    tap(4);
    frame();
    push(2);
    frame();
    for (int i = 0; i < 66; ++i) {
        turn(0, 1, true);
        frame(true);
    }
    tab(2);
    frame();
    frame();
    visible(0, OP1F_SHOWN_UP | OP1F_SHOWN_OFF);
    frame();
    frame();
    visible(0, OP1F_SHOWN_UP);
    frame();
    frame();
    // Walk every picker, including end stops, from a fresh page.
    for (int control : {17, 21, 25, 26, 29, 44, 45, 47}) {
        int v = control / 4, k = control & 3;
        screen(v);
        p.freeRate = 0;
        turn(k, -100);
        frame();
        Choices ch = choices(p, v, k);
        assert(ch.count && pickerKnob == k);
        for (int j = 1; j < ch.count; ++j) {
            turn(k, 1);
            frame();
        }
        assert(choices(p, v, k).index == ch.count - 1);
        for (int j = 0; j < 56; ++j)
            frame();
        assert(pickerKnob < 0);
    }
    // Exercise the partial meter erase in alternating buffers. Change
    // digits, sign, extremes and the presence of the stock effect.
    tab(4);
    push(0);
    turn(1, FxGrey - p.mod);
    turn(2, 100 - p.depth);
    turn(0, -p.modSource);
    linked = 1;
    key(7, true);
    play(1, true);
    frame();
    frame();
    b.engine_count = 0;
    for (int i = 0; i < 96; ++i) {
        b.on = i % 13 != 0;
        b.effect_count = i % 19 == 0 ? 0 : 4;
        b.effect_low[2] = i % 4 ? -999 : -32768;
        b.effect_high[2] = i % 4 ? 999 : 32767;
        b.effect_values[2] = 0;
        song().eg.volt[3].value = (i % 5 - 2) * 3000;
        dice_wave(&b);
        frame();
    }
    key(7, false);
    quiet();
    // Each retained canvas must pick up the hold cue exactly at the
    // threshold even though no further knob event has arrived.
    tab(1);
    rawTurn(3, 1 - baseMode(p.model));
    frame();
    assert(panelEvent(64, OP1F_DOWN));
    for (int k = 0; k < 132; ++k)
        frame();
    assert(holdReady());
    assert(panelEvent(64, OP1F_UP));
    assert(panelEvent(57, OP1F_DOWN));
    assert(panelEvent(57, OP1F_UP));
    assert(p.model == 4);
    frame();
    frame();
    // Cycle the other modes on both canvases. Include changes faster than
    // one frame, Gate edits, activations across a fresh canvas and Shift.
    button(57);
    frame();
    for (int m = 0; m < 3; ++m) {
        rawTurn(3, m - p.model);
        frame();
        frame();
        assert(panelEvent(64, OP1F_DOWN));
        for (int j = 0; j < 129; ++j) {
            if (j == 30 || j == 70)
                key(10, j == 30);
            frame();
        }
        if (m == 0) {
            rawTurn(1, 1);
            frame();
        } else if (m == 1)
            frame(true);
        assert(panelEvent(64, OP1F_UP));
        assert(p.model == (m == 2 ? 5 : m));
        frame();
        frame();
    }
    tab(2);
    rawTurn(0, -99);
    rawTurn(3, -99);
    frame();
    frame();
    assert(panelEvent(61, OP1F_DOWN));
    for (int j = 0; j < 152; ++j) {
        if (j == 20)
            assert(panelEvent(64, OP1F_DOWN));
        if (j == 50 || j == 100) {
            key(7, j == 50);
            play(1);
        }
        frame();
    }
    assert(panelEvent(64, OP1F_UP));
    frame();
    assert(panelEvent(61, OP1F_UP));
    frame();
    frame();
    assert(p.follow[0] == Locked && p.follow[1] == Locked);
    button(57);
    button(54);
    frame();
    frame();
    button(54);
    button(57);
    frame();
    frame();
    assert(p.follow[0] == Fresh && p.follow[1] == Fresh);
    // Switch hosts with two pending retained canvases. Walk all four
    // X actions, assignments, locks, Send targets and alternate pages.
    run_event(0,0);
    visible(1,1);
    state.live=12;
    run_event(1,1);
    frame(); frame();
    for (int view=0;view<8;++view) {
        tab(view%4+1,view>=4);
        frame(); frame(); frame(true); frame(true); frame(); frame();
        if(view==RoutePage) {
            for (int m=0;m<4;++m) {
                rawTurn(1,m-song().p.out[part].expression());
                frame(); frame();
                button(56); frame(); frame();
                for (int h=0; h<2 && assignPad; ++h) {
                    Op1fKey k{32,OP1F_DOWN,1,23-h,unsigned(76-h),98,0,0};
                    assert(key_event(&k)); frame();
                    k.what=OP1F_UP; assert(key_event(&k)); frame();
                }
                button(55); frame(); frame(); button(55);
                rawTurn(3,-100);frame();frame();rawTurn(3,80);
                button(54); frame(); frame();
            }
        }
    }
    button(57);
    assert(pageId == SendPage);
    rawTurn(1,-100);
    for(int i=0; i<14; ++i) {
        if (i) rawTurn(1,1);
        frame();frame();
        for(int j=0;j<55;++j)frame();
    }
    tab(2);button(56);frame();frame();
    tab(4,true);
    for(int j=0;j<224;++j) {
        Op1fTick t{32,1,0,0,12000,5208,0,0};
        for(int n=0;n<3;++n)tick(&t);
        frame();
    }
    run_event(1,0); quiet();
    visible(0,1); state.live=0; run_event(0,1);
    frame();frame();
    // Turn Load on both retained canvases, including from Memory with
    // Shift released before the next frame. Verify every resulting pixel.
    for (int kit : {0,1}) {
        state.live=kit?8:0; visible(kit,1); run_event(kit,1);
        tab(2); button(56);
        for (int page : {LoopPage, MemoryPage, RoutePage, SendPage}) {
            screen(page);
            frame(); frame();
            rawTurn(1,-100,true); frame(true); frame(true);
            for (int j=0;j<14;++j) {
                rawTurn(1,j<7?1:-1,true);
                frame(true);
                if(j%3==1) frame(true);
            }
            frame(); frame();
            rawTurn(1,4,true); frame(); frame();
            rawTurn(1,-4,true); frame(true); frame();
        }
        run_event(kit,0); quiet();
    }
    assert(!visual && !displayOption);
    displayOption = 1;
    // Walk the real note clock through each new view on both instruments.
    // Every held frame is checked against a fresh paint by frame() above.
    for (int kit : {0, 1}) {
        state.live = kit ? 8 : 0;
        visible(kit, 1);
        run_event(kit, 1);
        Patch &settings = song().p;
        settings.rate = 8;
        settings.freeRate = 0;
        settings.range = 2;
        Op1fTick t{32, unsigned(kit), 0, 0, 12000, 5208, 0, 0};
        auto advanceView = [&](int frames) {
            for (int i = 0; i < frames; ++i) {
                for (int k = 0; k < 3; ++k) tick(&t);
                frame();
            }
        };
        // The same 17 x 16 die and text baseline on main pages, while
        // holding Shift and on the detail page after releasing Shift.
        auto checkHeader = [](bool shifted) {
            auto pixel = [](int x, int y) { return canvas[(479-x)*256+y]; };
            for (int x = 0; x < 31; ++x)
                for (int y = 0; y < 25; ++y) {
                    bool inked = x >= 11 && x < 28 && y >= 8 && y < 24;
                    for (int i = 0; i < 3; ++i)
                        if (unsigned(x-14-4*i) < 3 && unsigned(y-10-4*i) < 3)
                            inked = false;
                    assert(pixel(x,y) == (inked ? (shifted ? ochre : blue) : 0));
                }
            for (int x = 32; x < 480; ++x) {
                for (int y = 0; y < 6; ++y) assert(!pixel(x,y));
                // Motion has a link and an arrow at the left. The
                // centre stays clear below the text on every page.
                if (x >= 160 && x < 320) assert(!pixel(x,22) && !pixel(x,23));
            }
        };
        // Each T button owns one column. Shift changes both the colour
        // and shape of its marker, including on Drum's Expression page.
        for (int n = 0; n < 8; ++n) {
            screen(n);
            frame();
            checkHeader(false);
            for (int k = 0; k < 4; ++k) {
                const bool on = k == (n & 3);
                assert(canvas[(479 - 60 - k*120)*256 + 211] == (on ? (n < 4 ? white : ochre) : 0));
                const int arrow = 50 + k * 120 - 6 * length(titles[TimingPage + k]);
                if (n >= 4) assert(canvas[(479 - arrow)*256 + 199] == (on ? ochre : 0));
            }
        }
        for (int n = 0; n < 8; ++n) {
            screen(n);
            frame(true);
            checkHeader(true);
            frame();
            checkHeader(false);
        }
        // Only the two bar fills dim. Check their endpoints as well
        // as their colours when either switch comes back on.
        {
            auto saved = settings;
            screen(LoopPage);
            settings.deja = 50;
            settings.length = 8;
            ++viewGeneration;
            for (int t : {Fresh, Follow, Locked, Fresh})
                for (int x : {Fresh, Follow, Locked, Fresh}) {
                    settings.follow[0] = t;
                    settings.follow[1] = x;
                    frame();
                    const bool off = t == Fresh && x == Fresh;
                    auto checkBar = [](int mid, unsigned fill) {
                        assert(canvas[(479-mid+45)*256+157] == fill);
                        assert(canvas[(479-mid+1)*256+157] == fill);
                        assert(canvas[(479-mid)*256+157] == dark);
                    };
                    checkBar(180, off ? OP1F_COLOUR(128, 96, 48) : ochre);
                    checkBar(300, off ? OP1F_COLOUR(112, 116, 120) : grey);
                    assert(settings.deja == 50 && settings.length == 8);
                }
            settings = saved;
            ++viewGeneration;
        }
        // Change only Y between pulses, with the Loop picture already held.
        // A stale arc must fail the full repaint comparison in frame().
        {
            auto saved = settings;
            int volts = song().eg.volt[3].value;
            screen(LoopPage);
            settings.model = 0;
            settings.follow[0] = Follow;
            settings.deja = 50;
            settings.mod = Repeat;
            settings.depth = 72;
            settings.modSource = 0;
            ++viewGeneration;
            for (int y : {0,0,-2000,-3600,0,2000,5000,-1000,0}) {
                song().eg.volt[3].value = y;
                frame();
            }
            song().eg.volt[3].value = volts;
            settings = saved;
            ++viewGeneration;
        }
        // A destination must be visible on the Shift frame itself, even if
        // the player never releases Shift between two presses.
        screen(RoutePage);
        for (int n = 1; n <= 4; ++n) {
            tab(n, true);
            assert(pageId == n + 3);
            frame(true); frame(true);
            for (int j = 0; j < 4; ++j)
                assert((canvas[(479 - 60 - j * 120) * 256 + 211] == ochre) == (n == j+1));
            frame();
            assert(canvas[(479 - 60 - (n-1)*120) * 256 + 211] == ochre);
        }
        tab(4, true); frame(true); frame();
        assert(pageId == MotionPage && canvas[(479 - 420) * 256 + 211] == white);
        const Patch initial = settings;
        // Alternate rapid navigation with edits in the background. Revisit
        // the same destination through both buffers while Shift stays down.
        unsigned rng = 713;
        auto pick = [&](unsigned count) {
            rng = rng * 1664525u + 1013904223u;
            return int((rng >> 8) % count);
        };
        const int previousPart = part;
        for (int cycle = 0; cycle < 300; ++cycle) {
            int page = pick(8);
            screen(page);
            ++viewGeneration;
            settings.model = pick(modelCount);
            settings.length = 1 + pick(16);
            settings.deja = pick(101);
            settings.follow[0] = pick(3);
            settings.follow[1] = pick(3);
            settings.tBias = pick(101);
            settings.jitter = pick(101);
            settings.rate = pick(9);
            settings.freeRate = cycle % 2;
            settings.freeBpm = 30 + pick(211);
            settings.ySteps = pick(101);
            settings.spread = pick(101);
            settings.steps = pick(101);
            settings.transpose = pick(49) - 24;
            part = pick(3);
            auto &route = settings.out[part];
            route.pad = pick(24);
            route.level = pick(101);
            if (kit) {
                route.expression() = pick(4);
                route.padB() = pick(24);
            } else {
                route.sound = pick(18);
                route.octave = pick(9) - 4;
            }
            frame(pick(4) == 0);
            frame();
            if (cycle % 3 == 0) { frame(true); frame(true); }
        }
        settings = initial;
        part = previousPart;
        ++viewGeneration;
        // Change the pack option on both retained canvases without a page turn.
        for (int page = 0; page < 8; ++page) {
            screen(page);
            for (int style : {0, 1, 0, 1}) {
                displayOption = style;
                frame(); frame(); frame(true); frame(); frame();
                assert(visual == bool(style));
            }
            for (int knob = 0; knob < 4; ++knob) {
                for (int amount : {-1, 1}) {
                    rawTurn(knob, amount);
                    frame(); frame(); frame();
                }
            }
        }
        settings = initial;
        expectKit = kit;
        // The eight-beat ruler stays visible before the first note and
        // throughout a turn. Check the slowest division and both triplets.
        screen(RhythmPage);
        settings.jitter = 0;
        for (int i = 0; i < 9; ++i) {
            settings.rate = i;
            ++viewGeneration;
            frame();
            int marks = 0;
            for (int x = 0; x < 120; ++x) {
                int at = (479 - x) * 256 + 35;
                if (canvas[at] == blue && (x == 0 || canvas[at+256] != blue)) ++marks;
            }
            assert(marks == (768 + ticksPerPulse[i] - 1) / ticksPerPulse[i]);
        }
        Patch example = settings;
        example.model = 30; // Seven keeps its beat.
        example.follow[0] = example.follow[1] = Follow;
        example.variation = 0;
        for (int n = 47; n <= 53; ++n) {
            example.deja = n;
            assert(!std::strcmp(loopCaption(example,true),kit ? "Repeat hits" : "Repeat notes"));
        }
        example.deja = 54;
        assert(!std::strcmp(loopCaption(example,true),kit ? "Shuffle hits" : "Shuffle notes"));
        example.deja = 46;
        assert(!std::strcmp(loopCaption(example,true),kit ? "Vary hits" : "Vary notes"));
        example.follow[1] = Locked;
        assert(!std::strcmp(loopCaption(example,true),"Fixed beat"));
        example.model = 0;
        assert(!std::strcmp(loopCaption(example,true),"Vary rhythm"));
        example.follow[1] = Follow;
        assert(!std::strcmp(loopCaption(example,true),"Vary both"));
        // Start the actual clock and verify the t and X pointers during
        // shuffle, exact repeat and a change of clock source.
        settings = initial;
        settings.length = 8;
        settings.model = settings.jitter = 0;
        settings.rate = 8;
        settings.range = 2;
        latch = true;
        for (int side : {0, 1}) {
            settings.follow[side] = Follow;
            settings.follow[1-side] = Fresh;
            settings.xClock = side ? 2 : 0;
            for (int amt : {50, 90, 100}) {
                settings.deja = amt;
                screen(LoopPage);
                unsigned start = pointerCount;
                for (int i = 0; i < 110; ++i) {
                    advanceView(1);
                    const Engine &e = song().eg;
                    if (i > 30) {
                        assert(currentSize == 8 && lastLane == side + 1);
                        assert(pointerIndex == (side ? e.x[0].index : e.t.index));
                    }
                }
                assert(pointerCount - start > 3);
            }
        }
        if (kit) {
            settings.follow[1] = Fresh;
            settings.model = tModes;
            screen(LoopPage);
            for (int i = 0; i < 100; ++i) {
                advanceView(1);
                if (i > 30) {
                    assert(lastLane == 3);
                    assert(pointerIndex == (song().eg.rhythm.drumStep + currentSize - 1) % currentSize);
                }
            }
        }
        for (int pg = 0; pg < 8; ++pg) {
            screen(pg);
            advanceView(45);
        }
        screen(MotionPage);
        for (int value : {-6000, -5999, 0, 6000, 6000, -6000, -5999, 300, 500, 6000}) {
            song().eg.volt[3].value = value;
            frame();
        }
        // Every value overlay times out while the clock keeps moving.
        for (int view : {RhythmPage, LoopPage}) {
            screen(view);
            frame();
            for (int k = 0; k < 4; ++k) {
                rawTurn(k, 1);
                advanceView(2);
                assert((pictures[(n-1)&1].progress >> 26) ==
                       unsigned(view == RhythmPage && k == 3 ? 0 : k + 1));
                advanceView(38);
                assert((pictures[(n-1)&1].progress >> 26) == 0);
            }
        }
        // Hold the page still while the two ratio rows or the drum mask
        // change. Include transitions between one and two digits.
        {
            auto saved = song().eg.rhythm;
            screen(RhythmPage);
            for (int m : {1, 2, 4}) {
                auto &r = song().eg.rhythm;
                settings.model = r.previousModel = m;
                ++viewGeneration;
                for (int seq = 0; seq < 128; ++seq) {
                    r.numerator[0] = 1 + (seq & 15);
                    r.numerator[1] = 1 + ((seq*7) & 15);
                    r.denominator[0] = 1 + ((seq>>4) & 7);
                    r.denominator[1] = 1 + ((seq>>3) & 7);
                    r.drumIndex = seq % 18;
                    frame();
                }
            }
            song().eg.rhythm = saved;
        }
        for (int m = 0; m < tModes + beatCount; ++m) {
            settings.model = m < tModes ? m : (m - tModes + 1) * tModes;
            for (int bias : {0, 50, 100}) {
                settings.tBias = bias;
                settings.jitter = 100 - bias;
                screen(RhythmPage);
                advanceView(16);
            }
        }
        for (int length = 1; length <= 16; ++length) {
            settings.model = 0;
            settings.extended = 1;
            settings.length = length;
            settings.deja = (length % 3) * 50;
            settings.follow[0] = length % 2 ? Locked : Follow;
            settings.follow[1] = length % 3;
            screen(LoopPage);
            advanceView(2 * length + 4);
            settings.follow[0] = Fresh;
            advanceView(3);
        }
        run_event(kit, 0);
        expectKit = false;
        quiet();
    }
    assert(unchanged > 600);
    std::printf("Dice panel: %u alternating screen checks, %u unchanged frames skipped, all menus, "
                "direct solos and live knob readings passed.\n",
                n, unchanged);
}

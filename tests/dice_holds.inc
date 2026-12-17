// Match the Field's two distinct events. A stationary press may produce
// a synthetic click as well. Feed actual frame timestamps to the timer.
static void holdTests() {
    page();
    tab(1);
    const auto &p = song().p;
    auto waitFrames = [](unsigned elapsed) {
        const unsigned start = frameMs;
        for (unsigned ms = 16; ms < elapsed; ms += 16) {
            Op1fFrame f{40, ms / 16, start + ms, 7, 0, 0, 0, &CARD, 0, nullptr};
            draw(&f);
        }
        Op1fFrame f{40, elapsed / 16, start + elapsed, 7, 0, 0, 0, &CARD, 0, nullptr};
        draw(&f);
    };
    auto clickPair = [](unsigned id) {
        assert(panelEvent(id, OP1F_DOWN));
        assert(panelEvent(id, OP1F_UP));
    };
    key(9, true);
    for (int m = 0; m < 3; ++m) {
        rawTurn(3, m - p.model);
        if (m == 2) frameMs = ~0u - 799; // Wrap the millisecond clock.
        assert(panelEvent(64, OP1F_DOWN));
        waitFrames(1999);
        assert(!holdReady() && modeHeld && p.model == m);
        const char *before[] = {"Hold for separate", "Hold for ratios", "Hold for rests"};
        const char *after[] = {"Release for separate", "Release for ratios", "Release for rests"};
        assert(!std::strcmp(pressCaption(RhythmPage, p), before[m]));
        play(96);
        waitFrames(1);
        assert(holdReady() && p.model == m);
        assert(!std::strcmp(pressCaption(RhythmPage, p), after[m]));
        if (m == 1)
            page("hold-ratios");
        if (m == 0) clickPair(57); // Click delivered before physical up.
        assert(p.model == m && holdReady());
        assert(panelEvent(64, OP1F_UP));
        if (m == 1) clickPair(57); // Click delivered after physical up.
        // The third pair also works if no synthetic click arrives.
        assert(!modeHeld && !holdReady() && p.model == m + 3);
        button(57);
        assert(p.model == m);
    }
    button(57, false, 1999);
    assert(p.model == 0);
    // Gate and Variation use the same physical press, even past two seconds.
    int width = p.width, variation = p.variation, bias = p.tBias, jitter = p.jitter;
    assert(panelEvent(64, OP1F_DOWN));
    waitFrames(2100);
    rawTurn(1, -5);
    rawTurn(2, 8);
    assert(!holdReady());
    assert(panelEvent(64, OP1F_UP));
    clickPair(57);
    assert(p.width == width - 5 && p.variation == variation + 8 && !p.model);
    assert(p.tBias == bias && p.jitter == jitter);
    // A moved orange knob gets no click. The next ordinary click still works.
    assert(panelEvent(64, OP1F_DOWN));
    rawTurn(3, 1);
    assert(panelEvent(64, OP1F_UP));
    assert(p.model == 1);
    button(57);
    assert(p.model == 2);
    // A late click must not alter another page or a covered panel.
    assert(panelEvent(64, OP1F_DOWN));
    tab(2);
    assert(panelEvent(64, OP1F_UP));
    clickPair(57);
    assert(p.follow[1] == Fresh && p.model == 2);
    for (int i : {0, 1}) {
        unsigned id = i ? 64 : 61;
        assert(panelEvent(id, OP1F_DOWN));
        waitFrames(2050);
        assert(!std::strcmp(pressCaption(LoopPage, p), "Release to lock"));
        if (!i) page("hold-lock");
        assert(panelEvent(id, OP1F_UP));
        clickPair(id - 7);
        assert(p.follow[i] == Locked);
        button(id - 7);
        assert(p.follow[i] == Follow);
        button(id - 7);
        assert(p.follow[i] == Fresh);
    }
    // Loop has two independent switches. Neither press can swallow the other
    // one, even when they overlap and the Field also sends both clicks.
    for (int first : {0, 1}) {
        unsigned a = first ? 64 : 61, b = first ? 61 : 64;
        assert(panelEvent(a, OP1F_DOWN));
        waitFrames(144);
        assert(panelEvent(b, OP1F_DOWN));
        assert(!std::strcmp(pressCaption(LoopPage, p), "Hold both to lock"));
        waitFrames(1856);
        assert(!std::strcmp(pressCaption(LoopPage, p),
                            first ? "Release orange to lock" : "Release blue to lock"));
        waitFrames(144);
        assert(!std::strcmp(pressCaption(LoopPage, p), "Release both to lock"));
        if (!first)
            page("hold-both");
        assert(panelEvent(a, OP1F_UP));
        clickPair(a - 7);
        assert(p.follow[first] == Locked && p.follow[!first] == Fresh);
        assert(!std::strcmp(pressCaption(LoopPage, p), "Release to lock"));
        clickPair(b - 7);
        assert(panelEvent(b, OP1F_UP));
        assert(p.follow[0] == Locked && p.follow[1] == Locked);
        assert(panelEvent(a, OP1F_DOWN));
        assert(panelEvent(b, OP1F_DOWN));
        assert(!std::strcmp(pressCaption(LoopPage, p), "Release to unlock both"));
        assert(panelEvent(b, OP1F_UP));
        clickPair(b - 7);
        assert(!std::strcmp(pressCaption(LoopPage, p), "Release to unlock"));
        assert(panelEvent(a, OP1F_UP));
        clickPair(a - 7);
        assert(p.follow[0] == Follow && p.follow[1] == Follow);
        // Only the first button has crossed two seconds when the other
        // is tapped. Release in the opposite order and then swap locks.
        assert(panelEvent(a, OP1F_DOWN));
        waitFrames(1980);
        button(b - 7, false, 40);
        assert(panelEvent(a, OP1F_UP));
        clickPair(a - 7);
        assert(p.follow[first] == Locked && p.follow[!first] == Fresh);
        assert(panelEvent(a, OP1F_DOWN));
        assert(panelEvent(b, OP1F_DOWN));
        waitFrames(2000);
        assert(!std::strcmp(pressCaption(LoopPage, p), "Release to swap locks"));
        assert(panelEvent(a, OP1F_UP));
        assert(panelEvent(b, OP1F_UP));
        assert(p.follow[first] == Follow && p.follow[!first] == Locked);
        button(b - 7);
        for (unsigned id : {54, 57}) {
            button(id);
        }
        assert(p.follow[0] == Fresh && p.follow[1] == Fresh);
    }
    key(9, false);
    quiet();
    assert(panelEvent(64, OP1F_DOWN));
    visible(0, OP1F_SHOWN_UP | OP1F_SHOWN_COVERED);
    waitFrames(2010);
    visible(0, OP1F_SHOWN_UP);
    assert(panelEvent(64, OP1F_UP));
    clickPair(57);
    assert(p.follow[1] == Fresh);
    assert(panelEvent(61, OP1F_DOWN));
    page(nullptr, true);
    assert(panelEvent(61, OP1F_UP));
    clickPair(54);
    assert(p.follow[0] == Fresh && !heldButtons);
    for (int interrupt = 0; interrupt < 2; ++interrupt) {
        assert(panelEvent(64, OP1F_DOWN));
        waitFrames(2100);
        if (interrupt == 0) {
            assert(!panelEvent(38, OP1F_DOWN));
            panelEvent(38, OP1F_UP);
        } else
            page(nullptr, false, 1);
        assert(panelEvent(64, OP1F_UP));
        clickPair(57);
        assert(p.follow[1] == Fresh && !heldButtons);
    }
    for (int covered : {int(OP1F_SHOWN_OFF), int(OP1F_SHOWN_COVERED), 0}) {
        assert(panelEvent(61, OP1F_DOWN));
        assert(panelEvent(64, OP1F_DOWN));
        waitFrames(2010);
        // A host popup or a fast change of screen can be shorter than one frame.
        visible(0, covered ? OP1F_SHOWN_UP | covered : 0);
        visible(0, OP1F_SHOWN_UP);
        assert(panelEvent(64, OP1F_UP));
        assert(panelEvent(61, OP1F_UP));
        clickPair(54);
        clickPair(57);
        assert(p.follow[0] == Fresh && p.follow[1] == Fresh && !heldButtons);
    }
    puts("Holds: physical edges, click order, three alternate modes, overlapping locks, gate edits, cancellation and clock wrap passed.");
}

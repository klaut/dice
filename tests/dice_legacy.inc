// The old factory pattern now exists only as a compatibility fixture.
// Simulate loading a saved copy without including a preset in the pack.
namespace dice {
static constexpr Route trioParts[parts] = {
    {Current, 0, 0, 90}, {Synth1 + 1, -1, 1, 60}, {Synth1 + 2, 1, 2, 45}
};
static constexpr int trioLength = 4;
// A freshly seeded loop advances *before* reading. Put Trio's four choices
// in playback order so Restart, a long rest and a transport jump all start
// on the same chord as Load. Only touch the new, staged factory pattern.
static void alignTrio(Memory &m) {
    constexpr int end = sizeof(m.words) / sizeof(m.words[0]);
    unsigned first = m.words[end - trioLength];
    for (int i = end - trioLength; i < end - 1; ++i)
        m.words[i] = m.words[i + 1];
    m.words[end - 1] = first;
    m.index = trioLength - 1;
}
static void makeTrio(Song &s) {
    initSong(s, 5149u);
    Patch &p = s.p;
    p.rate = 4;      // Quarter notes on the Field clock.
    p.model = 4;     // Ratios at 1:1.
    p.tBias = 50;
    p.length = trioLength;
    p.deja = 50;
    p.divider = 10;  // A new Y value every two X2 steps.
    p.ySpread = 70;
    p.mod = SynthGrey;
    p.depth = 35;
    for (int i = 0; i < parts; ++i)
        copyTo(p.out[i], trioParts[i]);
    alignTrio(s.eg.t);
    for (auto &line : s.eg.x)
        alignTrio(line);
}
static inline void recallLegacy() {
    screen(MemoryPage);
    job = ReadPattern;
    Song &staged = pendingSong();
    makeTrio(staged);
    queuePattern(staged, ReadPattern);
}
} // namespace dice

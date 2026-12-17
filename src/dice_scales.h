#pragma once
// All pitch classes are measured from C. The held key supplies the root.
namespace dice {
constexpr unsigned pcs() { return 0; }
template <class... Notes> constexpr unsigned pcs(int first, Notes... rest) {
    return (1u << first) | pcs(rest...);
}
struct Scale {
    const char *name;
    unsigned mask;
};
constexpr Scale scales[] = {
    {"Minor pentatonic", pcs(0,3,5,7,10)},
    {"Major pentatonic", pcs(0,2,4,7,9)},
    {"Major",            pcs(0,2,4,5,7,9,11)},
    {"Natural minor",    pcs(0,2,3,5,7,8,10)},
    {"Harmonic minor",   pcs(0,2,3,5,7,8,11)},
    {"Melodic minor",    pcs(0,2,3,5,7,9,11)},
    {"Dorian",           pcs(0,2,3,5,7,9,10)},
    {"Phrygian",         pcs(0,1,3,5,7,8,10)},
    {"Lydian",           pcs(0,2,4,6,7,9,11)},
    {"Mixolydian",       pcs(0,2,4,5,7,9,10)},
    {"Locrian",          pcs(0,1,3,5,6,8,10)},
    {"Minor blues",      pcs(0,3,5,6,7,10)},
    {"Major blues",      pcs(0,2,3,4,7,9)},
    {"Whole tone",       pcs(0,2,4,6,8,10)},
    {"Dim whole-half",   pcs(0,2,3,5,6,8,9,11)},
    {"Dim half-whole",   pcs(0,1,3,4,6,7,9,10)},
    {"Chromatic",        0xfff},
    {"Harmonic major",   pcs(0,2,4,5,7,8,11)},
    {"Phrygian dom",     pcs(0,1,4,5,7,8,10)},
    {"Double harmonic",  pcs(0,1,4,5,7,8,11)},
    {"Hungarian minor",  pcs(0,2,3,6,7,8,11)},
    {"Lydian dominant",  pcs(0,2,4,6,7,9,10)},
    {"Lydian augmented", pcs(0,2,4,6,8,9,11)},
    {"Altered",          pcs(0,1,3,4,6,8,10)},
    {"Dorian b2",        pcs(0,1,3,5,7,9,10)},
    {"Mixolydian b6",    pcs(0,2,4,5,7,8,10)},
    {"Locrian natural 2",pcs(0,2,3,5,6,8,10)},
    {"Bebop dominant",   pcs(0,2,4,5,7,9,10,11)},
    {"Bebop major",      pcs(0,2,4,5,7,8,9,11)},
    {"Hirajoshi",        pcs(0,2,3,7,8)},
    {"In sen",           pcs(0,1,5,7,10)},
    {"Egyptian",         pcs(0,2,5,7,10)},
};
constexpr int factoryCount = sizeof(scales) / sizeof(scales[0]);
constexpr int slotCount = 8;
// Return a pitch only once per successful gate. Spread 10 spans two
// octaves either side. For five-note scales every step adds one degree.
inline int interval(unsigned pitch, int spread, unsigned mask) {
    int count = 0;
    for (unsigned bits = mask; bits; bits &= bits - 1) ++count;
    if (!count) return 0;
    // Nearest integer to count * spread / 5, exact for products 0..120.
    int radius = ((count * spread + 2) * 205) >> 10;
    int degree = int(((pitch >> 16) * unsigned(2 * radius + 1)) >> 16) - radius;
    int semitones = 0;
    while (degree < 0) { degree += count; semitones -= 12; }
    while (degree >= count) { degree -= count; semitones += 12; }
    for (; mask; mask >>= 1, ++semitones) {
        if (!(mask & 1)) continue;
        if (!degree) break;
        --degree;
    }
    return semitones;
}
} // namespace dice

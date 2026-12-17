#pragma once
#include "common.h"
#include "dice_scales.h"
// Marbles RandomSequence::NextValue (non-deterministic input mode),
// NextVector and RandomGenerator. The loop stores words rather than floats.
namespace dice {
using namespace mi;
constexpr int maxTranspose = 24;
struct Loop {
    u32 seed, words[16];
    int head, step, size;
    static u32 next(u32 s) { return s * 1664525u + 1013904223u; }
    u32 random() { return seed = next(seed); }
    void init(u32 s) {
        seed = s;
        for (auto &w : words)
            w = random();
        head = step = 0;
        size = 8;
    }
    u32 take(int deja, int length) {
        if (size != length) {
            size = length;
            while (step >= size)
                step -= size;
        }
        int d = deja - 50;
        bool mutate = (random() >> 8) < u32(probability[d < 0 ? -d : d]);
        if (mutate && deja <= 50) {
            words[head] = random();
            head = (head + 1) & 15;
            step = size - 1;
        } else if (mutate) {
            step = int(((random() >> 8) * u32(size)) >> 24);
        } else if (++step >= size)
            step = 0;
        return words[(head + 16 - size + step) & 15];
    }
};
struct Player {
    Loop loop;
    int wait, remaining, sounding;
    void reset() {
        loop.init(0x6a09e667u);
        wait = remaining = 0;
        sounding = -1;
    }
    template <class Output>
    void pulse(int root, int velocity, const int *p, bool jumped, Output &sink,
               int transpose = 0, unsigned scale = scales[0].mask) {
        if (jumped || root < 0) {
            wait = remaining = 0;
        }
        if (sounding >= 0 && (!remaining || --remaining == 0 || wait == 0)) {
            sink.off(sounding);
            sounding = -1;
        }
        if (root < 0)
            return;
        if (wait > 0) {
            --wait;
            return;
        }
        wait = 23; // 1/16 at 96 PPQN
        u32 v = loop.take(p[0], p[1]);
        if (!scale || ((v >> 16) * 100u >> 16) >= u32(p[2]))
            return;
        // Three correlated uniform values drive rhythm, scale degree and accent.
        u32 pitch = Loop::next(v), accent = Loop::next(pitch);
        // Quantize first so a key change never rewrites the loop. Keep
        // the pitch class at the two MIDI limits by folding whole octaves.
        int note = root + interval(pitch, p[3], scale) + transpose;
        while (note < 0) note += 12;
        while (note > 127) note -= 12;
        int vel = limit((velocity * int(80 + (accent >> 27))) >> 7, 1, 127);
        if (sink.on(note, vel)) {
            sounding = note;
            remaining = 15;
        }
    }
};
} // namespace dice

#pragma once
#include "../build/tables.h"
namespace mi {
using u32 = unsigned;
static_assert(sizeof(int) == 4 && sizeof(short) == 2, "32-bit words");
inline int limit(int n, int lo, int hi) { return n < lo ? lo : n > hi ? hi : n; }
inline int clip(int n) { return limit(n, -32767, 32767); }
inline int q31(int n) { return clip(n) * 65536; }
inline int mul(int a, int b) { return (a * b) >> 15; }
inline int percent(int v) { return (v * 20971) >> 6; }
} // namespace mi

#pragma once
// The same random numbers on every computer: std::mt19937 is fixed by the standard, but the
// standard distributions are not, so this scales the raw number itself.
#include <random>
struct Random {
    std::mt19937 g{ 309 };
    float operator()(float lo, float hi) { return lo + (hi - lo) * float(g() / 4294967296.0); }
};

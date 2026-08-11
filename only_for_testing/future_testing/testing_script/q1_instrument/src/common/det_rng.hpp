#pragma once
// ---------------------------------------------------------------------------
// det_rng.hpp — deterministic sampling helpers built ONLY on raw std::mt19937
// output. The engine's bit stream is fully standardized ([rand.predef]);
// std::uniform_int_distribution / std::shuffle are implementation-defined and
// must never be used for anything that needs cross-toolchain replay
// (stack research §5; charter reproducibility rule).
// ---------------------------------------------------------------------------

#include <cstdint>
#include <random>
#include <vector>

// det_bounded() — unbiased integer in [0, n) via masked rejection.
inline uint32_t det_bounded(std::mt19937& rng, uint32_t n) {
    if (n <= 1) return 0;
    uint32_t mask = n - 1;
    mask |= mask >> 1;
    mask |= mask >> 2;
    mask |= mask >> 4;
    mask |= mask >> 8;
    mask |= mask >> 16;
    for (;;) {
        const uint32_t v = rng() & mask;
        if (v < n) return v;
    }
}

// det_unit() — double in [0, 1) from one 32-bit draw (plenty for sampling).
inline double det_unit(std::mt19937& rng) {
    return rng() * (1.0 / 4294967296.0);
}

// det_range() — double in [lo, hi).
inline double det_range(std::mt19937& rng, double lo, double hi) {
    return lo + (hi - lo) * det_unit(rng);
}

// det_shuffle() — Fisher–Yates with det_bounded (portable replacement for
// std::shuffle).
template <typename T>
inline void det_shuffle(std::mt19937& rng, std::vector<T>& v) {
    for (size_t i = v.size(); i > 1; --i) {
        const size_t j = det_bounded(rng, static_cast<uint32_t>(i));
        std::swap(v[i - 1], v[j]);
    }
}

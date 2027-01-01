#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>

namespace a15 {
// MoltenVK reports Metal drawable.presentedTime in nanoseconds. Compare
// successive callbacks only. Never mix the Metal and game clock epochs.
struct DisplayStats {
    uint64_t previous = 0;
    int samples = 0, early = 0, late = 0, invalid = 0, breaks = 0;
    double sum = 0, squares = 0, longest = 0;
    void add(uint64_t timestamp) {
        if (!timestamp || timestamp <= previous) {
            ++invalid;
            return;
        }
        const uint64_t delta = timestamp - previous;
        bool first = previous == 0;
        previous = timestamp;
        if (first) return;
        if (delta > 250000000) { ++breaks; return; }
        constexpr double budget = 1000.0 / 60;
        const double ms = double(delta) / 1e6;
        ++samples;
        sum += ms;
        squares += (ms - budget) * (ms - budget);
        early += ms < .75 * budget;
        late += ms > 1.25 * budget;
        longest = std::max(longest, ms);
    }
    double rms() const { return samples ? std::sqrt(squares / samples) : 0; }
    DisplayStats take() {
        auto result = *this;
        *this = {};
        previous = result.previous;
        return result;
    }
};
}

#pragma once

#include <algorithm>
#include <cmath>

namespace a15 {
constexpr double frame = 1.0 / 60.0;

// Time is monotonic seconds. Keep the hardware refresh rate separate from
// our presentation interval. Rebase after stalls instead of emitting a burst.
struct Cadence {
    double step = frame, due = 0, slot = 0;
    double plan(double now, double requested, double panel) {
        double next = std::max({frame, requested, panel});
        if (!due || std::abs(next - step) > 1e-6) due = now;
        step = next;
        return std::max(0.0, due - now);
    }
    void begin(double now) {
        slot = now > due + 0.25 * step ? now : due;
        due = slot + step;
    }
    double sample(double now) {
        // Queue waits or a long UI update can run past the current slot.
        if (now > slot + 0.25 * step) {
            slot = now;
            due = now + step;
        }
        return slot;
    }
    bool missed(double gap) const { return gap > 1.5 * step; }
};

// Only shorten a temporarily deeper presentation queue when there is
// room to absorb the skipped refresh. Repeated misses otherwise cycle it.
inline bool can_shorten(double gpu_ms, double step) {
    return gpu_ms > 0 && gpu_ms < step * 1000.0 * 0.75;
}

// CPU submission intervals only. This does not measure panel scanout.
struct Gaps {
    int count = 0, late = 0;
    double sum2 = 0, worst = 0;
    void record(double gap, const Cadence& c) {
        if (gap <= 0) return;
        ++count;
        late += c.missed(gap);
        double error = gap - c.step;
        sum2 += error * error;
        worst = std::max(worst, gap);
    }
    double rms_ms() const { return count ? 1000 * std::sqrt(sum2 / count) : 0; }
};
}

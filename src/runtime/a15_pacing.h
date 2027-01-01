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
        slot = now > due + 0.5 * step ? now : due;
        due = slot + step;
    }
    double sample(double now) {
        // Queue waits or a long UI update can run past the current slot.
        if (now > slot + 0.5 * step) {
            slot = now;
            due = now + step;
        }
        return slot;
    }
    bool missed(double gap) const { return gap > 1.5 * step; }
};

constexpr int launch_scale(int saved) { return saved == 62 ? 100 : saved; }

struct Resolution {
    static constexpr float scales[] = {1.f, .92f, .85f};
    static constexpr int last = sizeof(scales) / sizeof(scales[0]) - 1;
    int level = 0, over = 0, calm = 0, settle = 0;
    float scale() const { return scales[level]; }

    // One GPU average per second at 60 Hz. Keep short spikes from causing
    // allocations. Under critical thermal pressure move straight to the floor.
    bool update(double ms, int images, int heat, bool playing) {
        if (!playing || images < 10 || !std::isfinite(ms) || ms <= 0) {
            over = calm = 0;
            return false;
        }
        if (heat >= 3) {
            over = calm = 0;
            if (level == last) return false;
            level = last;
        } else {
            if (settle) { --settle; return false; }
            const double down = heat == 2 ? 14.0 : 15.0;
            if (ms > down) {
                calm = 0;
                if (level == last || ++over < 2) return false;
                ++level;
            } else {
                over = 0;
                if (!level) return false;
                const double ratio = scales[level - 1] / scale();
                const double predicted = 1.6 + std::max(ms - 1.6, 0.0) * ratio * ratio;
                calm = predicted < down - 1.0 ? calm + 1 : 0;
                if (calm < 5) return false;
                --level;
            }
        }
        over = calm = 0;
        settle = 1;
        return true;
    }
};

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

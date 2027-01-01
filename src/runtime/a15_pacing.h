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
    // Absolute percentages, even if a lower ceiling was selected in Display.
    static constexpr int steps[] = {100, 92, 85, 78, 72, 67};
    int ceiling, current;
    int over = 0, calm = 0, settle = 0;
    explicit Resolution(int selected = 100) : ceiling(selected), current(selected) {}
    float scale() const { return float(current) / float(ceiling); }

    // One average per second. Fixed costs include the full-size composition.
    // Avoid a series of intermediate target allocations on heavy scenes.
    bool update(double ms, int images, int heat, bool playing, double fixed = 1.6) {
        if (!playing || images < 10 || !std::isfinite(ms) || ms <= 0) {
            over = calm = 0;
            return false;
        }
        const int floor = std::min(67, ceiling);
        int next = current;
        if (heat >= 3) {
            next = floor;
        } else {
            if (settle) { --settle; if (ms < 18.0) return false; }
            const double down = heat == 2 ? 14.0 : 15.0;
            fixed = std::isfinite(fixed) ? std::clamp(fixed, 0.0, ms) : 0.0;
            auto predict = [&](int percent) {
                double ratio = double(percent) / current;
                return fixed + (ms - fixed) * ratio * ratio;
            };
            if (ms > down) {
                calm = 0;
                if (current <= floor || (ms < 18.0 && ++over < 2)) return false;
                for (int step : steps) {
                    if (step >= current) continue;
                    next = step;
                    if (predict(step) <= down - 0.5) break;
                }
            } else {
                over = 0;
                if (current >= ceiling) return false;
                next = ceiling;
                for (int step : steps)
                    if (step > current) next = std::min(next, step);
                calm = predict(next) < down - 1.0 ? calm + 1 : 0;
                if (calm < 5) return false;
            }
        }
        over = calm = 0;
        if (current == next) return false;
        current = next;
        settle = 1;
        return true;
    }
};

// A narrower crossfade between mip levels reduces texture reads only when
// the 3D pass is still expensive after reaching the resolution floor.
struct MipBudget {
    bool narrow = false;
    int over = 0, calm = 0;
    void update(bool at_floor, bool active, int images, double total, double world) {
        if (!at_floor) { *this = {}; return; }
        if (!active || images < 10 || !(total > 0) || !std::isfinite(total) ||
            !std::isfinite(world) || world < 0 || world > total) {
            over = calm = 0;
            return;
        }
        if (narrow) {
            calm = total < 13.0 ? calm + 1 : 0;
            if (calm >= 4) *this = {};
        } else {
            over = total > frame * 1000 && world > total * 0.5 ? over + 1 : 0;
            if (over >= 2) { narrow = true; over = 0; }
        }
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

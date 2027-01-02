#include "../src/runtime/a15_pacing.h"
#include "../src/video/a15_display_stats.h"
#include <cassert>
#include <cstdio>
#include "../src/video/a15_fixed.h"
#include <vector>

int main() {
    using namespace a15;
    for (double panel : {1./60, 1./120}) {
        Cadence c;
        Gaps g;
        double now = 1, last = 0;
        for (int i=0; i<3600; ++i) {
            double wait = c.plan(now, panel, panel);
            assert(wait >= 0);
            now += wait + (i % 5) * .00015;
            c.begin(now);
            double shown = c.sample(now + .001);
            if (i) {
                assert(std::abs(shown - last - frame) < 1e-9);
                g.record(shown - last, c);
            }
            last = shown;
            now += .003;
        }
        assert(g.late == 0 && g.rms_ms() < 1e-6);
        assert(c.missed(.026) && !c.missed(.019));
        now += 1;
        assert(c.plan(now, frame, panel) == 0);
        c.begin(now);
        assert(c.sample(now + .035) == now + .035);
        assert(c.plan(now + .036, frame, panel) > .015);
        assert(c.plan(now + .037, 1./30, panel) == 0);
        c.begin(now + .037);
        assert(!c.missed(1./30));
        assert(c.plan(now + .045, frame, panel) == 0 && c.step == frame);
    }
    DisplayStats panel;
    panel.add(0);
    panel.add(1000000000);
    panel.add(1016666667);
    panel.add(1016666667);
    assert(panel.invalid == 2 && panel.samples == 1 && panel.rms() < .001);
    auto previous = panel.take();
    assert(previous.samples == 1 && !panel.samples);
    panel.add(1025000000);
    panel.add(1050000000);
    assert(panel.early == 1 && panel.late == 1 && panel.rms() > 8);
    panel.add(2000000000);
    assert(panel.breaks == 1 && panel.samples == 2);
    Cadence c;
    c.plan(1.0, frame, frame/2);
    c.begin(1.0);
    // A six-millisecond stall must not cause a 10.7 ms catch-up gap.
    assert(c.sample(1.006) == 1.006);
    assert(std::abs(c.plan(1.006, frame, frame/2) - frame) < 1e-8);
    assert(!can_shorten(0, frame) && !can_shorten(17.25, frame));
    assert(!can_shorten(12.5, frame) && can_shorten(12.4, frame));
    assert(!can_shorten(NAN, frame));
    static_assert(height(720) == 720 && height(1080) == 1080 && height(62) == 1080);
    for (int h : {720, 1080}) {
        assert(width(16.f/9, h) == (h == 720 ? 1280u : 1920u));
        assert(width(2532.f/1170, h) == (h == 720 ? 1558u : 2337u));
        assert(width(4.f/3, h) == (h == 720 ? 960u : 1440u));
    }
    std::vector<uint32_t> front(496 * 384);
    std::vector<uint32_t> cells(62 * 49 * 4, 0xff1203abu);
    mark_empty(front.data(), cells.data());
    assert(cells[0] == 0xff1203ffu && cells[48*62*4] == 0xff1203abu);
    front[8*496 + 8] = 0xff000000;
    front.back() = 0x01000000;
    mark_empty(front.data(), cells.data());
    for (int y = 0; y < 48; ++y)
        for (int x = 0; x < 62; ++x) {
            int t = (y*62+x)*4;
            bool near = (x <= 1 && y <= 1) || (x == 61 && y == 47);
            assert(cells[t] == (near ? 0xff120300u : 0xff1203ffu));
            assert(cells[t+1] == 0xff1203abu && cells[t+2] == 0xff1203abu && cells[t+3] == 0xff1203abu);
        }
    puts("A15 cadence, fixed resolution and HUD tests passed");
}

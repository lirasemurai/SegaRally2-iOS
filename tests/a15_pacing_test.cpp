#include "../src/runtime/a15_pacing.h"
#include "../src/video/a15_display_stats.h"
#include <cassert>
#include <cstdio>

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
    static_assert(launch_scale(62) == 100);
    for (int saved : {50, 67, 75, 85, 100}) assert(launch_scale(saved) == saved);
    Resolution r;
    for (double t : {10.2,10.4,10.6,10.4,10.7,10.8,10.8,11.9,13.4,10.5})
        assert(!r.update(t,60,0,true));
    for (int i=0; i<20; ++i) assert(!r.update(12.7,60,2,true));
    assert(!r.update(17,60,0,true) && !r.update(12,60,0,true));
    assert(!r.update(16,60,0,true) && r.update(16,60,0,true));
    assert(r.level == 1);
    for (int i=0; i<5; ++i) assert(!r.update(7,60,0,true));
    assert(r.update(7,60,0,true) && r.level == 0);
    for (int i=0; i<20; ++i) r.update(16,60,0,true);
    assert(r.scale() == .85f);
    for (int i=0; i<40; ++i) r.update(5,60,0,true);
    assert(r.level == 0);
    assert(!r.update(18,60,0,false) && !r.update(19,5,0,true));
    assert(!r.update(14.5,60,2,true) && r.update(14.5,60,2,true));
    assert(r.update(11,60,3,true) && r.scale() == .85f);
    assert(!r.update(5,60,3,true));
    for (int i=0; i<15; ++i) r.update(9.4,60,2,true);
    assert(r.scale() == 1.f);
    assert(!r.update(35,25,0,true) && r.update(35,25,0,true));
    puts("A15 cadence, stall recovery, heat and resolution tests passed");
}

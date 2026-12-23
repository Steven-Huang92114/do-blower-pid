#include <cstdio>
#include <limits>
#include "aeration.hpp"
#include "tune.hpp"

static int failures = 0;
#define CHECK(c) do { if (!(c)) { ++failures; std::printf("FAIL line %d: %s\n", __LINE__, #c); } } while (0)

static AerationControl::Config config() {
    AerationControl::Config c;
    c.pid = simc(identify(38, 42, 30), 180);
    return c;
}
struct Loop {
    Tank t;
    AerationControl ctl{config()};
    double hz = 50, our = 30;
    void run(int sec) { for (int s = 0; s < sec; ++s) { if (s % 5 == 0) hz = ctl.update(t.read(), 5); t.step(hz, our, 1); } }
};

int main() {
    {   // no steady-state error, and load steps are rejected
        Loop l; l.run(7200); CHECK(std::fabs(l.t.c - 2) < 0.1);
        l.our = 40; l.run(7200); CHECK(std::fabs(l.t.c - 2) < 0.1);
    }
    {   // anti-windup: after hours at the limit the output leaves it promptly
        Loop l; l.run(3600); l.our = 70; l.run(4 * 3600); CHECK(l.hz > 59.9);
        l.our = 30; l.run(3600); CHECK(std::fabs(l.t.c - 2) < 0.3);
    }
    {   // limits and slew rate
        Pid p({100, 10, 0, 20, 60, 0.5, 0}); p.track(40, 2, 2);
        CHECK(std::fabs(p.update(5, 0, 1) - 40.5) < 1e-9);
        for (int i = 0; i < 200; ++i) p.update(5, 0, 1);
        CHECK(p.output() == 60);
    }
    {   // bumpless transfer
        Pid p({7, 500, 0, 20, 60, 0, 0}); p.track(43, 2, 1.2);
        CHECK(std::fabs(p.update(2, 1.2, 5) - 43) < 0.1);
    }
    {   // setpoint step gives no derivative kick
        Pid p({1, 0, 50, 0, 100, 0, 0}); p.track(50, 2, 2);
        CHECK(std::fabs(p.update(3, 2, 1) - 51) < 1e-9);
    }
    {   // sensor broken, out of range or frozen: go to the safe speed, then recover
        for (double bad : {std::numeric_limits<double>::quiet_NaN(), -5.0, 99.0}) {
            Loop l; l.run(7200); CHECK(l.ctl.mode() == AerationControl::Mode::Auto);
            for (int i = 0; i < 60; ++i) l.hz = l.ctl.update(bad, 5);
            CHECK(l.ctl.mode() == AerationControl::Mode::Fallback && l.hz == 50);
            l.run(3600); CHECK(l.ctl.mode() == AerationControl::Mode::Auto);
        }
        Loop l; l.run(7200);
        for (int i = 0; i < 200; ++i) l.hz = l.ctl.update(6.0, 5);  // stuck high would starve the tank
        CHECK(l.ctl.mode() == AerationControl::Mode::Fallback && l.hz == 50);
    }
    std::printf(failures ? "%d FAILED\n" : "all passed\n", failures);
    return failures ? 1 : 0;
}

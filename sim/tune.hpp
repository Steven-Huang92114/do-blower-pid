#pragma once
#include "pid.hpp"
#include "tank.hpp"

struct Fopdt { double k, tau, theta; };

/// Step the blower and fit a first-order-plus-dead-time model (28.3 % / 63.2 % method).
inline Fopdt identify(double hz0, double hz1, double our) {
    Tank t;
    t.noise = 0;
    for (int i = 0; i < 6 * 3600; ++i) t.step(hz0, our, 1);
    const double y0 = t.probe;
    Tank e = t;
    for (int i = 0; i < 6 * 3600; ++i) e.step(hz1, our, 1);
    const double dy = e.probe - y0;
    double t28 = 0, t63 = 0;
    for (int i = 1; !t63; ++i) {
        t.step(hz1, our, 1);
        const double y = (t.probe - y0) / dy;
        if (!t28 && y >= 0.283) t28 = i;
        if (y >= 0.632) t63 = i;
    }
    const double tau = 1.5 * (t63 - t28);
    return {dy / (hz1 - hz0), tau, std::max(1.0, t63 - tau)};
}

/// SIMC PI rule; tc is the wanted closed-loop time constant.
inline Pid::Config simc(Fopdt m, double tc) {
    Pid::Config c;
    c.kp = m.tau / (m.k * (tc + m.theta));
    c.ti = std::min(m.tau, 4 * (tc + m.theta));
    c.outMin = 20;
    c.outMax = 60;
    c.slewPerSec = 0.5;
    return c;
}

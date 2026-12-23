#pragma once
#include <algorithm>
#include <cmath>

/// PID for a real actuator: output limits, slew limit, anti-windup,
/// derivative on measurement (no kick on setpoint change) and bumpless transfer.
class Pid {
public:
    struct Config {
        double kp = 1, ti = 0, td = 0;  // ti, td in seconds; ti = 0 turns the I term off
        double outMin = 0, outMax = 100;
        double slewPerSec = 0;  // 0 = no limit
        double dFilterSec = 0;
    };
    explicit Pid(Config c) : c_(c) {}

    /// Take over from a known output (manual or fallback) without a jump.
    void track(double out, double sp, double pv) {
        out_ = clamp(out);
        i_ = out_ - c_.kp * (sp - pv);
        lastPv_ = pv;
        d_ = 0;
        ready_ = true;
    }

    double update(double sp, double pv, double dt) {
        if (!ready_) track(c_.outMin, sp, pv);
        const double e = sp - pv;
        const double rawD = -c_.kp * c_.td * (pv - lastPv_) / dt;
        d_ += (rawD - d_) * dt / (c_.dFilterSec + dt);
        lastPv_ = pv;

        const double di = c_.ti > 0 ? c_.kp * e * dt / c_.ti : 0;
        const double want = c_.kp * e + i_ + di + d_;
        double out = clamp(want);
        if (c_.slewPerSec > 0) {
            const double m = c_.slewPerSec * dt;
            out = std::clamp(out, out_ - m, out_ + m);
        }
        // Anti-windup: do not integrate further into a limit.
        const bool pushing = (want > out && di > 0) || (want < out && di < 0);
        if (!pushing) i_ += di;
        out_ = out;
        return out_;
    }
    double output() const { return out_; }

private:
    double clamp(double v) const { return std::clamp(v, c_.outMin, c_.outMax); }
    Config c_;
    double i_ = 0, d_ = 0, out_ = 0, lastPv_ = 0;
    bool ready_ = false;
};

#pragma once
#include "pid.hpp"

/// Dissolved-oxygen loop: reads DO (mg/L), returns the blower frequency (Hz).
/// A bad sensor must never slow the blower down, so any doubt about the signal
/// moves the blower to a fixed fallback speed that covers the peak load.
class AerationControl {
public:
    enum class Mode { Auto, Fallback };
    struct Config {
        Pid::Config pid;
        double setpoint = 2.0;
        double fallbackHz = 50;
        double doMin = 0, doMax = 20;     // plausible range
        double frozenSec = 600;           // a live probe always shows some noise
        double recoverSec = 60;           // signal must be good this long
    };
    explicit AerationControl(Config c) : c_(c), pid_(c.pid), hz_(c.fallbackHz) {}

    double update(double doMgL, double dt) {
        const bool inRange = std::isfinite(doMgL) && doMgL >= c_.doMin && doMgL <= c_.doMax;
        const bool changed = doMgL != last_;  // NaN counts as changed; range check catches it
        same_ = changed ? 0 : same_ + dt;
        last_ = doMgL;
        const bool good = inRange && same_ < c_.frozenSec;

        if (!good) {
            mode_ = Mode::Fallback;
            goodFor_ = 0;
        } else if (mode_ == Mode::Fallback) {
            goodFor_ += dt;
            if (goodFor_ >= c_.recoverSec) {
                pid_.track(hz_, c_.setpoint, doMgL);
                mode_ = Mode::Auto;
            }
        }
        if (mode_ == Mode::Auto) {
            hz_ = pid_.update(c_.setpoint, doMgL, dt);
        } else {
            const double m = c_.pid.slewPerSec > 0 ? c_.pid.slewPerSec * dt : 1e9;
            hz_ += std::clamp(c_.fallbackHz - hz_, -m, m);
        }
        return hz_;
    }
    Mode mode() const { return mode_; }

private:
    Config c_;
    Pid pid_;
    Mode mode_ = Mode::Fallback;  // start on the safe speed, then take over
    double hz_, last_ = -1, same_ = 0, goodFor_ = 0;
};

#pragma once
#include <algorithm>
#include <cmath>
#include <random>

/// Aeration tank: dC/dt = kLa(f) * (Csat - C) - OUR
/// All parameters are assumed textbook-scale values, not measurements.
struct Tank {
    double c = 2.0;       // true DO, mg/L
    double probe = 2.0;   // probe after its first-order lag
    double csat = 8.26;   // fresh water, 25 degC, 1 atm
    double kla50 = 8.0;   // 1/h at 50 Hz, taken as proportional to frequency
    double probeTau = 60; // s
    double noise = 0.02;  // mg/L, 1 sigma
    std::mt19937 rng{7};

    void step(double hz, double our, double dt) {
        const double kla = kla50 * hz / 50;
        c = std::max(0.0, c + (kla * (csat - c) - our) * dt / 3600);
        probe += (c - probe) * dt / probeTau;
    }
    double read() { return std::max(0.0, probe + std::normal_distribution<>(0, noise)(rng)); }
};

/// Oxygen uptake over one day, mg/L/h: two load peaks plus a sudden dump at 14:00.
inline double dailyOur(double tSec) {
    const double h = std::fmod(tSec / 3600, 24);
    auto bump = [&](double at, double w) { return std::exp(-std::pow((h - at) / w, 2)); };
    return 24 + 14 * bump(9, 2) + 12 * bump(19, 2.5) + (h >= 14 && h < 15 ? 10 : 0);
}

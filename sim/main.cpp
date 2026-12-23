// One simulated day: PI against fixed speed and on/off. Writes a CSV for the plot.
#include <cstdio>
#include <functional>
#include "aeration.hpp"
#include "tune.hpp"

struct Result { double rmse, low, energy; };

static Result day(const char* name, std::function<double(double)> ctl, FILE* csv) {
    Tank t;
    double hz = 40, se = 0, low = 0, en = 0;
    int n = 0;
    const int warm = 4 * 3600;
    for (int s = -warm; s < 86400; ++s) {
        const double our = dailyOur(s < 0 ? s + 86400 : s);
        if (s % 5 == 0) hz = ctl(t.read());
        t.step(hz, our, 1);
        if (s < 0) continue;
        se += (t.c - 2) * (t.c - 2);
        low += t.c < 1.5;
        en += std::pow(hz / 50, 3);  // fan law: shaft power ~ speed^3 (ideal)
        ++n;
        if (s % 120 == 0) std::fprintf(csv, "%s,%.4f,%.3f,%.2f,%.2f\n", name, s / 3600.0, t.c, hz, our);
    }
    return {std::sqrt(se / n), low / 60, en / n};
}

int main(int argc, char** argv) {
    const Fopdt m = identify(38, 42, 30);
    const Pid::Config pc = simc(m, 180);
    std::printf("model: K=%.3f mg/L/Hz  tau=%.0f s  theta=%.0f s\n", m.k, m.tau, m.theta);
    std::printf("PI:    Kp=%.2f Hz/(mg/L)  Ti=%.0f s\n\n", pc.kp, pc.ti);

    FILE* csv = std::fopen(argc > 1 ? argv[1] : "day.csv", "w");
    if (!csv) return 1;
    std::fprintf(csv, "mode,hour,do,hz,our\n");

    AerationControl::Config ac;
    ac.pid = pc;
    AerationControl pi(ac);
    bool on = false;
    const Result r[] = {
        day("Fixed 50 Hz", [](double) { return 50.0; }, csv),
        day("On/off", [&](double d) { if (d < 1.7) on = true; if (d > 2.3) on = false; return on ? 60.0 : 20.0; }, csv),
        day("PI", [&](double d) { return pi.update(d, 5); }, csv)};
    std::fclose(csv);
    const char* names[] = {"Fixed 50 Hz", "On/off", "PI"};
    std::printf("%-12s %14s %18s %16s\n", "", "RMSE (mg/L)", "DO < 1.5 (min)", "energy vs fixed");
    for (int i = 0; i < 3; ++i)
        std::printf("%-12s %14.2f %18.0f %15.0f%%\n", names[i], r[i].rmse, r[i].low, 100 * r[i].energy / r[0].energy);
}

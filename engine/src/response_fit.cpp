#include "lpd/response_fit.hpp"

#include <algorithm>
#include <cmath>
#include <cstddef>

namespace lpd {
namespace {

constexpr double kWindow_s = 0.5;      // long enough to rise above the picture noise
constexpr double kGustWindow_s = 1.0;  // longer: at half a second, noise looks like gusts
constexpr double kWarmUp_s = 1.0;      // the commands before a run are unknown: skip its start
constexpr int kFewestWindows = 300;    // about 10 s at 31 rounds a second

// Sums for a straight-line fit: moved = gain * modelled + push.
struct Sums {
    int n = 0;
    double x = 0.0, y = 0.0, xx = 0.0, xy = 0.0, yy = 0.0;
    void add(double modelled, double moved) {
        ++n;
        x += modelled;
        y += moved;
        xx += modelled * modelled;
        xy += modelled * moved;
        yy += moved * moved;
    }
    double spread_x() const { return xx - x * x / n; }
    double spread_y() const { return yy - y * y / n; }
    double together() const { return xy - x * y / n; }
    double gain() const { return together() / spread_x(); }
    double push() const { return (y - gain() * x) / n; }
    double left_over() const { return spread_y() - gain() * together(); }
};

// Flies the model through a run's commands and compares its movement over each window with the
// real one.
void compare(const ResponseRun& run, double delay_s, double response_s, double window_s,
             Sums& sums) {
    std::vector<double> model_m(run.size(), 0.0);
    double speed_mps = 0.0;
    std::size_t arrived = 0;  // the first command that has not reached the drone yet
    double command_mps = 0.0;
    for (std::size_t i = 1; i < run.size(); ++i) {
        const double dt_s = run[i].time_s - run[i - 1].time_s;
        while (arrived < i && run[arrived].time_s <= run[i].time_s - delay_s)
            command_mps = run[arrived++].command_mps;
        speed_mps += (command_mps - speed_mps) * dt_s / (response_s + dt_s);
        model_m[i] = model_m[i - 1] + speed_mps * dt_s;
    }
    std::size_t end = 0;
    for (std::size_t i = 0; i < run.size(); ++i) {
        if (run[i].time_s < run.front().time_s + kWarmUp_s) continue;
        while (end < run.size() && run[end].time_s < run[i].time_s + window_s) ++end;
        if (end == run.size()) return;
        sums.add(model_m[end] - model_m[i], run[end].at_m - run[i].at_m);
    }
}

Sums compare_all(const std::vector<ResponseRun>& runs, double delay_s, double response_s,
                 double window_s) {
    Sums sums;
    for (const ResponseRun& run : runs)
        if (!run.empty()) compare(run, delay_s, response_s, window_s, sums);
    return sums;
}

}  // namespace

std::optional<ResponseFit> fit_response(const std::vector<ResponseRun>& runs) {
    std::optional<ResponseFit> best;
    for (int delay = 0; delay <= 30; ++delay) {
        for (int response = 1; response <= 40; ++response) {
            const double delay_s = 0.02 * delay;
            const double response_s = 0.025 * response;
            const Sums sums = compare_all(runs, delay_s, response_s, kWindow_s);
            if (sums.n < kFewestWindows || sums.spread_x() <= 1e-9 || sums.spread_y() <= 1e-9)
                return std::nullopt;
            const double explained = 1.0 - sums.left_over() / sums.spread_y();
            if (best && explained <= best->explained) continue;
            best = ResponseFit{.delay_s = delay_s,
                               .response_s = response_s,
                               .gain = sums.gain(),
                               .drift_mps = sums.push() / kWindow_s,
                               .explained = explained,
                               .windows = sums.n};
        }
    }
    const Sums slow = compare_all(runs, best->delay_s, best->response_s, kGustWindow_s);
    if (slow.n > 0 && slow.spread_x() > 1e-9)
        best->gust_mps = std::sqrt(std::max(0.0, slow.left_over() / slow.n)) / kGustWindow_s;
    return best;
}

}  // namespace lpd

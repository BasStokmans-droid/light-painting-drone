// lpd_flight_fit: reads flight logs of the tracker and prints how the drone behaved, in the
// numbers the simulator uses (RiftSimParams): how late commands arrive, how fast the speed
// follows, how much the air pushes.
//
//   lpd_flight_fit LOG.csv [LOG.csv ...]      every log by itself, then all of them together
//   lpd_flight_fit --calibration FILE ...     for logs of before 2026-12-12, without the scales
//
// The positions are the sensors' own, in metres by the calibration of that flight. So a gain
// near 1 only says the calibration fits the commands, not that the metres are right.

#include <algorithm>
#include <array>
#include <cstdlib>
#include <format>
#include <fstream>
#include <iostream>
#include <iterator>
#include <map>
#include <optional>
#include <sstream>
#include <string>
#include <vector>

#include "lpd/calibration.hpp"
#include "lpd/response_fit.hpp"

namespace {

// The columns one direction is read from.
struct Direction {
    const char* name;
    const char* position;
    const char* command;
    const char* scale;
};
constexpr std::array<Direction, 3> kDirections{{
    {"right", "front_x_px", "right_mps", "right_px_per_m"},
    {"up", "front_y_px", "up_mps", "up_px_per_m"},
    {"forward", "side_x_px", "forward_mps", "forward_px_per_m"},
}};
using Runs = std::array<std::vector<lpd::ResponseRun>, 3>;

constexpr double kGap_s = 0.15;  // a longer gap starts a new run

std::vector<std::string> split(const std::string& line) {
    std::vector<std::string> cells;
    std::string cell;
    std::istringstream in(line);
    while (std::getline(in, cell, ',')) cells.push_back(cell);
    return cells;
}

// Every stretch in which the code steered and the sensor saw the marker, in metres.
std::optional<Runs> read_log(const std::string& path,
                             const std::optional<lpd::Calibration>& calibration) {
    std::ifstream file(path);
    std::string line;
    if (!std::getline(file, line)) return std::nullopt;
    std::map<std::string, std::size_t> column;
    const auto names = split(line);
    for (std::size_t i = 0; i < names.size(); ++i) column[names[i]] = i;
    std::vector<std::vector<std::string>> rows;
    while (std::getline(file, line)) rows.push_back(split(line));
    const auto cell = [&column](const std::vector<std::string>& row, const char* name) {
        const auto found = column.find(name);
        return found != column.end() && found->second < row.size() ? row[found->second]
                                                                   : std::string{};
    };

    std::array<double, 3> scale{};
    if (calibration)
        scale = {calibration->right.px_per_m, calibration->up.px_per_m,
                 calibration->forward ? calibration->forward->px_per_m : 0.0};
    // The flight's last calibration: the one it ended with is the best one it had.
    for (const auto& row : rows)
        for (std::size_t d = 0; d < 3; ++d)
            if (const std::string text = cell(row, kDirections[d].scale); !text.empty())
                scale[d] = std::atof(text.c_str());
    if (scale[0] == 0.0) return std::nullopt;

    Runs runs;
    for (std::size_t d = 0; d < 3; ++d) {
        double last_s = -1.0;
        for (const auto& row : rows) {
            const std::string at = cell(row, kDirections[d].position);
            const std::string stage = cell(row, "stage");
            if (at.empty() || scale[d] == 0.0 || stage == "remote" || stage.empty()) continue;
            const double time_s = std::atof(cell(row, "time_s").c_str());
            if (runs[d].empty() || time_s - last_s > kGap_s) runs[d].emplace_back();
            runs[d].back().push_back({time_s, std::atof(at.c_str()) / scale[d],
                                      std::atof(cell(row, kDirections[d].command).c_str())});
            last_s = time_s;
        }
    }
    return runs;
}

void print_fits(const std::string& title, const Runs& runs) {
    std::cout << title << "\n";
    for (std::size_t d = 0; d < 3; ++d) {
        const auto fit = lpd::fit_response(runs[d]);
        if (!fit) {
            std::cout << std::format("  {:8} too little data\n", kDirections[d].name);
            continue;
        }
        std::cout << std::format(
            "  {:8} delay {:.2f} s, response {:.2f} s, gain {:.2f}, drift {:+.3f} m/s, gusts "
            "{:.3f} m/s, explains {:.0f}% of the movement\n",
            kDirections[d].name, fit->delay_s, fit->response_s, fit->gain, fit->drift_mps,
            fit->gust_mps, 100.0 * fit->explained);
    }
}

}  // namespace

int main(int argc, char** argv) {
    std::optional<lpd::Calibration> calibration;
    std::vector<std::string> logs;
    for (int i = 1; i < argc; ++i) {
        const std::string arg = argv[i];
        if (arg == "--calibration" && i + 1 < argc) {
            std::ifstream file(argv[++i]);
            const std::string text{std::istreambuf_iterator<char>(file), {}};
            calibration = lpd::calibration_from_text(text);
            if (!calibration) {
                std::cerr << "Could not read " << argv[i] << "\n";
                return 1;
            }
        } else {
            logs.push_back(arg);
        }
    }
    if (logs.empty()) {
        std::cerr << "Usage: lpd_flight_fit [--calibration FILE] LOG.csv [LOG.csv ...]\n";
        return 2;
    }
    Runs all;
    for (const std::string& log : logs) {
        const auto runs = read_log(log, calibration);
        if (!runs) {
            std::cerr << log << ": no usable log, or no scales in it (use --calibration).\n";
            return 1;
        }
        print_fits(log, *runs);
        for (std::size_t d = 0; d < 3; ++d)
            all[d].insert(all[d].end(), (*runs)[d].begin(), (*runs)[d].end());
    }
    if (logs.size() > 1) print_fits("All together", all);
    return 0;
}

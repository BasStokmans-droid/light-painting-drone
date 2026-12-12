#pragma once
// Learns how the real drone answers speed commands, from a flight log, for the simulator: how
// late a command arrives, how fast the speed follows it, and how much the air pushes.

#include <optional>
#include <vector>

namespace lpd {

// One round of a flight, in one direction: where the sensor saw the drone and what was commanded.
struct ResponseSample {
    double time_s = 0.0;
    double at_m = 0.0;
    double command_mps = 0.0;
};
// Rounds without a gap between them. A lost marker or another flight starts a new run.
using ResponseRun = std::vector<ResponseSample>;

struct ResponseFit {
    double delay_s = 0.0;     // SimDroneParams::command_delay_s
    double response_s = 0.0;  // SimDroneParams::response_time_s
    double gain = 0.0;        // how much of the commanded speed it flies; 1 is exactly right
    double drift_mps = 0.0;   // steady push
    double gust_mps = 0.0;    // what neither explains: SimDroneParams::gust_mps
    double explained = 0.0;   // part of the movement the model explains, 0 to 1
    int windows = 0;          // pieces of flight compared
};

// Tries every delay and response time of a simple drone model (as SimDrone) and keeps the one
// whose movement over half a second looks most like the real one. Nothing with less than about
// 10 s of data, or when nothing was commanded.
std::optional<ResponseFit> fit_response(const std::vector<ResponseRun>& runs);

}  // namespace lpd

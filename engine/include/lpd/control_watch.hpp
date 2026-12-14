#pragma once

#include <algorithm>
#include <optional>
#include <string>

namespace lpd {

// Decides when the tracker must stop steering and give the drone back to the remote: when the
// pilot took over, when the tablet is silent, and when a sensor is blind for too long. On
// 2026-12-13 someone stood in front of the front sensor; the code kept steering without seeing
// left and right, and the drone hit a wall.
class ControlWatch {
  public:
    void start(double now_s) {
        steers_s_ = front_s_ = side_s_ = now_s;
        confirmed_ = false;
    }

    // Why to give the drone back now; empty: keep steering. code_steers is what the tablet said
    // last, if it said anything since the previous call.
    std::string check(double now_s, std::optional<bool> code_steers, bool front_sees,
                      bool side_sees) {
        if (code_steers && !*code_steers && confirmed_) return "the remote took over";
        if (code_steers && *code_steers) {
            steers_s_ = now_s;
            confirmed_ = true;
        }
        if (now_s - steers_s_ > kSilence_s)
            return confirmed_ ? "the tablet stopped answering"
                              : "the tablet does not confirm that the code steers";
        if (front_sees) front_s_ = now_s;
        if (side_sees) side_s_ = now_s;
        if (now_s - std::min(front_s_, side_s_) > kBlind_s)
            return front_s_ < side_s_ ? "the front sensor is blind" : "the side sensor is blind";
        return {};
    }

    static constexpr double kSilence_s = 3.0;
    static constexpr double kBlind_s = 5.0;

  private:
    double steers_s_ = 0.0;  // when the tablet last said that the code steers
    double front_s_ = 0.0;   // when each sensor last saw the drone
    double side_s_ = 0.0;
    bool confirmed_ = false;
};

}  // namespace lpd

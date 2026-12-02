#pragma once
// Follows the infrared marker from picture to picture, once the BeaconFinder has found it.
//
// Two steps, as the Oculus does with its headset:
//   1. Find (slow, certain): the BeaconFinder needs the marker standing roughly still for about
//      1.5 s to recognise its blink rhythm.
//   2. Follow (fast): from then on, every picture, the tracker predicts where the marker will be
//      (from where it was and how fast it moved), looks only in a small circle around that spot,
//      and takes the bright spot there. During the marker's short dark moments it keeps
//      predicting. Along the way it checks that the spot still blinks: a lamp never goes dark, so a
//      spot without a dark moment for too long is dropped, and the search starts again.

#include <vector>

#include "beacon_finder.hpp"

namespace rift {

enum class MarkerStatus {
    searching,  // not found yet, or lost: waiting for the BeaconFinder
    seen,       // followed, and visible in this picture
    dark,       // followed, but not visible in this picture: a blink, or briefly hidden
};

struct MarkerState {
    MarkerStatus status = MarkerStatus::searching;
    double x = 0.0;  // where it is; while dark, where it should be
    double y = 0.0;
    double contrast = 0.0;  // how much brighter than its surroundings, in grey levels
    double locked_s = 0.0;  // how long it has been followed without being lost
    int losses = 0;         // how often it was lost since the program started
};

class MarkerTracker {
  public:
    static constexpr int kMinContrast = 5;           // grey levels above the surroundings to count
    static constexpr double kSearchRadius = 30.0;    // pixels around the predicted spot
    static constexpr double kMaxRadius = 150.0;      // the circle never grows beyond this
    static constexpr double kSurpriseSpeed = 600.0;  // px/s it may have sped up by while unseen
    static constexpr double kMaxDarkS = 0.25;        // not seen for longer than this: lost
    static constexpr double kMaxNoBlinkS = 0.75;     // no dark moment for this long: not ours
    static constexpr double kSearchEveryS = 0.1;     // how often the finder searches while lost
    static constexpr double kBlinkPeriodS = 0.25;  // the firmware's rhythm: one blink every 250 ms
    static constexpr double kBlinkDarkS = 0.06;    // each blink 50 ms dark, plus a little margin
    static constexpr double kBlinkEarlyS = 0.01;   // and a little margin before it, too

    // Takes in a new picture and when it arrived (seconds, any steady clock).
    void add_frame(const std::vector<unsigned char>& frame, double time_s);

    const MarkerState& state() const { return state_; }
    const BeaconFinder& finder() const { return finder_; }

  private:
    // The bright spot in a circle around (cx, cy): its centre and contrast. False if the circle
    // is outside the picture.
    struct Look {
        double x = 0.0;
        double y = 0.0;
        double contrast = 0.0;
    };
    bool look(const std::vector<unsigned char>& frame, double cx, double cy, double radius,
              Look& found) const;

    BeaconFinder finder_;
    MarkerState state_;
    double last_search_s_ = -1.0;
    double lock_start_s_ = 0.0;
    double last_seen_s_ = 0.0;
    double seen_x_ = 0.0;  // where it was last seen
    double seen_y_ = 0.0;
    double vx_ = 0.0;  // how fast it moves, in pixels per second
    double vy_ = 0.0;
    double last_blink_s_ = 0.0;    // when it was last not visible
    double blink_start_s_ = -1.0;  // when one of its blinks started; -1: not known yet
    double on_contrast_ = 0.0;     // its usual contrast while on
};

}  // namespace rift

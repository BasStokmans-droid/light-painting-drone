#pragma once
// Follows the infrared marker from picture to picture, once the BeaconFinder has found it.
//
// Two steps, as the Oculus does with its headset:
//   1. Find (slow, certain): the BeaconFinder needs the marker standing roughly still for about
//      1.5 s to recognise its blink rhythm.
//   2. Follow (fast): from then on, every picture, the tracker predicts where the marker will be
//      (from where it was and how fast it moved), looks only in a small circle around that spot,
//      and takes the bright spot nearest to the prediction.
//
// It keeps checking that the spot really is the marker. The marker goes dark every 250 ms, so
// once one blink is seen, the tracker knows when the next ones are due. At those moments it
// doesn't move its position (whatever else is bright nearby gets no chance to take over), but it
// does look whether the spot really went dark. A new spot only counts ("confirmed") after two
// real blinks at the right moments; a spot that stays bright through three expected blinks is a
// lamp: it is dropped and the finder skips that place for a while. A confirmed marker may miss
// twelve (3 s): a blink can be missed for other reasons, like a lost picture or other infrared
// light right next to it. It never jumps to a spot away from where it should be: it is lost then,
// and the finder has to find something that blinks.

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
    bool confirmed = false;  // seen blinking at the right moments at least twice
    double x = 0.0;          // where it is; while dark, where it should be
    double y = 0.0;
    double contrast = 0.0;  // how much brighter than its surroundings, in grey levels
    double locked_s = 0.0;  // how long it has been followed without being lost
    int losses = 0;         // how often it was lost since the program started
    int rejected = 0;       // how many of those were spots that didn't blink (lamps)
};

class MarkerTracker {
  public:
    static constexpr int kMinContrast = 5;           // grey levels above the surroundings to count
    static constexpr double kNearRadius = 15.0;      // pixels around the predicted spot: first look
    static constexpr double kSearchRadius = 30.0;    // and if it isn't there, this far
    static constexpr double kMaxRadius = 150.0;      // the circle never grows beyond this
    static constexpr double kSurpriseSpeed = 150.0;  // px/s a drone may speed up by while unseen
    static constexpr double kRecheckS = 0.5;     // how often to look for a blinking spot above it
    static constexpr double kAboveFloor = 60.0;  // pixels above it to be the real marker
    static constexpr double kSmoothS = 0.05;     // its speed is smoothed over about this long
    static constexpr double kSteadyS = 3.0;  // lit this long without a dark moment: not the marker
    static constexpr double kMaxDarkS = 0.25;     // not seen for longer than this: lost
    static constexpr double kMaxNoBlinkS = 0.75;  // not a single dark moment this long: a lamp
    static constexpr int kMaxMissedBlinks = 3;    // bright through this many blinks: a lamp
    static constexpr int kMaxMissedBlinksConfirmed = 12;  // the same once confirmed: 3 s
    static constexpr int kBlinksToConfirm = 2;
    static constexpr double kSearchEveryS = 0.1;   // how often the finder searches while lost
    static constexpr double kAvoidS = 5.0;         // how long the finder skips a rejected place
    static constexpr double kBlinkPeriodS = 0.25;  // the firmware's rhythm: one blink every 250 ms
    static constexpr double kBlinkDarkS = 0.06;    // each blink 50 ms dark, plus a little margin
    static constexpr double kBlinkEarlyS = 0.01;   // and a little margin before it, too

    // Takes in a new picture and when it arrived (seconds, any steady clock).
    void add_frame(const std::vector<unsigned char>& frame, double time_s);

    const MarkerState& state() const { return state_; }
    const BeaconFinder& finder() const { return finder_; }

    // What happened in the last picture, for finding out why it was lost.
    struct Debug {
        bool expected_dark = false;  // a blink was due, so the position wasn't moved
        double radius = 0.0;         // the search circle
        double look_contrast = 0.0;  // the contrast of what was found in it (0: nothing)
    };
    const Debug& debug() const { return debug_; }

  private:
    // The bright spot in a circle around (cx, cy): its centre and contrast. False if the circle
    // is outside the picture or nothing in it is bright enough.
    struct Look {
        double x = 0.0;
        double y = 0.0;
        double contrast = 0.0;
    };
    bool look(const std::vector<unsigned char>& frame, double cx, double cy, double radius,
              Look& found) const;
    void start_following(double x, double y, double time_s);
    void drop(double time_s, bool not_blinking);
    BeaconSpot find(double time_s);

    struct Avoid {
        double x = 0.0;
        double y = 0.0;
        double until_s = 0.0;
    };

    BeaconFinder finder_;
    // The darkest every pixel has been: in the stretch before this one, and since steady_start_s_.
    std::vector<unsigned char> steady_ = std::vector<unsigned char>(kFrameSize, 255);
    std::vector<unsigned char> darkest_ = std::vector<unsigned char>(kFrameSize, 255);
    double steady_start_s_ = 0.0;
    MarkerState state_;
    Debug debug_;
    std::vector<Avoid> avoid_;  // places of rejected lamps, skipped by the finder for a while
    double last_search_s_ = -1.0;
    double lock_start_s_ = 0.0;
    double last_seen_s_ = 0.0;
    double seen_x_ = 0.0;  // where it was last seen
    double seen_y_ = 0.0;
    double vx_ = 0.0;  // how fast it moves, in pixels per second
    double vy_ = 0.0;
    double on_contrast_ = 0.0;  // its usual contrast while on

    // Its blink timing.
    double blink_start_s_ = -1.0;    // when one of its blinks started; -1: not known yet
    double pending_start_s_ = -1.0;  // an unexpected dark moment, maybe the real timing
    bool in_blink_ = false;          // the last picture was in an expected blink
    bool blink_went_dark_ = false;   // ...and in that blink it was dark at least once
    int confirmed_blinks_ = 0;
    int missed_blinks_ = 0;  // expected blinks in a row in which it stayed bright
};

}  // namespace rift

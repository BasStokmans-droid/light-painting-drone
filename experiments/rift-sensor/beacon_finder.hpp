#pragma once
// Finds the infrared marker by its blink rhythm instead of by its brightness.
//
// The marker goes dark for 50 ms every 250 ms: four times a second. A lamp, the sun or a
// reflection can be much brighter, but none of them flicker at exactly that speed. So the finder
// cuts each picture into 8 x 8 pixel blocks, remembers the last 1.5 seconds of every block's
// brightness, and measures how strongly each block swings at 4 per second. It compares that with
// the swing at 2 and 6 per second, which is what a moving hand or noise gives: the marker swings
// at 4 and hardly at 2 or 6.

#include <array>
#include <cstddef>
#include <vector>

#include "rift_frame.hpp"

namespace rift {

// Where the marker is, if it was found.
struct BeaconSpot {
    bool found = false;
    double x = 0.0;  // in pixels of the full 1280 x 960 picture
    double y = 0.0;
    double strength = 0.0;  // how far the spot's brightness swings at 4 per second, in grey levels
    double ratio = 0.0;     // that swing divided by the swing at 2 or 6 per second
};

class BeaconFinder {
  public:
    static constexpr int kBlock = 8;  // block size in pixels
    static constexpr int kColumns = kWidth / kBlock;
    static constexpr int kRows = kHeight / kBlock;
    static constexpr int kBlocks = kColumns * kRows;

    static constexpr double kBeaconHz = 4.0;                    // the firmware's rhythm: 250 ms
    static constexpr std::array<double, 2> kOtherHz{2.0, 6.0};  // speeds the marker doesn't have
    static constexpr double kWindowS = 1.5;      // how much history one search looks at
    static constexpr double kMinStrength = 0.5;  // grey levels; below this it is noise
    static constexpr double kMinRatio = 3.0;     // at least 3 times stronger at 4 than at 2 or 6

    // Takes in a new picture and when it arrived (seconds, any steady clock).
    void add_frame(const std::vector<unsigned char>& frame, double time_s);

    // Searches the last 1.5 seconds of pictures for the marker, skipping everything within
    // kSkipRadius of the places in `skip` (where a lamp was already rejected). Of several spots
    // that blink it takes the highest: the marker shines on the floor below it, and that blinks
    // too.
    struct Point {
        double x = 0.0;
        double y = 0.0;
    };
    static constexpr double kSkipRadius = 12.0;
    static constexpr double kMinShare = 0.2;  // weaker than this share of the strongest: noise
    BeaconSpot find(const std::vector<Point>& skip = {});

    // The swing at 4 per second of every block, from the last search (for showing it).
    const std::vector<float>& strength_map() const { return strength_; }

  private:
    struct Shot {
        double time_s = 0.0;
        std::vector<float> blocks = std::vector<float>(kBlocks);  // mean brightness per block
    };
    static constexpr std::size_t kHistory = 96;  // more than 1.5 seconds, even at 50 pictures/s

    std::vector<Shot> history_ = std::vector<Shot>(kHistory);
    std::size_t next_ = 0;    // where the next picture goes in history_ (a ring)
    std::size_t stored_ = 0;  // how many pictures are in it, up to kHistory
    std::vector<float> strength_ = std::vector<float>(kBlocks);
};

}  // namespace rift

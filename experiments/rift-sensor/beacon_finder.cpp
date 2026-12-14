#include "beacon_finder.hpp"

#include <algorithm>
#include <cmath>
#include <numbers>
#include <utility>

namespace rift {

void BeaconFinder::add_frame(const std::vector<unsigned char>& frame, double time_s) {
    Shot& shot = history_[next_];
    shot.time_s = time_s;
    std::fill(shot.blocks.begin(), shot.blocks.end(), 0.0f);
    // Add every pixel to its block, row by row.
    for (int y = 0; y < kHeight; ++y) {
        const unsigned char* row = frame.data() + static_cast<std::size_t>(y) * kWidth;
        float* blocks = shot.blocks.data() + static_cast<std::size_t>(y / kBlock) * kColumns;
        for (int x = 0; x < kWidth; ++x) blocks[x / kBlock] += row[x];
    }
    constexpr float kPixelsPerBlock = kBlock * kBlock;
    for (float& b : shot.blocks) b /= kPixelsPerBlock;
    next_ = (next_ + 1) % kHistory;
    stored_ = std::min(stored_ + 1, kHistory);
}

BeaconSpot BeaconFinder::find(const std::vector<Point>& skip) {
    BeaconSpot spot;
    if (stored_ == 0) return spot;

    // The pictures of the last 1.5 seconds, oldest first.
    const double newest = history_[(next_ + kHistory - 1) % kHistory].time_s;
    std::vector<const Shot*> shots;
    for (std::size_t i = 0; i < stored_; ++i) {
        const Shot& shot = history_[(next_ + kHistory - stored_ + i) % kHistory];
        if (newest - shot.time_s <= kWindowS) shots.push_back(&shot);
    }
    if (shots.size() < 12) return spot;  // too little to see a rhythm in
    const double start = shots.front()->time_s;
    const double span = newest - start;
    if (span < 0.6 * kWindowS) return spot;

    // Each picture's weight: small at the start and end of the stretch, large in the middle (a
    // "Hann window"). Without it, the sudden start and end of the stretch look like a flicker of
    // their own.
    constexpr double kTwoPi = 2.0 * std::numbers::pi;
    std::vector<double> weight(shots.size());
    double total_weight = 0.0;
    for (std::size_t k = 0; k < shots.size(); ++k) {
        weight[k] = 0.5 - 0.5 * std::cos(kTwoPi * (shots[k]->time_s - start) / span);
        total_weight += weight[k];
    }

    // Every block's average brightness over the stretch; the swing is measured around it.
    std::vector<float> mean(kBlocks, 0.0f);
    for (std::size_t k = 0; k < shots.size(); ++k) {
        const auto w = static_cast<float>(weight[k] / total_weight);
        const float* v = shots[k]->blocks.data();
        for (int b = 0; b < kBlocks; ++b) mean[static_cast<std::size_t>(b)] += w * v[b];
    }

    // How strongly every block swings at 4, 2 and 6 per second. For each speed, the brightness is
    // multiplied by a cosine and a sine wave of that speed and added up: if the block swings at
    // that speed, the products keep adding up; otherwise they cancel out.
    constexpr std::size_t kSpeeds = 3;
    const std::array<double, kSpeeds> hz{kBeaconHz, kOtherHz[0], kOtherHz[1]};
    std::vector<float> sums(kSpeeds * 2 * kBlocks, 0.0f);  // per speed: cosine sums, sine sums
    for (std::size_t k = 0; k < shots.size(); ++k) {
        std::array<float, kSpeeds * 2> wave{};
        for (std::size_t s = 0; s < kSpeeds; ++s) {
            const double angle = kTwoPi * hz[s] * (shots[k]->time_s - start);
            wave[2 * s] = static_cast<float>(weight[k] * std::cos(angle));
            wave[2 * s + 1] = static_cast<float>(weight[k] * std::sin(angle));
        }
        const float* v = shots[k]->blocks.data();
        for (std::size_t w = 0; w < wave.size(); ++w) {
            float* sum = sums.data() + w * kBlocks;
            const float factor = wave[w];
            for (int b = 0; b < kBlocks; ++b)
                sum[b] += factor * (v[b] - mean[static_cast<std::size_t>(b)]);
        }
    }
    // The size of the swing in grey levels, from a cosine sum and a sine sum.
    const auto swing = [&](std::size_t s, int b) {
        const float c = sums[(2 * s) * kBlocks + static_cast<std::size_t>(b)];
        const float n = sums[(2 * s + 1) * kBlocks + static_cast<std::size_t>(b)];
        return 2.0 * std::sqrt(static_cast<double>(c) * c + static_cast<double>(n) * n) /
               total_weight;
    };

    // The blocks that swing at 4 per second, and clearly harder than at 2 or 6.
    std::vector<std::pair<int, double>> blinking;  // block and ratio, from the top down
    float strongest = 0.0f;
    for (int b = 0; b < kBlocks; ++b) {
        const double beacon = swing(0, b);
        strength_[static_cast<std::size_t>(b)] = static_cast<float>(beacon);
        const double other = std::max(swing(1, b), swing(2, b));
        const double ratio = beacon / (other + 0.1);  // + 0.1: no dividing by almost zero
        if (beacon < kMinStrength || ratio < kMinRatio) continue;
        const double bx = (b % kColumns + 0.5) * kBlock;
        const double by = (b / kColumns + 0.5) * kBlock;
        const bool skipped = std::any_of(skip.begin(), skip.end(), [&](const Point& p) {
            return std::hypot(p.x - bx, p.y - by) < kSkipRadius;
        });
        if (skipped) continue;
        blinking.emplace_back(b, ratio);
        strongest = std::max(strongest, strength_[static_cast<std::size_t>(b)]);
    }
    // The highest spot, and of that spot the strongest block.
    constexpr int kSpotBlocks = 4;
    int top = -1;
    int best = -1;
    double best_ratio = 0.0;
    for (const auto& [b, ratio] : blinking) {
        const float strength = strength_[static_cast<std::size_t>(b)];
        if (strength < kMinShare * strongest) continue;
        if (top < 0) top = b;
        if (b / kColumns - top / kColumns > kSpotBlocks) break;
        if (std::abs(b % kColumns - top % kColumns) > kSpotBlocks) continue;
        if (best >= 0 && strength <= strength_[static_cast<std::size_t>(best)]) continue;
        best = b;
        best_ratio = ratio;
    }
    if (best < 0) return spot;

    // The marker usually covers a few blocks: its centre is the middle of the best block and its
    // neighbours, each counted by how strongly it swings.
    const int best_x = best % kColumns;
    const int best_y = best / kColumns;
    double sum = 0.0;
    double sum_x = 0.0;
    double sum_y = 0.0;
    for (int y = std::max(0, best_y - 1); y <= std::min(kRows - 1, best_y + 1); ++y) {
        for (int x = std::max(0, best_x - 1); x <= std::min(kColumns - 1, best_x + 1); ++x) {
            const double s = strength_[static_cast<std::size_t>(y * kColumns + x)];
            sum += s;
            sum_x += s * (x + 0.5);
            sum_y += s * (y + 0.5);
        }
    }
    spot.found = true;
    spot.x = sum_x / sum * kBlock;
    spot.y = sum_y / sum * kBlock;
    spot.strength = strength_[static_cast<std::size_t>(best)];
    spot.ratio = best_ratio;
    return spot;
}

}  // namespace rift

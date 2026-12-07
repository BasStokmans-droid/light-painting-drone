#pragma once
// The recording file of rift_view (C key), played back by rift_replay. Picture after picture, each
// as the time it arrived (a double, in seconds) followed by its 1280 x 960 grey bytes, as they came
// from the sensor. About 45 MB a second; the files stay out of git (*.rec).

#include <cstdio>
#include <ctime>
#include <string>
#include <vector>

#include "rift_frame.hpp"

namespace rift {

inline void write_recorded(std::FILE* file, double time_s,
                           const std::vector<unsigned char>& frame) {
    std::fwrite(&time_s, sizeof time_s, 1, file);
    std::fwrite(frame.data(), 1, frame.size(), file);
}

// The next picture; false at the end of the file.
inline bool read_recorded(std::FILE* file, double& time_s, std::vector<unsigned char>& frame) {
    frame.resize(kFrameSize);
    return std::fread(&time_s, sizeof time_s, 1, file) == 1 &&
           std::fread(frame.data(), 1, frame.size(), file) == frame.size();
}

// A file name with the sensor and the time in it, e.g. rift_WMTD305C4000EE_20261202-143000.rec.
inline std::string recording_name(const std::string& serial) {
    const std::time_t now = std::time(nullptr);
    std::tm local{};
    localtime_s(&local, &now);
    char stamp[32];
    std::strftime(stamp, sizeof stamp, "%Y%m%d-%H%M%S", &local);
    return "rift_" + serial + "_" + stamp + ".rec";
}

}  // namespace rift

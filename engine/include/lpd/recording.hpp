#pragma once

#include <filesystem>
#include <ostream>
#include <string>
#include <vector>

#include "lpd/color.hpp"
#include "lpd/show.hpp"
#include "lpd/vec3.hpp"

namespace lpd {

// Everything that happened at one time step.
struct Frame {
    double time_s = 0.0;
    Vec3 drone_m;   // where the drone was
    Vec3 target_m;  // where the show wanted it to be
    Rgbw led;
    double error_m = 0.0;
};

// One flight, simulated or real, saved so the viewer can replay it.
struct Recording {
    std::string name;
    std::string source = "sim";  // "sim" or "flight"
    double time_step_s = 0.0;
    Show show;
    std::vector<Cue> cues;
    std::vector<Frame> frames;
};

// Writes the recording as JSON (format "lpd-recording", version 1). The viewer reads this format.
void write_json(const Recording& recording, std::ostream& out);

// Saves to a file, creating missing folders. Returns false if the file could not be written.
bool save_json(const Recording& recording, const std::filesystem::path& path);

}  // namespace lpd

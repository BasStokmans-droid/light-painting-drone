// rift_replay: plays a recording from rift_view (C key) through the marker tracker, without a
// sensor, and prints what the tracker did with every picture. For finding out why it lost the
// marker on the real sensor.
//
//   rift_replay FILE.rec              one line per picture, and a summary
//   rift_replay FILE.rec --save N     also save picture N as rift_replay_N.pgm
//
// Columns: time (s), status (search / seen / dark), confirmed, position, contrast, whether a blink
// was due, the search circle, the contrast of what was found in it, losses and rejected lamps.

#include <algorithm>
#include <cstdio>
#include <fstream>
#include <string>
#include <string_view>
#include <vector>

#include "marker_tracker.hpp"
#include "rift_recording.hpp"

namespace {

void save_pgm(const std::string& path, const std::vector<unsigned char>& frame) {
    std::ofstream file(path, std::ios::binary);
    file << "P5\n" << rift::kWidth << ' ' << rift::kHeight << "\n255\n";
    file.write(reinterpret_cast<const char*>(frame.data()),
               static_cast<std::streamsize>(frame.size()));
}

const char* status_name(rift::MarkerStatus status) {
    switch (status) {
        case rift::MarkerStatus::searching:
            return "search";
        case rift::MarkerStatus::seen:
            return "seen";
        case rift::MarkerStatus::dark:
            return "dark";
    }
    return "?";
}

}  // namespace

int main(int argc, char** argv) {
    if (argc < 2) {
        std::fprintf(stderr, "Usage: rift_replay FILE.rec [--save N]\n");
        return 2;
    }
    int save = -1;
    for (int i = 2; i < argc; ++i) {
        if (std::string_view(argv[i]) == "--save" && i + 1 < argc) save = std::stoi(argv[++i]);
    }
    std::FILE* file = nullptr;
    if (fopen_s(&file, argv[1], "rb") != 0 || file == nullptr) {
        std::fprintf(stderr, "Could not open %s.\n", argv[1]);
        return 1;
    }

    rift::MarkerTracker tracker;
    std::vector<unsigned char> frame;
    double time_s = 0.0;
    double first_s = -1.0;
    int index = 0;
    int seen = 0;
    int dark = 0;
    int searching = 0;
    std::printf("  #    time  status conf      x      y  contr due radius  look lost rej\n");
    while (rift::read_recorded(file, time_s, frame)) {
        if (first_s < 0.0) first_s = time_s;
        tracker.add_frame(frame, time_s);
        const rift::MarkerState& s = tracker.state();
        const rift::MarkerTracker::Debug& d = tracker.debug();
        std::printf("%4d %7.3f  %-6s %4s %6.0f %6.0f %6.1f %3s %6.0f %5.1f %4d %3d\n", index,
                    time_s - first_s, status_name(s.status), s.confirmed ? "yes" : "", s.x, s.y,
                    s.contrast, d.expected_dark ? "yes" : "", d.radius, d.look_contrast, s.losses,
                    s.rejected);
        if (s.status == rift::MarkerStatus::seen) ++seen;
        if (s.status == rift::MarkerStatus::dark) ++dark;
        if (s.status == rift::MarkerStatus::searching) ++searching;
        if (index == save) {
            const std::string path = "rift_replay_" + std::to_string(index) + ".pgm";
            save_pgm(path, frame);
            std::printf("     saved %s\n", path.c_str());
        }
        ++index;
    }
    std::fclose(file);
    const rift::MarkerState& s = tracker.state();
    std::printf(
        "\n%d pictures in %.1f s (%.1f a second): %d seen, %d dark, %d searching; lost %d times, "
        "%d of them lamps rejected.\n",
        index, time_s - first_s, index / std::max(0.001, time_s - first_s), seen, dark, searching,
        s.losses, s.rejected);
    return 0;
}

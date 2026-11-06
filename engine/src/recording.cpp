#include "lpd/recording.hpp"

#include <format>
#include <fstream>
#include <string_view>
#include <system_error>

namespace lpd {
namespace {

// Names come from our own code, but escaping keeps the file valid whatever they contain.
std::string json_string(std::string_view text) {
    std::string out = "\"";
    for (const char c : text) {
        if (c == '"' || c == '\\') out += '\\';
        out += c;
    }
    return out + '"';
}

// Millimetre precision is plenty for positions; it keeps the files small.
std::string json_vec(const Vec3& v) { return std::format("[{:.4f},{:.4f},{:.4f}]", v.x, v.y, v.z); }

std::string json_color(Rgbw c) { return std::format("[{},{},{},{}]", c.r, c.g, c.b, c.w); }

// Writes `[a,b,c]` where each element is produced by `element(item)`.
template <typename Items, typename ToJson>
void write_array(std::ostream& out, const Items& items, ToJson element) {
    out << '[';
    bool first = true;
    for (const auto& item : items) {
        if (!first) out << ',';
        first = false;
        out << element(item);
    }
    out << ']';
}

}  // namespace

void write_json(const Recording& recording, std::ostream& out) {
    out << "{\n";
    out << "  \"format\": \"lpd-recording\",\n  \"version\": 1,\n";
    out << "  \"name\": " << json_string(recording.name) << ",\n";
    out << "  \"source\": " << json_string(recording.source) << ",\n";
    out << std::format("  \"time_step_s\": {},\n", recording.time_step_s);

    out << "  \"plan\": ";
    write_array(out, recording.show.waypoints, [](const Waypoint& wp) {
        return std::format("{{\"t\":{:.4f},\"p\":{},\"c\":{}}}", wp.time_s, json_vec(wp.position_m),
                           json_color(wp.color));
    });
    out << ",\n  \"cues\": ";
    write_array(out, recording.cues, [](const Cue& cue) {
        return std::format("{{\"name\":{},\"start_s\":{:.4f},\"end_s\":{:.4f}}}",
                           json_string(cue.name), cue.start_s, cue.end_s);
    });

    // Frames are stored as parallel arrays ("structure of arrays"): smaller files and faster to
    // load into the viewer's buffers than one object per frame.
    const auto& frames = recording.frames;
    out << ",\n  \"frames\": {\n    \"t\": ";
    write_array(out, frames, [](const Frame& f) { return std::format("{:.4f}", f.time_s); });
    out << ",\n    \"drone\": ";
    write_array(out, frames, [](const Frame& f) { return json_vec(f.drone_m); });
    out << ",\n    \"target\": ";
    write_array(out, frames, [](const Frame& f) { return json_vec(f.target_m); });
    out << ",\n    \"led\": ";
    write_array(out, frames, [](const Frame& f) { return json_color(f.led); });
    out << ",\n    \"error_m\": ";
    write_array(out, frames, [](const Frame& f) { return std::format("{:.4f}", f.error_m); });
    out << "\n  }\n}\n";
}

bool save_json(const Recording& recording, const std::filesystem::path& path) {
    std::error_code ignored;
    if (path.has_parent_path()) std::filesystem::create_directories(path.parent_path(), ignored);
    std::ofstream file(path);
    if (!file) return false;
    write_json(recording, file);
    return static_cast<bool>(file);
}

}  // namespace lpd

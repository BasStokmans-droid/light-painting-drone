// lpd_room_sim: a copy of the real room with a simulated drone in it, for the real tracker. It
// takes the place of the tablet and drone (it receives the speeds) and of rift_view (it sends what
// both sensors would see), so the tracker runs exactly as in a real flight, keys and all, while
// nothing can fly.
//
//   lpd_room_sim
//   lpd_tracker --rift 9770 --bridge 127.0.0.1 --on-site
//
// Add --esp 127.0.0.1 to the tracker and the simulated drone has the light too. The live 3D view
// (viewer/live.html, started with npm run dev) shows the room, the drone and its light.
//
// While the tracker doesn't steer, the drone hovers. "go RIGHT FORWARD UP" (metres) sent to the
// bridge port flies it somewhere, like the pilot with the remote; "quit" stops the program.
//   --room 12        the room of 12 December instead of 13 December
//   --start R F U    where the drone starts
//   --drift R F U    a steady push in m/s, as a real drone slowly drifts (default: none)
//   --seconds S      stop after this long (default: an hour)
//   --log FILE       the drone's true place ten times a second: time_s,right_m,forward_m,up_m,light

#include <algorithm>
#include <chrono>
#include <cstdlib>
#include <format>
#include <fstream>
#include <iostream>
#include <optional>
#include <sstream>
#include <string>
#include <string_view>
#include <thread>

#include "lpd/bridge_link.hpp"
#include "lpd/real_room.hpp"
#include "lpd/udp_receiver.hpp"
#include "lpd/udp_sender.hpp"

namespace {

constexpr std::uint16_t kTrackerPort = 9770;
constexpr std::uint16_t kLightPort = 4210;   // as the ESP32
constexpr std::uint16_t kViewerPort = 9780;  // see viewer/vite.config.ts
constexpr double kSilence_s = 0.3;  // without new speeds the real bridge hovers after this long

std::string sighting(const char* serial, const std::optional<lpd::PixelOffset>& offset,
                     const lpd::LedDetection& home) {
    if (!offset) return std::format("rift {} search 0 0 0", serial);
    // Offsets and simulated pictures count from the middle of the 1280 x 960 picture.
    return std::format("rift {} seen 1 {:.1f} {:.1f}", serial, 640.0 + home.x_px + offset->x_px,
                       480.0 + home.y_px + offset->y_px);
}

std::string as_json(const lpd::Vec3& at) {
    return std::format("[{:.3f},{:.3f},{:.3f}]", at.x, at.y, at.z);
}

double pilot_speed(double from_m, double to_m) {
    return std::clamp(0.8 * (to_m - from_m), -0.3, 0.3);
}

}  // namespace

int main(int argc, char** argv) {
    lpd::RealRoom real = lpd::room_of_13_dec();
    lpd::RiftSimParams room = real.sensors();
    double seconds = 3600.0;
    std::ofstream log;
    for (int i = 1; i < argc; ++i) {
        const std::string_view arg = argv[i];
        if (arg == "--start" && i + 3 < argc) {
            room.start_m = {std::atof(argv[i + 1]), std::atof(argv[i + 2]), std::atof(argv[i + 3])};
            i += 3;
        } else if (arg == "--drift" && i + 3 < argc) {
            room.drone.drift_mps = {std::atof(argv[i + 1]), std::atof(argv[i + 2]),
                                    std::atof(argv[i + 3])};
            i += 3;
        } else if (arg == "--room" && i + 1 < argc) {
            if (std::string_view(argv[++i]) == "12") real = lpd::room_of_12_dec();
            room.front_camera = real.front;
            room.side_camera = real.side;
        } else if (arg == "--seconds" && i + 1 < argc) {
            seconds = std::atof(argv[++i]);
        } else if (arg == "--log" && i + 1 < argc) {
            log.open(argv[++i]);
        } else {
            std::cerr << "Unknown option " << arg << ". See the top of room_sim_main.cpp.\n";
            return 1;
        }
    }

    lpd::RiftSim sim(room);
    const lpd::SpaceCorner home = sim.corner_at({});
    lpd::UdpReceiver bridge(lpd::BridgeLink::kPort);
    lpd::UdpReceiver light(kLightPort);
    lpd::UdpSender tracker("127.0.0.1", kTrackerPort);
    lpd::UdpSender viewer("127.0.0.1", kViewerPort);
    std::string corners;
    for (const lpd::Vec3& corner : real.corners_m)
        corners += (corners.empty() ? "" : ",") + as_json(corner);
    int color[4] = {};
    std::cout << "Simulated room running: no real drone. Start the tracker with --rift "
              << kTrackerPort << " --bridge 127.0.0.1 --on-site\n";

    bool code_steers = false;
    bool front_blocked = false;  // someone stands in front of the front sensor
    lpd::HoldCommand speed;
    double speed_at_s = 0.0;
    lpd::Vec3 pilot_goal_m = room.start_m;
    const auto start = std::chrono::steady_clock::now();
    for (int round = 0; sim.time_s() < seconds; ++round) {
        while (const auto message = bridge.receive()) {
            std::istringstream words(*message);
            std::string name;
            words >> name;
            if (name == "quit") return 0;
            if (name == "vs") {
                std::string on;
                words >> on;
                code_steers = on == "on";
                if (!code_steers) pilot_goal_m = sim.position_m();
            } else if (name == "v") {
                words >> speed.right_mps >> speed.forward_mps >> speed.up_mps;
                speed_at_s = sim.time_s();
            } else if (name == "block") {
                words >> front_blocked;
            } else if (name == "go") {
                words >> pilot_goal_m.x >> pilot_goal_m.y >> pilot_goal_m.z;
            }
        }
        while (const auto message = light.receive()) {
            std::istringstream levels(*message);
            for (int& level : color) levels >> level;
        }
        const lpd::Vec3 at = sim.position_m();
        lpd::HoldCommand command;
        if (!code_steers)
            command = {.right_mps = pilot_speed(at.x, pilot_goal_m.x),
                       .up_mps = pilot_speed(at.z, pilot_goal_m.z),
                       .forward_mps = pilot_speed(at.y, pilot_goal_m.y)};
        else if (sim.time_s() - speed_at_s < kSilence_s)
            command = speed;
        sim.step(command);
        tracker.send(
            sighting("WMTD305C4000QQ", front_blocked ? std::nullopt : sim.front(), home.front));
        tracker.send(sighting("WMTD305C4000EE", sim.side(), home.side));
        if (round % 10 == 0) bridge.answer(std::format(R"({{"virtual_stick":{}}})", code_steers));
        if (round % 2 == 0)
            viewer.send(std::format(
                R"({{"time_s":{:.2f},"drone":{},"light":[{},{},{},{}],"code_steers":{},"corners":[{}]}})",
                sim.time_s(), as_json(at), color[0], color[1], color[2], color[3], code_steers,
                corners));
        if (log && round % 5 == 0)
            log << std::format("{:.2f},{:.3f},{:.3f},{:.3f},{}\n", sim.time_s(), at.x, at.y, at.z,
                               std::max({color[0], color[1], color[2], color[3]}))
                << std::flush;
        std::this_thread::sleep_until(start + std::chrono::duration<double>(sim.time_s()));
    }
    return 0;
}

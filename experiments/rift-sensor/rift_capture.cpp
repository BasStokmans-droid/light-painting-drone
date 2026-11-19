// rift_capture: streams from a Rift CV1 sensor for a while and saves a few frames.
//
//   rift_capture [--seconds N]   stream for N seconds (default 3), save frames as .pgm files
//   rift_capture --watch         also print the brightest spot twice a second (for an IR LED)
//   rift_capture --serial S      use the sensor with this serial number (see rift_probe)
//   rift_capture --transfers N   transfers in flight at once (default 8)
//
// It sends the sensor only the standard UVC stream setup, nothing to the image sensor chip, so
// the sensor runs with the settings it starts up with. Needs libusbK on the sensor (see README).

#include <chrono>
#include <cstdio>
#include <fstream>
#include <string>
#include <string_view>
#include <vector>

#include "rift_stream.hpp"

namespace {

// The brightest pixel of a frame, and how many pixels are at least 100.
struct Brightest {
    int value = 0;
    int x = 0;
    int y = 0;
    int pixels_over_100 = 0;
};

Brightest find_brightest(const std::vector<unsigned char>& frame) {
    Brightest b;
    for (int i = 0; i < rift::kFrameSize; ++i) {
        const int v = frame[static_cast<std::size_t>(i)];
        if (v >= 100) ++b.pixels_over_100;
        if (v > b.value) {
            b.value = v;
            b.x = i % rift::kWidth;
            b.y = i / rift::kWidth;
        }
    }
    return b;
}

// A frame as a plain greyscale picture file (PGM), which most image tools can open.
void save_pgm(const std::string& path, const std::vector<unsigned char>& frame) {
    std::ofstream file(path, std::ios::binary);
    file << "P5\n" << rift::kWidth << ' ' << rift::kHeight << "\n255\n";
    file.write(reinterpret_cast<const char*>(frame.data()),
               static_cast<std::streamsize>(frame.size()));
}

}  // namespace

int main(int argc, char** argv) {
    bool watch = false;
    double seconds = 3.0;
    int transfers = 8;
    std::string serial;  // empty: the first sensor found
    for (int i = 1; i < argc; ++i) {
        const std::string_view arg = argv[i];
        if (arg == "--watch") {
            watch = true;
        } else if (arg == "--serial" && i + 1 < argc) {
            serial = argv[++i];
        } else if (arg == "--transfers" && i + 1 < argc) {
            transfers = std::stoi(argv[++i]);
        } else if (arg == "--seconds" && i + 1 < argc) {
            seconds = std::stod(argv[++i]);
        } else {
            std::fprintf(
                stderr,
                "Usage: rift_capture [--serial S] [--seconds N] [--transfers N] [--watch]\n");
            return 2;
        }
    }

    libusb_context* usb = nullptr;
    if (libusb_init_context(&usb, nullptr, 0) != 0) {
        std::fprintf(stderr, "Could not start libusb.\n");
        return 1;
    }
    int result = 1;
    {
        rift::SensorStream stream;
        if (!stream.start(usb, serial, transfers)) {
            std::fprintf(stderr, "Rift sensor: %s.\n", stream.error().c_str());
        } else {
            std::printf("Streaming from the Rift sensor %s.\n", stream.serial().c_str());
            std::vector<std::vector<unsigned char>> kept;  // a few frames, to save
            const auto start = std::chrono::steady_clock::now();
            double next_report_s = 0.5;
            double now_s = 0.0;
            while (now_s < seconds) {
                timeval wait{0, 100000};
                libusb_handle_events_timeout(usb, &wait);
                now_s =
                    std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count();
                if (kept.size() < 4 &&
                    stream.complete_frames() > 25 * static_cast<int>(kept.size()))
                    kept.push_back(stream.latest_frame());
                if (watch && now_s >= next_report_s && stream.complete_frames() > 0) {
                    const Brightest b = find_brightest(stream.latest_frame());
                    std::printf("%5.1f s  brightest %3d at (%4d, %3d), %6d pixels at 100 or more\n",
                                now_s, b.value, b.x, b.y, b.pixels_over_100);
                    std::fflush(stdout);
                    next_report_s += 0.5;
                }
            }
            std::printf(
                "In %.1f s: %d complete frames (%.1f a second), %d short frames, %d "
                "transfer errors\n",
                now_s, stream.complete_frames(), stream.complete_frames() / now_s,
                stream.short_frames(), stream.transfer_errors());
            for (std::size_t i = 0; i < kept.size(); ++i) {
                const std::string path = "rift_frame_" + std::to_string(i) + ".pgm";
                save_pgm(path, kept[i]);
                std::printf("  saved %s\n", path.c_str());
            }
            result = stream.complete_frames() > 0 ? 0 : 1;
        }
    }  // the stream stops and lets go of the sensor here, before libusb shuts down
    libusb_exit(usb);
    return result;
}

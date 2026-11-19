// rift_capture: starts the Rift CV1 sensor's picture stream over USB and saves a few frames.
//
//   rift_capture --open-only     only open the sensor and claim its interfaces, then let go
//   rift_capture [--seconds N]   stream for N seconds (default 3), save frames as .pgm files
//   rift_capture --watch         also print the brightest spot twice a second (for an IR LED)
//   rift_capture --serial S      use the sensor with this serial number (see rift_probe)
//
// It sends the sensor only the standard UVC stream setup (probe and commit) and nothing to the
// image sensor chip itself, so the sensor runs with whatever settings it starts up with.
// Needs the WinUSB driver on the sensor (see README).
//
// The stream setup and the payload parsing follow the open-source Rift sensor driver by Philipp
// Zabel and Jan Schmidt (OpenHMD, src/drv_oculus_rift/rift-sensor-uvc.c, Boost Software License
// 1.0: https://github.com/thaytan/OpenHMD).

#include <libusb.h>

#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <string>
#include <string_view>
#include <vector>

#include "rift_usb.hpp"

namespace {

constexpr int kControlInterface = 0;
constexpr int kStreamInterface = 1;
constexpr int kStreamAltSetting = 2;
constexpr unsigned char kStreamEndpoint = 0x81;
constexpr int kWidth = 1280;
constexpr int kHeight = 960;
constexpr int kFrameSize = kWidth * kHeight;  // 8-bit grey, one byte per pixel
constexpr unsigned kTimeoutMs = 1000;

// UVC class requests on an interface.
constexpr std::uint8_t kSetCur = 0x01;
constexpr std::uint8_t kGetCur = 0x81;
constexpr std::uint8_t kProbeControl = 1;
constexpr std::uint8_t kCommitControl = 2;

// The UVC "probe/commit" block: how the stream should look. Packed, as it goes over USB.
#pragma pack(push, 1)
struct ProbeCommit {
    std::uint16_t bmHint = 0;
    std::uint8_t bFormatIndex = 1;
    std::uint8_t bFrameIndex = 1;
    std::uint32_t dwFrameInterval = 0;  // in 100 ns
    std::uint16_t wKeyFrameRate = 0;
    std::uint16_t wPFrameRate = 0;
    std::uint16_t wCompQuality = 0;
    std::uint16_t wCompWindowSize = 0;
    std::uint16_t wDelay = 0;
    std::uint32_t dwMaxVideoFrameSize = 0;
    std::uint32_t dwMaxPayloadTransferSize = 0;
    std::uint32_t dwClockFrequency = 0;
    std::uint8_t bmFramingInfo = 0;
};
#pragma pack(pop)

int uvc_request(libusb_device_handle* sensor, bool get, std::uint8_t selector, ProbeCommit& block) {
    // Direction, "class request" and "to an interface", as the three bit groups of one byte.
    const auto type = static_cast<std::uint8_t>(
        static_cast<int>(get ? LIBUSB_ENDPOINT_IN : LIBUSB_ENDPOINT_OUT) |
        static_cast<int>(LIBUSB_REQUEST_TYPE_CLASS) | static_cast<int>(LIBUSB_RECIPIENT_INTERFACE));
    return libusb_control_transfer(
        sensor, type, get ? kGetCur : kSetCur, static_cast<std::uint16_t>(selector << 8),
        kStreamInterface, reinterpret_cast<unsigned char*>(&block), sizeof block, kTimeoutMs);
}

void print_block(const char* label, const ProbeCommit& b) {
    std::printf(
        "%s: format %u, frame %u, interval %u (x100 ns), max frame %u bytes, max payload "
        "%u bytes, clock %u Hz\n",
        label, b.bFormatIndex, b.bFrameIndex, b.dwFrameInterval, b.dwMaxVideoFrameSize,
        b.dwMaxPayloadTransferSize, b.dwClockFrequency);
}

// Puts the packets of the stream back together into frames. Each packet starts with a 12-byte
// UVC header; its lowest flag bit (the frame id) flips when a new frame begins.
struct Assembler {
    std::vector<unsigned char> frame = std::vector<unsigned char>(kFrameSize);
    int filled = 0;
    int frame_id = -1;
    int complete_frames = 0;
    int short_frames = 0;
    int bad_headers = 0;
    int error_packets = 0;
    std::vector<std::vector<unsigned char>> kept;  // a few frames, to save

    void packet(const unsigned char* data, int length) {
        if (length <= 12) return;  // empty, or only a header
        const int header = data[0];
        const int flags = data[1];
        if (header != 12) {
            ++bad_headers;
            return;
        }
        if (flags & 0x40) {
            ++error_packets;
            return;
        }
        const int id = flags & 0x01;
        if (id != frame_id) {
            if (filled > 0) ++short_frames;
            frame_id = id;
            filled = 0;
        }
        const int payload = length - header;
        if (filled + payload > kFrameSize) {
            filled = 0;  // overflow: start again with the next frame
            return;
        }
        std::memcpy(frame.data() + filled, data + header, static_cast<std::size_t>(payload));
        filled += payload;
        if (filled == kFrameSize) {
            ++complete_frames;
            if (complete_frames % 25 == 1 && kept.size() < 4) kept.push_back(frame);
            find_brightest();
            filled = 0;
        }
    }

    // The brightest pixel of the last complete frame, and how many pixels are at least 100:
    // enough to see whether an infrared LED shows up, and where.
    int brightest = 0;
    int brightest_x = 0;
    int brightest_y = 0;
    int pixels_over_100 = 0;

    void find_brightest() {
        brightest = 0;
        pixels_over_100 = 0;
        for (int i = 0; i < kFrameSize; ++i) {
            const int v = frame[static_cast<std::size_t>(i)];
            if (v >= 100) ++pixels_over_100;
            if (v > brightest) {
                brightest = v;
                brightest_x = i % kWidth;
                brightest_y = i / kWidth;
            }
        }
    }
};

struct Stream {
    Assembler assembler;
    bool stopping = false;
    int active = 0;
    int transfer_errors = 0;
    int last_error_status = 0;  // the libusb status of the last failed transfer
};

const char* status_name(int status) {
    switch (status) {
        case LIBUSB_TRANSFER_COMPLETED:
            return "completed";
        case LIBUSB_TRANSFER_ERROR:
            return "error";
        case LIBUSB_TRANSFER_TIMED_OUT:
            return "timed out";
        case LIBUSB_TRANSFER_CANCELLED:
            return "cancelled";
        case LIBUSB_TRANSFER_STALL:
            return "stall";
        case LIBUSB_TRANSFER_NO_DEVICE:
            return "no device";
        case LIBUSB_TRANSFER_OVERFLOW:
            return "overflow";
    }
    return "?";
}

void LIBUSB_CALL on_transfer(libusb_transfer* transfer) {
    auto* stream = static_cast<Stream*>(transfer->user_data);
    if (transfer->status != LIBUSB_TRANSFER_COMPLETED) {
        if (transfer->status != LIBUSB_TRANSFER_CANCELLED) {
            ++stream->transfer_errors;
            stream->last_error_status = transfer->status;
        }
        --stream->active;
        return;
    }
    for (int i = 0; i < transfer->num_iso_packets; ++i) {
        const auto& packet = transfer->iso_packet_desc[i];
        if (packet.status != LIBUSB_TRANSFER_COMPLETED) continue;
        stream->assembler.packet(
            libusb_get_iso_packet_buffer_simple(transfer, static_cast<unsigned>(i)),
            static_cast<int>(packet.actual_length));
    }
    if (stream->stopping || libusb_submit_transfer(transfer) != 0) --stream->active;
}

// A frame as a plain greyscale picture file (PGM), which almost any image tool can open.
void save_pgm(const std::string& path, const std::vector<unsigned char>& frame) {
    std::ofstream file(path, std::ios::binary);
    file << "P5\n" << kWidth << ' ' << kHeight << "\n255\n";
    file.write(reinterpret_cast<const char*>(frame.data()),
               static_cast<std::streamsize>(frame.size()));
}

void print_brightness(const std::vector<unsigned char>& frame, int number) {
    int lowest = 255, highest = 0, bright = 0;
    double sum = 0.0;
    for (unsigned char v : frame) {
        lowest = v < lowest ? v : lowest;
        highest = v > highest ? v : highest;
        sum += v;
        if (v >= 200) ++bright;
    }
    std::printf("  frame %d: brightness %d..%d, average %.1f, %d pixels at 200 or more\n", number,
                lowest, highest, sum / static_cast<double>(frame.size()), bright);
}

int stream_frames(libusb_context* usb, libusb_device_handle* sensor, double seconds,
                  int transfer_count, bool watch) {
    ProbeCommit block;
    block.bFrameIndex = 4;
    block.dwFrameInterval = 192000;  // 19.2 ms: about 52 frames a second
    block.dwMaxVideoFrameSize = kFrameSize;
    block.dwMaxPayloadTransferSize = 3072;
    block.dwClockFrequency = 40000000;
    print_block("Asking for", block);
    if (uvc_request(sensor, false, kProbeControl, block) < 0) {
        std::fprintf(stderr, "PROBE (set) failed.\n");
        return 1;
    }
    if (uvc_request(sensor, true, kProbeControl, block) < 0) {
        std::fprintf(stderr, "PROBE (get) failed.\n");
        return 1;
    }
    print_block("Sensor offers", block);
    if (uvc_request(sensor, false, kCommitControl, block) < 0) {
        std::fprintf(stderr, "COMMIT failed.\n");
        return 1;
    }
    if (const int ret =
            libusb_set_interface_alt_setting(sensor, kStreamInterface, kStreamAltSetting);
        ret != 0) {
        std::fprintf(stderr, "Could not switch the stream on (alt setting): %s\n",
                     libusb_error_name(ret));
        return 1;
    }
    const int packet_size =
        libusb_get_max_iso_packet_size(libusb_get_device(sensor), kStreamEndpoint);
    std::printf("Isochronous packets of %d bytes\n", packet_size);
    if (packet_size <= 0) return 1;

    const int kTransfers = transfer_count;  // transfers in flight at once
    constexpr int kPacketsPerTransfer = 32;
    Stream stream;
    std::vector<libusb_transfer*> transfers;
    std::vector<std::vector<unsigned char>> buffers(kTransfers);
    for (int i = 0; i < kTransfers; ++i) {
        libusb_transfer* transfer = libusb_alloc_transfer(kPacketsPerTransfer);
        buffers[i].resize(static_cast<std::size_t>(packet_size) * kPacketsPerTransfer);
        libusb_fill_iso_transfer(transfer, sensor, kStreamEndpoint, buffers[i].data(),
                                 static_cast<int>(buffers[i].size()), kPacketsPerTransfer,
                                 on_transfer, &stream, 0);  // 0: no time limit, wait for data
        libusb_set_iso_packet_lengths(transfer, static_cast<unsigned>(packet_size));
        if (libusb_submit_transfer(transfer) == 0) {
            ++stream.active;
        } else {
            std::fprintf(stderr, "Could not start transfer %d.\n", i);
        }
        transfers.push_back(transfer);
    }

    const auto start = std::chrono::steady_clock::now();
    double next_report_s = 0.5;
    while (true) {
        const double now_s =
            std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count();
        if (now_s >= seconds) break;
        timeval wait{0, 100000};
        libusb_handle_events_timeout(usb, &wait);
        if (watch && now_s >= next_report_s) {  // twice a second: the brightest spot
            const Assembler& a = stream.assembler;
            std::printf("%5.1f s  brightest %3d at (%4d, %3d), %6d pixels at 100 or more\n", now_s,
                        a.brightest, a.brightest_x, a.brightest_y, a.pixels_over_100);
            std::fflush(stdout);
            next_report_s += 0.5;
        }
    }
    const double elapsed =
        std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count();

    // Stop: no more resubmitting, cancel what's in flight, wait until all have come back.
    stream.stopping = true;
    for (libusb_transfer* transfer : transfers) libusb_cancel_transfer(transfer);
    while (stream.active > 0) {
        timeval wait{0, 100000};
        libusb_handle_events_timeout(usb, &wait);
    }
    for (libusb_transfer* transfer : transfers) libusb_free_transfer(transfer);
    libusb_set_interface_alt_setting(sensor, kStreamInterface, 0);  // stream off

    const Assembler& a = stream.assembler;
    std::printf(
        "In %.1f s: %d complete frames (%.1f a second), %d short frames, %d bad headers, "
        "%d error packets, %d transfer errors\n",
        elapsed, a.complete_frames, a.complete_frames / elapsed, a.short_frames, a.bad_headers,
        a.error_packets, stream.transfer_errors);
    if (stream.transfer_errors > 0)
        std::printf("Last transfer error: %s\n", status_name(stream.last_error_status));
    for (std::size_t i = 0; i < a.kept.size(); ++i) {
        const std::string path = "rift_frame_" + std::to_string(i) + ".pgm";
        save_pgm(path, a.kept[i]);
        print_brightness(a.kept[i], static_cast<int>(i));
        std::printf("  saved %s\n", path.c_str());
    }
    return a.complete_frames > 0 ? 0 : 1;
}

}  // namespace

int main(int argc, char** argv) {
    bool open_only = false;
    bool watch = false;
    double seconds = 3.0;
    int transfers = 8;
    std::string serial;  // empty: the first sensor found
    for (int i = 1; i < argc; ++i) {
        const std::string_view arg = argv[i];
        if (arg == "--watch") {
            watch = true;
        } else if (arg == "--open-only") {
            open_only = true;
        } else if (arg == "--serial" && i + 1 < argc) {
            serial = argv[++i];
        } else if (arg == "--transfers" && i + 1 < argc) {
            transfers = std::stoi(argv[++i]);
        } else if (arg == "--seconds" && i + 1 < argc) {
            seconds = std::stod(argv[++i]);
        } else {
            std::fprintf(stderr,
                         "Usage: rift_capture [--open-only] [--serial S] [--seconds N] "
                         "[--transfers N] [--watch]\n");
            return 2;
        }
    }

    libusb_context* usb = nullptr;
    if (libusb_init_context(&usb, nullptr, 0) != 0) {
        std::fprintf(stderr, "Could not start libusb.\n");
        return 1;
    }
    libusb_device_handle* sensor = rift::open_sensor(usb, serial);
    if (sensor == nullptr) {
        std::fprintf(stderr, "Could not open the Rift sensor (is libusbK installed on it?).\n");
        libusb_exit(usb);
        return 1;
    }
    std::printf("Opened the Rift sensor %s.\n", rift::serial_of(libusb_get_device(sensor)).c_str());

    int result = 1;
    const int control = libusb_claim_interface(sensor, kControlInterface);
    const int streaming = libusb_claim_interface(sensor, kStreamInterface);
    std::printf("Claim control interface: %s; claim stream interface: %s\n",
                control == 0 ? "ok" : libusb_error_name(control),
                streaming == 0 ? "ok" : libusb_error_name(streaming));
    if (control == 0 && streaming == 0) {
        result = open_only ? 0 : stream_frames(usb, sensor, seconds, transfers, watch);
    }
    if (streaming == 0) libusb_release_interface(sensor, kStreamInterface);
    if (control == 0) libusb_release_interface(sensor, kControlInterface);
    libusb_close(sensor);
    libusb_exit(usb);
    return result;
}

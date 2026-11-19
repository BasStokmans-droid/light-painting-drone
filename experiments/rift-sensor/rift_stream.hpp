#pragma once
// One Rift CV1 sensor's picture stream over USB: open, set up the stream, collect frames, stop.
// Used by rift_capture and rift_view.
//
// The stream setup and the payload parsing follow the open-source Rift sensor driver by Philipp
// Zabel and Jan Schmidt (OpenHMD, src/drv_oculus_rift/rift-sensor-uvc.c, Boost Software License
// 1.0: https://github.com/thaytan/OpenHMD).

#include <libusb.h>

#include <string>
#include <vector>

namespace rift {

constexpr int kWidth = 1280;
constexpr int kHeight = 960;
constexpr int kFrameSize = kWidth * kHeight;  // 8-bit grey, one byte per pixel

class SensorStream {
  public:
    SensorStream() = default;
    ~SensorStream() { stop(); }
    SensorStream(const SensorStream&) = delete;
    SensorStream& operator=(const SensorStream&) = delete;

    // Opens the sensor with this serial number (empty: the first one found), claims its
    // interfaces, sets up the stream and starts the transfers. Only the standard UVC stream setup
    // is sent, nothing to the image sensor chip. On failure, error() says why.
    bool start(libusb_context* usb, const std::string& serial, int transfers = 8);

    // Stops the stream and lets go of the sensor. Safe to call twice.
    void stop();

    const std::string& serial() const { return serial_; }
    const std::string& error() const { return error_; }

    // The newest complete frame, and how many complete frames have arrived so far. Frames only
    // arrive while the caller lets libusb handle events (libusb_handle_events_timeout).
    const std::vector<unsigned char>& latest_frame() const { return latest_; }
    int complete_frames() const { return complete_; }
    int short_frames() const { return short_; }
    int transfer_errors() const { return transfer_errors_; }

  private:
    static void LIBUSB_CALL on_transfer(libusb_transfer* transfer);
    void take_packet(const unsigned char* data, int length);
    bool fail(const std::string& why);

    libusb_context* usb_ = nullptr;
    libusb_device_handle* handle_ = nullptr;
    bool control_claimed_ = false;
    bool stream_claimed_ = false;
    std::vector<libusb_transfer*> transfers_;
    std::vector<std::vector<unsigned char>> buffers_;
    std::vector<unsigned char> filling_ = std::vector<unsigned char>(kFrameSize);
    std::vector<unsigned char> latest_ = std::vector<unsigned char>(kFrameSize);
    int filled_ = 0;
    int frame_id_ = -1;
    int complete_ = 0;
    int short_ = 0;
    int transfer_errors_ = 0;
    int active_ = 0;
    bool stopping_ = false;
    std::string serial_;
    std::string error_;
};

}  // namespace rift

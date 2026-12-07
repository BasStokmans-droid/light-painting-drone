#include "rift_stream.hpp"

#include <cstdint>
#include <cstring>

#include "rift_usb.hpp"

namespace rift {

namespace {

constexpr int kControlInterface = 0;
constexpr int kStreamInterface = 1;
constexpr int kStreamAltSetting = 2;
constexpr unsigned char kStreamEndpoint = 0x81;
constexpr unsigned kTimeoutMs = 1000;
constexpr int kPacketsPerTransfer = 32;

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
    std::uint8_t bFrameIndex = 4;            // 1280 x 960
    std::uint32_t dwFrameInterval = 192000;  // in 100 ns: 19.2 ms
    std::uint16_t wKeyFrameRate = 0;
    std::uint16_t wPFrameRate = 0;
    std::uint16_t wCompQuality = 0;
    std::uint16_t wCompWindowSize = 0;
    std::uint16_t wDelay = 0;
    std::uint32_t dwMaxVideoFrameSize = kFrameSize;
    std::uint32_t dwMaxPayloadTransferSize = 3072;
    std::uint32_t dwClockFrequency = 40000000;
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

}  // namespace

bool SensorStream::fail(const std::string& why) {
    error_ = why;
    stop();
    return false;
}

bool SensorStream::start(libusb_context* usb, const std::string& serial, int transfers) {
    usb_ = usb;
    handle_ = open_sensor(usb, serial);
    if (handle_ == nullptr) return fail("could not open the sensor (is libusbK installed on it?)");
    serial_ = serial_of(libusb_get_device(handle_));
    control_claimed_ = libusb_claim_interface(handle_, kControlInterface) == 0;
    stream_claimed_ = libusb_claim_interface(handle_, kStreamInterface) == 0;
    if (!control_claimed_ || !stream_claimed_) return fail("could not claim the interfaces");

    ProbeCommit block;
    if (uvc_request(handle_, false, kProbeControl, block) < 0 ||
        uvc_request(handle_, true, kProbeControl, block) < 0 ||
        uvc_request(handle_, false, kCommitControl, block) < 0) {
        return fail("the stream setup (probe/commit) failed");
    }
    if (libusb_set_interface_alt_setting(handle_, kStreamInterface, kStreamAltSetting) != 0)
        return fail("could not switch the stream on");
    const int packet_size =
        libusb_get_max_iso_packet_size(libusb_get_device(handle_), kStreamEndpoint);
    if (packet_size <= 0) return fail("could not read the packet size");

    buffers_.resize(static_cast<std::size_t>(transfers));
    for (int i = 0; i < transfers; ++i) {
        libusb_transfer* transfer = libusb_alloc_transfer(kPacketsPerTransfer);
        auto& buffer = buffers_[static_cast<std::size_t>(i)];
        buffer.resize(static_cast<std::size_t>(packet_size) * kPacketsPerTransfer);
        libusb_fill_iso_transfer(transfer, handle_, kStreamEndpoint, buffer.data(),
                                 static_cast<int>(buffer.size()), kPacketsPerTransfer, on_transfer,
                                 this, 0);
        libusb_set_iso_packet_lengths(transfer, static_cast<unsigned>(packet_size));
        transfers_.push_back(transfer);
        if (libusb_submit_transfer(transfer) == 0) ++active_;
    }
    if (active_ == 0) return fail("no transfer could be started");
    return true;
}

void SensorStream::stop() {
    // No more resubmitting; cancel what's in flight and wait until all of it has come back.
    stopping_ = true;
    for (libusb_transfer* transfer : transfers_) libusb_cancel_transfer(transfer);
    while (active_ > 0 && usb_ != nullptr) {
        timeval wait{0, 100000};
        libusb_handle_events_timeout(usb_, &wait);
    }
    for (libusb_transfer* transfer : transfers_) libusb_free_transfer(transfer);
    transfers_.clear();
    if (handle_ != nullptr) {
        if (stream_claimed_) {
            libusb_set_interface_alt_setting(handle_, kStreamInterface, 0);  // stream off
            libusb_release_interface(handle_, kStreamInterface);
        }
        if (control_claimed_) libusb_release_interface(handle_, kControlInterface);
        libusb_close(handle_);
        handle_ = nullptr;
    }
    control_claimed_ = stream_claimed_ = false;
}

void LIBUSB_CALL SensorStream::on_transfer(libusb_transfer* transfer) {
    auto* self = static_cast<SensorStream*>(transfer->user_data);
    // Stopping, or the sensor was unplugged: this transfer is done for good.
    if (self->stopping_ || transfer->status == LIBUSB_TRANSFER_CANCELLED ||
        transfer->status == LIBUSB_TRANSFER_NO_DEVICE) {
        --self->active_;
        return;
    }
    if (transfer->status == LIBUSB_TRANSFER_COMPLETED) {
        for (int i = 0; i < transfer->num_iso_packets; ++i) {
            const auto& packet = transfer->iso_packet_desc[i];
            if (packet.status != LIBUSB_TRANSFER_COMPLETED) continue;
            self->take_packet(
                libusb_get_iso_packet_buffer_simple(transfer, static_cast<unsigned>(i)),
                static_cast<int>(packet.actual_length));
        }
    } else {
        // An error, for example when the computer collected the packets too late. The frame being
        // put together is missing a piece now: start over with the next one. And send the
        // transfer out again: without that, a few errors in a row stop the whole stream (the
        // picture freezes).
        ++self->transfer_errors_;
        self->filled_ = 0;
    }
    if (libusb_submit_transfer(transfer) != 0) --self->active_;
}

// Puts the packets back together into frames. Each packet starts with a 12-byte UVC header; its
// lowest flag bit (the frame id) flips when a new frame begins.
void SensorStream::take_packet(const unsigned char* data, int length) {
    if (length <= 12) return;  // empty, or only a header
    const int header = data[0];
    const int flags = data[1];
    if (header != 12 || (flags & 0x40)) return;  // not a header we know, or an error packet
    const int id = flags & 0x01;
    if (id != frame_id_) {
        if (filled_ > 0) ++short_;
        frame_id_ = id;
        filled_ = 0;
    }
    const int payload = length - header;
    if (filled_ + payload > kFrameSize) {
        filled_ = 0;  // overflow: start again with the next frame
        return;
    }
    std::memcpy(filling_.data() + filled_, data + header, static_cast<std::size_t>(payload));
    filled_ += payload;
    if (filled_ == kFrameSize) {
        latest_.swap(filling_);
        ++complete_;
        filled_ = 0;
    }
}

}  // namespace rift

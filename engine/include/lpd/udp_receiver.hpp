#pragma once

#include <cstdint>
#include <memory>
#include <optional>
#include <string>

namespace lpd {

// Receives short text messages on one UDP port of this computer, from programs on this same
// computer only (127.0.0.1). It never waits: receive() returns at once, with nothing if no
// message is waiting.
class UdpReceiver {
  public:
    explicit UdpReceiver(std::uint16_t port);
    ~UdpReceiver();

    // One open socket has one owner: copying would close it twice.
    UdpReceiver(const UdpReceiver&) = delete;
    UdpReceiver& operator=(const UdpReceiver&) = delete;

    // The oldest waiting message, or nothing.
    std::optional<std::string> receive();

    // Answers whoever sent the last message received.
    void answer(const std::string& message);

  private:
    struct Impl;  // the operating-system socket details live in the .cpp file
    std::unique_ptr<Impl> impl_;
};

}  // namespace lpd

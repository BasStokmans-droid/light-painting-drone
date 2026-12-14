#pragma once

#include <cstdint>
#include <memory>
#include <optional>
#include <string>

namespace lpd {

// Sends short text messages to one address over UDP. UDP is fire-and-forget: a lost packet is
// simply replaced by the next one, which is what we want for live control.
class UdpSender {
  public:
    UdpSender(const std::string& ipv4_address, std::uint16_t port);
    ~UdpSender();

    // One open socket has one owner: copying would close it twice.
    UdpSender(const UdpSender&) = delete;
    UdpSender& operator=(const UdpSender&) = delete;

    void send(const std::string& message);

    // The oldest waiting answer, or nothing.
    std::optional<std::string> receive();

  private:
    struct Impl;  // the operating-system socket details live in the .cpp file
    std::unique_ptr<Impl> impl_;
};

}  // namespace lpd

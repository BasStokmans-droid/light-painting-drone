#pragma once

#include <cstdint>
#include <memory>
#include <string>

#include "lpd/color.hpp"

namespace lpd {

// Sends LED colours to the ESP32 over UDP as the text "r g b w" (the ESP sketch listens on 4210).
// UDP is fire-and-forget: a lost packet is simply replaced by the next one, which is what we want
// for live control.
class UdpLedLink {
  public:
    UdpLedLink(const std::string& ipv4_address, std::uint16_t port);
    ~UdpLedLink();

    // One open socket has one owner: copying would close it twice.
    UdpLedLink(const UdpLedLink&) = delete;
    UdpLedLink& operator=(const UdpLedLink&) = delete;

    void send(Rgbw color);

  private:
    struct Impl;  // the operating-system socket details live in the .cpp file
    std::unique_ptr<Impl> impl_;
};

}  // namespace lpd

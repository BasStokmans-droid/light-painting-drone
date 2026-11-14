#pragma once

#include <cstdint>
#include <string>

#include "lpd/color.hpp"
#include "lpd/udp_sender.hpp"

namespace lpd {

// Sends LED colours to the ESP32 as the text "r g b w" (the ESP sketch listens on 4210).
class UdpLedLink {
  public:
    UdpLedLink(const std::string& ipv4_address, std::uint16_t port) : sender_(ipv4_address, port) {}

    void send(Rgbw color);

  private:
    UdpSender sender_;
};

}  // namespace lpd

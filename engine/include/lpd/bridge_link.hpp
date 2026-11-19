#pragma once

#include <cstdint>
#include <format>
#include <string>

#include "lpd/udp_sender.hpp"

namespace lpd {

// Sends commands to the bridge app on the tablet, which turns them into DJI Virtual Stick
// commands. If no speed arrives for 0.3 s, the bridge sets the speed to zero by itself: hover.
class BridgeLink {
  public:
    static constexpr std::uint16_t kPort = 9750;

    explicit BridgeLink(const std::string& tablet_ipv4) : sender_(tablet_ipv4, kPort) {}

    // On: our code steers. Off: the remote steers again.
    void virtual_stick(bool on) { sender_.send(on ? "vs on" : "vs off"); }

    // Speeds in m/s, from the drone's point of view. Turning stays zero.
    void send_speed(double right_mps, double forward_mps, double up_mps) {
        sender_.send(std::format("v {:.3f} {:.3f} {:.3f} 0", right_mps, forward_mps, up_mps));
    }

  private:
    UdpSender sender_;
};

}  // namespace lpd

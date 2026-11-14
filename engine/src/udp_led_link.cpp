#include "lpd/udp_led_link.hpp"

namespace lpd {

void UdpLedLink::send(Rgbw color) {
    sender_.send(std::to_string(color.r) + ' ' + std::to_string(color.g) + ' ' +
                 std::to_string(color.b) + ' ' + std::to_string(color.w));
}

}  // namespace lpd

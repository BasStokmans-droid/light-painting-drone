#include "lpd/udp_led_link.hpp"

#include <stdexcept>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <winsock2.h>
#include <ws2tcpip.h>
#else
#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>
#endif

namespace lpd {

#ifdef _WIN32
using NativeSocket = SOCKET;
constexpr NativeSocket kInvalidSocket = INVALID_SOCKET;
#else
using NativeSocket = int;
constexpr NativeSocket kInvalidSocket = -1;
#endif

// Owns the socket. Its destructor also runs if the UdpLedLink constructor throws halfway,
// so nothing leaks.
struct UdpLedLink::Impl {
    bool winsock_started = false;
    NativeSocket socket = kInvalidSocket;
    sockaddr_in target{};

    ~Impl() {
#ifdef _WIN32
        if (socket != kInvalidSocket) closesocket(socket);
        if (winsock_started) WSACleanup();
#else
        if (socket != kInvalidSocket) close(socket);
#endif
    }
};

UdpLedLink::UdpLedLink(const std::string& ipv4_address, std::uint16_t port)
    : impl_(std::make_unique<Impl>()) {
#ifdef _WIN32
    WSADATA wsa_data{};
    if (WSAStartup(MAKEWORD(2, 2), &wsa_data) != 0) {
        throw std::runtime_error("could not start Windows networking (WSAStartup)");
    }
    impl_->winsock_started = true;
#endif
    impl_->socket = ::socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    if (impl_->socket == kInvalidSocket) {
        throw std::runtime_error("could not create a UDP socket");
    }
    impl_->target.sin_family = AF_INET;
    impl_->target.sin_port = htons(port);
    if (inet_pton(AF_INET, ipv4_address.c_str(), &impl_->target.sin_addr) != 1) {
        throw std::invalid_argument("not an IPv4 address: " + ipv4_address);
    }
}

UdpLedLink::~UdpLedLink() = default;

void UdpLedLink::send(Rgbw color) {
    const std::string message = std::to_string(color.r) + ' ' + std::to_string(color.g) + ' ' +
                                std::to_string(color.b) + ' ' + std::to_string(color.w);
    const auto* address = reinterpret_cast<const sockaddr*>(&impl_->target);
    // Fire-and-forget: a failed send is not worth stopping the show for.
#ifdef _WIN32
    sendto(impl_->socket, message.data(), static_cast<int>(message.size()), 0, address,
           static_cast<int>(sizeof(impl_->target)));
#else
    sendto(impl_->socket, message.data(), message.size(), 0, address, sizeof(impl_->target));
#endif
}

}  // namespace lpd

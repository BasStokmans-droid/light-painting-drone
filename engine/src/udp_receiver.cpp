#include "lpd/udp_receiver.hpp"

#include <array>
#include <stdexcept>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <winsock2.h>
#include <ws2tcpip.h>
#else
#include <arpa/inet.h>
#include <fcntl.h>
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

// Owns the socket, like UdpSender::Impl: its destructor also runs if the constructor throws.
struct UdpReceiver::Impl {
    bool winsock_started = false;
    NativeSocket socket = kInvalidSocket;
    sockaddr_in last_sender{};

    ~Impl() {
#ifdef _WIN32
        if (socket != kInvalidSocket) closesocket(socket);
        if (winsock_started) WSACleanup();
#else
        if (socket != kInvalidSocket) close(socket);
#endif
    }
};

UdpReceiver::UdpReceiver(std::uint16_t port) : impl_(std::make_unique<Impl>()) {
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
    // Only this computer can send to it: 127.0.0.1, not the WiFi.
    sockaddr_in address{};
    address.sin_family = AF_INET;
    address.sin_port = htons(port);
    address.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    if (bind(impl_->socket, reinterpret_cast<const sockaddr*>(&address), sizeof(address)) != 0) {
        throw std::runtime_error("could not listen on UDP port " + std::to_string(port) +
                                 " (in use by another program?)");
    }
    // Non-blocking: receive() must never hold up the steering loop.
#ifdef _WIN32
    u_long non_blocking = 1;
    ioctlsocket(impl_->socket, FIONBIO, &non_blocking);
#else
    fcntl(impl_->socket, F_SETFL, fcntl(impl_->socket, F_GETFL, 0) | O_NONBLOCK);
#endif
}

UdpReceiver::~UdpReceiver() = default;

std::optional<std::string> UdpReceiver::receive() {
    std::array<char, 512> buffer{};
    sockaddr_in sender{};
    socklen_t sender_size = sizeof(sender);
    const auto length = recvfrom(impl_->socket, buffer.data(), static_cast<int>(buffer.size()), 0,
                                 reinterpret_cast<sockaddr*>(&sender), &sender_size);
    if (length <= 0) return std::nullopt;  // nothing waiting (or an error: also nothing)
    impl_->last_sender = sender;
    return std::string(buffer.data(), static_cast<std::size_t>(length));
}

void UdpReceiver::answer(const std::string& message) {
    if (impl_->last_sender.sin_port == 0) return;  // nobody sent anything yet
    sendto(impl_->socket, message.data(), static_cast<int>(message.size()), 0,
           reinterpret_cast<const sockaddr*>(&impl_->last_sender), sizeof(impl_->last_sender));
}

}  // namespace lpd

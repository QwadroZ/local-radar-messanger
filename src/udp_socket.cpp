#include "udp_socket.hpp"

namespace {
constexpr std::size_t kReceiveBufferBytes = 2048;
}

UdpSocket::~UdpSocket() {
    close();
}

void UdpSocket::close() noexcept {
    if (sock_ != net::kInvalidSocket) {
        net::close_socket(sock_);
        sock_ = net::kInvalidSocket;
    }
}

bool UdpSocket::open_broadcaster() {
    close();

    sock_ = ::socket(AF_INET, SOCK_DGRAM, 0);
    if (sock_ == net::kInvalidSocket) {
        return false;
    }
    if (!net::set_broadcast(sock_)) {
        close();
        return false;
    }
    return true;
}

bool UdpSocket::open_listener(std::uint16_t port, int recv_timeout_ms) {
    close();

    sock_ = ::socket(AF_INET, SOCK_DGRAM, 0);
    if (sock_ == net::kInvalidSocket) {
        return false;
    }
    if (!net::set_reuse_addr(sock_) || !net::set_timeout(sock_, SO_RCVTIMEO, recv_timeout_ms)) {
        close();
        return false;
    }

    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = ::htonl(INADDR_ANY);
    addr.sin_port = ::htons(port);

    if (::bind(sock_, reinterpret_cast<const sockaddr*>(&addr), static_cast<int>(sizeof(addr))) != 0) {
        close();
        return false;
    }
    return true;
}

bool UdpSocket::send_to(const std::string& ip, std::uint16_t port, const std::string& data) const {
    if (sock_ == net::kInvalidSocket) {
        return false;
    }

    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_port = ::htons(port);
    if (::inet_pton(AF_INET, ip.c_str(), &addr.sin_addr) != 1) {
        return false;
    }

    const int sent = static_cast<int>(::sendto(
        sock_, data.data(), static_cast<int>(data.size()), 0,
        reinterpret_cast<const sockaddr*>(&addr), static_cast<int>(sizeof(addr))));
    return sent == static_cast<int>(data.size());
}

bool UdpSocket::recv_from(std::string& data, std::string& sender_ip) const {
    data.clear();
    sender_ip.clear();
    if (sock_ == net::kInvalidSocket) {
        return false;
    }

    char buffer[kReceiveBufferBytes];
    sockaddr_in from{};
    net::SockLen from_len = sizeof(from);

    const int received = static_cast<int>(::recvfrom(
        sock_, buffer, static_cast<int>(sizeof(buffer)), 0,
        reinterpret_cast<sockaddr*>(&from), &from_len));
    if (received <= 0) {
        return false; // таймаут SO_RCVTIMEO или ошибка
    }

    char ip_text[INET_ADDRSTRLEN]{};
    if (::inet_ntop(AF_INET, &from.sin_addr, ip_text, sizeof(ip_text)) == nullptr) {
        return false;
    }

    data.assign(buffer, static_cast<std::size_t>(received));
    sender_ip = ip_text;
    return true;
}

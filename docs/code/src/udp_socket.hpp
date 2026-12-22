#pragma once

#include "net.hpp"

#include <cstdint>
#include <string>

// RAII-обёртка над UDP-сокетом: дескриптор закрывается в деструкторе.
class UdpSocket {
public:
    UdpSocket() = default;
    ~UdpSocket();

    UdpSocket(const UdpSocket&) = delete;
    UdpSocket& operator=(const UdpSocket&) = delete;

    // Сокет для широковещательной рассылки HELLO (SO_BROADCAST).
    bool open_broadcaster();

    // Сокет для приёма HELLO/BYE на порту port (SO_REUSEADDR + SO_RCVTIMEO).
    bool open_listener(std::uint16_t port, int recv_timeout_ms);

    bool send_to(const std::string& ip, std::uint16_t port, const std::string& data) const;

    // Принимает одну датаграмму; sender_ip берётся из sockaddr_in (recvfrom).
    // false - таймаут ожидания или ошибка.
    bool recv_from(std::string& data, std::string& sender_ip) const;

private:
    void close() noexcept;

    net::Socket sock_ = net::kInvalidSocket;
};

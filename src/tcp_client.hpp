#pragma once

#include "net.hpp"

#include <cstdint>
#include <string>

struct SendResult {
    bool delivered = false;
    std::string reason;
};

// RAII-клиент TCP: подключается к получателю, отправляет MSG, читает ACK,
// закрывает сокет в деструкторе.
class TcpClient {
public:
    TcpClient() = default;
    ~TcpClient();

    TcpClient(const TcpClient&) = delete;
    TcpClient& operator=(const TcpClient&) = delete;

    SendResult send_message(const std::string& ip,
                            std::uint16_t port,
                            const std::string& packet,
                            int timeout_ms = 3000);

private:
    void close() noexcept;

    net::Socket socket_ = net::kInvalidSocket;
};

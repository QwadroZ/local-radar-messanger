#pragma once

#include "net.hpp"

#include <cstdint>
#include <string>
#include <string_view>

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
    static std::string error_text(std::string_view stage, int code);

    // Неблокирующий connect с ожиданием через select: не даём программе зависнуть
    // на системном таймауте, если получатель недоступен.
    static bool connect_with_timeout(net::Socket socket,
                                     const sockaddr_in& addr,
                                     int timeout_ms,
                                     std::string& reason);

    void close() noexcept;

    net::Socket socket_ = net::kInvalidSocket;
};

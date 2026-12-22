#pragma once

#include "net.hpp"

#include <atomic>
#include <cstdint>
#include <mutex>
#include <string>

// RAII-сервер входящих TCP-сообщений: слушает порт, принимает соединение,
// читает одну строку протокола до '\n', печатает MSG и отвечает ACK.
class TcpServer {
public:
    TcpServer(std::string my_id, std::string my_nickname, std::mutex& console_mutex);
    ~TcpServer();

    TcpServer(const TcpServer&) = delete;
    TcpServer& operator=(const TcpServer&) = delete;

    bool start(std::uint16_t port);

    // Цикл приёма подключений; проверяет stop каждые 500 мс (select с таймаутом).
    void run(const std::atomic<bool>& stop);

private:
    // RAII-обёртка клиентского сокета: closesocket/close в деструкторе.
    class SocketGuard {
    public:
        explicit SocketGuard(net::Socket socket) noexcept;
        ~SocketGuard();

        SocketGuard(const SocketGuard&) = delete;
        SocketGuard& operator=(const SocketGuard&) = delete;

        net::Socket get() const noexcept;

    private:
        net::Socket socket_;
    };

    void handle_client(net::Socket client_socket);
    void close() noexcept;

    net::Socket listen_socket_ = net::kInvalidSocket;
    std::string my_id_;
    std::string my_nickname_;
    std::mutex& console_mutex_;
};

#include "tcp_server.hpp"

#include "protocol.hpp"

#include <iostream>
#include <utility>

namespace {

// RAII-обёртка клиентского сокета: closesocket/close в деструкторе.
class SocketGuard {
public:
    explicit SocketGuard(net::Socket socket) noexcept : socket_(socket) {}

    ~SocketGuard() {
        if (socket_ != net::kInvalidSocket) {
            net::close_socket(socket_);
        }
    }

    SocketGuard(const SocketGuard&) = delete;
    SocketGuard& operator=(const SocketGuard&) = delete;

    net::Socket get() const noexcept {
        return socket_;
    }

private:
    net::Socket socket_;
};

} // namespace

TcpServer::TcpServer(std::string my_id, std::string my_nickname, std::mutex& console_mutex)
    : my_id_(std::move(my_id)),
      my_nickname_(std::move(my_nickname)),
      console_mutex_(console_mutex) {}

TcpServer::~TcpServer() {
    close();
}

void TcpServer::close() noexcept {
    if (listen_socket_ != net::kInvalidSocket) {
        net::close_socket(listen_socket_);
        listen_socket_ = net::kInvalidSocket;
    }
}

bool TcpServer::start(std::uint16_t port) {
    close();

    listen_socket_ = ::socket(AF_INET, SOCK_STREAM, 0);
    if (listen_socket_ == net::kInvalidSocket) {
        return false;
    }
    if (!net::set_reuse_addr(listen_socket_)) {
        close();
        return false;
    }

    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = ::htonl(INADDR_ANY);
    addr.sin_port = ::htons(port);

    if (::bind(listen_socket_, reinterpret_cast<const sockaddr*>(&addr), static_cast<int>(sizeof(addr))) != 0) {
        close();
        return false;
    }
    if (::listen(listen_socket_, SOMAXCONN) != 0) {
        close();
        return false;
    }
    return true;
}

void TcpServer::run(const std::atomic<bool>& stop) {
    if (listen_socket_ == net::kInvalidSocket) {
        return;
    }

    while (!stop.load()) {
        fd_set read_set;
        FD_ZERO(&read_set);
        FD_SET(listen_socket_, &read_set);

        timeval timeout{};
        timeout.tv_sec = 0;
        timeout.tv_usec = 500000; // 500 мс: чтобы проверять stop и не зависать в accept

        const int ready = ::select(net::select_nfds(listen_socket_), &read_set, nullptr, nullptr, &timeout);
        if (ready <= 0 || !FD_ISSET(listen_socket_, &read_set)) {
            continue;
        }

        sockaddr_in client_addr{};
        net::SockLen addr_len = sizeof(client_addr);
        const net::Socket client_socket = ::accept(
            listen_socket_, reinterpret_cast<sockaddr*>(&client_addr), &addr_len);
        if (client_socket == net::kInvalidSocket) {
            continue;
        }

        handle_client(client_socket);
    }
}

void TcpServer::handle_client(net::Socket client_socket) {
    SocketGuard guard(client_socket);

    net::set_timeout(guard.get(), SO_RCVTIMEO, 3000);
    net::set_timeout(guard.get(), SO_SNDTIMEO, 3000);

    std::string raw_line;
    if (!net::recv_line(guard.get(), ittop::kMaxPacketBytes, raw_line)) {
        return; // таймаут, обрыв или строка без '\n' длиннее лимита
    }

    const auto packet = ittop::parse_packet(raw_line, true);
    if (!packet.has_value() || packet->type != ittop::PacketType::Msg) {
        return; // битые данные молча отбрасываем
    }

    {
        std::lock_guard<std::mutex> lock(console_mutex_);
        std::cout << "\n[MSG] " << packet->nickname << " (" << packet->sender_id << "): "
                  << packet->payload << '\n' << std::flush;
    }

    const auto ack = ittop::build_ack(my_id_, my_nickname_);
    if (ack.has_value()) {
        net::send_all(guard.get(), *ack);
    }
}

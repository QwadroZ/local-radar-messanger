#include "tcp_client.hpp"

#include "protocol.hpp"

#include <optional>
#include <string_view>

std::string TcpClient::error_text(std::string_view stage, int code) {
    return std::string(stage) + " (код " + std::to_string(code) + ")";
}

// Неблокирующий connect с ожиданием через select: не даём программе зависнуть
// на системном таймауте, если получатель недоступен.
bool TcpClient::connect_with_timeout(net::Socket socket,
                                     const sockaddr_in& addr,
                                     int timeout_ms,
                                     std::string& reason) {
    if (!net::set_non_blocking(socket, true)) {
        reason = error_text("ioctlsocket/fcntl", net::last_error());
        return false;
    }

    const int result = ::connect(socket, reinterpret_cast<const sockaddr*>(&addr), static_cast<int>(sizeof(addr)));
    if (result != 0) {
        const int error = net::last_error();
        if (!net::is_connect_in_progress(error)) {
            reason = error_text("connect", error);
            return false;
        }

        fd_set write_set;
        fd_set error_set;
        FD_ZERO(&write_set);
        FD_ZERO(&error_set);
        FD_SET(socket, &write_set);
        FD_SET(socket, &error_set);

        timeval timeout{};
        timeout.tv_sec = timeout_ms / 1000;
        timeout.tv_usec = (timeout_ms % 1000) * 1000;

        const int ready = ::select(net::select_nfds(socket), nullptr, &write_set, &error_set, &timeout);
        if (ready == 0) {
            reason = "таймаут подключения";
            return false;
        }
        if (ready < 0) {
            reason = error_text("select", net::last_error());
            return false;
        }

        int socket_error = 0;
        net::SockLen error_len = sizeof(socket_error);
        const int opt_result = ::getsockopt(socket, SOL_SOCKET, SO_ERROR,
                                            reinterpret_cast<char*>(&socket_error), &error_len);
        if (opt_result != 0 || socket_error != 0) {
            reason = error_text("connect", socket_error != 0 ? socket_error : net::last_error());
            return false;
        }
    }

    if (!net::set_non_blocking(socket, false)) {
        reason = error_text("ioctlsocket/fcntl", net::last_error());
        return false;
    }
    return true;
}

TcpClient::~TcpClient() {
    close();
}

void TcpClient::close() noexcept {
    if (socket_ != net::kInvalidSocket) {
        net::close_socket(socket_);
        socket_ = net::kInvalidSocket;
    }
}

SendResult TcpClient::send_message(const std::string& ip,
                                   std::uint16_t port,
                                   const std::string& packet,
                                   int timeout_ms) {
    close();

    socket_ = ::socket(AF_INET, SOCK_STREAM, 0);
    if (socket_ == net::kInvalidSocket) {
        return {false, error_text("socket", net::last_error())};
    }

    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_port = ::htons(port);
    if (::inet_pton(AF_INET, ip.c_str(), &addr.sin_addr) != 1) {
        close();
        return {false, "некорректный IP получателя: " + ip};
    }

    std::string reason;
    if (!connect_with_timeout(socket_, addr, timeout_ms, reason)) {
        close();
        return {false, reason};
    }

    net::set_timeout(socket_, SO_RCVTIMEO, timeout_ms);
    net::set_timeout(socket_, SO_SNDTIMEO, timeout_ms);

    if (!net::send_all(socket_, packet)) {
        close();
        return {false, "ошибка отправки MSG"};
    }

    std::string reply;
    if (!net::recv_line(socket_, ittop::kMaxPacketBytes, reply)) {
        close();
        return {false, "не получен ответ ACK"};
    }

    close();

    const std::optional<ittop::Packet> ack = ittop::parse_packet(reply, true);
    if (!ack.has_value() || ack.value().type != ittop::PacketType::Ack) {
        return {false, "получатель прислал некорректный ACK"};
    }
    return {true, ""};
}

#pragma once

// Кроссплатформенный слой системных сокетов:
//   Windows   - Winsock2 (ws2_32.lib)
//   Linux/macOS - BSD sockets
//
// Здесь спрятаны все вызовы сетевого API (socket, bind, listen, accept,
// connect, send, recv, sendto, recvfrom, closesocket/close, WSAStartup/WSACleanup).
// Классы UdpSocket, TcpServer и TcpClient пользуются только этими обёртками,
// а main() не вызывает сетевой API напрямую.

#ifdef _WIN32

#include <WinSock2.h>
#include <WS2tcpip.h>
#include <Windows.h>

#include <cstddef>
#include <string>

namespace net {

using Socket = SOCKET;
using SockLen = int;

inline constexpr Socket kInvalidSocket = INVALID_SOCKET;

inline void close_socket(Socket socket) noexcept {
    ::closesocket(socket);
}

inline int last_error() noexcept {
    return ::WSAGetLastError();
}

inline bool is_connect_in_progress(int error) noexcept {
    return error == WSAEWOULDBLOCK;
}

inline int select_nfds(Socket) noexcept {
    return 0; // в Winsock первый аргумент select игнорируется
}

inline bool set_broadcast(Socket socket) noexcept {
    const BOOL value = TRUE;
    return ::setsockopt(socket, SOL_SOCKET, SO_BROADCAST,
                        reinterpret_cast<const char*>(&value), sizeof(value)) == 0;
}

inline bool set_reuse_addr(Socket socket) noexcept {
    const BOOL value = TRUE;
    return ::setsockopt(socket, SOL_SOCKET, SO_REUSEADDR,
                        reinterpret_cast<const char*>(&value), sizeof(value)) == 0;
}

// option - SO_RCVTIMEO или SO_SNDTIMEO; в Windows значение задаётся в миллисекундах.
inline bool set_timeout(Socket socket, int option, int timeout_ms) noexcept {
    const DWORD value = static_cast<DWORD>(timeout_ms);
    return ::setsockopt(socket, SOL_SOCKET, option,
                        reinterpret_cast<const char*>(&value), sizeof(value)) == 0;
}

inline bool set_non_blocking(Socket socket, bool enable) noexcept {
    u_long mode = enable ? 1 : 0;
    return ::ioctlsocket(socket, FIONBIO, &mode) == 0;
}

inline bool send_all(Socket socket, const std::string& data) noexcept {
    std::size_t total = 0;
    while (total < data.size()) {
        const int sent = ::send(socket, data.data() + total,
                                static_cast<int>(data.size() - total), 0);
        if (sent <= 0) {
            return false;
        }
        total += static_cast<std::size_t>(sent);
    }
    return true;
}

// Читает байты до '\n', но не более max_bytes. Без '\n' в пределах лимита - false.
inline bool recv_line(Socket socket, std::size_t max_bytes, std::string& line) noexcept {
    line.clear();
    char ch = '\0';
    while (line.size() < max_bytes) {
        const int received = ::recv(socket, &ch, 1, 0);
        if (received <= 0) {
            return false;
        }
        line.push_back(ch);
        if (ch == '\n') {
            return true;
        }
    }
    return false;
}

// RAII-обёртка Winsock: WSAStartup в конструкторе, WSACleanup в деструкторе.
class NetSession {
public:
    NetSession() noexcept {
        WSADATA data{};
        const WORD version = 0x0202; // Winsock 2.2
        ok_ = (::WSAStartup(version, &data) == 0);
    }

    ~NetSession() {
        if (ok_) {
            ::WSACleanup();
        }
    }

    NetSession(const NetSession&) = delete;
    NetSession& operator=(const NetSession&) = delete;

    bool is_ok() const noexcept {
        return ok_;
    }

private:
    bool ok_ = false;
};

// Перевод консоли Windows в UTF-8, чтобы русский текст не превращался в "кракозябры".
inline void init_console() noexcept {
    ::SetConsoleCP(CP_UTF8);
    ::SetConsoleOutputCP(CP_UTF8);
}

} // namespace net

#else // POSIX (Linux / macOS)

#include <arpa/inet.h>
#include <cerrno>
#include <fcntl.h>
#include <netinet/in.h>
#include <sys/select.h>
#include <sys/socket.h>
#include <unistd.h>

#include <cstddef>
#include <string>

namespace net {

using Socket = int;
using SockLen = socklen_t;

inline constexpr Socket kInvalidSocket = -1;

inline void close_socket(Socket socket) noexcept {
    ::close(socket);
}

inline int last_error() noexcept {
    return errno;
}

inline bool is_connect_in_progress(int error) noexcept {
    return error == EINPROGRESS;
}

inline int select_nfds(Socket socket) noexcept {
    return socket + 1;
}

inline bool set_broadcast(Socket socket) noexcept {
    const int value = 1;
    return ::setsockopt(socket, SOL_SOCKET, SO_BROADCAST, &value, sizeof(value)) == 0;
}

inline bool set_reuse_addr(Socket socket) noexcept {
    const int value = 1;
    return ::setsockopt(socket, SOL_SOCKET, SO_REUSEADDR, &value, sizeof(value)) == 0;
}

// option - SO_RCVTIMEO или SO_SNDTIMEO; в POSIX значение задаётся структурой timeval.
inline bool set_timeout(Socket socket, int option, int timeout_ms) noexcept {
    timeval value{};
    value.tv_sec = timeout_ms / 1000;
    value.tv_usec = (timeout_ms % 1000) * 1000;
    return ::setsockopt(socket, SOL_SOCKET, option, &value, sizeof(value)) == 0;
}

inline bool set_non_blocking(Socket socket, bool enable) noexcept {
    const int flags = ::fcntl(socket, F_GETFL, 0);
    if (flags < 0) {
        return false;
    }
    const int new_flags = enable ? (flags | O_NONBLOCK) : (flags & ~O_NONBLOCK);
    return ::fcntl(socket, F_SETFL, new_flags) == 0;
}

inline bool send_all(Socket socket, const std::string& data) noexcept {
    int flags = 0;
#ifdef MSG_NOSIGNAL
    flags = MSG_NOSIGNAL; // не роняем процесс SIGPIPE, если получатель закрыл сокет
#endif
    std::size_t total = 0;
    while (total < data.size()) {
        const int sent = static_cast<int>(
            ::send(socket, data.data() + total, data.size() - total, flags));
        if (sent <= 0) {
            return false;
        }
        total += static_cast<std::size_t>(sent);
    }
    return true;
}

// Читает байты до '\n', но не более max_bytes. Без '\n' в пределах лимита - false.
inline bool recv_line(Socket socket, std::size_t max_bytes, std::string& line) noexcept {
    line.clear();
    char ch = '\0';
    while (line.size() < max_bytes) {
        const int received = static_cast<int>(::recv(socket, &ch, 1, 0));
        if (received <= 0) {
            if (received < 0 && last_error() == EINTR) {
                continue;
            }
            return false;
        }
        line.push_back(ch);
        if (ch == '\n') {
            return true;
        }
    }
    return false;
}

// На POSIX инициализация сокетов не требуется, интерфейс сохранён для единообразия.
class NetSession {
public:
    bool is_ok() const noexcept {
        return true;
    }
};

inline void init_console() noexcept {}

} // namespace net

#endif

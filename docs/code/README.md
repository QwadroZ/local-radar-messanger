# Полный код проекта с построчными пояснениями

В этой папке лежит копия всего исходного кода проекта (без тестов) и построчный разбор каждого файла.

- `src/` — точные копии файлов из корневой папки `src/` (для сборки используется именно корневая `src/`, эта папка нужна только для документации).
- `explained/<файл>.md` — таблица «№ строки | строка кода | что происходит» для каждого файла: объяснение есть у каждой строки, включая пустые строки и закрывающие скобки.

## Содержание

| Файл | Полный код | Построчный разбор |
|---|---|---|
| `main.cpp` | [src/main.cpp](src/main.cpp) | [explained/main.cpp.md](explained/main.cpp.md) |
| `net.hpp` | [src/net.hpp](src/net.hpp) | [explained/net.hpp.md](explained/net.hpp.md) |
| `protocol.hpp` | [src/protocol.hpp](src/protocol.hpp) | [explained/protocol.hpp.md](explained/protocol.hpp.md) |
| `protocol.cpp` | [src/protocol.cpp](src/protocol.cpp) | [explained/protocol.cpp.md](explained/protocol.cpp.md) |
| `peer_manager.hpp` | [src/peer_manager.hpp](src/peer_manager.hpp) | [explained/peer_manager.hpp.md](explained/peer_manager.hpp.md) |
| `peer_manager.cpp` | [src/peer_manager.cpp](src/peer_manager.cpp) | [explained/peer_manager.cpp.md](explained/peer_manager.cpp.md) |
| `udp_socket.hpp` | [src/udp_socket.hpp](src/udp_socket.hpp) | [explained/udp_socket.hpp.md](explained/udp_socket.hpp.md) |
| `udp_socket.cpp` | [src/udp_socket.cpp](src/udp_socket.cpp) | [explained/udp_socket.cpp.md](explained/udp_socket.cpp.md) |
| `tcp_server.hpp` | [src/tcp_server.hpp](src/tcp_server.hpp) | [explained/tcp_server.hpp.md](explained/tcp_server.hpp.md) |
| `tcp_server.cpp` | [src/tcp_server.cpp](src/tcp_server.cpp) | [explained/tcp_server.cpp.md](explained/tcp_server.cpp.md) |
| `tcp_client.hpp` | [src/tcp_client.hpp](src/tcp_client.hpp) | [explained/tcp_client.hpp.md](explained/tcp_client.hpp.md) |
| `tcp_client.cpp` | [src/tcp_client.cpp](src/tcp_client.cpp) | [explained/tcp_client.cpp.md](explained/tcp_client.cpp.md) |

Всего: 12 файлов исходного кода, 1332 строки.

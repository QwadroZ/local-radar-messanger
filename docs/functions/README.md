# Таблица функций проекта

Краткое описание всех функций и методов по файлам.

## `src/net.hpp` — кроссплатформенный слой сокетов (пространство имён `net`)

| Функция | Что выполняет |
|---|---|
| `close_socket(Socket)` | Закрывает сокет: `closesocket` в Windows, `close` в POSIX. |
| `last_error()` | Возвращает код последней ошибки сокета: `WSAGetLastError()` / `errno`. |
| `is_connect_in_progress(int error)` | Проверяет, что неблокирующий `connect` ещё выполняется (`WSAEWOULDBLOCK` / `EINPROGRESS`). |
| `select_nfds(Socket)` | Возвращает первый аргумент для `select`: `0` в Windows, `socket + 1` в POSIX. |
| `set_broadcast(Socket)` | Включает опцию `SO_BROADCAST` — разрешает широковещательную отправку. |
| `set_reuse_addr(Socket)` | Включает опцию `SO_REUSEADDR` — разрешает повторно использовать адрес/порт. |
| `set_timeout(Socket, option, timeout_ms)` | Устанавливает таймаут `SO_RCVTIMEO` или `SO_SNDTIMEO` в миллисекундах. |
| `set_non_blocking(Socket, bool enable)` | Переключает сокет в неблокирующий или блокирующий режим. |
| `send_all(Socket, const std::string& data)` | Отправляет все байты строки в цикле, пока не отправит всё или не произойдёт ошибка. |
| `recv_line(Socket, max_bytes, std::string& line)` | Читает байты по одному до `\n`, но не более `max_bytes`; без `\n` возвращает `false`. |
| `NetSession::NetSession()` | Конструктор: вызывает `WSAStartup` в Windows (в POSIX ничего не делает). |
| `NetSession::~NetSession()` | Деструктор: вызывает `WSACleanup` в Windows. |
| `NetSession::is_ok() const` | Возвращает, успешно ли прошла инициализация Winsock. |
| `init_console()` | Переводит консоль Windows в UTF-8 (`SetConsoleCP` / `SetConsoleOutputCP`). |

## `src/protocol.cpp` — протокол ITTOP (пространство имён `ittop`)

| Функция | Что выполняет |
|---|---|
| `type_to_string(PacketType)` | Преобразует тип пакета в строку: `HELLO`, `BYE`, `MSG` или `ACK`. |
| `type_from_string(std::string_view)` | Преобразует строку в `PacketType`; при неизвестном значении возвращает `std::nullopt`. |
| `is_valid_sender_id(std::string_view)` | Проверяет `SENDER_ID`: цифры, при необходимости один суффикс `_N`. |
| `is_valid_nickname(std::string_view)` | Проверяет ник: непустой, не длиннее 64 байт, без `\|` и управляющих символов. |
| `is_valid_text(std::string_view)` | Проверяет текст `MSG`: непустой, без `\r`, `\n`, `\0`. |
| `build_hello(id, nickname)` | Собирает UDP-пакет `HELLO` с пустым payload. |
| `build_bye(id, nickname)` | Собирает UDP-пакет `BYE` с пустым payload. |
| `build_msg(id, nickname, text)` | Собирает TCP-пакет `MSG` с текстом и завершающим `\n`. |
| `build_ack(id, nickname)` | Собирает TCP-пакет `ACK` с пустым payload и завершающим `\n`. |
| `parse_packet(std::string_view raw, bool tcp)` | Разбирает и проверяет строку протокола; возвращает `Packet` или `std::nullopt`. |
| `is_digit(char)` (static) | Проверяет, что символ — цифра от `0` до `9`. |
| `has_forbidden_chars(std::string_view, bool forbid_pipe)` (static) | Проверяет наличие `\0`, `\r`, `\n` и (если нужно) символа `\|`. |
| `is_type_allowed(PacketType, bool tcp)` (static) | Проверяет допустимость типа для транспорта: UDP — `HELLO`/`BYE`, TCP — `MSG`/`ACK`. |
| `build(PacketType, id, nickname, payload, bool tcp)` (static) | Общая сборка пакета с проверкой полей, типа и лимита 1024 байта. |

## `src/peer_manager.cpp` — таблица активных пользователей

| Функция | Что выполняет |
|---|---|
| `PeerManager::upsert(id, nickname, ip)` | Добавляет или обновляет запись о пользователе и время последнего `HELLO`. |
| `PeerManager::remove(id)` | Удаляет пользователя из таблицы (обработка `BYE`). |
| `PeerManager::remove_expired(timeout)` | Удаляет пользователей, от которых не было `HELLO` дольше `timeout`. |
| `PeerManager::find(id) const` | Ищет пользователя по `SENDER_ID`; возвращает `PeerInfo` или `std::nullopt`. |
| `PeerManager::list() const` | Возвращает копию всех записей в виде вектора пар, упорядоченных по `SENDER_ID`. |

## `src/udp_socket.cpp` — UDP-сокет

| Функция | Что выполняет |
|---|---|
| `UdpSocket::~UdpSocket()` | Деструктор: закрывает сокет. |
| `UdpSocket::open_broadcaster()` | Создаёт UDP-сокет и включает `SO_BROADCAST` для рассылки `HELLO`/`BYE`. |
| `UdpSocket::open_listener(port, recv_timeout_ms)` | Создаёт UDP-сокет, включает `SO_REUSEADDR`, ставит таймаут приёма и привязывается к `0.0.0.0:port`. |
| `UdpSocket::send_to(ip, port, data) const` | Отправляет одну UDP-датаграмму на указанный IP и порт. |
| `UdpSocket::recv_from(data, sender_ip) const` | Принимает одну датаграмму, возвращает её текст и IP отправителя. |
| `UdpSocket::close() noexcept` | Закрывает сокет, если он открыт, и сбрасывает дескриптор в `kInvalidSocket`. |

## `src/tcp_server.cpp` — TCP-сервер входящих сообщений

| Функция | Что выполняет |
|---|---|
| `TcpServer::SocketGuard::SocketGuard(net::Socket)` | Конструктор RAII-обёртки: запоминает клиентский сокет. |
| `TcpServer::SocketGuard::~SocketGuard()` | Деструктор: закрывает клиентский сокет. |
| `TcpServer::SocketGuard::get() const` | Возвращает хранящийся сокет. |
| `TcpServer::TcpServer(my_id, my_nickname, console_mutex)` | Конструктор: сохраняет свой ID, ник и ссылку на мьютекс вывода. |
| `TcpServer::~TcpServer()` | Деструктор: закрывает слушающий сокет. |
| `TcpServer::start(port)` | Создаёт TCP-сокет, включает `SO_REUSEADDR`, делает `bind` и `listen`. |
| `TcpServer::run(stop)` | Цикл приёма: `select` с таймаутом 500 мс, `accept` и вызов `handle_client`. |
| `TcpServer::handle_client(client_socket)` | Читает строку, разбирает `MSG`, печатает сообщение и отправляет `ACK`. |
| `TcpServer::close() noexcept` | Закрывает слушающий сокет, если он открыт. |

## `src/tcp_client.cpp` — TCP-клиент отправки сообщений

| Функция | Что выполняет |
|---|---|
| `TcpClient::~TcpClient()` | Деструктор: закрывает сокет. |
| `TcpClient::send_message(ip, port, packet, timeout_ms)` | Подключается к получателю, отправляет `MSG`, ждёт `ACK` и возвращает результат доставки. |
| `TcpClient::error_text(stage, code)` (static) | Формирует строку ошибки вида `connect (код 10060)`. |
| `TcpClient::connect_with_timeout(socket, addr, timeout_ms, reason)` (static) | Выполняет неблокирующий `connect` с ожиданием через `select` и таймаутом. |
| `TcpClient::close() noexcept` | Закрывает сокет, если он открыт. |

## `src/main.cpp` — точка входа и потоки

| Функция | Что выполняет |
|---|---|
| `sleep_interruptible(stop, duration)` | Спит шагами по 100 мс, проверяя флаг `stop` (чтобы `/exit` не ждал 3 секунды). |
| `run_udp_broadcaster(socket, broadcast_ip, my_id, my_nickname, stop)` | Поток 1: каждые 3 с рассылает `HELLO`, при выходе дважды отправляет `BYE`. |
| `run_udp_listener(socket, peers, my_id, stop)` | Поток 2: принимает `HELLO`/`BYE`, обновляет таблицу пиров и удаляет устаревшие записи. |
| `print_peers(peers, console_mutex)` | Выводит список активных пользователей по команде `/list`. |
| `send_msg_command(args, peers, my_id, my_nickname, console_mutex)` | Обрабатывает `/msg`: проверяет аргументы, ищет пира, отправляет сообщение и печатает результат. |
| `main(argc, argv)` | Точка входа: инициализация, разбор аргументов, запуск потоков, чтение команд и корректное завершение. |

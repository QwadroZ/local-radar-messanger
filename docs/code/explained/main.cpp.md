# Разбор кода: `src/main.cpp`

Полный исходный файл: [src/main.cpp](../src/main.cpp)

| № | Строка кода | Что происходит |
|---:|---|---|
| 1 | `#include "peer_manager.hpp"` | Подключает заголовок `peer_manager.hpp` — таблицу пользователей. |
| 2 | `#include "protocol.hpp"` | Подключает заголовок `protocol.hpp` — протокол ITTOP. |
| 3 | `#include "tcp_client.hpp"` | Подключает заголовок `tcp_client.hpp` — TCP-клиент отправки сообщений. |
| 4 | `#include "tcp_server.hpp"` | Подключает заголовок `tcp_server.hpp` — TCP-сервер приёма сообщений. |
| 5 | `#include "udp_socket.hpp"` | Подключает заголовок `udp_socket.hpp` — UDP-сокет. |
| 6 | `(пустая строка)` | Пустая строка — разделитель для читаемости. |
| 7 | `#include <atomic>` | Подключает `<atomic>` — `std::atomic<bool>`. |
| 8 | `#include <chrono>` | Подключает `<chrono>` — длительности и время (`milliseconds`, `seconds`, `steady_clock`). |
| 9 | `#include <iostream>` | Подключает `<iostream>` — `std::cout`, `std::cerr`, `std::cin`. |
| 10 | `#include <mutex>` | Подключает `<mutex>` — `std::mutex`, `std::lock_guard`. |
| 11 | `#include <optional>` | Подключает `<optional>` — `std::optional`. |
| 12 | `#include <string>` | Подключает `<string>` — `std::string`. |
| 13 | `#include <string_view>` | Подключает `<string_view>` — `std::string_view`. |
| 14 | `#include <thread>` | Подключает `<thread>` — `std::thread`, `std::this_thread`. |
| 15 | `#include <utility>` | Подключает `<utility>` — `std::pair`, `std::ref`, `std::cref`. |
| 16 | `#include <vector>` | Подключает `<vector>` — `std::vector`. |
| 17 | `(пустая строка)` | Пустая строка — разделитель для читаемости. |
| 18 | `// Прерываемый сон: проверяем stop каждые 100 мс, чтобы /exit не ждал 3 секунды.` | Комментарий: Прерываемый сон: проверяем stop каждые 100 мс, чтобы /exit не ждал 3 секунды. |
| 19 | `static void sleep_interruptible(const std::atomic<bool>& stop, std::chrono::milliseconds duration) {` | `static void sleep_interruptible` — прерываемый сон; параметры `stop` и `duration`. |
| 20 | `    const std::chrono::milliseconds step(100);` | Шаг проверки флага — 100 мс. |
| 21 | `    for (std::chrono::milliseconds elapsed(0); !stop.load() && elapsed < duration; elapsed += step) {` | Цикл: пока не остановлено и не прошло `duration`, прибавляем по 100 мс. |
| 22 | `        std::this_thread::sleep_for(step);` | Спим 100 мс. |
| 23 | `    }` | Закрывающая фигурная скобка — конец блока. |
| 24 | `}` | Закрывающая фигурная скобка — конец блока. |
| 25 | `(пустая строка)` | Пустая строка — разделитель для читаемости. |
| 26 | `// Поток 1 (UdpBroadcaster): каждые 3 секунды рассылает UDP-маяк HELLO,` | Комментарий: Поток 1 (UdpBroadcaster): каждые 3 секунды рассылает UDP-маяк HELLO, |
| 27 | `// а при выходе отправляет BYE.` | Комментарий: а при выходе отправляет BYE. |
| 28 | `static void run_udp_broadcaster(const UdpSocket& socket,` | `static void run_udp_broadcaster` — поток 1, рассылка `HELLO`/`BYE` (начало сигнатуры). |
| 29 | `                         const std::string& broadcast_ip,` | Параметр `broadcast_ip` — адрес широковещания. |
| 30 | `                         const std::string& my_id,` | Параметр `my_id` — собственный ID. |
| 31 | `                         const std::string& my_nickname,` | Параметр `my_nickname` — собственный ник. |
| 32 | `                         const std::atomic<bool>& stop) {` | Параметр `stop` — флаг остановки; открывается тело функции. |
| 33 | `    const std::optional<std::string> hello = ittop::build_hello(my_id, my_nickname);` | Заранее собираем пакет `HELLO`. |
| 34 | `    const std::optional<std::string> bye = ittop::build_bye(my_id, my_nickname);` | Заранее собираем пакет `BYE`. |
| 35 | `    if (!hello.has_value() \|\| !bye.has_value()) {` | Если хотя бы один пакет не собрался... |
| 36 | `        return;` | ...выходим из потока. |
| 37 | `    }` | Закрывающая фигурная скобка — конец блока. |
| 38 | `(пустая строка)` | Пустая строка — разделитель для читаемости. |
| 39 | `    while (!stop.load()) {` | Пока флаг `stop` не установлен... |
| 40 | `        socket.send_to(broadcast_ip, ittop::kPort, hello.value());` | ...отправляем `HELLO` на `broadcast_ip:49500`. |
| 41 | `        sleep_interruptible(stop, std::chrono::seconds(3));` | Спим 3 секунды прерываемым сном. |
| 42 | `    }` | Закрывающая фигурная скобка — конец блока. |
| 43 | `(пустая строка)` | Пустая строка — разделитель для читаемости. |
| 44 | `    // BYE отправляем дважды: UDP не гарантирует доставку.` | Комментарий: BYE отправляем дважды: UDP не гарантирует доставку. |
| 45 | `    socket.send_to(broadcast_ip, ittop::kPort, bye.value());` | Первая отправка `BYE`. |
| 46 | `    std::this_thread::sleep_for(std::chrono::milliseconds(50));` | Пауза 50 мс. |
| 47 | `    socket.send_to(broadcast_ip, ittop::kPort, bye.value());` | Вторая отправка `BYE`. |
| 48 | `}` | Закрывающая фигурная скобка — конец блока. |
| 49 | `(пустая строка)` | Пустая строка — разделитель для читаемости. |
| 50 | `// Поток 2 (UdpListener): слушает 49500/UDP, отсекает собственные пакеты по SENDER_ID,` | Комментарий: Поток 2 (UdpListener): слушает 49500/UDP, отсекает собственные пакеты по SENDER_ID, |
| 51 | `// обновляет таблицу пользователей и удаляет тех, кого не слышно более 10 секунд.` | Комментарий: обновляет таблицу пользователей и удаляет тех, кого не слышно более 10 секунд. |
| 52 | `static void run_udp_listener(const UdpSocket& socket,` | `static void run_udp_listener` — поток 2, приём UDP (начало сигнатуры). |
| 53 | `                      PeerManager& peers,` | Параметр `peers` — таблица активных пользователей. |
| 54 | `                      const std::string& my_id,` | Параметр `my_id` — собственный ID. |
| 55 | `                      const std::atomic<bool>& stop) {` | Параметр `stop` — флаг остановки; открывается тело функции. |
| 56 | `    std::string raw;` | Строка для сырых данных пакета. |
| 57 | `    std::string sender_ip;` | Строка для IP отправителя. |
| 58 | `(пустая строка)` | Пустая строка — разделитель для читаемости. |
| 59 | `    while (!stop.load()) {` | Пока флаг `stop` не установлен... |
| 60 | `        if (socket.recv_from(raw, sender_ip)) {` | ...если пришла датаграмма (`recv_from` ждёт до 500 мс)... |
| 61 | `            const std::optional<ittop::Packet> packet = ittop::parse_packet(raw, false);` | ...разбираем её как UDP-пакет (`tcp = false`). |
| 62 | `            if (packet.has_value() && packet.value().sender_id != my_id) {` | Если пакет валиден и это не наш собственный ID... |
| 63 | `                if (packet.value().type == ittop::PacketType::Hello) {` | ...если тип `HELLO`... |
| 64 | `                    peers.upsert(packet.value().sender_id, packet.value().nickname, sender_ip);` | ...добавляем или обновляем пользователя в таблице. |
| 65 | `                } else if (packet.value().type == ittop::PacketType::Bye) {` | Иначе если тип `BYE`... |
| 66 | `                    peers.remove(packet.value().sender_id);` | ...удаляем пользователя из таблицы. |
| 67 | `                }` | Закрывающая фигурная скобка — конец блока. |
| 68 | `            }` | Закрывающая фигурная скобка — конец блока. |
| 69 | `        }` | Закрывающая фигурная скобка — конец блока. |
| 70 | `        peers.remove_expired(std::chrono::seconds(10));` | Удаляем записи, не обновлявшиеся дольше 10 секунд. |
| 71 | `    }` | Закрывающая фигурная скобка — конец блока. |
| 72 | `}` | Закрывающая фигурная скобка — конец блока. |
| 73 | `(пустая строка)` | Пустая строка — разделитель для читаемости. |
| 74 | `static void print_peers(const PeerManager& peers, std::mutex& console_mutex) {` | `static void print_peers` — вывод списка пользователей по `/list`. |
| 75 | `    const std::vector<std::pair<std::string, PeerInfo>> list = peers.list();` | Получаем копию списка пиров из `PeerManager`. |
| 76 | `    const std::chrono::steady_clock::time_point now = std::chrono::steady_clock::now();` | Запоминаем текущее монотонное время. |
| 77 | `(пустая строка)` | Пустая строка — разделитель для читаемости. |
| 78 | `    std::lock_guard<std::mutex> lock(console_mutex);` | Захватываем мьютекс консоли. |
| 79 | `    if (list.empty()) {` | Если список пуст... |
| 80 | `        std::cout << "Активных пользователей нет.\n";` | ...печатаем «Активных пользователей нет.». |
| 81 | `        return;` | Выходим. |
| 82 | `    }` | Закрывающая фигурная скобка — конец блока. |
| 83 | `(пустая строка)` | Пустая строка — разделитель для читаемости. |
| 84 | `    std::cout << "Активные пользователи (" << list.size() << "):\n";` | Печатаем заголовок с количеством пользователей. |
| 85 | `    for (const std::pair<std::string, PeerInfo>& entry : list) {` | Цикл по всем записям списка. |
| 86 | `        const std::string& id = entry.first;` | `id` — первый элемент пары (ID пользователя). |
| 87 | `        const PeerInfo& info = entry.second;` | `info` — второй элемент пары (данные пользователя). |
| 88 | `        const std::chrono::seconds::rep age =` | Переменная для возраста записи в секундах. |
| 89 | `            std::chrono::duration_cast<std::chrono::seconds>(now - info.last_seen).count();` | Считаем, сколько секунд прошло с последнего `HELLO`. |
| 90 | `        std::cout << "  " << id << " \| " << info.nickname << " \| " << info.ip << " \| " << age << " с назад\n";` | Печатаем строку `ID \| ник \| IP \| N с назад`. |
| 91 | `    }` | Закрывающая фигурная скобка — конец блока. |
| 92 | `}` | Закрывающая фигурная скобка — конец блока. |
| 93 | `(пустая строка)` | Пустая строка — разделитель для читаемости. |
| 94 | `static void send_msg_command(std::string_view args,` | `static void send_msg_command` — обработка команды `/msg` (начало сигнатуры). |
| 95 | `                      const PeerManager& peers,` | Параметр `peers` — таблица пользователей. |
| 96 | `                      const std::string& my_id,` | Параметр `my_id` — собственный ID. |
| 97 | `                      const std::string& my_nickname,` | Параметр `my_nickname` — собственный ник. |
| 98 | `                      std::mutex& console_mutex) {` | Параметр `console_mutex` — мьютекс вывода; открывается тело функции. |
| 99 | `    while (!args.empty() && args.front() == ' ') {` | Пока в начале аргументов есть пробелы... |
| 100 | `        args.remove_prefix(1);` | ...срезаем по одному символу. |
| 101 | `    }` | Закрывающая фигурная скобка — конец блока. |
| 102 | `(пустая строка)` | Пустая строка — разделитель для читаемости. |
| 103 | `    const std::size_t space_pos = args.find(' ');` | Ищем первый пробел между ID и текстом. |
| 104 | `    if (space_pos == std::string_view::npos) {` | Если пробела нет... |
| 105 | `        std::lock_guard<std::mutex> lock(console_mutex);` | ...захватываем мьютекс консоли. |
| 106 | `        std::cout << "Использование: /msg <SENDER_ID> <текст>\n";` | ...печатаем подсказку по использованию команды. |
| 107 | `        return;` | Выходим. |
| 108 | `    }` | Закрывающая фигурная скобка — конец блока. |
| 109 | `(пустая строка)` | Пустая строка — разделитель для читаемости. |
| 110 | `    const std::string_view target_id = args.substr(0, space_pos);` | `target_id` — часть аргументов до пробела. |
| 111 | `    std::string_view text = args.substr(space_pos + 1);` | `text` — часть аргументов после пробела. |
| 112 | `    while (!text.empty() && text.front() == ' ') {` | Пока в начале текста есть пробелы... |
| 113 | `        text.remove_prefix(1);` | ...срезаем их. |
| 114 | `    }` | Закрывающая фигурная скобка — конец блока. |
| 115 | `(пустая строка)` | Пустая строка — разделитель для читаемости. |
| 116 | `    if (!ittop::is_valid_sender_id(target_id) \|\| !ittop::is_valid_text(text)) {` | Если ID невалиден или текст пустой/с запрещёнными символами... |
| 117 | `        std::lock_guard<std::mutex> lock(console_mutex);` | ...захватываем мьютекс. |
| 118 | `        std::cout << "Некорректный SENDER_ID или пустой текст сообщения.\n";` | ...печатаем сообщение об ошибке. |
| 119 | `        return;` | Выходим. |
| 120 | `    }` | Закрывающая фигурная скобка — конец блока. |
| 121 | `    if (target_id == my_id) {` | Если пытаемся отправить сообщение самому себе... |
| 122 | `        std::lock_guard<std::mutex> lock(console_mutex);` | ...захватываем мьютекс. |
| 123 | `        std::cout << "Нельзя отправить сообщение самому себе.\n";` | ...печатаем предупреждение. |
| 124 | `        return;` | Выходим. |
| 125 | `    }` | Закрывающая фигурная скобка — конец блока. |
| 126 | `(пустая строка)` | Пустая строка — разделитель для читаемости. |
| 127 | `    const std::optional<PeerInfo> peer = peers.find(std::string(target_id));` | Ищем получателя в таблице по ID. |
| 128 | `    if (!peer.has_value()) {` | Если пользователь не найден... |
| 129 | `        std::lock_guard<std::mutex> lock(console_mutex);` | ...захватываем мьютекс. |
| 130 | `        std::cout << "Пользователь " << target_id << " не найден в списке онлайн.\n";` | ...печатаем «не найден в списке онлайн». |
| 131 | `        return;` | Выходим. |
| 132 | `    }` | Закрывающая фигурная скобка — конец блока. |
| 133 | `(пустая строка)` | Пустая строка — разделитель для читаемости. |
| 134 | `    const std::optional<std::string> packet = ittop::build_msg(my_id, my_nickname, text);` | Собираем пакет `MSG`. |
| 135 | `    if (!packet.has_value()) {` | Если пакет не собрался (превышен лимит 1024 байта)... |
| 136 | `        std::lock_guard<std::mutex> lock(console_mutex);` | ...захватываем мьютекс. |
| 137 | `        std::cout << "Ошибка: сообщение превышает лимит " << ittop::kMaxPacketBytes << " байт.\n";` | ...печатаем сообщение об ошибке. |
| 138 | `        return;` | Выходим. |
| 139 | `    }` | Закрывающая фигурная скобка — конец блока. |
| 140 | `(пустая строка)` | Пустая строка — разделитель для читаемости. |
| 141 | `    TcpClient client;` | Создаём TCP-клиент. |
| 142 | `    const SendResult result = client.send_message(peer.value().ip, ittop::kPort, packet.value());` | Отправляем сообщение получателю: IP, порт 49500, пакет; получаем результат. |
| 143 | `(пустая строка)` | Пустая строка — разделитель для читаемости. |
| 144 | `    std::lock_guard<std::mutex> lock(console_mutex);` | Захватываем мьютекс для печати результата. |
| 145 | `    if (result.delivered) {` | Если сообщение доставлено... |
| 146 | `        std::cout << "Доставлено (" << peer.value().nickname << ", " << peer.value().ip << ")\n";` | ...печатаем «Доставлено (ник, IP)». |
| 147 | `    } else {` | Иначе... |
| 148 | `        std::cout << "Не доставлено: " << result.reason << '\n';` | ...печатаем «Не доставлено: причина». |
| 149 | `    }` | Закрывающая фигурная скобка — конец блока. |
| 150 | `}` | Закрывающая фигурная скобка — конец блока. |
| 151 | `(пустая строка)` | Пустая строка — разделитель для читаемости. |
| 152 | `int main(int argc, char* argv[]) {` | `main` — точка входа; `argc` — количество аргументов, `argv` — массив строк. |
| 153 | `    net::init_console();` | Переводим консоль в UTF-8. |
| 154 | `(пустая строка)` | Пустая строка — разделитель для читаемости. |
| 155 | `    net::NetSession session;` | Создаём `NetSession` — инициализация Winsock по RAII. |
| 156 | `    if (!session.is_ok()) {` | Если инициализация не удалась... |
| 157 | `        std::cerr << "Ошибка инициализации Winsock.\n";` | ...печатаем ошибку в `std::cerr`. |
| 158 | `        return 1;` | Возвращаем код 1. |
| 159 | `    }` | Закрывающая фигурная скобка — конец блока. |
| 160 | `(пустая строка)` | Пустая строка — разделитель для читаемости. |
| 161 | `    std::vector<std::string> arguments;` | Вектор аргументов командной строки. |
| 162 | `    arguments.reserve(static_cast<std::size_t>(argc));` | Резервируем место под `argc` элементов. |
| 163 | `    for (int i = 0; i < argc; i++) {` | Цикл по всем аргументам. |
| 164 | `        arguments.push_back(argv[i]);` | Копируем очередной `argv[i]` в вектор. |
| 165 | `    }` | Закрывающая фигурная скобка — конец блока. |
| 166 | `(пустая строка)` | Пустая строка — разделитель для читаемости. |
| 167 | `    // Аргументы запуска: [broadcast_ip] [sender_id] [nickname]` | Комментарий: Аргументы запуска: [broadcast_ip] [sender_id] [nickname] |
| 168 | `    const std::string broadcast_ip =` | `broadcast_ip` — адрес для широковещательной рассылки. |
| 169 | `        (arguments.size() >= 2 && !arguments.at(1).empty()) ? arguments.at(1) : std::string(ittop::kDefaultBroadcast);` | Берём `arguments.at(1)`, если он есть и непустой, иначе значение по умолчанию. |
| 170 | `    const std::string my_id =` | `my_id` — идентификатор узла. |
| 171 | `        (arguments.size() >= 3 && !arguments.at(2).empty()) ? arguments.at(2) : std::string(ittop::kDefaultSenderId);` | Берём `arguments.at(2)` или значение по умолчанию. |
| 172 | `    const std::string my_nickname =` | `my_nickname` — ник узла. |
| 173 | `        (arguments.size() >= 4 && !arguments.at(3).empty()) ? arguments.at(3) : std::string(ittop::kDefaultNickname);` | Берём `arguments.at(3)` или значение по умолчанию. |
| 174 | `(пустая строка)` | Пустая строка — разделитель для читаемости. |
| 175 | `    if (!ittop::is_valid_sender_id(my_id) \|\| !ittop::is_valid_nickname(my_nickname)) {` | Если ID или ник невалидны... |
| 176 | `        std::cerr << "Некорректный SENDER_ID или NICKNAME (в нике запрещён символ '\|').\n";` | ...печатаем ошибку в `std::cerr`. |
| 177 | `        return 1;` | Возвращаем код 1. |
| 178 | `    }` | Закрывающая фигурная скобка — конец блока. |
| 179 | `(пустая строка)` | Пустая строка — разделитель для читаемости. |
| 180 | `    PeerManager peers;` | Создаём таблицу активных пользователей. |
| 181 | `    std::mutex console_mutex;` | Создаём мьютекс для защиты консоли. |
| 182 | `    std::atomic<bool> stop{false};` | Создаём атомарный флаг остановки, изначально `false`. |
| 183 | `(пустая строка)` | Пустая строка — разделитель для читаемости. |
| 184 | `    UdpSocket broadcaster;` | Создаём UDP-сокет для рассылки. |
| 185 | `    if (!broadcaster.open_broadcaster()) {` | Если не удалось открыть сокет рассылки... |
| 186 | `        std::cerr << "Не удалось открыть UDP-сокет для рассылки HELLO.\n";` | ...печатаем ошибку. |
| 187 | `        return 1;` | Возвращаем код 1. |
| 188 | `    }` | Закрывающая фигурная скобка — конец блока. |
| 189 | `(пустая строка)` | Пустая строка — разделитель для читаемости. |
| 190 | `    UdpSocket listener;` | Создаём UDP-сокет для приёма. |
| 191 | `    if (!listener.open_listener(ittop::kPort, 500)) {` | Если не удалось занять 49500/UDP (таймаут приёма 500 мс)... |
| 192 | `        std::cerr << "Не удалось занять порт " << ittop::kPort << "/UDP.\n";` | ...печатаем ошибку. |
| 193 | `        return 1;` | Возвращаем код 1. |
| 194 | `    }` | Закрывающая фигурная скобка — конец блока. |
| 195 | `(пустая строка)` | Пустая строка — разделитель для читаемости. |
| 196 | `    TcpServer server(my_id, my_nickname, console_mutex);` | Создаём TCP-сервер со своим ID, ником и мьютексом консоли. |
| 197 | `    if (!server.start(ittop::kPort)) {` | Если не удалось занять 49500/TCP... |
| 198 | `        std::cerr << "Не удалось занять порт " << ittop::kPort << "/TCP.\n";` | ...печатаем ошибку. |
| 199 | `        return 1;` | Возвращаем код 1. |
| 200 | `    }` | Закрывающая фигурная скобка — конец блока. |
| 201 | `(пустая строка)` | Пустая строка — разделитель для читаемости. |
| 202 | `    // Потоки 1-3; поток 4 - main (чтение команд с терминала).` | Комментарий: Потоки 1-3; поток 4 - main (чтение команд с терминала). |
| 203 | `    std::thread broadcaster_thread(run_udp_broadcaster, std::cref(broadcaster), std::cref(broadcast_ip),` | Поток 1 — рассылка `HELLO`/`BYE`; аргументы передаются по ссылке через `std::cref`. |
| 204 | `                                   std::cref(my_id), std::cref(my_nickname), std::cref(stop));` | Продолжение списка аргументов потока 1. |
| 205 | `    std::thread listener_thread(run_udp_listener, std::cref(listener), std::ref(peers),` | Поток 2 — приём UDP; `peers` передаётся по ссылке через `std::ref`. |
| 206 | `                                std::cref(my_id), std::cref(stop));` | Продолжение списка аргументов потока 2. |
| 207 | `    std::thread server_thread(&TcpServer::run, &server, std::cref(stop));` | Поток 3 — метод `TcpServer::run` для объекта `server`; `stop` по ссылке. |
| 208 | `(пустая строка)` | Пустая строка — разделитель для читаемости. |
| 209 | `    {` | Блок для вывода стартового баннера. |
| 210 | `        std::lock_guard<std::mutex> lock(console_mutex);` | Захватываем мьютекс консоли. |
| 211 | `        std::cout << "ITTOP чат запущен: ID=" << my_id << ", ник=" << my_nickname` | Печатаем строку запуска: ID и ник. |
| 212 | `                  << ", порт=" << ittop::kPort << ", broadcast=" << broadcast_ip << "\n";` | Продолжение строки: порт и адрес broadcast. |
| 213 | `        std::cout << "Команды: /list, /msg <SENDER_ID> <текст>, /exit\n";` | Печатаем список доступных команд. |
| 214 | `    }` | Закрывающая фигурная скобка — конец блока. |
| 215 | `(пустая строка)` | Пустая строка — разделитель для читаемости. |
| 216 | `    std::string line;` | Строка для ввода команды. |
| 217 | `    while (std::getline(std::cin, line)) {` | Читаем строки из `std::cin`, пока ввод доступен. |
| 218 | `        if (!line.empty() && line.back() == '\r') {` | Если в конце строки есть `\r` (перевод строки Windows)... |
| 219 | `            line.pop_back();` | ...убираем его. |
| 220 | `        }` | Закрывающая фигурная скобка — конец блока. |
| 221 | `        if (line.empty()) {` | Если строка пустая... |
| 222 | `            continue;` | ...пропускаем её. |
| 223 | `        }` | Закрывающая фигурная скобка — конец блока. |
| 224 | `        if (line == "/exit") {` | Если команда `/exit`... |
| 225 | `            break;` | ...выходим из цикла чтения команд. |
| 226 | `        }` | Закрывающая фигурная скобка — конец блока. |
| 227 | `        if (line == "/list") {` | Если команда `/list`... |
| 228 | `            print_peers(peers, console_mutex);` | ...вызываем `print_peers`. |
| 229 | `            continue;` | Переходим к следующей команде. |
| 230 | `        }` | Закрывающая фигурная скобка — конец блока. |
| 231 | `        if (line.rfind("/msg", 0) == 0 && (line.size() == 4 \|\| line.at(4) == ' ')) {` | Если строка начинается с `/msg` и после него конец строки или пробел... |
| 232 | `            send_msg_command(std::string_view(line).substr(4), peers, my_id, my_nickname, console_mutex);` | ...вызываем обработчик `/msg`, передавая аргументы после `/msg`. |
| 233 | `            continue;` | Переходим к следующей команде. |
| 234 | `        }` | Закрывающая фигурная скобка — конец блока. |
| 235 | `(пустая строка)` | Пустая строка — разделитель для читаемости. |
| 236 | `        std::lock_guard<std::mutex> lock(console_mutex);` | Захватываем мьютекс консоли. |
| 237 | `        std::cout << "Неизвестная команда. Доступны: /list, /msg <SENDER_ID> <текст>, /exit\n";` | Печатаем сообщение о неизвестной команде. |
| 238 | `    }` | Закрывающая фигурная скобка — конец блока. |
| 239 | `(пустая строка)` | Пустая строка — разделитель для читаемости. |
| 240 | `    stop.store(true);` | Устанавливаем флаг остановки — фоновые потоки начинают завершаться. |
| 241 | `    broadcaster_thread.join();` | Ждём завершения потока 1 (`join`). |
| 242 | `    listener_thread.join();` | Ждём завершения потока 2. |
| 243 | `    server_thread.join();` | Ждём завершения потока 3. |
| 244 | `(пустая строка)` | Пустая строка — разделитель для читаемости. |
| 245 | `    {` | Блок для финального сообщения. |
| 246 | `        std::lock_guard<std::mutex> lock(console_mutex);` | Захватываем мьютекс консоли. |
| 247 | `        std::cout << "Выход выполнен.\n";` | Печатаем «Выход выполнен.». |
| 248 | `    }` | Закрывающая фигурная скобка — конец блока. |
| 249 | `    return 0;` | Возвращаем 0 — успешное завершение программы. |
| 250 | `}` | Закрывающая фигурная скобка — конец блока. |

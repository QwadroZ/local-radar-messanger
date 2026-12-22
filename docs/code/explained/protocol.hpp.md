# Разбор кода: `src/protocol.hpp`

Полный исходный файл: [src/protocol.hpp](../src/protocol.hpp)

| № | Строка кода | Что происходит |
|---:|---|---|
| 1 | `#pragma once` | Защита от повторного подключения заголовка в одной сборке. |
| 2 | `(пустая строка)` | Пустая строка — разделитель для читаемости. |
| 3 | `#include <cstddef>` | Подключает `<cstddef>` — тип `std::size_t`. |
| 4 | `#include <cstdint>` | Подключает `<cstdint>` — тип `std::uint16_t`. |
| 5 | `#include <optional>` | Подключает `<optional>` — `std::optional` для результатов разбора. |
| 6 | `#include <string>` | Подключает `<string>` — `std::string`. |
| 7 | `#include <string_view>` | Подключает `<string_view>` — `std::string_view` для разбора без копирования. |
| 8 | `(пустая строка)` | Пустая строка — разделитель для читаемости. |
| 9 | `// Текстовый протокол ITTOP:` | Комментарий: Текстовый протокол ITTOP: |
| 10 | `//   ITTOP\|1\|<TYPE>\|<SENDER_ID>\|<NICKNAME>\|<PAYLOAD>` | Комментарий: ITTOP\|1\|<TYPE>\|<SENDER_ID>\|<NICKNAME>\|<PAYLOAD> |
| 11 | `//` | Комментарий:  |
| 12 | `//   UDP: HELLO (маяк присутствия), BYE (выход из сети)` | Комментарий: UDP: HELLO (маяк присутствия), BYE (выход из сети) |
| 13 | `//   TCP: MSG (личное сообщение), ACK (подтверждение); строка заканчивается '\n'` | Комментарий: TCP: MSG (личное сообщение), ACK (подтверждение); строка заканчивается '\n' |
| 14 | `namespace ittop {` | Открывает пространство имён `ittop` — все имена протокола живут здесь. |
| 15 | `(пустая строка)` | Пустая строка — разделитель для читаемости. |
| 16 | `inline constexpr std::uint16_t kPort = 49500;` | Константа `kPort = 49500` — порт для UDP и TCP. |
| 17 | `inline constexpr std::size_t kMaxPacketBytes = 1024;` | Константа `kMaxPacketBytes = 1024` — максимальный размер пакета в байтах. |
| 18 | `(пустая строка)` | Пустая строка — разделитель для читаемости. |
| 19 | `inline constexpr std::string_view kSignature = "ITTOP";` | Константа `kSignature = "ITTOP"` — сигнатура протокола. |
| 20 | `inline constexpr std::string_view kVersion = "1";` | Константа `kVersion = "1"` — версия протокола. |
| 21 | `(пустая строка)` | Пустая строка — разделитель для читаемости. |
| 22 | `inline constexpr std::string_view kDefaultBroadcast = "255.255.255.255";` | Значение по умолчанию для адреса широковещания. |
| 23 | `inline constexpr std::string_view kDefaultSenderId = "1205";` | Значение по умолчанию для `SENDER_ID`. |
| 24 | `inline constexpr std::string_view kDefaultNickname = "Sergey";` | Значение по умолчанию для ника. |
| 25 | `(пустая строка)` | Пустая строка — разделитель для читаемости. |
| 26 | `enum class PacketType {` | Перечисление `PacketType` — типы пакетов протокола. |
| 27 | `    Hello,` | Тип `Hello` — UDP-маяк присутствия. |
| 28 | `    Bye,` | Тип `Bye` — UDP-пакет выхода из сети. |
| 29 | `    Msg,` | Тип `Msg` — TCP-личное сообщение. |
| 30 | `    Ack` | Тип `Ack` — TCP-подтверждение получения. |
| 31 | `};` | Закрывает объявление класса/структуры. |
| 32 | `(пустая строка)` | Пустая строка — разделитель для читаемости. |
| 33 | `struct Packet {` | Структура `Packet` — результат разбора строки протокола. |
| 34 | `    PacketType type = PacketType::Hello;` | Поле `type` — тип пакета, по умолчанию `Hello`. |
| 35 | `    std::string sender_id;` | Поле `sender_id` — ID отправителя. |
| 36 | `    std::string nickname;` | Поле `nickname` — ник отправителя. |
| 37 | `    std::string payload;` | Поле `payload` — полезная нагрузка (текст только у `MSG`). |
| 38 | `};` | Закрывает объявление класса/структуры. |
| 39 | `(пустая строка)` | Пустая строка — разделитель для читаемости. |
| 40 | `std::string_view type_to_string(PacketType type) noexcept;` | Объявление `type_to_string` — тип пакета в строку. |
| 41 | `std::optional<PacketType> type_from_string(std::string_view text) noexcept;` | Объявление `type_from_string` — строка в тип пакета. |
| 42 | `(пустая строка)` | Пустая строка — разделитель для читаемости. |
| 43 | `// SENDER_ID: цифры, при необходимости с суффиксом _N (например, 1205 или 1205_1).` | Комментарий: SENDER_ID: цифры, при необходимости с суффиксом _N (например, 1205 или 1205_1). |
| 44 | `bool is_valid_sender_id(std::string_view sender_id) noexcept;` | Объявление `is_valid_sender_id` — проверка формата ID. |
| 45 | `(пустая строка)` | Пустая строка — разделитель для читаемости. |
| 46 | `// NICKNAME: непустой, без '\|' и управляющих символов.` | Комментарий: NICKNAME: непустой, без '\|' и управляющих символов. |
| 47 | `bool is_valid_nickname(std::string_view nickname) noexcept;` | Объявление `is_valid_nickname` — проверка ника. |
| 48 | `(пустая строка)` | Пустая строка — разделитель для читаемости. |
| 49 | `// Текст MSG: непустой, без '\n', '\r' и '\0' (символ '\|' в тексте разрешён).` | Комментарий: Текст MSG: непустой, без '\n', '\r' и '\0' (символ '\|' в тексте разрешён). |
| 50 | `bool is_valid_text(std::string_view text) noexcept;` | Объявление `is_valid_text` — проверка текста сообщения. |
| 51 | `(пустая строка)` | Пустая строка — разделитель для читаемости. |
| 52 | `std::optional<std::string> build_hello(std::string_view sender_id, std::string_view nickname);` | Объявление `build_hello` — собрать пакет `HELLO`. |
| 53 | `std::optional<std::string> build_bye(std::string_view sender_id, std::string_view nickname);` | Объявление `build_bye` — собрать пакет `BYE`. |
| 54 | `std::optional<std::string> build_msg(std::string_view sender_id,` | Объявление `build_msg` — собрать пакет `MSG` (сигнатура перенесена на несколько строк). |
| 55 | `                                     std::string_view nickname,` | Вторая строка сигнатуры `build_msg` — параметр `nickname`. |
| 56 | `                                     std::string_view text);` | Третья строка сигнатуры `build_msg` — параметр `text`. |
| 57 | `std::optional<std::string> build_ack(std::string_view sender_id, std::string_view nickname);` | Объявление `build_ack` — собрать пакет `ACK`. |
| 58 | `(пустая строка)` | Пустая строка — разделитель для читаемости. |
| 59 | `// Разбор строки протокола. tcp = true: обязателен '\n' в конце, допустимы только MSG/ACK.` | Комментарий: Разбор строки протокола. tcp = true: обязателен '\n' в конце, допустимы только MSG/ACK. |
| 60 | `// tcp = false: допустимы только HELLO/BYE. Любой мусор возвращает std::nullopt.` | Комментарий: tcp = false: допустимы только HELLO/BYE. Любой мусор возвращает std::nullopt. |
| 61 | `std::optional<Packet> parse_packet(std::string_view raw, bool tcp) noexcept;` | Объявление `parse_packet` — разобрать и проверить строку протокола. |
| 62 | `(пустая строка)` | Пустая строка — разделитель для читаемости. |
| 63 | `} // namespace ittop` | Закрывает пространство имён `ittop`. |

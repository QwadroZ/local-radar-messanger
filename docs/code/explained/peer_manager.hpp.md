# Разбор кода: `src/peer_manager.hpp`

Полный исходный файл: [src/peer_manager.hpp](../src/peer_manager.hpp)

| № | Строка кода | Что происходит |
|---:|---|---|
| 1 | `#pragma once` | Защита от повторного подключения заголовка в одной сборке. |
| 2 | `(пустая строка)` | Пустая строка — разделитель для читаемости. |
| 3 | `#include <chrono>` | Подключает `<chrono>` — типы времени `steady_clock::time_point` и `seconds`. |
| 4 | `#include <map>` | Подключает `<map>` — словарь `std::map` для таблицы пользователей. |
| 5 | `#include <mutex>` | Подключает `<mutex>` — `std::mutex` и `std::lock_guard`. |
| 6 | `#include <optional>` | Подключает `<optional>` — возврат «значение или ничего» из `find`. |
| 7 | `#include <string>` | Подключает `<string>` — строки для ID, ника и IP. |
| 8 | `#include <utility>` | Подключает `<utility>` — `std::pair` для элементов списка. |
| 9 | `#include <vector>` | Подключает `<vector>` — вектор результатов `list()`. |
| 10 | `(пустая строка)` | Пустая строка — разделитель для читаемости. |
| 11 | `struct PeerInfo {` | Объявляет структуру `PeerInfo` — запись об одном пользователе. |
| 12 | `    std::string nickname;` | Ник пользователя из последнего `HELLO`. |
| 13 | `    std::string ip;` | IP-адрес, с которого пришёл `HELLO` (берётся из `recvfrom`). |
| 14 | `    std::chrono::steady_clock::time_point last_seen;` | Монотонное время последнего `HELLO` — по нему проверяется устаревание. |
| 15 | `};` | Закрывает объявление класса/структуры. |
| 16 | `(пустая строка)` | Пустая строка — разделитель для читаемости. |
| 17 | `// Таблица активных пользователей: SENDER_ID -> {Nickname, IP, LastSeen}.` | Комментарий: Таблица активных пользователей: SENDER_ID -> {Nickname, IP, LastSeen}. |
| 18 | `// Все методы потокобезопасны: доступ к std::map защищён std::mutex + std::lock_guard.` | Комментарий: Все методы потокобезопасны: доступ к std::map защищён std::mutex + std::lock_guard. |
| 19 | `class PeerManager {` | Объявляет класс `PeerManager` — потокобезопасную таблицу активных пользователей. |
| 20 | `public:` | Публичная секция класса. |
| 21 | `    void upsert(const std::string& sender_id, const std::string& nickname, const std::string& ip);` | Объявление `upsert` — добавить или обновить пользователя. |
| 22 | `    void remove(const std::string& sender_id);` | Объявление `remove` — удалить пользователя по ID. |
| 23 | `    void remove_expired(std::chrono::seconds timeout);` | Объявление `remove_expired` — удалить записи старше `timeout`. |
| 24 | `(пустая строка)` | Пустая строка — разделитель для читаемости. |
| 25 | `    std::optional<PeerInfo> find(const std::string& sender_id) const;` | Объявление `find` — найти пользователя по ID, результат в `std::optional`. |
| 26 | `    std::vector<std::pair<std::string, PeerInfo>> list() const;` | Объявление `list` — вернуть копию всех записей для команды `/list`. |
| 27 | `(пустая строка)` | Пустая строка — разделитель для читаемости. |
| 28 | `private:` | Приватная секция класса. |
| 29 | `    mutable std::mutex mutex_;` | `mutable std::mutex mutex_` — замок, защищающий таблицу; `mutable` позволяет блокировать его в `const`-методах. |
| 30 | `    std::map<std::string, PeerInfo> peers_;` | `std::map<std::string, PeerInfo> peers_` — сама таблица «ID → данные», отсортированная по ID. |
| 31 | `};` | Закрывает объявление класса/структуры. |

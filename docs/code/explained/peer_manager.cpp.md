# Разбор кода: `src/peer_manager.cpp`

Полный исходный файл: [src/peer_manager.cpp](../src/peer_manager.cpp)

| № | Строка кода | Что происходит |
|---:|---|---|
| 1 | `#include "peer_manager.hpp"` | Подключение заголовочного файла. |
| 2 | `(пустая строка)` | Пустая строка — разделитель для читаемости. |
| 3 | `void PeerManager::upsert(const std::string& sender_id, const std::string& nickname, const std::string& ip) {` | Определение метода `PeerManager::upsert` — добавить или обновить пользователя. |
| 4 | `    const std::chrono::steady_clock::time_point now = std::chrono::steady_clock::now();` | Запоминаем текущее монотонное время как `last_seen`. |
| 5 | `    std::lock_guard<std::mutex> lock(mutex_);` | Захватываем мьютекс через RAII-обёртку `std::lock_guard`. |
| 6 | `    peers_.insert_or_assign(sender_id, PeerInfo{nickname, ip, now});` | `insert_or_assign` вставляет новую запись или заменяет существующую с тем же ID. |
| 7 | `}` | Закрывающая фигурная скобка — конец блока. |
| 8 | `(пустая строка)` | Пустая строка — разделитель для читаемости. |
| 9 | `void PeerManager::remove(const std::string& sender_id) {` | Определение метода `PeerManager::remove` — удалить пользователя. |
| 10 | `    std::lock_guard<std::mutex> lock(mutex_);` | Захватываем мьютекс. |
| 11 | `    peers_.erase(sender_id);` | Удаляем запись по ключу `sender_id`. |
| 12 | `}` | Закрывающая фигурная скобка — конец блока. |
| 13 | `(пустая строка)` | Пустая строка — разделитель для читаемости. |
| 14 | `void PeerManager::remove_expired(std::chrono::seconds timeout) {` | Определение метода `PeerManager::remove_expired` — удалить устаревшие записи. |
| 15 | `    const std::chrono::steady_clock::time_point now = std::chrono::steady_clock::now();` | Текущее время для сравнения с `last_seen`. |
| 16 | `    std::lock_guard<std::mutex> lock(mutex_);` | Захватываем мьютекс. |
| 17 | `    for (std::map<std::string, PeerInfo>::iterator it = peers_.begin(); it != peers_.end();) {` | Цикл по всем записям; шаг итератора делается вручную, чтобы `erase` был безопасным. |
| 18 | `        if (now - it->second.last_seen > timeout) {` | Проверяем, прошло ли с последнего `HELLO` больше `timeout`. |
| 19 | `            it = peers_.erase(it);` | Удаляем устаревшую запись; `erase` возвращает итератор на следующую. |
| 20 | `        } else {` | Иначе (запись ещё свежая)... |
| 21 | `            it++;` | ...переходим к следующему элементу. |
| 22 | `        }` | Закрывающая фигурная скобка — конец блока. |
| 23 | `    }` | Закрывающая фигурная скобка — конец блока. |
| 24 | `}` | Закрывающая фигурная скобка — конец блока. |
| 25 | `(пустая строка)` | Пустая строка — разделитель для читаемости. |
| 26 | `std::optional<PeerInfo> PeerManager::find(const std::string& sender_id) const {` | Определение метода `PeerManager::find` — поиск пользователя по ID. |
| 27 | `    std::lock_guard<std::mutex> lock(mutex_);` | Захватываем мьютекс (`mutex_` объявлен `mutable`, поэтому это возможно в `const`-методе). |
| 28 | `    const std::map<std::string, PeerInfo>::const_iterator it = peers_.find(sender_id);` | Ищем запись в `std::map` по ключу. |
| 29 | `    if (it == peers_.end()) {` | Если ключ не найден... |
| 30 | `        return std::nullopt;` | ...возвращаем `std::nullopt` («ничего»). |
| 31 | `    }` | Закрывающая фигурная скобка — конец блока. |
| 32 | `    return it->second;` | Если найден — возвращаем копию `PeerInfo`. |
| 33 | `}` | Закрывающая фигурная скобка — конец блока. |
| 34 | `(пустая строка)` | Пустая строка — разделитель для читаемости. |
| 35 | `std::vector<std::pair<std::string, PeerInfo>> PeerManager::list() const {` | Определение метода `PeerManager::list` — вернуть копию всех записей. |
| 36 | `    std::vector<std::pair<std::string, PeerInfo>> result;` | Создаём вектор результата. |
| 37 | `    {` | Отдельный блок, чтобы мьютекс держался только на время копирования. |
| 38 | `        std::lock_guard<std::mutex> lock(mutex_);` | Захватываем мьютекс. |
| 39 | `        result.reserve(peers_.size());` | Резервируем память под число записей. |
| 40 | `        for (const std::pair<const std::string, PeerInfo>& entry : peers_) {` | Идём по `std::map` (он уже упорядочен по ключу `SENDER_ID`). |
| 41 | `            result.push_back(entry);` | Копируем очередную пару «ID → данные» в вектор. |
| 42 | `        }` | Закрывающая фигурная скобка — конец блока. |
| 43 | `    }` | Блок закончился — мьютекс автоматически освобождён. |
| 44 | `    return result;` | Возвращаем готовый вектор. |
| 45 | `}` | Закрывающая фигурная скобка — конец блока. |

#pragma once

#include <chrono>
#include <map>
#include <mutex>
#include <optional>
#include <string>
#include <utility>
#include <vector>

struct PeerInfo {
    std::string nickname;
    std::string ip;
    std::chrono::steady_clock::time_point last_seen;
};

// Таблица активных пользователей: SENDER_ID -> {Nickname, IP, LastSeen}.
// Все методы потокобезопасны: доступ к std::map защищён std::mutex + std::lock_guard.
class PeerManager {
public:
    void upsert(const std::string& sender_id, const std::string& nickname, const std::string& ip);
    void remove(const std::string& sender_id);
    void remove_expired(std::chrono::seconds timeout);

    std::optional<PeerInfo> find(const std::string& sender_id) const;
    std::vector<std::pair<std::string, PeerInfo>> list() const;

private:
    mutable std::mutex mutex_;
    std::map<std::string, PeerInfo> peers_;
};

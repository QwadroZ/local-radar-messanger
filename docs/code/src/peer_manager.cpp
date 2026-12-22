#include "peer_manager.hpp"

void PeerManager::upsert(const std::string& sender_id, const std::string& nickname, const std::string& ip) {
    const std::chrono::steady_clock::time_point now = std::chrono::steady_clock::now();
    std::lock_guard<std::mutex> lock(mutex_);
    peers_.insert_or_assign(sender_id, PeerInfo{nickname, ip, now});
}

void PeerManager::remove(const std::string& sender_id) {
    std::lock_guard<std::mutex> lock(mutex_);
    peers_.erase(sender_id);
}

void PeerManager::remove_expired(std::chrono::seconds timeout) {
    const std::chrono::steady_clock::time_point now = std::chrono::steady_clock::now();
    std::lock_guard<std::mutex> lock(mutex_);
    for (std::map<std::string, PeerInfo>::iterator it = peers_.begin(); it != peers_.end();) {
        if (now - it->second.last_seen > timeout) {
            it = peers_.erase(it);
        } else {
            it++;
        }
    }
}

std::optional<PeerInfo> PeerManager::find(const std::string& sender_id) const {
    std::lock_guard<std::mutex> lock(mutex_);
    const std::map<std::string, PeerInfo>::const_iterator it = peers_.find(sender_id);
    if (it == peers_.end()) {
        return std::nullopt;
    }
    return it->second;
}

std::vector<std::pair<std::string, PeerInfo>> PeerManager::list() const {
    std::vector<std::pair<std::string, PeerInfo>> result;
    {
        std::lock_guard<std::mutex> lock(mutex_);
        result.reserve(peers_.size());
        for (const std::pair<const std::string, PeerInfo>& entry : peers_) {
            result.push_back(entry);
        }
    }
    return result;
}

#include "server/MessageHistoryManagement.hpp"
#include <algorithm>
#include <spdlog/spdlog.h>

namespace com::message::server {

std::string MessageHistoryManagement::getWhisperKey(const std::string& user1, const std::string& user2) const {
    if (user1 < user2) {
        return user1 + ":" + user2;
    }
    return user2 + ":" + user1;
}

void MessageHistoryManagement::saveWhisper(const com::message::dto::PrivateRequest& msg) {
    std::lock_guard<std::mutex> lock(mutex_);
    std::string key = getWhisperKey(msg.senderId, msg.receiverId);
    whisperHistories_[key].push_back(msg);
    spdlog::info("[MessageHistoryManagement] Whisper saved. From: {}, To: {}, Key: {}", 
                 msg.senderId, msg.receiverId, key);
}

std::vector<com::message::dto::PrivateRequest> MessageHistoryManagement::getWhisperHistory(
    const std::string& user1, const std::string& user2) {
    std::lock_guard<std::mutex> lock(mutex_);
    std::string key = getWhisperKey(user1, user2);
    auto it = whisperHistories_.find(key);
    if (it != whisperHistories_.end()) {
        return it->second;
    }
    return {};
}

} // namespace com::message::server

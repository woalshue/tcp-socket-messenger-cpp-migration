#pragma once

#include <unordered_map>
#include <string>
#include <vector>
#include <mutex>
#include <memory>
#include "common/Dtos.hpp"

namespace com::message::server {

class MessageHistoryManagement {
private:
    MessageHistoryManagement() = default;
    ~MessageHistoryManagement() = default;

    MessageHistoryManagement(const MessageHistoryManagement&) = delete;
    MessageHistoryManagement& operator=(const MessageHistoryManagement&) = delete;

    // whisper key (ex: "admin:marco") -> 귓속말 리스트
    std::unordered_map<std::string, std::vector<com::message::dto::PrivateRequest>> whisperHistories_;
    std::mutex mutex_;

    std::string getWhisperKey(const std::string& user1, const std::string& user2) const;

public:
    static MessageHistoryManagement& getInstance() {
        static MessageHistoryManagement instance;
        return instance;
    }

    void saveWhisper(const com::message::dto::PrivateRequest& msg);
    std::vector<com::message::dto::PrivateRequest> getWhisperHistory(const std::string& user1, const std::string& user2);
};

} // namespace com::message::server

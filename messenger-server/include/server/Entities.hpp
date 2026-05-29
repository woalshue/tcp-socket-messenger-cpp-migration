#pragma once

#include <string>
#include <vector>
#include <unordered_set>
#include <memory>
#include <mutex>

namespace com::message::server {

// ==========================================
// 1. User Entity
// ==========================================
struct UserEntity {
    std::string userId;
    std::string name;
    std::string passWord;
};

// ==========================================
// 2. Chat Entity 상속 구조
// ==========================================
enum class ChatType {
    ROOM,
    WHISPER
};

struct Chat {
    ChatType type;
    std::string message;
    
    virtual ~Chat() = default;

protected:
    Chat(ChatType t, std::string msg) : type(t), message(std::move(msg)) {}
};

struct WhisperChatEntity : public Chat {
    std::string senderId;
    std::string receiverId;

    WhisperChatEntity(std::string msg, std::string sId, std::string rId)
        : Chat(ChatType::WHISPER, std::move(msg)), senderId(std::move(sId)), receiverId(std::move(rId)) {}
};

struct RoomChatEntity : public Chat {
    std::string userId;
    long long messageId = 0;

    RoomChatEntity(std::string msg, std::string uId, long long msgId)
        : Chat(ChatType::ROOM, std::move(msg)), userId(std::move(uId)), messageId(msgId) {}
};

// ==========================================
// 3. Room Entity
// ==========================================
class RoomEntity {
private:
    long long roomId_;
    std::string roomName_;
    int userCount_;
    std::vector<std::shared_ptr<Chat>> chatList_;
    std::unordered_set<std::string> participantUserIds_;
    std::mutex mutex_;

public:
    RoomEntity(long long rId, std::string rName, int uCount)
        : roomId_(rId), roomName_(std::move(rName)), userCount_(uCount) {}

    long long roomId() const { return roomId_; }
    std::string roomName() const { return roomName_; }
    
    void addParticipant(const std::string& userId) {
        std::lock_guard<std::mutex> lock(mutex_);
        participantUserIds_.insert(userId);
    }

    void removeParticipant(const std::string& userId) {
        std::lock_guard<std::mutex> lock(mutex_);
        participantUserIds_.erase(userId);
    }

    int getUserCount() {
        std::lock_guard<std::mutex> lock(mutex_);
        return static_cast<int>(participantUserIds_.size());
    }

    std::vector<std::string> getParticipants() {
        std::lock_guard<std::mutex> lock(mutex_);
        return std::vector<std::string>(participantUserIds_.begin(), participantUserIds_.end());
    }

    void addChat(std::shared_ptr<Chat> chat) {
        std::lock_guard<std::mutex> lock(mutex_);
        chatList_.push_back(chat);
    }

    // 특정 유저에게 귀속되거나 전체 노출되어야 하는 채팅 내역 획득
    std::vector<std::shared_ptr<Chat>> getChatting(const std::string& userId) {
        std::lock_guard<std::mutex> lock(mutex_);
        std::vector<std::shared_ptr<Chat>> filtered;
        for (const auto& c : chatList_) {
            if (c->type == ChatType::WHISPER) {
                auto whisper = std::dynamic_pointer_cast<WhisperChatEntity>(c);
                if (whisper && (whisper->receiverId == userId || whisper->senderId == userId)) {
                    filtered.push_back(c);
                }
            } else {
                filtered.push_back(c); // 일반 채팅방 메시지는 전체 노출
            }
        }
        return filtered;
    }
};

} // namespace com::message::server

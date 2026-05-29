#include "server/SessionManager.hpp"
#include "server/Session.hpp"
#include <spdlog/spdlog.h>

namespace com::message::server {

void SessionManager::addSession(const std::string& sessionId, std::shared_ptr<Session> session) {
    std::lock_guard<std::mutex> lock(mutex_);
    sessions_[sessionId] = session;
    spdlog::info("[SessionManager] Session added: {}", sessionId.c_str());
}

void SessionManager::removeSession(const std::string& sessionId) {
    std::lock_guard<std::mutex> lock(mutex_);
    
    // 유저 매핑 해제 확인
    auto it = sessions_.find(sessionId);
    if (it != sessions_.end()) {
        const std::string& userId = it->second->userId();
        if (!userId.empty()) {
            userToSessionMap_.erase(userId);
            spdlog::info("[SessionManager] Unbound userId '{}' from sessionId '{}' due to disconnect", userId.c_str(), sessionId.c_str());
        }
        sessions_.erase(it);
        spdlog::info("[SessionManager] Session removed: {}", sessionId.c_str());
    }
}

std::shared_ptr<Session> SessionManager::getSession(const std::string& sessionId) {
    std::lock_guard<std::mutex> lock(mutex_);
    auto it = sessions_.find(sessionId);
    if (it != sessions_.end()) {
        return it->second;
    }
    return nullptr;
}

std::shared_ptr<Session> SessionManager::getSessionByUserId(const std::string& userId) {
    std::lock_guard<std::mutex> lock(mutex_);
    auto itMap = userToSessionMap_.find(userId);
    if (itMap != userToSessionMap_.end()) {
        auto itSession = sessions_.find(itMap->second);
        if (itSession != sessions_.end()) {
            return itSession->second;
        }
    }
    return nullptr;
}

void SessionManager::bindUser(const std::string& sessionId, const std::string& userId) {
    std::lock_guard<std::mutex> lock(mutex_);
    auto it = sessions_.find(sessionId);
    if (it != sessions_.end()) {
        it->second->setUserId(userId);
        userToSessionMap_[userId] = sessionId;
        spdlog::info("[SessionManager] Bound userId '{}' to sessionId '{}'", userId.c_str(), sessionId.c_str());
    } else {
        spdlog::warn("[SessionManager] bindUser failed. Session not found: {}", sessionId.c_str());
    }
}

void SessionManager::unbindUser(const std::string& sessionId) {
    std::lock_guard<std::mutex> lock(mutex_);
    auto it = sessions_.find(sessionId);
    if (it != sessions_.end()) {
        const std::string& userId = it->second->userId();
        if (!userId.empty()) {
            userToSessionMap_.erase(userId);
            it->second->setUserId("");
            spdlog::info("[SessionManager] Unbound userId '{}' from sessionId '{}' manually", userId.c_str(), sessionId.c_str());
        }
    }
}

std::vector<std::string> SessionManager::getAllSessionIds() {
    std::lock_guard<std::mutex> lock(mutex_);
    std::vector<std::string> ids;
    ids.reserve(sessions_.size());
    for (const auto& [id, _] : sessions_) {
        ids.push_back(id);
    }
    return ids;
}

std::vector<std::string> SessionManager::getSessionIdsByUserIds(const std::vector<std::string>& userIds) {
    std::lock_guard<std::mutex> lock(mutex_);
    std::vector<std::string> sessionIds;
    for (const auto& userId : userIds) {
        auto it = userToSessionMap_.find(userId);
        if (it != userToSessionMap_.end()) {
            sessionIds.push_back(it->second);
        }
    }
    return sessionIds;
}

void SessionManager::sendToSession(const std::string& sessionId, const std::string& message) {
    std::shared_ptr<Session> session = getSession(sessionId);
    if (session) {
        session->send(message);
    } else {
        spdlog::warn("[SessionManager] Send failed. Session '{}' not active", sessionId.c_str());
    }
}

void SessionManager::sendToSessions(const std::vector<std::string>& sessionIds, const std::string& message) {
    for (const auto& sid : sessionIds) {
        sendToSession(sid, message);
    }
}

void SessionManager::broadcast(const std::string& message, const std::string& excludeSessionId) {
    std::lock_guard<std::mutex> lock(mutex_);
    for (const auto& [sid, session] : sessions_) {
        if (sid != excludeSessionId) {
            session->send(message);
        }
    }
}

} // namespace com::message::server

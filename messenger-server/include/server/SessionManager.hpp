#pragma once

#include <string>
#include <unordered_map>
#include <memory>
#include <mutex>
#include <vector>

namespace com::message::server {

class Session; // 전방 선언

class SessionManager {
private:
    SessionManager() = default;
    ~SessionManager() = default;

    SessionManager(const SessionManager&) = delete;
    SessionManager& operator=(const SessionManager&) = delete;

    std::unordered_map<std::string, std::shared_ptr<Session>> sessions_; // sessionId -> Session
    std::unordered_map<std::string, std::string> userToSessionMap_;      // userId -> sessionId
    std::mutex mutex_;

public:
    static SessionManager& getInstance() {
        static SessionManager instance;
        return instance;
    }

    // 세션 추가 및 제거
    void addSession(const std::string& sessionId, std::shared_ptr<Session> session);
    void removeSession(const std::string& sessionId);

    // 세션 조회
    std::shared_ptr<Session> getSession(const std::string& sessionId);
    std::shared_ptr<Session> getSessionByUserId(const std::string& userId);

    // 로그인 성공 시 유저 ID 바인딩
    void bindUser(const std::string& sessionId, const std::string& userId);
    void unbindUser(const std::string& sessionId);

    // 모든 접속 세션 ID 획득
    std::vector<std::string> getAllSessionIds();

    // 유저 ID 목록을 기반으로 세션 ID 목록 획득
    std::vector<std::string> getSessionIdsByUserIds(const std::vector<std::string>& userIds);

    // 단일 세션 전송
    void sendToSession(const std::string& sessionId, const std::string& message);

    // 멀티 세션 전송 (동기화 알림용)
    void sendToSessions(const std::vector<std::string>& sessionIds, const std::string& message);

    // 방 또는 전체 브로드캐스트
    void broadcast(const std::string& message, const std::string& excludeSessionId = "");
};

} // namespace com::message::server

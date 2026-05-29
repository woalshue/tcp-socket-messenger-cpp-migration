#pragma once

#include "server/Handler.hpp"

namespace com::message::server {

// 1. 로그인 핸들러
class LoginHandler : public Handler {
public:
    std::string getMethod() const override;
    nlohmann::json execute(std::shared_ptr<Session> session, 
                           const com::message::dto::RequestHeader& header, 
                           const nlohmann::json& rawData) override;
};

// 2. 로그아웃 핸들러
class LogoutHandler : public Handler {
public:
    std::string getMethod() const override;
    nlohmann::json execute(std::shared_ptr<Session> session, 
                           const com::message::dto::RequestHeader& header, 
                           const nlohmann::json& rawData) override;
};

// 3. 사용자 목록 핸들러
class UserListHandler : public Handler {
public:
    std::string getMethod() const override;
    nlohmann::json execute(std::shared_ptr<Session> session, 
                           const com::message::dto::RequestHeader& header, 
                           const nlohmann::json& rawData) override;
};

// 4. 일반 메시지 전송 핸들러
class ChatMessageHandler : public Handler {
public:
    std::string getMethod() const override;
    nlohmann::json execute(std::shared_ptr<Session> session, 
                           const com::message::dto::RequestHeader& header, 
                           const nlohmann::json& rawData) override;
};

// 5. 방 생성 핸들러
class RoomCreateHandler : public Handler {
public:
    std::string getMethod() const override;
    nlohmann::json execute(std::shared_ptr<Session> session, 
                           const com::message::dto::RequestHeader& header, 
                           const nlohmann::json& rawData) override;
};

// 6. 방 목록 조회 핸들러
class RoomListHandler : public Handler {
public:
    std::string getMethod() const override;
    nlohmann::json execute(std::shared_ptr<Session> session, 
                           const com::message::dto::RequestHeader& header, 
                           const nlohmann::json& rawData) override;
};

// 7. 방 입장 핸들러
class RoomEnterHandler : public Handler {
public:
    std::string getMethod() const override;
    nlohmann::json execute(std::shared_ptr<Session> session, 
                           const com::message::dto::RequestHeader& header, 
                           const nlohmann::json& rawData) override;
};

// 8. 방 퇴장 핸들러
class RoomExitHandler : public Handler {
public:
    std::string getMethod() const override;
    nlohmann::json execute(std::shared_ptr<Session> session, 
                           const com::message::dto::RequestHeader& header, 
                           const nlohmann::json& rawData) override;
};

// 9. 귓속말 전송 핸들러
class ChatPrivateHandler : public Handler {
public:
    std::string getMethod() const override;
    nlohmann::json execute(std::shared_ptr<Session> session, 
                           const com::message::dto::RequestHeader& header, 
                           const nlohmann::json& rawData) override;
};

// 10. 귓속말 이력 조회 핸들러
class ChatPrivateHistoryHandler : public Handler {
public:
    std::string getMethod() const override;
    nlohmann::json execute(std::shared_ptr<Session> session, 
                           const com::message::dto::RequestHeader& header, 
                           const nlohmann::json& rawData) override;
};

// 11. 채팅방 이력 조회 핸들러
class ChatHistoryHandler : public Handler {
public:
    std::string getMethod() const override;
    nlohmann::json execute(std::shared_ptr<Session> session, 
                           const com::message::dto::RequestHeader& header, 
                           const nlohmann::json& rawData) override;
};

} // namespace com::message::server

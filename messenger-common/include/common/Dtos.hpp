#pragma once

#include <string>
#include <vector>
#include <nlohmann/json.hpp>

namespace com::message::dto {

// ==========================================
// 1. 공통 헤더 및 DTO 프레임 구조체
// ==========================================

struct RequestHeader {
    std::string type;
    std::string timestamp; // OffsetDateTime 대응 ISO-8601 string
    std::string sessionId;
};

struct ResponseHeader {
    std::string type;
    bool success = false;
    std::string timestamp;
    long long messageId = 0;
};

// C++에서 리플렉션 없이 다형적 DTO 처리를 위해 
// data 영역을 raw nlohmann::json으로 선언하여 파싱을 비즈니스 단으로 지연
struct RequestDto {
    RequestHeader header;
    nlohmann::json data;
};

struct ResponseDto {
    ResponseHeader header;
    nlohmann::json data;
};

// ==========================================
// 2. Auth DTO
// ==========================================

struct LoginRequest {
    std::string userId;
    std::string password;
};

struct LoginResponse {
    std::string userId;
    std::string sessionId;
    std::string message;
};

struct LogoutResponse {
    std::string message;
};

// ==========================================
// 3. User DTO
// ==========================================

struct UserInfo {
    std::string id;
    std::string name;
    bool online = false;
};

// 자바의 @JsonValue 대체: DTO 통째로 JSON 배열 매핑
struct UserListResponse {
    std::vector<UserInfo> users;
};

// ==========================================
// 4. Chat DTO
// ==========================================

struct MessageRequest {
    long long roomId = 0;
    std::string message;
};

struct MessageResponse {
    long long roomId = 0;
    long long messageId = 0;
};

struct PrivateRequest {
    std::string senderId;
    std::string receiverId;
    std::string message;
};

struct PrivateResponse {
    std::string senderId;
    std::string receiverId;
    std::string message;
    long long messageId = 0;
};

struct PrivateHistoryRequest {
    std::string targetId;
};

struct PrivateHistoryResponse {
    std::string targetId;
    std::vector<PrivateRequest> messages;
    bool hasMore = false;
};

struct HistoryRequest {
    long long roomId = 0;
    int limit = 0;
    long long beforeMessageId = 0;
};

struct ChatMessage {
    long long messageId = 0;
    std::string senderId;
    std::string senderName;
    std::string timestamp;
    std::string content;
};

struct HistoryResponse {
    long long roomId = 0;
    std::vector<ChatMessage> messages;
    bool hasMore = false;
};

// ==========================================
// 5. Room DTO
// ==========================================

struct CreateRequest {
    std::string roomName;
};

struct CreateResponse {
    long long roomId = 0;
    std::string roomName;
};

struct RoomSummary {
    long long roomId = 0;
    std::string roomName;
    int userCount = 0;
};

struct RoomListResponse {
    std::vector<RoomSummary> rooms;
};

struct EnterRequest {
    long long roomId = 0;
};

struct EnterResponse {
    long long roomId = 0;
    std::vector<std::string> users;
};

struct ExitRequest {
    long long roomId = 0;
};

struct ExitResponse {
    long long roomId = 0;
    std::string message;
};

// ==========================================
// 6. Sync DTO
// ==========================================

// 자바의 @JsonValue 대체: DTO 통째로 JSON 배열 매핑
struct UserSync {
    std::vector<UserInfo> users;
};

struct RoomListSync {
    std::vector<RoomSummary> rooms;
};

struct HistorySyncResponse {
    long long roomId = 0;
    std::vector<ChatMessage> messages;
    bool hasMore = false;
};

struct PrivateSyncResponse {
    std::string senderId;
    std::string receiverId;
    std::string message;
    long long messageId = 0;
};

// ==========================================
// 7. Error DTO
// ==========================================

struct ErrorDto {
    std::string code;
    std::string message;
};

// ==========================================
// JSON 직렬화 매크로 바인딩 정의 (NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE)
// ==========================================

NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(RequestHeader, type, timestamp, sessionId)
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(ResponseHeader, type, success, timestamp, messageId)
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(RequestDto, header, data)
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(ResponseDto, header, data)

NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(LoginRequest, userId, password)
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(LoginResponse, userId, sessionId, message)
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(LogoutResponse, message)

NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(UserInfo, id, name, online)

NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(MessageRequest, roomId, message)
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(MessageResponse, roomId, messageId)
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(PrivateRequest, senderId, receiverId, message)
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(PrivateResponse, senderId, receiverId, message, messageId)
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(PrivateHistoryRequest, targetId)
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(PrivateHistoryResponse, targetId, messages, hasMore)
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(HistoryRequest, roomId, limit, beforeMessageId)
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(ChatMessage, messageId, senderId, senderName, timestamp, content)
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(HistoryResponse, roomId, messages, hasMore)

NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(CreateRequest, roomName)
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(CreateResponse, roomId, roomName)
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(RoomSummary, roomId, roomName, userCount)
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(RoomListResponse, rooms)
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(EnterRequest, roomId)
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(EnterResponse, roomId, users)
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(ExitRequest, roomId)
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(ExitResponse, roomId, message)

NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(RoomListSync, rooms)
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(HistorySyncResponse, roomId, messages, hasMore)
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(PrivateSyncResponse, senderId, receiverId, message, messageId)

NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(ErrorDto, code, message)

// ==========================================
// JSON 최상위가 배열이 되어야 하는 DTO 커스텀 직렬화 오버로딩 (자바의 @JsonValue 대체)
// ==========================================

inline void to_json(nlohmann::json& j, const UserListResponse& p) {
    j = p.users;
}
inline void from_json(const nlohmann::json& j, UserListResponse& p) {
    p.users = j.get<std::vector<UserInfo>>();
}

inline void to_json(nlohmann::json& j, const UserSync& p) {
    j = p.users;
}
inline void from_json(const nlohmann::json& j, UserSync& p) {
    p.users = j.get<std::vector<UserInfo>>();
}

} // namespace com::message::dto

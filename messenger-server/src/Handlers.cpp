#include "server/Handlers.hpp"
#include "server/Session.hpp"
#include "server/SessionManager.hpp"
#include "server/UserManagement.hpp"
#include "server/RoomManagement.hpp"
#include "server/MessageHistoryManagement.hpp"
#include "server/ExecutionManager.hpp"
#include "common/TypeManagement.hpp"
#include "common/Dtos.hpp"
#include <spdlog/spdlog.h>
#include <stdexcept>
#include <algorithm>

namespace com::message::server {

namespace {
// 헬퍼: Chat 엔티티 포인터를 ChatMessage DTO로 변환
dto::ChatMessage toChatMessageDto(std::shared_ptr<Chat> chat) {
    dto::ChatMessage dto;
    if (chat->type == ChatType::ROOM) {
        auto roomChat = std::dynamic_pointer_cast<RoomChatEntity>(chat);
        if (roomChat) {
            dto.messageId = roomChat->messageId;
            dto.senderId = roomChat->userId;
            
            auto user = UserManagement::getInstance().getUser(roomChat->userId);
            dto.senderName = user ? user->name : roomChat->userId;
            dto.timestamp = ExecutionManager::getIsoTimestamp();
            dto.content = roomChat->message;
        }
    }
    return dto;
}

// 헬퍼: 접속 유저 동기화 푸시 메시지 발송
void sendSynchronizedUsers(const std::vector<std::string>& sessionIds) {
    if (sessionIds.empty()) {
        spdlog::debug("No active sessions to synchronize users.");
        return;
    }

    spdlog::debug("[Sync Users] Synchronizing active user list...");
    
    // 1. 온라인 상태 유저 정보 빌드
    std::vector<dto::UserInfo> onlineUsers;
    for (const auto& sid : sessionIds) {
        auto session = SessionManager::getInstance().getSession(sid);
        if (session && !session->userId().empty()) {
            auto user = UserManagement::getInstance().getUser(session->userId());
            if (user) {
                onlineUsers.push_back(dto::UserInfo{user->userId, user->name, true});
            }
        }
    }

    dto::UserSync syncBody{onlineUsers};

    dto::ResponseHeader syncHeader;
    syncHeader.type = TypeManagement::Sync::USER;
    syncHeader.success = true;
    syncHeader.timestamp = ExecutionManager::getIsoTimestamp();
    syncHeader.messageId = ExecutionManager::getNextMessageId();

    dto::ResponseDto syncPack{syncHeader, syncBody};
    std::string syncMsg = nlohmann::json(syncPack).dump();

    SessionManager::getInstance().sendToSessions(sessionIds, syncMsg);
}

// 헬퍼: 채팅방 목록 동기화 푸시 메시지 발송 (전체 세션 대상)
void sendSynchronizedRooms(const std::vector<std::string>& sessionIds) {
    if (sessionIds.empty()) return;

    spdlog::debug("[Sync Rooms] Synchronizing room list...");

    auto rooms = RoomManagement::getInstance().getAllRooms();
    std::vector<dto::RoomSummary> summaries;
    summaries.reserve(rooms.size());

    for (const auto& r : rooms) {
        summaries.push_back(dto::RoomSummary{r->roomId(), r->roomName(), r->getUserCount()});
    }

    dto::RoomListSync syncBody{summaries};

    dto::ResponseHeader syncHeader;
    syncHeader.type = TypeManagement::Room::LIST_SUCCESS; // 자바 규격: LIST_SUCCESS로 푸시 발송
    syncHeader.success = true;
    syncHeader.timestamp = ExecutionManager::getIsoTimestamp();
    syncHeader.messageId = ExecutionManager::getNextMessageId();

    dto::ResponseDto syncPack{syncHeader, syncBody};
    std::string syncMsg = nlohmann::json(syncPack).dump();

    SessionManager::getInstance().sendToSessions(sessionIds, syncMsg);
}
} // namespace

// ==========================================================
// 1. LoginHandler 구현
// ==========================================================
std::string LoginHandler::getMethod() const {
    return TypeManagement::Auth::LOGIN;
}

nlohmann::json LoginHandler::execute(std::shared_ptr<Session> session, 
                                     const dto::RequestHeader& /*header*/, 
                                     const nlohmann::json& rawData) {
    auto req = rawData.get<dto::LoginRequest>();
    
    // 유저 검증
    auto userOpt = UserManagement::getInstance().getUser(req.userId);
    if (!userOpt.has_value()) {
        throw std::runtime_error("존재하지 않는 유저 정보 요청입니다.");
    }

    if (userOpt->passWord != req.password) {
        throw std::runtime_error("비밀번호가 올바르지 않습니다.");
    }

    // 로그인 완료 응답 데이터 구성
    dto::LoginResponse loginBody{userOpt->userId, session->sessionId(), "로그인 성공!"};

    dto::ResponseHeader respHeader;
    respHeader.type = TypeManagement::Auth::LOGIN_SUCCESS;
    respHeader.success = true;
    respHeader.timestamp = ExecutionManager::getIsoTimestamp();
    respHeader.messageId = ExecutionManager::getNextMessageId();

    // 임시로 먼저 유저 바인딩을 적용 (동기화 전송 대상 세션 획득을 위함)
    SessionManager::getInstance().bindUser(session->sessionId(), userOpt->userId);

    // 타 접속자 유저 목록 동기화 발송
    sendSynchronizedUsers(SessionManager::getInstance().getAllSessionIds());

    dto::ResponseDto resp{respHeader, loginBody};
    return resp;
}

// ==========================================================
// 2. LogoutHandler 구현
// ==========================================================
std::string LogoutHandler::getMethod() const {
    return TypeManagement::Auth::LOGOUT;
}

nlohmann::json LogoutHandler::execute(std::shared_ptr<Session> session, 
                                      const dto::RequestHeader& /*header*/, 
                                      const nlohmann::json& /*rawData*/) {
    // 로그아웃 응답 데이터
    dto::LogoutResponse logoutBody{"로그아웃 성공!"};

    dto::ResponseHeader respHeader;
    respHeader.type = TypeManagement::Auth::LOGOUT_SUCCESS;
    respHeader.success = true;
    respHeader.timestamp = ExecutionManager::getIsoTimestamp();
    respHeader.messageId = ExecutionManager::getNextMessageId();

    // 먼저 바인딩 해제
    SessionManager::getInstance().unbindUser(session->sessionId());

    // 남은 사용자 목록 동기화 푸시 발송
    sendSynchronizedUsers(SessionManager::getInstance().getAllSessionIds());

    dto::ResponseDto resp{respHeader, logoutBody};
    return resp;
}

// ==========================================================
// 3. UserListHandler 구현
// ==========================================================
std::string UserListHandler::getMethod() const {
    return TypeManagement::User::LIST;
}

nlohmann::json UserListHandler::execute(std::shared_ptr<Session> /*session*/, 
                                        const dto::RequestHeader& /*header*/, 
                                        const nlohmann::json& /*rawData*/) {
    auto sessionIds = SessionManager::getInstance().getAllSessionIds();
    std::vector<dto::UserInfo> onlineUsers;
    for (const auto& sid : sessionIds) {
        auto sess = SessionManager::getInstance().getSession(sid);
        if (sess && !sess->userId().empty()) {
            auto user = UserManagement::getInstance().getUser(sess->userId());
            if (user) {
                onlineUsers.push_back(dto::UserInfo{user->userId, user->name, true});
            }
        }
    }

    dto::UserListResponse listBody{onlineUsers};

    dto::ResponseHeader respHeader;
    respHeader.type = TypeManagement::User::LIST_SUCCESS;
    respHeader.success = true;
    respHeader.timestamp = ExecutionManager::getIsoTimestamp();
    respHeader.messageId = ExecutionManager::getNextMessageId();

    dto::ResponseDto resp{respHeader, listBody};
    return resp;
}

// ==========================================================
// 4. ChatMessageHandler 구현
// ==========================================================
std::string ChatMessageHandler::getMethod() const {
    return TypeManagement::Chat::MESSAGE;
}

nlohmann::json ChatMessageHandler::execute(std::shared_ptr<Session> session, 
                                           const dto::RequestHeader& /*header*/, 
                                           const nlohmann::json& rawData) {
    auto req = rawData.get<dto::MessageRequest>();

    auto room = RoomManagement::getInstance().getRoom(req.roomId);
    if (!room) {
        throw std::runtime_error("존재하지 않는 채팅방입니다.");
    }

    long long msgId = ExecutionManager::getNextMessageId();
    
    // 룸 엔티티 내에 일반 룸 채팅 추가
    auto roomChat = std::make_shared<RoomChatEntity>(req.message, session->userId(), msgId);
    room->addChat(roomChat);

    // 해당 방 안의 유저들에게 업데이트된 최신 채팅 이력 동기화 푸시 발송
    std::vector<std::string> participantIds = room->getParticipants();
    std::vector<std::string> sids = SessionManager::getInstance().getSessionIdsByUserIds(participantIds);

    auto chattings = room->getChatting(session->userId());
    std::vector<dto::ChatMessage> chatDtos;
    chatDtos.reserve(chattings.size());
    for (const auto& c : chattings) {
        chatDtos.push_back(toChatMessageDto(c));
    }

    dto::HistorySyncResponse syncBody{room->roomId(), chatDtos, false};

    dto::ResponseHeader syncHeader;
    syncHeader.type = TypeManagement::Sync::ROOM_CHAT;
    syncHeader.success = true;
    syncHeader.timestamp = ExecutionManager::getIsoTimestamp();
    syncHeader.messageId = ExecutionManager::getNextMessageId();

    dto::ResponseDto syncPack{syncHeader, syncBody};
    SessionManager::getInstance().sendToSessions(sids, nlohmann::json(syncPack).dump());

    // 요청자 결과 응답
    dto::MessageResponse successBody{room->roomId(), msgId};

    dto::ResponseHeader respHeader;
    respHeader.type = TypeManagement::Chat::MESSAGE_SUCCESS;
    respHeader.success = true;
    respHeader.timestamp = ExecutionManager::getIsoTimestamp();
    respHeader.messageId = msgId;

    dto::ResponseDto resp{respHeader, successBody};
    return resp;
}

// ==========================================================
// 5. RoomCreateHandler 구현
// ==========================================================
std::string RoomCreateHandler::getMethod() const {
    return TypeManagement::Room::CREATE;
}

nlohmann::json RoomCreateHandler::execute(std::shared_ptr<Session> session, 
                                          const dto::RequestHeader& /*header*/, 
                                          const nlohmann::json& rawData) {
    auto req = rawData.get<dto::CreateRequest>();

    // 룸 생성 및 소유자 자동 참여
    auto room = RoomManagement::getInstance().createRoom(req.roomName);
    room->addParticipant(session->userId());

    // 전체 세션에 채팅방 목록 동기화 발송
    sendSynchronizedRooms(SessionManager::getInstance().getAllSessionIds());

    dto::CreateResponse successBody{room->roomId(), room->roomName()};

    dto::ResponseHeader respHeader;
    respHeader.type = TypeManagement::Room::CREATE_SUCCESS;
    respHeader.success = true;
    respHeader.timestamp = ExecutionManager::getIsoTimestamp();
    respHeader.messageId = ExecutionManager::getNextMessageId();

    dto::ResponseDto resp{respHeader, successBody};
    return resp;
}

// ==========================================================
// 6. RoomListHandler 구현
// ==========================================================
std::string RoomListHandler::getMethod() const {
    return TypeManagement::Room::LIST;
}

nlohmann::json RoomListHandler::execute(std::shared_ptr<Session> /*session*/, 
                                        const dto::RequestHeader& /*header*/, 
                                        const nlohmann::json& /*rawData*/) {
    auto rooms = RoomManagement::getInstance().getAllRooms();
    std::vector<dto::RoomSummary> summaries;
    summaries.reserve(rooms.size());

    for (const auto& r : rooms) {
        summaries.push_back(dto::RoomSummary{r->roomId(), r->roomName(), r->getUserCount()});
    }

    dto::RoomListResponse listBody{summaries};

    dto::ResponseHeader respHeader;
    respHeader.type = TypeManagement::Room::LIST_SUCCESS;
    respHeader.success = true;
    respHeader.timestamp = ExecutionManager::getIsoTimestamp();
    respHeader.messageId = ExecutionManager::getNextMessageId();

    dto::ResponseDto resp{respHeader, listBody};
    return resp;
}

// ==========================================================
// 7. RoomEnterHandler 구현
// ==========================================================
std::string RoomEnterHandler::getMethod() const {
    return TypeManagement::Room::ENTER;
}

nlohmann::json RoomEnterHandler::execute(std::shared_ptr<Session> session, 
                                         const dto::RequestHeader& /*header*/, 
                                         const nlohmann::json& rawData) {
    auto req = rawData.get<dto::EnterRequest>();

    auto room = RoomManagement::getInstance().getRoom(req.roomId);
    if (!room) {
        throw std::runtime_error("존재하지 않는 채팅방입니다.");
    }

    // 방에 참여자 등록
    room->addParticipant(session->userId());

    // 전체 세션에 유저수 갱신을 위해 방 목록 동기화 발송
    sendSynchronizedRooms(SessionManager::getInstance().getAllSessionIds());

    dto::EnterResponse successBody{room->roomId(), room->getParticipants()};

    dto::ResponseHeader respHeader;
    respHeader.type = TypeManagement::Room::ENTER_SUCCESS;
    respHeader.success = true;
    respHeader.timestamp = ExecutionManager::getIsoTimestamp();
    respHeader.messageId = ExecutionManager::getNextMessageId();

    dto::ResponseDto resp{respHeader, successBody};
    return resp;
}

// ==========================================================
// 8. RoomExitHandler 구현
// ==========================================================
std::string RoomExitHandler::getMethod() const {
    return TypeManagement::Room::EXIT;
}

nlohmann::json RoomExitHandler::execute(std::shared_ptr<Session> session, 
                                        const dto::RequestHeader& /*header*/, 
                                        const nlohmann::json& rawData) {
    auto req = rawData.get<dto::ExitRequest>();

    auto room = RoomManagement::getInstance().getRoom(req.roomId);
    if (!room) {
        throw std::runtime_error("존재하지 않는 채팅방입니다.");
    }

    // 방에서 탈퇴
    room->removeParticipant(session->userId());

    // 전체 세션에 방 목록 동기화 발송
    sendSynchronizedRooms(SessionManager::getInstance().getAllSessionIds());

    dto::ExitResponse successBody{room->roomId(), "채팅방에서 나갔습니다."};

    dto::ResponseHeader respHeader;
    respHeader.type = TypeManagement::Room::EXIT_SUCCESS;
    respHeader.success = true;
    respHeader.timestamp = ExecutionManager::getIsoTimestamp();
    respHeader.messageId = ExecutionManager::getNextMessageId();

    dto::ResponseDto resp{respHeader, successBody};
    return resp;
}

// ==========================================================
// 9. ChatPrivateHandler 구현 (귓속말)
// ==========================================================
std::string ChatPrivateHandler::getMethod() const {
    return TypeManagement::Chat::PRIVATE;
}

nlohmann::json ChatPrivateHandler::execute(std::shared_ptr<Session> session, 
                                           const dto::RequestHeader& /*header*/, 
                                           const nlohmann::json& rawData) {
    auto req = rawData.get<dto::PrivateRequest>();
    req.senderId = session->userId(); // 신뢰할 수 있는 세션 아이디 바인딩

    long long msgId = ExecutionManager::getNextMessageId();

    // 1. 귓속말 전역 기록 보관
    MessageHistoryManagement::getInstance().saveWhisper(req);

    // 2. 수신 세션 조회 후 귓속말 동기화 푸시 발송
    auto targetSess = SessionManager::getInstance().getSessionByUserId(req.receiverId);
    if (targetSess) {
        dto::PrivateSyncResponse syncBody{req.senderId, req.receiverId, req.message, msgId};

        dto::ResponseHeader syncHeader;
        syncHeader.type = TypeManagement::Sync::PRIVATE_CHAT;
        syncHeader.success = true;
        syncHeader.timestamp = ExecutionManager::getIsoTimestamp();
        syncHeader.messageId = msgId;

        dto::ResponseDto syncPack{syncHeader, syncBody};
        targetSess->send(nlohmann::json(syncPack).dump());
    }

    // 3. 발신 세션 응답 리턴
    dto::PrivateResponse successBody{req.senderId, req.receiverId, req.message, msgId};

    dto::ResponseHeader respHeader;
    respHeader.type = TypeManagement::Chat::PRIVATE_SUCCESS;
    respHeader.success = true;
    respHeader.timestamp = ExecutionManager::getIsoTimestamp();
    respHeader.messageId = msgId;

    dto::ResponseDto resp{respHeader, successBody};
    return resp;
}

// ==========================================================
// 10. ChatPrivateHistoryHandler 구현
// ==========================================================
std::string ChatPrivateHistoryHandler::getMethod() const {
    return TypeManagement::Chat::PRIVATE_HISTORY;
}

nlohmann::json ChatPrivateHistoryHandler::execute(std::shared_ptr<Session> session, 
                                                  const dto::RequestHeader& /*header*/, 
                                                  const nlohmann::json& rawData) {
    auto req = rawData.get<dto::PrivateHistoryRequest>();

    // 귓속말 목록 조회
    auto whispers = MessageHistoryManagement::getInstance().getWhisperHistory(session->userId(), req.targetId);

    dto::PrivateHistoryResponse historyBody{req.targetId, whispers, false};

    dto::ResponseHeader respHeader;
    respHeader.type = TypeManagement::Chat::PRIVATE_HISTORY_SUCCESS;
    respHeader.success = true;
    respHeader.timestamp = ExecutionManager::getIsoTimestamp();
    respHeader.messageId = ExecutionManager::getNextMessageId();

    dto::ResponseDto resp{respHeader, historyBody};
    return resp;
}

// ==========================================================
// 11. ChatHistoryHandler 구현
// ==========================================================
std::string ChatHistoryHandler::getMethod() const {
    return TypeManagement::Chat::HISTORY;
}

nlohmann::json ChatHistoryHandler::execute(std::shared_ptr<Session> session, 
                                           const dto::RequestHeader& /*header*/, 
                                           const nlohmann::json& rawData) {
    auto req = rawData.get<dto::HistoryRequest>();

    auto room = RoomManagement::getInstance().getRoom(req.roomId);
    if (!room) {
        throw std::runtime_error("존재하지 않는 채팅방입니다.");
    }

    // 방 내부 채팅 (나를 향한 귓속말 및 일반 메시지 자동 보안 필터링 조회)
    auto chattings = room->getChatting(session->userId());
    std::vector<dto::ChatMessage> chatDtos;
    chatDtos.reserve(chattings.size());
    for (const auto& c : chattings) {
        chatDtos.push_back(toChatMessageDto(c));
    }

    dto::HistoryResponse historyBody{room->roomId(), chatDtos, false};

    dto::ResponseHeader respHeader;
    respHeader.type = TypeManagement::Chat::HISTORY_SUCCESS;
    respHeader.success = true;
    respHeader.timestamp = ExecutionManager::getIsoTimestamp();
    respHeader.messageId = ExecutionManager::getNextMessageId();

    dto::ResponseDto resp{respHeader, historyBody};
    return resp;
}

} // namespace com::message::server

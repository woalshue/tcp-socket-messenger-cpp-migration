#pragma once

#include <string>

// C 표준 stdlib.h 매크로 EXIT_SUCCESS(0) 와의 네이밍 충돌 방지
#ifdef EXIT_SUCCESS
#undef EXIT_SUCCESS
#endif

namespace com::message::TypeManagement {

// --- 공통 및 에러 ---
inline const std::string ERROR = "ERROR";

// --- 로그인 관련 (Authentication) ---
namespace Auth {
    inline const std::string LOGIN = "LOGIN";
    inline const std::string LOGIN_SUCCESS = "LOGIN-SUCCESS";
    inline const std::string LOGOUT = "LOGOUT";
    inline const std::string LOGOUT_SUCCESS = "LOGOUT-SUCCESS";
}

// --- 사용자 관련 (User) ---
namespace User {
    inline const std::string LIST = "USER-LIST";
    inline const std::string LIST_SUCCESS = "USER-LIST-SUCCESS";
}

// --- 채팅 기능 (Chat & Room) ---
namespace Chat {
    inline const std::string MESSAGE = "CHAT-MESSAGE";
    inline const std::string MESSAGE_SUCCESS = "CHAT-MESSAGE-SUCCESS";
    inline const std::string MESSAGE_RECEIVE = "CHAT-MESSAGE-RECEIVE";

    inline const std::string PRIVATE = "PRIVATE-MESSAGE";
    inline const std::string PRIVATE_SUCCESS = "PRIVATE-MESSAGE-SUCCESS";
    inline const std::string PRIVATE_MESSAGE_RECEIVE = "PRIVATE-MESSAGE-RECEIVE";
    
    inline const std::string PRIVATE_HISTORY = "PRIVATE-MESSAGE-HISTORY";
    inline const std::string PRIVATE_HISTORY_SUCCESS = "PRIVATE-MESSAGE-HISTORY-SUCCESS";

    inline const std::string HISTORY = "CHAT-MESSAGE-HISTORY";
    inline const std::string HISTORY_SUCCESS = "CHAT-MESSAGE-HISTORY-SUCCESS";
}

namespace Room {
    inline const std::string LIST = "CHAT-ROOM-LIST";
    inline const std::string LIST_SUCCESS = "CHAT-ROOM-LIST-SUCCESS";
    
    inline const std::string CREATE = "CHAT-ROOM-CREATE";
    inline const std::string CREATE_SUCCESS = "CHAT-ROOM-CREATE-SUCCESS";
    
    inline const std::string ENTER = "CHAT-ROOM-ENTER";
    inline const std::string ENTER_SUCCESS = "CHAT-ROOM-ENTER-SUCCESS";
    
    inline const std::string EXIT = "CHAT-ROOM-EXIT";
    inline const std::string EXIT_SUCCESS = "CHAT-ROOM-EXIT-SUCCESS";
}

namespace Sync {
    inline const std::string USER = "SYNC-USER";
    inline const std::string ROOM = "SYNC-ROOM";
    inline const std::string ROOM_CHAT = "SYNC-ROOM-CHAT";
    inline const std::string PRIVATE_CHAT = "SYNC-PRIVATE-CHAT";
}

} // namespace com::message::TypeManagement

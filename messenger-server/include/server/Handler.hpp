#pragma once

#include <string>
#include <memory>
#include <nlohmann/json.hpp>
#include "common/Dtos.hpp"

namespace com::message::server {

class Session; // 전방 선언

class Handler {
public:
    virtual ~Handler() = default;
    
    // 핸들러가 처리하는 커맨드 타입 식별 문자열 (예: "LOGIN", "CHAT-MESSAGE")
    virtual std::string getMethod() const = 0;
    
    // 비즈니스 로직을 수행하고 nlohmann::json 타입의 응답 바디 데이터를 반환
    // 구체 DTO 캐스팅은 이 함수 내에서 rawData.get<SpecificRequest>() 형식으로 처리
    virtual nlohmann::json execute(std::shared_ptr<Session> session, 
                                   const com::message::dto::RequestHeader& header, 
                                   const nlohmann::json& rawData) = 0;
};

} // namespace com::message::server

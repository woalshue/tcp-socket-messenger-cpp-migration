#include "server/ExecutionManager.hpp"
#include "server/HandlerFactory.hpp"
#include "server/SessionManager.hpp"
#include "common/TypeManagement.hpp"
#include "common/Dtos.hpp"
#include <nlohmann/json.hpp>
#include <spdlog/spdlog.h>
#include <chrono>
#include <iomanip>
#include <sstream>

namespace com::message::server {

namespace {
// 에러 응답 공통 헬퍼
void sendErrorResponse(std::shared_ptr<Session> session, const std::string& code, const std::string& message) {
    com::message::dto::ResponseHeader respHeader;
    respHeader.type = com::message::TypeManagement::ERROR;
    respHeader.success = false;
    respHeader.timestamp = ExecutionManager::getIsoTimestamp();
    respHeader.messageId = ExecutionManager::getNextMessageId();

    com::message::dto::ErrorDto errBody{code, message};
    
    com::message::dto::ResponseDto resp{respHeader, errBody};
    session->send(nlohmann::json(resp).dump());
}
} // namespace

std::string ExecutionManager::getIsoTimestamp() {
    auto now = std::chrono::system_clock::now();
    auto in_time_t = std::chrono::system_clock::to_time_t(now);
    
    // 밀리초 정보 추출
    auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(
        now.time_since_epoch()
    ) % 1000;

    std::stringstream ss;
    ss << std::put_time(std::gmtime(&in_time_t), "%Y-%m-%dT%H:%M:%S");
    ss << '.' << std::setfill('0') << std::setw(3) << ms.count() << 'Z';
    return ss.str();
}

void ExecutionManager::dispatch(std::shared_ptr<Session> session, const std::string& jsonPacket) {
    try {
        // 1. JSON 파싱
        nlohmann::json root;
        try {
            root = nlohmann::json::parse(jsonPacket);
        } catch (const std::exception& e) {
            spdlog::error("[ExecutionManager] JSON Parse error: {}", e.what());
            sendErrorResponse(session, "400", "Bad Request: Invalid JSON format.");
            return;
        }

        // 2. 헤더 역직렬화
        com::message::dto::RequestHeader header;
        try {
            header = root.at("header").get<com::message::dto::RequestHeader>();
        } catch (const std::exception& e) {
            spdlog::error("[ExecutionManager] Header parse error: {}", e.what());
            sendErrorResponse(session, "400", "Bad Request: Missing or invalid request header.");
            return;
        }

        spdlog::debug("[ExecutionManager] Dispatching command: {}", header.type.c_str());

        // 3. 핸들러 획득
        auto handler = HandlerFactory::getInstance().getHandler(header.type);
        if (!handler) {
            spdlog::warn("[ExecutionManager] Handler not found for: {}", header.type.c_str());
            sendErrorResponse(session, "404", "Not Found: Unknown request type '" + header.type + "'");
            return;
        }

        // 4. 핸들러 실행
        nlohmann::json rawData = root.contains("data") ? root.at("data") : nlohmann::json::object();
        nlohmann::json responseJson;
        try {
            responseJson = handler->execute(session, header, rawData);
        } catch (const std::exception& e) {
            spdlog::error("[ExecutionManager] Business exception in handler '{}': {}", header.type.c_str(), e.what());
            sendErrorResponse(session, "500", std::string("Internal Business Error: ") + e.what());
            return;
        }

        // 5. 로그인 성공 시 유저 상태 및 세션 매핑 적용 (SessionManager 체크)
        // LoginHandler가 성공적으로 끝나면 응답 데이터에 sessionId가 들어있다.
        // nlohmann::json에서 응답 헤더와 바디의 정보가 존재하므로 이를 분석한다.
        if (header.type == com::message::TypeManagement::Auth::LOGIN && responseJson.contains("header")) {
            auto respHeader = responseJson.at("header").get<com::message::dto::ResponseHeader>();
            if (respHeader.success && responseJson.contains("data")) {
                auto loginResp = responseJson.at("data").get<com::message::dto::LoginResponse>();
                // 세션 매니저에 유저 바인딩 수행
                SessionManager::getInstance().bindUser(session->sessionId(), loginResp.userId);
            }
        } 
        // 로그아웃 요청의 경우 소켓 해제
        else if (header.type == com::message::TypeManagement::Auth::LOGOUT) {
            SessionManager::getInstance().unbindUser(session->sessionId());
        }

        // 6. 패킷 최종 전송
        session->send(responseJson.dump());

    } catch (const std::exception& e) {
        spdlog::error("[ExecutionManager] Global exception: {}", e.what());
        sendErrorResponse(session, "500", std::string("Fatal internal error: ") + e.what());
    }
}

} // namespace com::message::server

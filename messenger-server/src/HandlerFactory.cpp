#include "server/HandlerFactory.hpp"
#include "server/Handlers.hpp"
#include <spdlog/spdlog.h>

namespace com::message::server {

void HandlerFactory::registerHandler(std::shared_ptr<Handler> handler) {
    if (handler) {
        std::string method = handler->getMethod();
        handlerMap_[method] = handler;
        spdlog::info("[HandlerFactory] Registered handler for command: {}", method.c_str());
    }
}

std::shared_ptr<Handler> HandlerFactory::getHandler(const std::string& method) {
    auto it = handlerMap_.find(method);
    if (it != handlerMap_.end()) {
        return it->second;
    }
    spdlog::warn("[HandlerFactory] Handler not found for command: {}", method.c_str());
    return nullptr;
}

// 4단계의 비즈니스 핸들러 구현체 등록 완료
void HandlerFactory::init() {
    spdlog::info("[HandlerFactory] Initializing all handlers...");
    
    registerHandler(std::make_shared<LoginHandler>());
    registerHandler(std::make_shared<LogoutHandler>());
    registerHandler(std::make_shared<UserListHandler>());
    registerHandler(std::make_shared<ChatMessageHandler>());
    registerHandler(std::make_shared<RoomCreateHandler>());
    registerHandler(std::make_shared<RoomListHandler>());
    registerHandler(std::make_shared<RoomEnterHandler>());
    registerHandler(std::make_shared<RoomExitHandler>());
    registerHandler(std::make_shared<ChatPrivateHandler>());
    registerHandler(std::make_shared<ChatPrivateHistoryHandler>());
    registerHandler(std::make_shared<ChatHistoryHandler>());
}

} // namespace com::message::server

#pragma once

#include <unordered_map>
#include <string>
#include <memory>
#include "server/Handler.hpp"

namespace com::message::server {

class HandlerFactory {
private:
    HandlerFactory() = default;
    ~HandlerFactory() = default;

    std::unordered_map<std::string, std::shared_ptr<Handler>> handlerMap_;

public:
    static HandlerFactory& getInstance() {
        static HandlerFactory instance;
        return instance;
    }

    // 서버 시작 시 수동으로 모든 핸들러를 등록해주는 함수 (자바의 Reflections 리플렉션 스캔 대체)
    void init();

    // 팩토리에 핸들러 등록
    void registerHandler(std::shared_ptr<Handler> handler);

    // 커맨드 타입에 따른 핸들러 획득
    std::shared_ptr<Handler> getHandler(const std::string& method);
};

} // namespace com::message::server

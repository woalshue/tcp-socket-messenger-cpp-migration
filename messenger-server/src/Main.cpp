#include <asio.hpp>
#include <spdlog/spdlog.h>
#include "server/MessageServer.hpp"
#include "server/HandlerFactory.hpp"

int main() {
    // 로그 포맷 세팅
    spdlog::set_pattern("[%Y-%m-%d %H:%M:%S.%f] [%^%l%$] %v");
    spdlog::info("Starting Messenger Server...");

    try {
        // 정적 비즈니스 핸들러 팩토리 로드
        com::message::server::HandlerFactory::getInstance().init();

        asio::io_context ioContext;

        // 서버 뼈대 생성 및 기동 (포트 8080)
        com::message::server::MessageServer server(ioContext, 8080);
        server.start();

        // 비동기 이벤트 루프 실행 (동작하는 동안 블로킹됨)
        ioContext.run();

    } catch (const std::exception& e) {
        spdlog::critical("Fatal exception in main: {}", e.what());
        return 1;
    }

    return 0;
}

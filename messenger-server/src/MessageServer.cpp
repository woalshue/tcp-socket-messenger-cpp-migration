#include "server/MessageServer.hpp"
#include "server/Session.hpp"
#include <spdlog/spdlog.h>

namespace com::message::server {

MessageServer::MessageServer(asio::io_context& ioContext, int port)
    : ioContext_(ioContext),
      acceptor_(ioContext, asio::ip::tcp::endpoint(asio::ip::tcp::v4(), port)) {
    spdlog::info("MessageServer initialized on port {}", port);
}

void MessageServer::start() {
    doAccept();
}

void MessageServer::doAccept() {
    acceptor_.async_accept(
        [this](asio::error_code ec, asio::ip::tcp::socket socket) {
            if (!ec) {
                spdlog::info("New client connection accepted from: {}", 
                             socket.remote_endpoint().address().to_string().c_str());

                // 1. 소켓 소유권을 담은 Session 생성
                auto session = std::make_shared<Session>(std::move(socket));
                
                // 2. 세션 비동기 수신 대기 시작
                session->start();
            } else {
                spdlog::error("Accept error: {}", ec.message().c_str());
            }

            // 3. 지속적인 다음 접속 비동기 대기
            doAccept();
        }
    );
}

} // namespace com::message::server

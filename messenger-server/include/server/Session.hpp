#pragma once

#include <asio.hpp>
#include <memory>
#include <vector>
#include <string>
#include <queue>
#include <mutex>
#include "common/Protocol.hpp"

namespace com::message::server {

class Session : public std::enable_shared_from_this<Session> {
private:
    asio::ip::tcp::socket socket_;
    std::vector<char> readBuffer_;
    std::vector<char> inputBuffer_; // 누적 버퍼 추가
    com::message::protocol::FramingHelper::ParserState parserState_;

    // 비동기 쓰기 버퍼 제어용 큐 및 뮤텍스 (스레드 세이프)
    std::queue<std::string> writeQueue_;
    std::mutex writeMutex_;
    bool isWriting_ = false;

    std::string sessionId_;
    std::string userId_;

public:
    explicit Session(asio::ip::tcp::socket socket);
    ~Session();

    void start();
    void send(const std::string& message);
    void close();

    asio::ip::tcp::socket& socket() { return socket_; }
    const std::string& sessionId() const { return sessionId_; }
    const std::string& userId() const { return userId_; }
    void setUserId(const std::string& userId) { userId_ = userId; }

private:
    void doRead();
    void doWriteLoop();
    void handlePacket(const std::string& jsonPacket);
};

} // namespace com::message::server

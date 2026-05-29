#include "server/Session.hpp"
#include "server/SessionManager.hpp"
#include "server/ExecutionManager.hpp"
#include <random>
#include <sstream>
#include <iomanip>
#include <spdlog/spdlog.h>

namespace com::message::server {

namespace {
// 세션 고유 ID(UUID 형태의 16바이트 hex 값) 생성기
std::string generateSessionId() {
    static std::random_device rd;
    static std::mt19937 gen(rd());
    std::uniform_int_distribution<> dis(0, 15);
    std::stringstream ss;
    ss << std::hex;
    for (int i = 0; i < 16; ++i) {
        ss << dis(gen);
    }
    return ss.str();
}
} // namespace

Session::Session(asio::ip::tcp::socket socket)
    : socket_(std::move(socket)),
      readBuffer_(8192),
      sessionId_(generateSessionId()) {
    spdlog::info("Session created. sessionId: {}", sessionId_.c_str());
}

Session::~Session() {
    spdlog::info("Session destroyed. sessionId: {}", sessionId_.c_str());
}

void Session::start() {
    SessionManager::getInstance().addSession(sessionId_, shared_from_this());
    doRead();
}

void Session::send(const std::string& message) {
    // 1. 송신할 본문 데이터 패킹 ("message-length:<len>\n<data>")
    std::string packedMessage = com::message::protocol::FramingHelper::pack(message);
    
    // 2. 큐에 집어넣고 전송 루프 기동
    bool startWrite = false;
    {
        std::lock_guard<std::mutex> lock(writeMutex_);
        writeQueue_.push(std::move(packedMessage));
        
        if (!isWriting_) {
            isWriting_ = true;
            startWrite = true;
        }
    }
    
    if (startWrite) {
        doWriteLoop();
    }
}

void Session::close() {
    asio::error_code ec;
    socket_.close(ec);
    SessionManager::getInstance().removeSession(sessionId_);
}

void Session::doRead() {
    auto self(shared_from_this());
    socket_.async_read_some(
        asio::buffer(readBuffer_.data(), readBuffer_.size()),
        [this, self](asio::error_code ec, std::size_t length) {
            if (!ec && length > 0) {
                // 1. 수신 데이터를 영구 inputBuffer에 추가
                inputBuffer_.insert(inputBuffer_.end(), readBuffer_.begin(), readBuffer_.begin() + length);

                // 2. 데이터 유닛이 다 채워진 완전한 패킷들을 연속 추출하여 처리
                while (true) {
                    auto packetOpt = com::message::protocol::FramingHelper::tryUnpack(inputBuffer_, parserState_);
                    if (!packetOpt.has_value()) {
                        break; // 더 이상 완성된 패킷이 없음
                    }

                    // 완전한 JSON 패킷 처리
                    handlePacket(packetOpt.value());
                }

                // 3. 지속적인 비동기 읽기 수행
                doRead();
            } else {
                if (ec == asio::error::eof || ec == asio::error::connection_reset) {
                    spdlog::info("Client disconnected gracefully. sessionId: {}", sessionId_.c_str());
                } else {
                    spdlog::error("Session read error: {}, sessionId: {}", ec.message().c_str(), sessionId_.c_str());
                }
                close();
            }
        }
    );
}

void Session::doWriteLoop() {
    auto self(shared_from_this());
    
    std::string currentMsg;
    {
        std::lock_guard<std::mutex> lock(writeMutex_);
        if (writeQueue_.empty()) {
            isWriting_ = false;
            return;
        }
        currentMsg = writeQueue_.front();
    }

    // 비동기 쓰기 시작
    asio::async_write(
        socket_,
        asio::buffer(currentMsg.data(), currentMsg.size()),
        [this, self](asio::error_code ec, std::size_t /*length*/) {
            if (!ec) {
                {
                    std::lock_guard<std::mutex> lock(writeMutex_);
                    writeQueue_.pop(); // 성공적으로 보낸 것 제거
                }
                // 다음 메시지 연속 전송 루프 기동
                doWriteLoop();
            } else {
                spdlog::error("Session write error: {}, sessionId: {}", ec.message().c_str(), sessionId_.c_str());
                close();
            }
        }
    );
}

// 추출된 본문 패킷을 비즈니스 핸들러로 전달하는 진입점
void Session::handlePacket(const std::string& jsonPacket) {
    spdlog::debug("Received full packet: {}", jsonPacket.c_str());
    
    // 4단계: 비동기 데이터 라우팅 핸들러 실행
    ExecutionManager::dispatch(shared_from_this(), jsonPacket);
}

} // namespace com::message::server

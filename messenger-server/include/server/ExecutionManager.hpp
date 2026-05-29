#pragma once

#include <string>
#include <memory>
#include <atomic>
#include "server/Session.hpp"

namespace com::message::server {

class ExecutionManager {
private:
    inline static std::atomic<long long> nextMessageId_{1};

public:
    // 응답 메시지 고유 ID 시퀀스 획득 (자바의 AtomicLongIdManagement 대체)
    static long long getNextMessageId() {
        return nextMessageId_.fetch_add(1);
    }

    // ISO-8601 호환 문자열 생성 헬퍼
    static std::string getIsoTimestamp();

    // 완전한 패킷 문자열을 받아서 헤더 파싱 후 매핑 핸들러 기동 (NIO ExecutionManager 대체)
    static void dispatch(std::shared_ptr<Session> session, const std::string& jsonPacket);
};

} // namespace com::message::server

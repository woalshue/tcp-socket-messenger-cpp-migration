#pragma once

#include <string>
#include <optional>
#include <vector>

namespace com::message::protocol {

class FramingHelper {
public:
    // 송신용 메시지 패킹: "message-length:<body_len>\n<body_json>"
    static std::string pack(const std::string& bodyJson);

    // 수신 버퍼 파싱 상태 구조체
    struct ParserState {
        int targetBodyLength = -1;
        int headerFullLength = -1;
    };

    // 버퍼에서 완전한 패킷이 있는지 검사하고, 있으면 본문을 잘라내 반환
    // input_buffer: 누적된 바이너리 버퍼
    // state: 파서 상태 객체 (세션별 보관 필요)
    // 리턴: 완전한 JSON 본문 문자열 (준비되지 않았으면 std::nullopt)
    static std::optional<std::string> tryUnpack(std::vector<char>& inputBuffer, ParserState& state);
};

} // namespace com::message::protocol

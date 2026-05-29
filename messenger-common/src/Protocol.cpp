#include "common/Protocol.hpp"
#include <algorithm>
#include <string_view>
#include <stdexcept>
#include <spdlog/spdlog.h>

namespace com::message::protocol {

std::string FramingHelper::pack(const std::string& bodyJson) {
    std::string header = "message-length:" + std::to_string(bodyJson.size()) + "\n";
    return header + bodyJson;
}

std::optional<std::string> FramingHelper::tryUnpack(std::vector<char>& inputBuffer, ParserState& state) {
    const std::string_view prefix = "message-length:";

    // 1. 헤더 길이 정보가 아직 파싱되지 않은 경우
    if (state.targetBodyLength == -1) {
        // 버퍼에서 개행 문자 '\n'을 검색
        auto it = std::find(inputBuffer.begin(), inputBuffer.end(), '\n');
        if (it == inputBuffer.end()) {
            return std::nullopt; // 아직 개행 문자가 들어오지 않음
        }

        // 개행 문자까지의 헤더 문자열 파싱
        std::string headerStr(inputBuffer.begin(), it);
        state.headerFullLength = static_cast<int>(std::distance(inputBuffer.begin(), it)) + 1; // '\n' 자체 길이 포함

        if (headerStr.rfind(prefix, 0) == 0) { // prefix로 시작하는지 확인
            std::string lenStr = headerStr.substr(prefix.size());
            try {
                state.targetBodyLength = std::stoi(lenStr);
            } catch (const std::exception& e) {
                spdlog::error("Invalid header format for body length: {}, err: {}", headerStr.c_str(), e.what());
                // 잘못된 패킷 복구를 위해 일단 버퍼를 리셋하거나 개행 문자 영역까지 삭제
                inputBuffer.erase(inputBuffer.begin(), inputBuffer.begin() + state.headerFullLength);
                state.targetBodyLength = -1;
                state.headerFullLength = -1;
                return std::nullopt;
            }
        } else {
            spdlog::error("Invalid packet header prefix: {}", headerStr.c_str());
            // 잘못된 헤더이므로 강제 파괴 처리
            inputBuffer.erase(inputBuffer.begin(), inputBuffer.begin() + state.headerFullLength);
            state.headerFullLength = -1;
            return std::nullopt;
        }
    }

    // 2. 바디가 다 왔는지 검사
    int requiredTotalSize = state.headerFullLength + state.targetBodyLength;
    if (static_cast<int>(inputBuffer.size()) < requiredTotalSize) {
        return std::nullopt; // 바디 데이터 부족
    }

    // 3. 본문 패킷 추출
    std::string bodyJson(inputBuffer.begin() + state.headerFullLength, inputBuffer.begin() + requiredTotalSize);

    // 4. 버퍼에서 추출 완료한 패킷 제거
    inputBuffer.erase(inputBuffer.begin(), inputBuffer.begin() + requiredTotalSize);

    // 5. 파서 상태 초기화
    state.targetBodyLength = -1;
    state.headerFullLength = -1;

    return bodyJson;
}

} // namespace com::message::protocol

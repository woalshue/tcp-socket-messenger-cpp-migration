#pragma once

#include <iostream>
#include <string>
#include <sstream>
#include <mutex>

namespace spdlog {

enum class level {
    trace, debug, info, warn, err, critical, off
};

inline void set_pattern(const std::string&) {}

inline std::mutex& get_log_mutex() {
    static std::mutex mtx;
    return mtx;
}

// 헬퍼: 단일 인자를 문자열 스트림에 삽입하고 다음 포지션 갱신
template<typename T>
void format_helper(std::stringstream& ss, const std::string& fmt, size_t& lastPos, const T& value) {
    size_t pos = fmt.find("{}", lastPos);
    if (pos != std::string::npos) {
        ss << fmt.substr(lastPos, pos - lastPos);
        ss << value;
        lastPos = pos + 2;
    }
}

// 가변 인자 팩을 순차 치환하여 형식 문자열 생성
template<typename... Args>
std::string format_string(const std::string& fmt, const Args&... args) {
    std::stringstream ss;
    size_t lastPos = 0;
    
    // 이니셜라이저 리스트로 가변 템플릿 전개 및 치환 실행
    int dummy[] = { 0, ( (void)format_helper(ss, fmt, lastPos, args), 0 )... };
    (void)dummy;

    if (lastPos < fmt.size()) {
        ss << fmt.substr(lastPos);
    }
    return ss.str();
}

inline std::string format_string(const std::string& fmt) {
    return fmt;
}

// ==========================================
// 로그 레벨별 표준 출력 프론트엔드 함수 정의
// ==========================================

template<typename... Args>
void info(const std::string& fmt, const Args&... args) {
    std::lock_guard<std::mutex> lock(get_log_mutex());
    std::cout << "[INFO] " << format_string(fmt, args...) << "\n" << std::flush;
}

template<typename... Args>
void error(const std::string& fmt, const Args&... args) {
    std::lock_guard<std::mutex> lock(get_log_mutex());
    std::cerr << "[ERROR] " << format_string(fmt, args...) << "\n" << std::flush;
}

template<typename... Args>
void warn(const std::string& fmt, const Args&... args) {
    std::lock_guard<std::mutex> lock(get_log_mutex());
    std::cerr << "[WARN] " << format_string(fmt, args...) << "\n" << std::flush;
}

template<typename... Args>
void debug(const std::string& fmt, const Args&... args) {
    std::lock_guard<std::mutex> lock(get_log_mutex());
    std::cout << "[DEBUG] " << format_string(fmt, args...) << "\n" << std::flush;
}

template<typename... Args>
void critical(const std::string& fmt, const Args&... args) {
    std::lock_guard<std::mutex> lock(get_log_mutex());
    std::cerr << "[CRITICAL] " << format_string(fmt, args...) << "\n" << std::flush;
}

} // namespace spdlog

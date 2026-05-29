cmake_minimum_required(VERSION 3.20)

# 최신 CMake(4.x 이상)에서 오래된 서브 모듈(nlohmann/json 등)의 하위 호환 정책 에러를 우회
set(CMAKE_POLICY_VERSION_MINIMUM 3.5)
if(POLICY CMP0135)
    cmake_policy(SET CMP0135 NEW)
endif()

project(messenger-system VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# 의존성 모듈 로드
include(cmake/Dependencies.cmake)

# FetchContent 완료 후 Asio 및 Json 헤더 단독(Header-Only) include 경로를 명시적 바인딩
# FetchContent 완료 후 Asio 및 Json 헤더 단독(Header-Only) include 경로를 절대 경로로 보장 등록
include_directories(SYSTEM ${CMAKE_BINARY_DIR}/_deps/asio-src/asio/include)
include_directories(SYSTEM ${CMAKE_BINARY_DIR}/_deps/json-src/include)

# 공통 컴파일 정의 설정 (독립형 Asio 매크로 포함)
add_compile_definitions(ASIO_STANDALONE)

# 하위 프로젝트 포함
add_subdirectory(messenger-common)
add_subdirectory(messenger-server)
add_subdirectory(messenger-client)

message(STATUS "Messenger System configured successfully.")

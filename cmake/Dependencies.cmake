include(FetchContent)

# 1. Standalone Asio (독립형 Asio - Boost 의존 없이 가볍게 비동기 네트워크 구동)
message(STATUS "Fetching Standalone Asio...")
FetchContent_Declare(
    asio
    GIT_REPOSITORY https://github.com/chriskohlhoff/asio.git
    GIT_TAG asio-1-28-0
)
FetchContent_MakeAvailable(asio)

# Asio 헤더 단독 라이브러리의 include 경로를 명시적으로 등록
FetchContent_GetProperties(asio)
if(NOT asio_POPULATED)
    FetchContent_Populate(asio)
endif()
include_directories(SYSTEM ${asio_SOURCE_DIR}/include)

# 2. nlohmann/json (Modern C++ JSON 파서)
message(STATUS "Fetching nlohmann/json...")
FetchContent_Declare(
    json
    URL https://github.com/nlohmann/json/releases/download/v3.11.2/json.tar.xz
)
FetchContent_MakeAvailable(json)

add_library(messenger-common STATIC
    src/Protocol.cpp
)

target_include_directories(messenger-common PUBLIC
    include
    ${CMAKE_BINARY_DIR}/_deps/asio-src/asio/include
    ${CMAKE_BINARY_DIR}/_deps/json-src/include
)

# 외부 라이브러리 연동
target_link_libraries(messenger-common PUBLIC
    nlohmann_json::nlohmann_json
)

add_executable(messenger-client
    src/Main.cpp
)

target_include_directories(messenger-client PRIVATE
    include
)

target_link_libraries(messenger-client PRIVATE
    messenger-common
    nlohmann_json::nlohmann_json
)

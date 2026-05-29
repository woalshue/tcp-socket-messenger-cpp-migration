add_executable(messenger-server
    src/Main.cpp
    src/Session.cpp
    src/MessageServer.cpp
    src/SessionManager.cpp
    src/UserManagement.cpp
    src/RoomManagement.cpp
    src/MessageHistoryManagement.cpp
    src/HandlerFactory.cpp
    src/Handlers.cpp
    src/ExecutionManager.cpp
)

target_include_directories(messenger-server PRIVATE
    include
)

# 하위 모듈 의존성 링크
target_link_libraries(messenger-server PRIVATE
    messenger-common
    nlohmann_json::nlohmann_json
)

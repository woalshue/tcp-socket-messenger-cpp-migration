#pragma once

#include <unordered_map>
#include <string>
#include <mutex>
#include <memory>
#include <vector>
#include <atomic>
#include "server/Entities.hpp"

namespace com::message::server {

class RoomManagement {
private:
    RoomManagement() = default;
    ~RoomManagement() = default;

    RoomManagement(const RoomManagement&) = delete;
    RoomManagement& operator=(const RoomManagement&) = delete;

    std::unordered_map<long long, std::shared_ptr<RoomEntity>> rooms_;
    std::mutex mutex_;
    std::atomic<long long> nextRoomId_{1}; // 룸 생성용 Atomic Sequence

public:
    static RoomManagement& getInstance() {
        static RoomManagement instance;
        return instance;
    }

    // 새로운 채팅방 생성 및 등록 (Atomic ID 자동 생성 및 반환)
    std::shared_ptr<RoomEntity> createRoom(const std::string& roomName);

    void addRoom(std::shared_ptr<RoomEntity> room);
    std::shared_ptr<RoomEntity> getRoom(long long roomId);
    std::vector<std::shared_ptr<RoomEntity>> getAllRooms();
};

} // namespace com::message::server

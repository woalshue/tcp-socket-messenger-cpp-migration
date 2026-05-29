#include "server/RoomManagement.hpp"
#include <spdlog/spdlog.h>

namespace com::message::server {

std::shared_ptr<RoomEntity> RoomManagement::createRoom(const std::string& roomName) {
    long long roomId = nextRoomId_.fetch_add(1); // 스레드 세이프 시퀀스 증가
    auto room = std::make_shared<RoomEntity>(roomId, roomName, 0);
    
    addRoom(room);
    return room;
}

void RoomManagement::addRoom(std::shared_ptr<RoomEntity> room) {
    if (room) {
        std::lock_guard<std::mutex> lock(mutex_);
        rooms_[room->roomId()] = room;
        spdlog::info("[RoomManagement] Room registered: ID={}, Name={}", room->roomId(), room->roomName());
    }
}

std::shared_ptr<RoomEntity> RoomManagement::getRoom(long long roomId) {
    std::lock_guard<std::mutex> lock(mutex_);
    auto it = rooms_.find(roomId);
    if (it != rooms_.end()) {
        return it->second;
    }
    return nullptr;
}

std::vector<std::shared_ptr<RoomEntity>> RoomManagement::getAllRooms() {
    std::lock_guard<std::mutex> lock(mutex_);
    std::vector<std::shared_ptr<RoomEntity>> result;
    result.reserve(rooms_.size());
    for (const auto& [_, room] : rooms_) {
        result.push_back(room);
    }
    return result;
}

} // namespace com::message::server

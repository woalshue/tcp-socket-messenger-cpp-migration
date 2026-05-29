#include "server/UserManagement.hpp"
#include <stdexcept>
#include <spdlog/spdlog.h>

namespace com::message::server {

UserManagement::UserManagement() {
    // 기본 시스템 등록 유저 초기화 (자바와 동일 규격)
    users_["marco"] = UserEntity{"marco", "마르코", "nhnacademy123"};
    users_["admin"] = UserEntity{"admin", "admin", "1234"};
    users_["jaemin"] = UserEntity{"jaemin", "재민", "1234"};
    spdlog::info("[UserManagement] Default system users initialized.");
}

void UserManagement::addUser(const UserEntity& user) {
    std::lock_guard<std::mutex> lock(mutex_);
    if (users_.find(user.userId) != users_.end()) {
        throw std::runtime_error("AlreadyExistException: 이미 존재하는 아이디입니다.");
    }
    users_[user.userId] = user;
    spdlog::info("[UserManagement] User added: {}", user.userId);
}

std::optional<UserEntity> UserManagement::getUser(const std::string& userId) {
    std::lock_guard<std::mutex> lock(mutex_);
    auto it = users_.find(userId);
    if (it != users_.end()) {
        return it->second;
    }
    spdlog::warn("[UserManagement] User not found: {}", userId);
    return std::nullopt;
}

std::vector<UserEntity> UserManagement::getAllUsers() {
    std::lock_guard<std::mutex> lock(mutex_);
    std::vector<UserEntity> result;
    result.reserve(users_.size());
    for (const auto& [_, user] : users_) {
        result.push_back(user);
    }
    return result;
}

} // namespace com::message::server

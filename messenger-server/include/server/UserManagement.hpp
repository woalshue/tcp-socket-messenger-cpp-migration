#pragma once

#include <unordered_map>
#include <string>
#include <mutex>
#include <vector>
#include <optional>
#include "server/Entities.hpp"

namespace com::message::server {

class UserManagement {
private:
    UserManagement();
    ~UserManagement() = default;

    UserManagement(const UserManagement&) = delete;
    UserManagement& operator=(const UserManagement&) = delete;

    std::unordered_map<std::string, UserEntity> users_;
    std::mutex mutex_;

public:
    static UserManagement& getInstance() {
        static UserManagement instance;
        return instance;
    }

    void addUser(const UserEntity& user);
    std::optional<UserEntity> getUser(const std::string& userId);
    std::vector<UserEntity> getAllUsers();
};

} // namespace com::message::server

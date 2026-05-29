#include "common/Dtos.hpp"
#include "common/Protocol.hpp"
#include "common/TypeManagement.hpp"
#include <asio.hpp>
#include <chrono>
#include <iomanip>
#include <iostream>
#include <mutex>
#include <nlohmann/json.hpp>
#include <spdlog/spdlog.h>
#include <sstream>
#include <string>
#include <thread>
#include <vector>

using asio::ip::tcp;

// 클라이언트 상태 전역 변수
std::string g_sessionId = "";
std::string g_userId = "";
std::string g_userName = "";
bool g_running = true;

std::mutex g_socketMutex;
std::vector<char> g_inputBuffer;
com::message::protocol::FramingHelper::ParserState g_parserState;

// ISO-8601 타임스탬프 획득 헬퍼
std::string getIsoTimestamp() {
  auto now = std::chrono::system_clock::now();
  auto in_time_t = std::chrono::system_clock::to_time_t(now);
  auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(
                now.time_since_epoch()) %
            1000;

  std::stringstream ss;
  ss << std::put_time(std::gmtime(&in_time_t), "%Y-%m-%dT%H:%M:%S");
  ss << '.' << std::setfill('0') << std::setw(3) << ms.count() << 'Z';
  return ss.str();
}

// 패킷 송신 헬퍼
void sendPacket(tcp::socket &socket, const std::string &type,
                const nlohmann::json &data) {
  com::message::dto::RequestHeader header;
  header.type = type;
  header.sessionId = g_sessionId;
  header.timestamp = getIsoTimestamp();

  com::message::dto::RequestDto req{header, data};
  std::string bodyJson = nlohmann::json(req).dump();
  std::string packed = com::message::protocol::FramingHelper::pack(bodyJson);

  std::lock_guard<std::mutex> lock(g_socketMutex);
  asio::error_code ec;
  asio::write(socket, asio::buffer(packed.data(), packed.size()), ec);
  if (ec) {
    spdlog::error("Packet transmission failed: {}", ec.message());
  }
}

// 서버 푸시 및 응답 패킷 핸들러
void handleServerPacket(const std::string &jsonPacket) {
  try {
    auto root = nlohmann::json::parse(jsonPacket);

    // 에러 또는 응답/푸시 분기
    if (root.contains("header")) {
      auto header = root.at("header").get<com::message::dto::ResponseHeader>();

      // 1. 에러 패킷 처리
      if (header.type == com::message::TypeManagement::ERROR) {
        auto err = root.at("data").get<com::message::dto::ErrorDto>();
        std::cout << "\n\033[1;31m[서버 오류 - " << err.code << "] "
                  << err.message << "\033[0m\n>> " << std::flush;
        return;
      }

      // 2. 로그인 성공 처리 (세션 ID 보관)
      if (header.type == com::message::TypeManagement::Auth::LOGIN_SUCCESS) {
        auto login = root.at("data").get<com::message::dto::LoginResponse>();
        g_sessionId = login.sessionId;
        g_userId = login.userId;
        std::cout << "\n\033[1;32m[로그인 성공] 환영합니다, " << login.userId
                  << "님! (SessionID: " << login.sessionId << ")\033[0m\n>> "
                  << std::flush;
        return;
      }

      // 3. 로그아웃 완료 처리
      if (header.type == com::message::TypeManagement::Auth::LOGOUT_SUCCESS) {
        auto logout = root.at("data").get<com::message::dto::LogoutResponse>();
        g_sessionId = "";
        g_userId = "";
        std::cout << "\n\033[1;33m[로그아웃 완료] " << logout.message
                  << "\033[0m\n>> " << std::flush;
        return;
      }

      // 4. 실시간 접속자 동기화 푸시 수신 (SYNC-USER)
      if (header.type == com::message::TypeManagement::Sync::USER) {
        auto sync = root.at("data").get<com::message::dto::UserSync>();
        std::cout << "\n\033[1;36m[접속 유저 동기화 푸시] 현재 접속 중인 "
                     "아카데미 회원 목록:\033[0m\n";
        for (const auto &u : sync.users) {
          std::cout << "  * " << u.name << " (" << u.id << ") ["
                    << (u.online ? "ONLINE" : "OFFLINE") << "]\n";
        }
        std::cout << ">> " << std::flush;
        return;
      }

      // 5. 실시간 채팅방 목록 푸시 수신 (Sync.ROOM 인데 자바에서는 LIST_SUCCESS
      // 타입으로 푸시 발송함)
      if (header.type == com::message::TypeManagement::Room::LIST_SUCCESS &&
          root.at("data").contains("rooms")) {
        auto sync = root.at("data").get<com::message::dto::RoomListSync>();
        std::cout << "\n\033[1;36m[방 목록 동기화 푸시] 현재 개설된 실시간 "
                     "채팅방 목록:\033[0m\n";
        for (const auto &r : sync.rooms) {
          std::cout << "  [ID: " << r.roomId << "] " << r.roomName << " ("
                    << r.userCount << "명 참여 중)\n";
        }
        std::cout << ">> " << std::flush;
        return;
      }

      // 6. 실시간 채팅방 대화 동기화 푸시 수신 (SYNC-ROOM-CHAT)
      if (header.type == com::message::TypeManagement::Sync::ROOM_CHAT) {
        auto sync =
            root.at("data").get<com::message::dto::HistorySyncResponse>();
        std::cout << "\n\033[1;35m[방 실시간 대화 푸시 - 방 ID: " << sync.roomId
                  << "]\033[0m\n";
        for (const auto &m : sync.messages) {
          std::cout << "  [" << m.senderName << " (" << m.senderId
                    << ")]: " << m.content << "\n";
        }
        std::cout << ">> " << std::flush;
        return;
      }

      // 7. 실시간 1:1 귓속말 동기화 푸시 수신 (SYNC-PRIVATE-CHAT)
      if (header.type == com::message::TypeManagement::Sync::PRIVATE_CHAT) {
        auto sync =
            root.at("data").get<com::message::dto::PrivateSyncResponse>();
        std::cout << "\n\033[1;35m[귓속말 수신 푸시 - From: " << sync.senderId
                  << "] " << sync.message << "\033[0m\n>> " << std::flush;
        return;
      }

      // 8. 기타 일반 응답들
      if (header.type == com::message::TypeManagement::Room::CREATE_SUCCESS) {
        auto room = root.at("data").get<com::message::dto::CreateResponse>();
        std::cout << "\n\033[1;32m[방 생성 완료] 방 ID: " << room.roomId
                  << ", 방 이름: " << room.roomName << "\033[0m\n>> "
                  << std::flush;
        return;
      }

      if (header.type == com::message::TypeManagement::Room::ENTER_SUCCESS) {
        auto room = root.at("data").get<com::message::dto::EnterResponse>();
        std::cout << "\n\033[1;32m[방 입장 완료 - 방 ID: " << room.roomId
                  << "] 참여자 목록:\033[0m\n";
        for (const auto &u : room.users) {
          std::cout << "  - " << u << "\n";
        }
        std::cout << ">> " << std::flush;
        return;
      }

      if (header.type == com::message::TypeManagement::Room::EXIT_SUCCESS) {
        auto room = root.at("data").get<com::message::dto::ExitResponse>();
        std::cout << "\n\033[1;33m[방 퇴장 완료 - 방 ID: " << room.roomId
                  << "] " << room.message << "\033[0m\n>> " << std::flush;
        return;
      }

      if (header.type == com::message::TypeManagement::Chat::HISTORY_SUCCESS) {
        auto hist = root.at("data").get<com::message::dto::HistoryResponse>();
        std::cout << "\n\033[1;32m[채팅방 대화 이력 조회 - 방 ID: "
                  << hist.roomId << "]\033[0m\n";
        if (hist.messages.empty()) {
          std::cout << "  대화 기록이 비어 있습니다.\n";
        } else {
          for (const auto &m : hist.messages) {
            std::cout << "  [" << m.senderName << " (" << m.senderId
                      << ")]: " << m.content << "\n";
          }
        }
        std::cout << ">> " << std::flush;
        return;
      }

      if (header.type ==
          com::message::TypeManagement::Chat::PRIVATE_HISTORY_SUCCESS) {
        auto hist =
            root.at("data").get<com::message::dto::PrivateHistoryResponse>();
        std::cout << "\n\033[1;32m[귓속말 대화 이력 조회 - 대상 ID: "
                  << hist.targetId << "]\033[0m\n";
        if (hist.messages.empty()) {
          std::cout << "  귓속말 기록이 비어 있습니다.\n";
        } else {
          for (const auto &m : hist.messages) {
            std::cout << "  * " << m.senderId << " -> " << m.receiverId << " : "
                      << m.message << "\n";
          }
        }
        std::cout << ">> " << std::flush;
        return;
      }

      if (header.type == com::message::TypeManagement::Chat::MESSAGE_SUCCESS) {
        std::cout << "\n[메시지 전송 성공]\n>> " << std::flush;
        return;
      }

      if (header.type == com::message::TypeManagement::Chat::PRIVATE_SUCCESS) {
        std::cout << "\n[귓속말 전송 성공]\n>> " << std::flush;
        return;
      }

      // Fallback 출력
      std::cout << "\n[수신됨] " << header.type << " - "
                << root.at("data").dump() << "\n>> " << std::flush;
    }
  } catch (const std::exception &e) {
    spdlog::error("Exception in client packet handling: {}", e.what());
  }
}

// 비동기 지속 수신 함수
void startAsyncRead(tcp::socket &socket) {
  static std::vector<char> readBuf(8192);
  socket.async_read_some(
      asio::buffer(readBuf.data(), readBuf.size()),
      [&socket](asio::error_code ec, std::size_t length) {
        if (!ec && length > 0) {
          g_inputBuffer.insert(g_inputBuffer.end(), readBuf.begin(),
                               readBuf.begin() + length);

          // 완전한 패킷들 파싱
          while (true) {
            auto packetOpt = com::message::protocol::FramingHelper::tryUnpack(
                g_inputBuffer, g_parserState);
            if (!packetOpt.has_value()) {
              break;
            }
            handleServerPacket(packetOpt.value());
          }

          // 루프 계속
          startAsyncRead(socket);
        } else {
          if (g_running) {
            spdlog::critical("Disconnected from server: {}", ec.message());
            g_running = false;
          }
        }
      });
}

// 텍스트 기반 메뉴 명령어 사용법 출력
void printUsage() {
  std::cout
      << "\n=======================================================\n"
      << " \033[1;36mNHN ACADEMY Messenger CLI 마이그레이션 테스트 "
         "클라이언트\033[0m\n"
      << "=======================================================\n"
      << " 사용 가능한 CLI 명령어 메뉴 목록:\n"
      << "  \033[1;32m/login <userId> <password>\033[0m - 로그인 시도 (jaemin "
         "/ 1234)\n"
      << "  \033[1;32m/logout\033[0m                    - 로그아웃 및 상태 "
         "해제\n"
      << "  \033[1;32m/users\033[0m                     - 현재 접속 온라인 "
         "유저 동적 획득\n"
      << "  \033[1;32m/rooms\033[0m                     - 전체 생성된 채팅방 "
         "리스트 획득\n"
      << "  \033[1;32m/create <roomName>\033[0m         - 새로운 채팅방 개설\n"
      << "  \033[1;32m/enter <roomId>\033[0m            - 지정 채팅방 참가 및 "
         "동기화\n"
      << "  \033[1;32m/exit <roomId>\033[0m             - 채팅방 퇴장\n"
      << "  \033[1;32m/send <roomId> <message>\033[0m   - 해당 방 참여자 "
         "전체에게 실시간 전송\n"
      << "  \033[1;32m/whisper <userId> <msg>\033[0m    - 1:1 비밀 귓속말 "
         "실시간 송신\n"
      << "  \033[1;32m/r-history <roomId>\033[0m        - 해당 방 전체 대화 "
         "이력 획득\n"
      << "  \033[1;32m/w-history <userId>\033[0m        - 지정 유저와 나눈 1:1 "
         "비밀 대화 이력 획득\n"
      << "  \033[1;32m/help\033[0m                      - 도움말 인쇄\n"
      << "  \033[1;31m/quit\033[0m                      - 테스트 에이전트 "
         "종료\n"
      << "=======================================================\n";
}

int main() {
  spdlog::set_pattern("[%Y-%m-%d %H:%M:%S.%f] [%^%l%$] %v");
  spdlog::info("Client CLI started.");

  try {
    asio::io_context ioContext;
    tcp::socket socket(ioContext);

    spdlog::info("Connecting to server at 127.0.0.1:8080...");
    asio::error_code ec;
    socket.connect(
        tcp::endpoint(asio::ip::address::from_string("127.0.0.1"), 8080), ec);
    if (ec) {
      spdlog::critical("Connection to server failed: {}", ec.message());
      return 1;
    }

    spdlog::info("Connection established. Starting event loop thread...");

    // 비동기 수신 스레드 실행
    startAsyncRead(socket);
    std::thread ioThread([&ioContext]() { ioContext.run(); });

    printUsage();

    // 메인 사용자 입력 대기 루프
    std::string line;
    while (g_running) {
      std::cout << ">> " << std::flush;
      if (!std::getline(std::cin, line)) {
        break;
      }

      if (line.empty())
        continue;

      std::stringstream ss(line);
      std::string cmd;
      ss >> cmd;

      if (cmd == "/login") {
        std::string uid, pw;
        if (ss >> uid >> pw) {
          com::message::dto::LoginRequest req{uid, pw};
          sendPacket(socket, com::message::TypeManagement::Auth::LOGIN, req);
        } else {
          std::cout << "사용법: /login <userId> <password>\n";
        }
      } else if (cmd == "/logout") {
        nlohmann::json dummy = nlohmann::json::object();
        sendPacket(socket, com::message::TypeManagement::Auth::LOGOUT, dummy);
      } else if (cmd == "/users") {
        nlohmann::json dummy = nlohmann::json::object();
        sendPacket(socket, com::message::TypeManagement::User::LIST, dummy);
      } else if (cmd == "/rooms") {
        nlohmann::json dummy = nlohmann::json::object();
        sendPacket(socket, com::message::TypeManagement::Room::LIST, dummy);
      } else if (cmd == "/create") {
        std::string roomName;
        std::getline(ss, roomName);
        if (!roomName.empty() && roomName[0] == ' ') {
          roomName = roomName.substr(1); // 공백 트리밍
        }
        if (!roomName.empty()) {
          com::message::dto::CreateRequest req{roomName};
          sendPacket(socket, com::message::TypeManagement::Room::CREATE, req);
        } else {
          std::cout << "사용법: /create <roomName>\n";
        }
      } else if (cmd == "/enter") {
        long long rid;
        if (ss >> rid) {
          com::message::dto::EnterRequest req{rid};
          sendPacket(socket, com::message::TypeManagement::Room::ENTER, req);
        } else {
          std::cout << "사용법: /enter <roomId>\n";
        }
      } else if (cmd == "/exit") {
        long long rid;
        if (ss >> rid) {
          com::message::dto::ExitRequest req{rid};
          sendPacket(socket, com::message::TypeManagement::Room::EXIT, req);
        } else {
          std::cout << "사용법: /exit <roomId>\n";
        }
      } else if (cmd == "/send") {
        long long rid;
        std::string msg;
        if (ss >> rid) {
          std::getline(ss, msg);
          if (!msg.empty() && msg[0] == ' ') {
            msg = msg.substr(1);
          }
          if (!msg.empty()) {
            com::message::dto::MessageRequest req{rid, msg};
            sendPacket(socket, com::message::TypeManagement::Chat::MESSAGE,
                       req);
          } else {
            std::cout << "사용법: /send <roomId> <message>\n";
          }
        } else {
          std::cout << "사용법: /send <roomId> <message>\n";
        }
      } else if (cmd == "/whisper") {
        std::string target;
        std::string msg;
        if (ss >> target) {
          std::getline(ss, msg);
          if (!msg.empty() && msg[0] == ' ') {
            msg = msg.substr(1);
          }
          if (!msg.empty()) {
            com::message::dto::PrivateRequest req{"", target, msg};
            sendPacket(socket, com::message::TypeManagement::Chat::PRIVATE,
                       req);
          } else {
            std::cout << "사용법: /whisper <userId> <message>\n";
          }
        } else {
          std::cout << "사용법: /whisper <userId> <message>\n";
        }
      } else if (cmd == "/r-history") {
        long long rid;
        if (ss >> rid) {
          com::message::dto::HistoryRequest req{rid, 50, 0};
          sendPacket(socket, com::message::TypeManagement::Chat::HISTORY, req);
        } else {
          std::cout << "사용법: /r-history <roomId>\n";
        }
      } else if (cmd == "/w-history") {
        std::string target;
        if (ss >> target) {
          com::message::dto::PrivateHistoryRequest req{target};
          sendPacket(socket,
                     com::message::TypeManagement::Chat::PRIVATE_HISTORY, req);
        } else {
          std::cout << "사용법: /w-history <userId>\n";
        }
      } else if (cmd == "/help") {
        printUsage();
      } else if (cmd == "/quit") {
        g_running = false;
        std::cout << "프로그램이 종료됩니다." << std::endl;
        break;
      } else {
        std::cout << "알 수 없는 명령어입니다. 도움말을 확인하시려면 /help 를 "
                     "입력하세요.\n";
      }
    }

    // 스레드 강제 중료 유도 및 조인
    g_running = false;
    ioContext.stop();
    if (ioThread.joinable()) {
      ioThread.join();
    }

  } catch (const std::exception &e) {
    spdlog::critical("Fatal error in client: {}", e.what());
  }

  return 0;
}

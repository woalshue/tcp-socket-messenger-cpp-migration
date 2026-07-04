# Messenger Server C++ Migration

TCP Socket Messenger Server Java → C++ 마이그레이션 프로젝트입니다.
Standalone Asio 기반 비동기 TCP 서버와 CLI 테스트 클라이언트로 구성되어 있습니다.

## 프로젝트 구조

```
messenger-server-cpp-migration/
├── CMakeLists.txt                  # 루트 빌드 설정
├── cmake/
│   └── Dependencies.cmake          # 외부 의존성 FetchContent 선언
├── messenger-common/               # 공통 라이브러리 (정적 라이브러리)
│   ├── include/common/
│   │   ├── Dtos.hpp                # 요청/응답 DTO 구조체 및 JSON 직렬화 바인딩
│   │   ├── Protocol.hpp            # 커스텀 프레이밍 헬퍼 (FramingHelper)
│   │   └── TypeManagement.hpp      # 메시지 타입 상수 (커맨드 문자열 정의)
│   └── src/
│       └── Protocol.cpp            # 프레이밍 pack/unpack 구현
├── messenger-server/               # 서버 실행 파일
│   ├── include/server/
│   │   ├── Entities.hpp            # 도메인 엔티티 (User, Room, Chat)
│   │   ├── Session.hpp             # 개별 클라이언트 세션
│   │   ├── SessionManager.hpp      # 세션 전역 관리 (싱글톤)
│   │   ├── UserManagement.hpp      # 유저 정보 관리 (싱글톤)
│   │   ├── RoomManagement.hpp      # 채팅방 관리 (싱글톤)
│   │   ├── MessageHistoryManagement.hpp  # 귓속말 이력 관리 (싱글톤)
│   │   ├── ExecutionManager.hpp    # 패킷 라우팅 및 메시지 ID 발급
│   │   ├── Handler.hpp             # 핸들러 인터페이스
│   │   ├── Handlers.hpp            # 구체 핸들러 11개 선언
│   │   ├── HandlerFactory.hpp      # 핸들러 팩토리 (싱글톤)
│   │   └── MessageServer.hpp       # TCP acceptor
│   └── src/
│       ├── Main.cpp
│       ├── MessageServer.cpp
│       ├── Session.cpp
│       ├── SessionManager.cpp
│       ├── UserManagement.cpp
│       ├── RoomManagement.cpp
│       ├── MessageHistoryManagement.cpp
│       ├── ExecutionManager.cpp
│       ├── HandlerFactory.cpp
│       └── Handlers.cpp
└── messenger-client/               # CLI 테스트 클라이언트 실행 파일
    └── src/
        └── Main.cpp
```

## 기술 스택

| 항목 | 내용 |
|------|------|
| 언어 | C++20 |
| 빌드 시스템 | CMake 3.20+ |
| 네트워크 | Standalone Asio 1.28.0 (Boost 미사용) |
| JSON 파싱 | nlohmann/json 3.11.2 |
| 로깅 | spdlog (헤더 전용, 번들 포함) |

외부 의존성은 CMake FetchContent로 자동 다운로드됩니다.

## 아키텍처

### 서버 동작 흐름

```
클라이언트 접속
    ↓
MessageServer (TCP Acceptor, 포트 8080)
    ↓
Session 생성 (asio::io_context 비동기 읽기/쓰기 큐)
    ↓
FramingHelper::tryUnpack (커스텀 프레이밍 → JSON 추출)
    ↓
ExecutionManager::dispatch (헤더 타입 파싱)
    ↓
HandlerFactory::getHandler (커맨드 → 핸들러 매핑)
    ↓
Handler::execute (비즈니스 로직 수행)
    ↓
Session::send → FramingHelper::pack → 클라이언트 응답
```

### 패킷 프레이밍 프로토콜

송신 패킷 형식:
```
message-length:<본문_바이트_수>\n<JSON_본문>
```

요청 패킷 (클라이언트 → 서버):
```json
{
  "header": { "type": "LOGIN", "timestamp": "2026-07-04T00:00:00.000Z", "sessionId": "" },
  "data": { "userId": "jaemin", "password": "1234" }
}
```

응답 패킷 (서버 → 클라이언트):
```json
{
  "header": { "type": "LOGIN-SUCCESS", "success": true, "timestamp": "...", "messageId": 1 },
  "data": { "userId": "jaemin", "sessionId": "a1b2c3d4e5f6...", "message": "로그인 성공!" }
}
```

### 싱글톤 관리자

| 클래스 | 역할 |
|--------|------|
| `SessionManager` | sessionId ↔ Session 맵, userId ↔ sessionId 맵, 브로드캐스트 |
| `UserManagement` | 유저 정보 저장 (시작 시 기본 유저 3개 등록) |
| `RoomManagement` | 채팅방 생성·조회, Atomic 시퀀스 ID |
| `MessageHistoryManagement` | 귓속말 이력 저장 (`"user1:user2"` 키) |
| `HandlerFactory` | 커맨드 문자열 → Handler 매핑 |

### 실시간 동기화 푸시

이벤트 발생 시 관련 세션들에 자동으로 동기화 패킷을 푸시합니다.

| 이벤트 | 푸시 타입 | 대상 |
|--------|-----------|------|
| 로그인 / 로그아웃 | `SYNC-USER` | 전체 접속 세션 |
| 방 생성 / 입장 / 퇴장 | `CHAT-ROOM-LIST-SUCCESS` | 전체 접속 세션 |
| 채팅 메시지 전송 | `SYNC-ROOM-CHAT` | 해당 방 참여자 세션 |
| 귓속말 전송 | `SYNC-PRIVATE-CHAT` | 수신자 세션 |

## 빌드 방법

```bash
# 빌드 디렉토리 생성 및 구성 (의존성 자동 다운로드)
mkdir build && cd build
cmake ..

# 빌드
cmake --build .
```

빌드 결과물:
- `build/messenger-server/messenger-server` — 서버 실행 파일
- `build/messenger-client/messenger-client` — 클라이언트 실행 파일

## 실행 방법

터미널 두 개를 열어 각각 실행합니다.

**서버 실행 (포트 8080)**
```bash
./build/messenger-server/messenger-server
```

**클라이언트 실행**
```bash
./build/messenger-client/messenger-client
```

## 기본 등록 유저

서버 시작 시 아래 유저가 자동으로 등록됩니다.

| ID | 이름 | 비밀번호 |
|----|------|----------|
| `marco` | 마르코 | `nhnacademy123` |
| `admin` | admin | `1234` |
| `jaemin` | 재민 | `1234` |

## 클라이언트 CLI 명령어

| 명령어 | 설명 |
|--------|------|
| `/login <userId> <password>` | 로그인 |
| `/logout` | 로그아웃 |
| `/users` | 현재 접속 중인 유저 목록 조회 |
| `/rooms` | 전체 채팅방 목록 조회 |
| `/create <roomName>` | 새 채팅방 생성 |
| `/enter <roomId>` | 채팅방 입장 |
| `/exit <roomId>` | 채팅방 퇴장 |
| `/send <roomId> <message>` | 채팅방 메시지 전송 |
| `/whisper <userId> <message>` | 1:1 귓속말 전송 |
| `/r-history <roomId>` | 채팅방 대화 이력 조회 |
| `/w-history <userId>` | 귓속말 대화 이력 조회 |
| `/help` | 도움말 출력 |
| `/quit` | 클라이언트 종료 |

## 지원 메시지 타입

### 요청 타입 (클라이언트 → 서버)

| 타입 | 설명 |
|------|------|
| `LOGIN` | 로그인 |
| `LOGOUT` | 로그아웃 |
| `USER-LIST` | 유저 목록 조회 |
| `CHAT-ROOM-LIST` | 채팅방 목록 조회 |
| `CHAT-ROOM-CREATE` | 채팅방 생성 |
| `CHAT-ROOM-ENTER` | 채팅방 입장 |
| `CHAT-ROOM-EXIT` | 채팅방 퇴장 |
| `CHAT-MESSAGE` | 채팅방 메시지 전송 |
| `PRIVATE-MESSAGE` | 귓속말 전송 |
| `CHAT-MESSAGE-HISTORY` | 채팅방 이력 조회 |
| `PRIVATE-MESSAGE-HISTORY` | 귓속말 이력 조회 |

### 응답 / 푸시 타입 (서버 → 클라이언트)

| 타입 | 설명 |
|------|------|
| `LOGIN-SUCCESS` | 로그인 성공 |
| `LOGOUT-SUCCESS` | 로그아웃 성공 |
| `USER-LIST-SUCCESS` | 유저 목록 응답 |
| `CHAT-ROOM-LIST-SUCCESS` | 채팅방 목록 응답 / 방 목록 동기화 푸시 |
| `CHAT-ROOM-CREATE-SUCCESS` | 방 생성 성공 |
| `CHAT-ROOM-ENTER-SUCCESS` | 방 입장 성공 |
| `CHAT-ROOM-EXIT-SUCCESS` | 방 퇴장 성공 |
| `CHAT-MESSAGE-SUCCESS` | 메시지 전송 성공 |
| `CHAT-MESSAGE-HISTORY-SUCCESS` | 채팅방 이력 응답 |
| `PRIVATE-MESSAGE-SUCCESS` | 귓속말 전송 성공 |
| `PRIVATE-MESSAGE-HISTORY-SUCCESS` | 귓속말 이력 응답 |
| `SYNC-USER` | 접속 유저 동기화 푸시 |
| `SYNC-ROOM-CHAT` | 채팅방 실시간 대화 푸시 |
| `SYNC-PRIVATE-CHAT` | 귓속말 실시간 수신 푸시 |
| `ERROR` | 오류 응답 |

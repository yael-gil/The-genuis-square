// NetworkManager.cpp
#include "NetworkManager.h"
#include <cstdio>
#include <cstdlib>
#include <algorithm>

#ifdef __EMSCRIPTEN__
#include <emscripten/websocket.h>

static EM_BOOL wsOnOpen(int, const EmscriptenWebSocketOpenEvent*, void* userData) {
    static_cast<NetworkManager*>(userData)->onSocketOpen();
    return EM_TRUE;
}

static EM_BOOL wsOnMessage(int, const EmscriptenWebSocketMessageEvent* e, void* userData) {
    if (e->isText && e->data != nullptr) {
        std::string msg(reinterpret_cast<const char*>(e->data), e->numBytes);
        static_cast<NetworkManager*>(userData)->onSocketMessage(msg);
    }
    return EM_TRUE;
}

static EM_BOOL wsOnClose(int, const EmscriptenWebSocketCloseEvent*, void* userData) {
    static_cast<NetworkManager*>(userData)->onSocketClose();
    return EM_TRUE;
}

static EM_BOOL wsOnError(int, const EmscriptenWebSocketErrorEvent*, void* userData) {
    static_cast<NetworkManager*>(userData)->onSocketError();
    return EM_TRUE;
}
#endif

NetworkManager::NetworkManager()
    : socketHandle(0),
      role(NetRole::None),
      state(NetState::Disconnected),
      serverUrl("wss://the-genuis-square.onrender.com"),
      localPlayerName("Player1"),
      opponentName("Opponent"),
      opponentFilledCount(0),
      matchStartReceived(false),
      opponentWonFlag(false),
      opponentWinTime(0.0) {
    for (int r = 0; r < Board::SIZE; ++r) {
        opponentGrid[r].fill(0);
    }
}

NetworkManager::~NetworkManager() {
    disconnect();
}

void NetworkManager::disconnect() {
#ifdef __EMSCRIPTEN__
    if (socketHandle > 0) {
        emscripten_websocket_close(socketHandle, 1000, "Client disconnect");
        emscripten_websocket_delete(socketHandle);
        socketHandle = 0;
    }
#endif
    role = NetRole::None;
    state = NetState::Disconnected;
    roomCode.clear();
    opponentName = "Opponent";
    lastErrorMsg.clear();
    resetMatchFlags();
}

void NetworkManager::resetMatchFlags() {
    matchStartReceived = false;
    receivedBlockers.clear();
    opponentWonFlag = false;
    opponentWinTime = 0.0;
    opponentFilledCount = 0;
    for (int r = 0; r < Board::SIZE; ++r) {
        opponentGrid[r].fill(0);
    }
}

void NetworkManager::connectAndSend(const std::string& initialJson) {
    NetRole savedRole = role;
    disconnect();
    role = savedRole;
    pendingInitialMessage = initialJson;
    state = NetState::Connecting;

#ifdef __EMSCRIPTEN__
    if (!emscripten_websocket_is_supported()) {
        state = NetState::Disconnected;
        role = NetRole::None;
        lastErrorMsg = "WebSockets not supported in this browser";
        return;
    }

    EmscriptenWebSocketCreateAttributes attr;
    emscripten_websocket_init_create_attributes(&attr);
    attr.url = serverUrl.c_str();

    socketHandle = emscripten_websocket_new(&attr);
    if (socketHandle <= 0) {
        state = NetState::Disconnected;
        role = NetRole::None;
        lastErrorMsg = "Failed to open WebSocket";
        return;
    }

    emscripten_websocket_set_onopen_callback(socketHandle, this, wsOnOpen);
    emscripten_websocket_set_onmessage_callback(socketHandle, this, wsOnMessage);
    emscripten_websocket_set_onclose_callback(socketHandle, this, wsOnClose);
    emscripten_websocket_set_onerror_callback(socketHandle, this, wsOnError);
#else
    state = NetState::Disconnected;
    role = NetRole::None;
    lastErrorMsg = "Run Web build (index.html) for browser multiplayer";
#endif
}

void NetworkManager::sendRawJson(const std::string& json) {
#ifdef __EMSCRIPTEN__
    if (socketHandle > 0) {
        emscripten_websocket_send_utf8_text(socketHandle, json.c_str());
    }
#else
    (void)json;
#endif
}

void NetworkManager::createRoom(const std::string& playerName) {
    localPlayerName = playerName;
    role = NetRole::Host;
    connectAndSend("{\"type\":\"CREATE_ROOM\"}");
}

void NetworkManager::joinRoom(const std::string& code, const std::string& playerName) {
    localPlayerName = playerName;
    role = NetRole::Client;
    std::string cleanCode = code;
    for (char& ch : cleanCode) {
        if (ch >= 'a' && ch <= 'z') ch = static_cast<char>(ch - 'a' + 'A');
    }
    connectAndSend("{\"type\":\"JOIN_ROOM\",\"roomCode\":\"" + cleanCode + "\"}");
}

void NetworkManager::onSocketOpen() {
    if (!pendingInitialMessage.empty()) {
        sendRawJson(pendingInitialMessage);
        pendingInitialMessage.clear();
    }
}

void NetworkManager::onSocketClose() {
    socketHandle = 0;
    state = NetState::Disconnected;
    role = NetRole::None;
}

void NetworkManager::onSocketError() {
    lastErrorMsg = "Server connection error";
    state = NetState::Disconnected;
}

void NetworkManager::sendPlayerInfo() {
    sendRawJson("{\"type\":\"PLAYER_INFO\",\"name\":\"" + localPlayerName + "\"}");
}

void NetworkManager::sendStartMatch(const Board& board) {
    if (!isConnected()) return;

    std::string coords;
    bool first = true;
    for (int r = 0; r < Board::SIZE; ++r) {
        for (int c = 0; c < Board::SIZE; ++c) {
            if (board.getCell(r, c) == static_cast<int>(CellState::Blocker)) {
                if (!first) coords += ",";
                coords += std::to_string(r) + "," + std::to_string(c);
                first = false;
            }
        }
    }
    sendRawJson("{\"type\":\"START_MATCH\",\"blockers\":\"" + coords + "\"}");
}

void NetworkManager::sendBoardUpdate(const Board& board) {
    if (!isConnected()) return;

    std::string cells;
    cells.reserve(Board::SIZE * Board::SIZE * 3);
    bool first = true;
    for (int r = 0; r < Board::SIZE; ++r) {
        for (int c = 0; c < Board::SIZE; ++c) {
            if (!first) cells += ",";
            cells += std::to_string(board.getCell(r, c));
            first = false;
        }
    }
    sendRawJson("{\"type\":\"BOARD_UPDATE\",\"cells\":\"" + cells + "\"}");
}

void NetworkManager::sendMatchWon(double elapsedSeconds) {
    if (!isConnected()) return;
    char buf[96];
    std::snprintf(buf, sizeof(buf), "{\"type\":\"MATCH_WON\",\"time\":%.2f}", elapsedSeconds);
    sendRawJson(buf);
}

void NetworkManager::handleServerMessage(const std::string& json) {
    std::string type = extractJsonString(json, "type");

    if (type == "ROOM_CREATED") {
        roomCode = extractJsonString(json, "roomCode");
        state = NetState::WaitingForOpponent;
        lastErrorMsg.clear();
    } else if (type == "JOINED_ROOM") {
        roomCode = extractJsonString(json, "roomCode");
        state = NetState::Connected;
        lastErrorMsg.clear();
        sendPlayerInfo();
    } else if (type == "OPPONENT_JOINED") {
        state = NetState::Connected;
        lastErrorMsg.clear();
        sendPlayerInfo();
    } else if (type == "OPPONENT_LEFT") {
        lastErrorMsg = "Opponent disconnected";
        state = NetState::Disconnected;
        role = NetRole::None;
    } else if (type == "ERROR") {
        lastErrorMsg = extractJsonString(json, "message");
        state = NetState::Disconnected;
        role = NetRole::None;
    } else if (type == "PLAYER_INFO") {
        std::string name = extractJsonString(json, "name");
        if (!name.empty()) opponentName = name;
    } else if (type == "START_MATCH") {
        std::string bStr = extractJsonString(json, "blockers");
        resetMatchFlags();
        std::vector<int> nums;
        size_t pos = 0;
        while (pos < bStr.size()) {
            size_t comma = bStr.find(',', pos);
            std::string tok = (comma == std::string::npos) ? bStr.substr(pos) : bStr.substr(pos, comma - pos);
            nums.push_back(std::atoi(tok.c_str()));
            if (comma == std::string::npos) break;
            pos = comma + 1;
        }
        for (size_t i = 0; i + 1 < nums.size(); i += 2) {
            receivedBlockers.push_back({ nums[i], nums[i + 1] });
        }
        matchStartReceived = true;
    } else if (type == "BOARD_UPDATE") {
        std::string cStr = extractJsonString(json, "cells");
        int filled = 0;
        size_t pos = 0;
        for (int idx = 0; idx < Board::SIZE * Board::SIZE && pos < cStr.size(); ++idx) {
            size_t comma = cStr.find(',', pos);
            std::string tok = (comma == std::string::npos) ? cStr.substr(pos) : cStr.substr(pos, comma - pos);
            int val = std::atoi(tok.c_str());
            opponentGrid[idx / Board::SIZE][idx % Board::SIZE] = val;
            if (val >= 1) filled++;
            if (comma == std::string::npos) break;
            pos = comma + 1;
        }
        opponentFilledCount = filled;
    } else if (type == "MATCH_WON") {
        opponentWinTime = extractJsonNumber(json, "time");
        opponentWonFlag = true;
        opponentFilledCount = 29;
    }
}

void NetworkManager::onSocketMessage(const std::string& message) {
    handleServerMessage(message);
}

bool NetworkManager::consumeMatchStart(std::vector<Point>& outBlockers) {
    if (!matchStartReceived) return false;
    outBlockers = receivedBlockers;
    matchStartReceived = false;
    return true;
}

bool NetworkManager::hasOpponentWon(double& outWinTime) const {
    if (!opponentWonFlag) return false;
    outWinTime = opponentWinTime;
    return true;
}

std::string NetworkManager::extractJsonString(const std::string& json, const std::string& key) {
    std::string pattern = "\"" + key + "\":\"";
    size_t start = json.find(pattern);
    if (start == std::string::npos) return "";
    start += pattern.size();
    size_t end = json.find('"', start);
    if (end == std::string::npos) return "";
    return json.substr(start, end - start);
}

double NetworkManager::extractJsonNumber(const std::string& json, const std::string& key) {
    std::string pattern = "\"" + key + "\":";
    size_t start = json.find(pattern);
    if (start == std::string::npos) return 0.0;
    start += pattern.size();
    return std::atof(json.c_str() + start);
}

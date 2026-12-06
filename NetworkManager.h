// NetworkManager.h
#pragma once
#include "Types.h"
#include "Board.h"
#include <string>
#include <vector>
#include <array>

enum class NetRole {
    None,
    Host,
    Client
};

enum class NetState {
    Disconnected,
    Connecting,
    WaitingForOpponent,
    Connected
};

class NetworkManager {
private:
    int socketHandle;
    NetRole role;
    NetState state;

    std::string serverUrl;
    std::string roomCode;
    std::string localPlayerName;
    std::string opponentName;
    std::string lastErrorMsg;

    std::array<std::array<int, Board::SIZE>, Board::SIZE> opponentGrid;
    int opponentFilledCount;

    bool matchStartReceived;
    std::vector<Point> receivedBlockers;
    bool opponentWonFlag;
    double opponentWinTime;

    void connectAndSend(const std::string& initialJson);
    void sendRawJson(const std::string& json);
    void handleServerMessage(const std::string& json);

    static std::string extractJsonString(const std::string& json, const std::string& key);
    static double extractJsonNumber(const std::string& json, const std::string& key);

public:
    NetworkManager();
    ~NetworkManager();

    void setServerUrl(const std::string& url) { serverUrl = url; }
    void createRoom(const std::string& playerName);
    void joinRoom(const std::string& code, const std::string& playerName);
    void disconnect();

    void sendPlayerInfo();
    void sendStartMatch(const Board& board);
    void sendBoardUpdate(const Board& board);
    void sendMatchWon(double elapsedSeconds);

    bool consumeMatchStart(std::vector<Point>& outBlockers);
    bool hasOpponentWon(double& outWinTime) const;
    void resetMatchFlags();

    NetRole getRole() const { return role; }
    NetState getState() const { return state; }
    bool isConnected() const { return state == NetState::Connected; }
    const std::string& getRoomCode() const { return roomCode; }
    const std::string& getOpponentName() const { return opponentName; }
    const std::string& getLastError() const { return lastErrorMsg; }
    int getOpponentCell(int r, int c) const { return opponentGrid[r][c]; }
    int getOpponentFilledCount() const { return opponentFilledCount; }

    void onSocketOpen();
    void onSocketMessage(const std::string& message);
    void onSocketClose();
    void onSocketError();

private:
    std::string pendingInitialMessage;
};

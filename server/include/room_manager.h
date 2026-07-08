#pragma once

#include "json.hpp"
#include "game.h"
#include <string>
#include <vector>
#include <map>
#include <memory>
#include <functional>
#include <random>

using json = nlohmann::json;

enum class PlayerStatus {
    Waiting,
    Ready,
    InGame
};

struct RoomPlayer {
    int id = 0;
    std::string name;
    Color color = Color::Yellow;
    PlayerStatus status = PlayerStatus::Waiting;
    bool connected = true;
};

struct Room {
    std::string code;
    std::string roomName;
    std::string password;
    std::string roomType; // "1v1" or "2v2"
    std::vector<RoomPlayer> players;
    std::unique_ptr<Game> game;
    bool gameStarted = false;
    int hostId = 0;
    std::mt19937 rng;
};

class RoomManager {
public:
    RoomManager();

    std::string createRoom(const std::string& playerName, const std::string& roomName, const std::string& password, const std::string& roomType);
    bool joinRoom(const std::string& code, const std::string& playerName, const std::string& password, int& outPlayerId, std::string& error);
    bool leaveRoom(const std::string& code, int playerId);
    bool setReady(const std::string& code, int playerId, bool ready);
    bool startGame(const std::string& code, int playerId, std::string& error);
    bool playCard(const std::string& code, int playerId, int marbleId, CardId cardId, int split1, int split2, std::string& error);
    bool playForceDiscard(const std::string& code, int playerId, CardId cardPlayed, CardId victimDiscard, std::string& error);
    bool discardCard(const std::string& code, int playerId, CardId cardId, std::string& error);

    Room* getRoom(const std::string& code);
    json serializeState(const std::string& code, int forPlayerId);
    json serializePlayerState(const Room& room, int forPlayerId);

    // Disconnect handling
    void handleDisconnect(const std::string& code, int playerId);

private:
    std::map<std::string, std::unique_ptr<Room>> rooms_;
    std::mt19937 rng_;
    int nextPlayerId_ = 0;

    std::string generateCode();
    std::string colorName(Color c);
    int colorIndex(Color c);
    json serializeCard(const Card& card);
    json serializeMarble(const Marble& m);
};

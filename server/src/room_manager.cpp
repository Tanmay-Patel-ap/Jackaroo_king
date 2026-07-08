#include "room_manager.h"
#include <algorithm>
#include <sstream>
#include <iomanip>
#include <cctype>

// ---- Helper: sanitize player name ----
static std::string sanitizeName(const std::string& name) {
    if (name.empty()) return "Player";
    std::string out;
    for (char c : name) {
        if (std::isprint(static_cast<unsigned char>(c)) && c != '\n' && c != '\r') {
            out += c;
        }
    }
    if (out.empty()) return "Player";
    if (out.size() > 20) out = out.substr(0, 20);
    return out;
}

// ---- Helper: check room code format (6-digit) ----
static bool validCode(const std::string& code) {
    if (code.size() != 6) return false;
    for (char c : code) {
        if (!std::isdigit(static_cast<unsigned char>(c))) return false;
    }
    return true;
}

RoomManager::RoomManager()
    : rng_(std::random_device{}())
{}

std::string RoomManager::generateCode() {
    std::uniform_int_distribution<int> dist(100000, 999999);
    std::string code;
    do { code = std::to_string(dist(rng_)); } while (rooms_.count(code));
    return code;
}

std::string RoomManager::createRoom(const std::string& playerName, const std::string& roomName, const std::string& password, const std::string& roomType) {
    std::string code;
    do { code = generateCode(); } while (rooms_.count(code));
    auto room = std::make_unique<Room>();
    room->code = code;
    room->roomName = roomName.empty() ? "Unnamed Room" : roomName;
    room->password = password;
    room->roomType = (roomType == "2v2") ? "2v2" : "1v1";
    room->hostId = nextPlayerId_;
    room->gameStarted = false;
    room->rng.seed(std::random_device{}());

    RoomPlayer rp;
    rp.id = nextPlayerId_++;
    rp.name = sanitizeName(playerName);
    // First player always gets Green (Team A)
    rp.color = Color::Green;
    rp.status = PlayerStatus::Waiting;
    rp.connected = true;
    room->players.push_back(rp);

    rooms_[code] = std::move(room);
    return code;
}

bool RoomManager::joinRoom(const std::string& code, const std::string& playerName, const std::string& password, int& outPlayerId, std::string& error) {
    if (!validCode(code)) {
        error = "Invalid room code format";
        return false;
    }

    auto it = rooms_.find(code);
    if (it == rooms_.end()) {
        error = "Room not found";
        return false;
    }

    Room& room = *it->second;
    if (room.gameStarted) {
        error = "Game already started";
        return false;
    }

    // Check password
    if (!room.password.empty() && room.password != password) {
        error = "Incorrect password";
        return false;
    }

    // Determine max players based on room type
    int maxPlayers = (room.roomType == "1v1") ? 2 : 4;
    if (room.players.size() >= maxPlayers) {
        error = "Room is full";
        return false;
    }

    std::string cleanName = sanitizeName(playerName);
    if (cleanName.empty()) cleanName = "Player";

    // Check for duplicate name among connected players
    for (auto& p : room.players) {
        if (p.connected && p.name == cleanName) {
            error = "Name already taken";
            return false;
        }
    }

    // Check for existing disconnected player with same name
    for (auto& p : room.players) {
        if (!p.connected && p.name == cleanName) {
            p.connected = true;
            p.status = PlayerStatus::Waiting;
            outPlayerId = p.id;
            return true;
        }
    }

    // Alternate teams: Green(T1), Yellow(T2), Blue(T1), Red(T2)
    static const Color colorOrder1v1[] = {Color::Green, Color::Yellow};
    static const Color colorOrder2v2[] = {Color::Green, Color::Yellow, Color::Blue, Color::Red};
    const Color* colorOrder = (room.roomType == "1v1") ? colorOrder1v1 : colorOrder2v2;
    int maxColors = (room.roomType == "1v1") ? 2 : 4;

    if (room.players.size() >= maxColors) {
        error = "Room is full";
        return false;
    }

    Color assignedColor = colorOrder[room.players.size()];

    RoomPlayer rp;
    rp.id = nextPlayerId_++;
    rp.name = cleanName;
    rp.color = assignedColor;
    rp.status = PlayerStatus::Waiting;
    rp.connected = true;
    room.players.push_back(rp);
    outPlayerId = rp.id;
    return true;
}

bool RoomManager::leaveRoom(const std::string& code, int playerId) {
    auto it = rooms_.find(code);
    if (it == rooms_.end()) return false;
    Room& room = *it->second;
    auto pit = std::find_if(room.players.begin(), room.players.end(),
        [playerId](const RoomPlayer& p) { return p.id == playerId; });
    if (pit == room.players.end()) return false;
    pit->connected = false;

    // Clean up empty rooms
    bool allDisconnected = true;
    for (auto& p : room.players) {
        if (p.connected) { allDisconnected = false; break; }
    }
    if (allDisconnected) {
        rooms_.erase(it);
    }
    return true;
}

bool RoomManager::setReady(const std::string& code, int playerId, bool ready) {
    auto it = rooms_.find(code);
    if (it == rooms_.end()) return false;
    Room& room = *it->second;
    if (room.gameStarted) return false;
    auto pit = std::find_if(room.players.begin(), room.players.end(),
        [playerId](const RoomPlayer& p) { return p.id == playerId; });
    if (pit == room.players.end()) return false;
    pit->status = ready ? PlayerStatus::Ready : PlayerStatus::Waiting;
    return true;
}

bool RoomManager::startGame(const std::string& code, int playerId, std::string& error) {
    auto it = rooms_.find(code);
    if (it == rooms_.end()) { error = "Room not found"; return false; }

    Room& room = *it->second;
    if (room.gameStarted) { error = "Game already started"; return false; }
    if (room.hostId != playerId) { error = "Only the host can start the game"; return false; }

    // Count connected players
    std::vector<RoomPlayer> connected;
    for (auto& p : room.players) {
        if (p.connected) connected.push_back(p);
    }

    int requiredPlayers = (room.roomType == "1v1") ? 2 : 4;
    if (connected.size() < requiredPlayers) {
        error = "Need " + std::to_string(requiredPlayers) + " connected players to start (have " + std::to_string(connected.size()) + ")";
        return false;
    }

    // Check all connected players are ready
    for (auto& p : connected) {
        if (p.status != PlayerStatus::Ready) {
            error = p.name + " is not ready";
            return false;
        }
    }

    std::vector<std::string> names;
    std::vector<Color> colors;
    for (auto& p : connected) {
        names.push_back(p.name);
        colors.push_back(p.color);
    }

    try {
        room.game = std::make_unique<Game>(names, colors);
        room.game->start();
    } catch (const std::exception& e) {
        error = std::string("Failed to create game: ") + e.what();
        return false;
    } catch (...) {
        error = "Failed to create game: unknown error";
        return false;
    }

    room.gameStarted = true;
    return true;
}

bool RoomManager::playCard(const std::string& code, int playerId, int marbleId, CardId cardId, int split1, int split2, std::string& error) {
    auto it = rooms_.find(code);
    if (it == rooms_.end()) { error = "Room not found"; return false; }

    Room& room = *it->second;
    if (!room.game) { error = "No active game in this room"; return false; }

    if (room.game->isGameOver()) { error = "Game is over"; return false; }

    int playerIdx = -1;
    for (int i = 0; i < room.game->playerCount(); ++i) {
        if (room.game->player(i).id() == playerId) { playerIdx = i; break; }
    }
    if (playerIdx < 0) { error = "Player not found in game"; return false; }

    if (room.game->turnManager().currentPlayerIndex() != playerIdx) {
        error = "It is not your turn";
        return false;
    }

    // Validate marble index
    if (marbleId < 0 || marbleId > 3) { error = "Invalid marble index"; return false; }

    // Validate split values for Split7
    if (cardId == CardId::Split7) {
        if (split1 < 0 || split2 < 0 || split1 + split2 != 7) {
            error = "Split values must be non-negative and sum to 7";
            return false;
        }
    }

    try {
        bool ok = room.game->playCard(playerIdx, marbleId, cardId, {split1, split2});
        if (!ok) { error = "Invalid move"; return false; }
    } catch (const std::exception& e) {
        error = std::string("Game error: ") + e.what();
        return false;
    } catch (...) {
        error = "Unknown game error";
        return false;
    }

    return true;
}

bool RoomManager::playForceDiscard(const std::string& code, int playerId, CardId cardPlayed, CardId victimDiscard, std::string& error) {
    auto it = rooms_.find(code);
    if (it == rooms_.end()) { error = "Room not found"; return false; }

    Room& room = *it->second;
    if (!room.game) { error = "No active game in this room"; return false; }
    if (room.game->isGameOver()) { error = "Game is over"; return false; }

    int playerIdx = -1;
    for (int i = 0; i < room.game->playerCount(); ++i) {
        if (room.game->player(i).id() == playerId) { playerIdx = i; break; }
    }
    if (playerIdx < 0) { error = "Player not found in game"; return false; }
    if (room.game->turnManager().currentPlayerIndex() != playerIdx) {
        error = "It is not your turn";
        return false;
    }

    try {
        bool ok = room.game->playForceDiscard(playerIdx, cardPlayed, victimDiscard);
        if (!ok) { error = "Invalid force discard"; return false; }
    } catch (const std::exception& e) {
        error = std::string("Game error: ") + e.what();
        return false;
    } catch (...) {
        error = "Unknown game error";
        return false;
    }

    return true;
}

bool RoomManager::discardCard(const std::string& code, int playerId, CardId cardId, std::string& error) {
    auto it = rooms_.find(code);
    if (it == rooms_.end()) { error = "Room not found"; return false; }

    Room& room = *it->second;
    if (!room.game) { error = "No active game in this room"; return false; }
    if (room.game->isGameOver()) { error = "Game is over"; return false; }

    int playerIdx = -1;
    for (int i = 0; i < room.game->playerCount(); ++i) {
        if (room.game->player(i).id() == playerId) { playerIdx = i; break; }
    }
    if (playerIdx < 0) { error = "Player not found in game"; return false; }
    if (room.game->turnManager().currentPlayerIndex() != playerIdx) {
        error = "It is not your turn";
        return false;
    }

    try {
        bool ok = room.game->discardCard(playerIdx, cardId);
        if (!ok) { error = "Invalid discard"; return false; }
    } catch (const std::exception& e) {
        error = std::string("Game error: ") + e.what();
        return false;
    } catch (...) {
        error = "Unknown game error";
        return false;
    }

    return true;
}

Room* RoomManager::getRoom(const std::string& code) {
    if (!validCode(code)) return nullptr;
    auto it = rooms_.find(code);
    return it != rooms_.end() ? it->second.get() : nullptr;
}

void RoomManager::handleDisconnect(const std::string& code, int playerId) {
    auto it = rooms_.find(code);
    if (it == rooms_.end()) return;
    Room& room = *it->second;
    auto pit = std::find_if(room.players.begin(), room.players.end(),
        [playerId](const RoomPlayer& p) { return p.id == playerId; });
    if (pit == room.players.end()) return;
    pit->connected = false;
}

std::string RoomManager::colorName(Color c) {
    switch (c) {
        case Color::Yellow: return "Yellow";
        case Color::Green:  return "Green";
        case Color::Red:    return "Red";
        case Color::Blue:   return "Blue";
    }
    return "Unknown";
}

int RoomManager::colorIndex(Color c) {
    return static_cast<int>(c);
}

json RoomManager::serializeCard(const Card& card) {
    return {{"id", static_cast<int>(card.id)}, {"red", card.isRed}};
}

json RoomManager::serializeMarble(const Marble& m) {
    std::string state;
    switch (m.state) {
        case MarbleState::InGraveyard: state = "graveyard"; break;
        case MarbleState::OnTrack:     state = "track"; break;
        case MarbleState::InSafeZone:  state = "safezone"; break;
        case MarbleState::AtHome:      state = "home"; break;
    }
    return {
        {"state", state},
        {"track", m.trackIndex},
        {"sz", m.safeZoneStep}
    };
}

json RoomManager::serializePlayerState(const Room& room, int forPlayerId) {
    if (!room.game) {
        return {{"error", "No game in session"}};
    }

    int forPlayerIdx = -1;
    for (int i = 0; i < room.game->playerCount(); ++i) {
        if (room.game->player(i).id() == forPlayerId) { forPlayerIdx = i; break; }
    }

    json playersJson = json::array();
    for (int i = 0; i < room.game->playerCount(); ++i) {
        const Player& p = room.game->player(i);

        json marblesJson = json::array();
        for (int mi = 0; mi < 4; ++mi) {
            marblesJson.push_back(serializeMarble(p.marble(mi)));
        }

        json playerJson = {
            {"id", i},
            {"color", static_cast<int>(p.color())},
            {"name", p.name()},
            {"marbles", marblesJson}
        };

        if (i == forPlayerIdx) {
            json handJson = json::array();
            for (const auto& card : p.hand()) {
                handJson.push_back(serializeCard(card));
            }
            playerJson["hand"] = handJson;
            playerJson["hand_count"] = p.handSize();
        } else {
            playerJson["hand"] = json::array();
            playerJson["hand_count"] = p.handSize();
        }

        playersJson.push_back(playerJson);
    }

    json boardJson = json::array();
    const Board& b = room.game->board();
    for (int i = 0; i < Board::kTrackSize; ++i) {
        boardJson.push_back({
            {"player", b.trackCell(i).occupantPlayerId},
            {"marble", b.trackCell(i).occupantMarbleId}
        });
    }

    json state = {
        {"players", playersJson},
        {"turn", room.game->turnManager().currentPlayerIndex()},
        {"game_over", room.game->isGameOver()},
        {"winner", -1},
        {"board", boardJson},
        {"extra_turn", room.game->turnManager().isExtraTurn()}
    };

    if (room.game->isGameOver()) {
        for (int i = 0; i < room.game->playerCount(); ++i) {
            if (room.game->player(i).allMarblesAtHome()) {
                state["winner"] = i;
                break;
            }
        }
    }

    return state;
}

json RoomManager::serializeState(const std::string& code, int forPlayerId) {
    auto it = rooms_.find(code);
    if (it == rooms_.end()) {
        return {{"error", "Room not found"}};
    }
    return serializePlayerState(*it->second, forPlayerId);
}

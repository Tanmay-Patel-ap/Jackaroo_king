#define CROW_MAIN
#define CROW_ENFORCE_WS_SPEC
#include "crow_all.h"
#include "json.hpp"
#include "room_manager.h"
#include <unordered_map>
#include <mutex>

using json = nlohmann::json;

struct ConnInfo {
    std::string roomCode;
    int playerId = -1;
};

// Validate JSON field exists, send error and return false if missing
static bool requireField(const json& msg, const std::string& field, crow::websocket::connection& conn) {
    if (!msg.contains(field) || msg[field].is_null()) {
        try { conn.send_text(json{{"type","error"},{"message","Missing field: " + field}}.dump()); } catch (...) {}
        return false;
    }
    return true;
}

// Validate string field is non-empty
static bool requireNonEmpty(const json& msg, const std::string& field, crow::websocket::connection& conn) {
    if (!requireField(msg, field, conn)) return false;
    if (!msg[field].is_string() || msg[field].get<std::string>().empty()) {
        try { conn.send_text(json{{"type","error"},{"message","Field '" + field + "' must be a non-empty string"}}.dump()); } catch (...) {}
        return false;
    }
    return true;
}

// Validate int field is in range
static bool requireInt(const json& msg, const std::string& field, int minVal, int maxVal, crow::websocket::connection& conn) {
    if (!requireField(msg, field, conn)) return false;
    if (!msg[field].is_number_integer()) {
        try { conn.send_text(json{{"type","error"},{"message","Field '" + field + "' must be an integer"}}.dump()); } catch (...) {}
        return false;
    }
    int val = msg[field].get<int>();
    if (val < minVal || val > maxVal) {
        try { conn.send_text(json{{"type","error"},{"message","Field '" + field + "' out of range [" + std::to_string(minVal) + "," + std::to_string(maxVal) + "]"}}.dump()); } catch (...) {}
        return false;
    }
    return true;
}

static void sendError(crow::websocket::connection& conn, const std::string& message) {
    try { conn.send_text(json{{"type","error"},{"message",message}}.dump()); } catch (...) {}
}

static void sendNotInRoom(crow::websocket::connection& conn) {
    sendError(conn, "Not in a room");
}

int main() {
    crow::SimpleApp app;
    RoomManager roomManager;
    std::unordered_map<crow::websocket::connection*, ConnInfo> conns;
    std::mutex mtx;

    auto broadcast = [&](const std::string& roomCode, const json& msg, int excludePlayer = -1) {
        std::string payload = msg.dump();
        for (auto& [conn, info] : conns) {
            if (info.roomCode == roomCode && info.playerId != excludePlayer) {
                try { conn->send_text(payload); } catch (...) {}
            }
        }
    };

    auto sendToPlayer = [&](const std::string& roomCode, int playerId, const json& msg) {
        std::string payload = msg.dump();
        for (auto& [conn, info] : conns) {
            if (info.roomCode == roomCode && info.playerId == playerId) {
                try { conn->send_text(payload); } catch (...) {}
                return;
            }
        }
    };

    auto broadcastGameState = [&](const std::string& roomCode) {
        Room* room = roomManager.getRoom(roomCode);
        if (!room || !room->game) return;
        for (auto& p : room->players) {
            if (!p.connected) continue;
            json state = roomManager.serializeState(roomCode, p.id);
            sendToPlayer(roomCode, p.id, {{"type","game_state"},{"state",state}});
        }
    };

    auto serializeRoomInfo = [](Room& room) -> json {
        json playersArr = json::array();
        for (auto& p : room.players) {
            playersArr.push_back({
                {"id", p.id},
                {"name", p.name},
                {"color", static_cast<int>(p.color)},
                {"ready", p.status == PlayerStatus::Ready},
                {"connected", p.connected}
            });
        }
        std::string passwordDisplay = room.password.empty() ? "" : "****";
        return {
            {"room_code", room.code},
            {"room_name", room.roomName},
            {"password", passwordDisplay},
            {"room_type", room.roomType},
            {"players", playersArr},
            {"host_id", room.hostId},
            {"game_started", room.gameStarted}
        };
    };

    CROW_WEBSOCKET_ROUTE(app, "/ws")
        .onopen([&](crow::websocket::connection& conn) {
            std::lock_guard<std::mutex> lock(mtx);
            conns[&conn] = ConnInfo{};
        })
        .onclose([&](crow::websocket::connection& conn, const std::string& /*reason*/, unsigned short int /*code*/) {
            std::lock_guard<std::mutex> lock(mtx);
            auto it = conns.find(&conn);
            if (it != conns.end()) {
                if (!it->second.roomCode.empty()) {
                    roomManager.handleDisconnect(it->second.roomCode, it->second.playerId);
                    std::string roomCode = it->second.roomCode;
                    int playerId = it->second.playerId;
                    Room* room = roomManager.getRoom(roomCode);
                    if (room) {
                        broadcast(roomCode, {{"type","player_left"},{"player_id",playerId}}, playerId);
                        broadcast(roomCode, serializeRoomInfo(*room));
                    }
                }
                conns.erase(it);
            }
        })
        .onmessage([&](crow::websocket::connection& conn, const std::string& data, bool /*is_binary*/) {
            std::lock_guard<std::mutex> lock(mtx);
            auto connIt = conns.find(&conn);
            if (connIt == conns.end()) return;

            json msg;
            try { msg = json::parse(data); }
            catch (const std::exception& e) {
                sendError(conn, std::string("Invalid JSON: ") + e.what());
                return;
            }
            catch (...) {
                sendError(conn, "Invalid JSON");
                return;
            }

            if (!requireField(msg, "type", conn)) return;
            std::string type = msg["type"];

            // ---- create_room ----
            if (type == "create_room") {
                if (msg.contains("player_name") && !msg["player_name"].is_string()) {
                    sendError(conn, "'player_name' must be a string");
                    return;
                }
                // Ensure previous connection data is cleared
                if (!connIt->second.roomCode.empty()) {
                    roomManager.handleDisconnect(connIt->second.roomCode, connIt->second.playerId);
                    connIt->second.roomCode.clear();
                    connIt->second.playerId = -1;
                }
                std::string playerName = msg.value("player_name", "Player");
                if (playerName.empty()) playerName = "Player";
                std::string roomName = msg.value("room_name", "Unnamed Room");
                std::string password = msg.value("password", "");
                std::string roomType = msg.value("room_type", "1v1");
                if (roomType != "1v1" && roomType != "2v2") roomType = "1v1";
                std::string roomCode = roomManager.createRoom(playerName, roomName, password, roomType);
                connIt->second.roomCode = roomCode;
                connIt->second.playerId = 0;
                Room* room = roomManager.getRoom(roomCode);
                json resp = serializeRoomInfo(*room);
                resp["type"] = "room_created";
                resp["player_id"] = 0;
                try { conn.send_text(resp.dump()); } catch (...) {}
                return;
            }

            // ---- join_room ----
            if (type == "join_room") {
                if (!requireNonEmpty(msg, "room_code", conn)) return;
                if (!requireNonEmpty(msg, "player_name", conn)) return;
                std::string roomCode = msg["room_code"].get<std::string>();
                // Normalize room code
                for (auto& c : roomCode) c = static_cast<char>(toupper(static_cast<unsigned char>(c)));
                std::string playerName = msg["player_name"].get<std::string>();
                if (playerName.empty()) playerName = "Player";
                std::string password = msg.value("password", "");

                int playerId = -1;
                std::string error;
                if (!roomManager.joinRoom(roomCode, playerName, password, playerId, error)) {
                    sendError(conn, error);
                    return;
                }

                // Clear any previous room state for this connection
                if (!connIt->second.roomCode.empty() && connIt->second.roomCode != roomCode) {
                    roomManager.handleDisconnect(connIt->second.roomCode, connIt->second.playerId);
                }
                connIt->second.roomCode = roomCode;
                connIt->second.playerId = playerId;

                Room* room = roomManager.getRoom(roomCode);
                json joinResp = serializeRoomInfo(*room);
                joinResp["type"] = "joined";
                joinResp["player_id"] = playerId;
                try { conn.send_text(joinResp.dump()); } catch (...) {}

                // Find the name and color of the newly joined player
                for (auto& p : room->players) {
                    if (p.id == playerId) {
                        broadcast(roomCode, {
                            {"type", "player_joined"},
                            {"player_id", playerId},
                            {"name", p.name},
                            {"color", static_cast<int>(p.color)}
                        }, playerId);
                        break;
                    }
                }
                broadcast(roomCode, serializeRoomInfo(*room));
                return;
            }

            // ---- set_ready ----
            if (type == "set_ready") {
                if (connIt->second.roomCode.empty()) { sendNotInRoom(conn); return; }
                if (!msg.contains("ready")) { sendError(conn, "Missing field: ready"); return; }
                if (!msg["ready"].is_boolean()) { sendError(conn, "'ready' must be boolean"); return; }
                bool ready = msg["ready"];
                std::string roomCode = connIt->second.roomCode;
                int playerId = connIt->second.playerId;
                Room* room = roomManager.getRoom(roomCode);
                if (!room || room->gameStarted) {
                    sendError(conn, room && room->gameStarted ? "Game already started" : "Room not found");
                    return;
                }
                roomManager.setReady(roomCode, playerId, ready);
                broadcast(roomCode, serializeRoomInfo(*room));
                return;
            }

            // ---- start_game ----
            if (type == "start_game") {
                if (connIt->second.roomCode.empty()) { sendNotInRoom(conn); return; }
                std::string roomCode = connIt->second.roomCode;
                int playerId = connIt->second.playerId;
                std::string error;
                if (!roomManager.startGame(roomCode, playerId, error)) {
                    sendError(conn, error);
                    return;
                }
                broadcastGameState(roomCode);
                return;
            }

            // ---- play_card ----
            if (type == "play_card") {
                if (connIt->second.roomCode.empty()) { sendNotInRoom(conn); return; }
                if (!requireInt(msg, "marble_id", 0, 3, conn)) return;
                if (!requireInt(msg, "card_id", 0, 15, conn)) return;
                std::string roomCode = connIt->second.roomCode;
                int playerId = connIt->second.playerId;
                int marbleId = msg["marble_id"];
                int cardId = msg["card_id"];
                int split1 = msg.value("split1", 0);
                int split2 = msg.value("split2", 0);

                Room* room = roomManager.getRoom(roomCode);
                if (!room || !room->game) { sendError(conn, "No active game"); return; }

                std::string error;
                if (!roomManager.playCard(roomCode, playerId, marbleId, static_cast<CardId>(cardId), split1, split2, error)) {
                    sendError(conn, error);
                    return;
                }
                broadcastGameState(roomCode);
                return;
            }

            // ---- play_force_discard ----
            if (type == "play_force_discard") {
                if (connIt->second.roomCode.empty()) { sendNotInRoom(conn); return; }
                if (!requireInt(msg, "card_played", 0, 15, conn)) return;
                if (!requireInt(msg, "victim_card", 0, 15, conn)) return;
                std::string roomCode = connIt->second.roomCode;
                int playerId = connIt->second.playerId;
                int cardPlayed = msg["card_played"];
                int victimCard = msg["victim_card"];

                Room* room = roomManager.getRoom(roomCode);
                if (!room || !room->game) { sendError(conn, "No active game"); return; }

                std::string error;
                if (!roomManager.playForceDiscard(roomCode, playerId, static_cast<CardId>(cardPlayed), static_cast<CardId>(victimCard), error)) {
                    sendError(conn, error);
                    return;
                }
                broadcastGameState(roomCode);
                return;
            }

            // ---- discard_card ----
            if (type == "discard_card") {
                if (connIt->second.roomCode.empty()) { sendNotInRoom(conn); return; }
                if (!requireInt(msg, "card_id", 0, 15, conn)) return;
                std::string roomCode = connIt->second.roomCode;
                int playerId = connIt->second.playerId;
                int cardId = msg["card_id"];

                Room* room = roomManager.getRoom(roomCode);
                if (!room || !room->game) { sendError(conn, "No active game"); return; }

                std::string error;
                if (!roomManager.discardCard(roomCode, playerId, static_cast<CardId>(cardId), error)) {
                    sendError(conn, error);
                    return;
                }
                broadcastGameState(roomCode);
                return;
            }

            // ---- get_state ----
            if (type == "get_state") {
                if (connIt->second.roomCode.empty()) { sendNotInRoom(conn); return; }
                std::string roomCode = connIt->second.roomCode;
                int playerId = connIt->second.playerId;
                Room* room = roomManager.getRoom(roomCode);
                if (!room) { sendError(conn, "Room not found"); return; }
                if (room->gameStarted) {
                    json state = roomManager.serializeState(roomCode, playerId);
                    try { conn.send_text(json{{"type","game_state"},{"state",state}}.dump()); } catch (...) {}
                } else {
                    json info = serializeRoomInfo(*room);
                    info["type"] = "room_info";
                    try { conn.send_text(info.dump()); } catch (...) {}
                }
                return;
            }

            // ---- get_room_info (lookup by code without joining) ----
            if (type == "get_room_info") {
                if (!requireNonEmpty(msg, "room_code", conn)) return;
                std::string roomCode = msg["room_code"].get<std::string>();
                for (auto& c : roomCode) c = static_cast<char>(toupper(static_cast<unsigned char>(c)));
                Room* room = roomManager.getRoom(roomCode);
                if (room) {
                    try { conn.send_text(json{{"type","room_info_lookup"},{"room_name",room->roomName},{"room_type",room->roomType}}.dump()); } catch (...) {}
                } else {
                    try { conn.send_text(json{{"type","room_info_lookup"}}.dump()); } catch (...) {}
                }
                return;
            }

            // ---- leave_room ----
            if (type == "leave_room") {
                if (connIt->second.roomCode.empty()) { sendNotInRoom(conn); return; }
                std::string roomCode = connIt->second.roomCode;
                int playerId = connIt->second.playerId;
                roomManager.handleDisconnect(roomCode, playerId);
                Room* room = roomManager.getRoom(roomCode);
                if (room) {
                    broadcast(roomCode, {{"type","player_left"},{"player_id",playerId}}, playerId);
                    broadcast(roomCode, serializeRoomInfo(*room));
                }
                connIt->second.roomCode.clear();
                connIt->second.playerId = -1;
                try { conn.send_text(json{{"type","left_room"}}.dump()); } catch (...) {}
                return;
            }

            sendError(conn, "Unknown message type: " + type);
        });

    app.port(8080).multithreaded().run();
}

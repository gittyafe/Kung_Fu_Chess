#pragma once

#include "kfchess/engine/GameEvents.h"
#include "kfchess/model/Position.h"
#include "kfchess/model/Types.h"

#include <optional>
#include <string>
#include <string_view>
#include <variant>

// The JSON messages between the browser and the room on the server.
// One message per WebSocket frame, always an object with a "type".
namespace kfchess::net {

// Browser -> server

struct MoveCommand {
    Position from;
    Position to;
};
struct JumpCommand {
    Position square;
};
struct RematchCommand {};

using ClientMessage = std::variant<MoveCommand, JumpCommand, RematchCommand>;

// Server -> browser

struct Welcome {
    Color color;  // the side this browser plays
};
struct Waiting {};  // the opponent hasn't joined yet
struct Start {};    // a game begins (the first one or a rematch)
struct StateUpdate {
    GameSnapshot snapshot;
};
struct MoveEvent {
    MoveRecord move;
};
struct CaptureEvent {
    CaptureRecord capture;
};
struct GameOver {
    std::optional<Color> winner;
    std::string reason;  // "king" or "disconnect"
};
struct OpponentLeft {
    int graceMs = 0;  // how long they have to come back; 0 after the game ended
};
struct OpponentBack {};
struct RematchOffer {};  // the opponent asked for a rematch
struct Rejected {
    std::string reason;  // why a move or jump was refused, e.g. "InvalidMove"
};
struct RoomFull {};
struct RoomTaken {};   // creating a room whose code is already in use
struct NoSuchRoom {};  // joining a room nobody created (or that ended)
struct Watching {};    // welcome for a spectator: both seats are taken
struct RoomClosed {};  // both players left; spectators have nothing more to watch

using ServerMessage = std::variant<Welcome, Waiting, Start, StateUpdate, MoveEvent, CaptureEvent,
                                   GameOver, OpponentLeft, OpponentBack, RematchOffer, Rejected,
                                   RoomFull, RoomTaken, NoSuchRoom, Watching, RoomClosed>;

std::string encode(const ClientMessage& message);
std::string encode(const ServerMessage& message);

// nullopt for anything malformed: bad JSON, an unknown type, missing or wrong fields.
std::optional<ClientMessage> parseClientMessage(std::string_view json);
std::optional<ServerMessage> parseServerMessage(std::string_view json);

}  // namespace kfchess::net

#include "kfchess/net/Protocol.h"

#include "kfchess/util/Overloaded.h"

#include <nlohmann/json.hpp>

#include <array>
#include <utility>

namespace kfchess::net {

namespace {

using nlohmann::json;

// Readers that never throw: the server must survive any input.

const json* field(const json& object, const char* key) {
    if (!object.is_object()) return nullptr;
    const auto it = object.find(key);
    return it == object.end() ? nullptr : &*it;
}

std::optional<std::string> getString(const json& object, const char* key) {
    const json* value = field(object, key);
    if (value == nullptr || !value->is_string()) return std::nullopt;
    return value->get<std::string>();
}

std::optional<int> getInt(const json& object, const char* key) {
    const json* value = field(object, key);
    if (value == nullptr || !value->is_number_integer()) return std::nullopt;
    return value->get<int>();
}

std::optional<Position> getPosition(const json& object, const char* key) {
    const auto text = getString(object, key);
    return text ? Position::parse(*text) : std::nullopt;
}

std::string colorName(Color color) { return color == Color::White ? "white" : "black"; }

std::optional<Color> parseColor(const std::optional<std::string>& name) {
    if (name == "white") return Color::White;
    if (name == "black") return Color::Black;
    return std::nullopt;
}

constexpr std::array<std::pair<State, const char*>, 6> kStateNames{{
    {State::Idle, "idle"},
    {State::Moving, "moving"},
    {State::Jumping, "jumping"},
    {State::ShortRest, "short_rest"},
    {State::LongRest, "long_rest"},
    {State::Captured, "captured"},
}};

const char* stateName(State state) {
    for (const auto& [value, name] : kStateNames) {
        if (value == state) return name;
    }
    return "idle";
}

std::optional<State> parseState(const std::optional<std::string>& name) {
    for (const auto& [value, text] : kStateNames) {
        if (name == text) return value;
    }
    return std::nullopt;
}

std::optional<PieceType> parsePieceType(const std::optional<std::string>& letter) {
    if (!letter || letter->size() != 1) return std::nullopt;
    return pieceTypeFromChar((*letter)[0]);
}

json pieceToJson(const PieceSnapshot& piece) {
    return {{"id", piece.id},
            {"type", std::string(1, toChar(piece.type))},
            {"color", colorName(piece.color)},
            {"at", piece.square.toString()},
            {"to", piece.target.toString()},
            {"state", stateName(piece.state)},
            {"left", piece.remainingMs},
            {"duration", piece.durationMs}};
}

std::optional<PieceSnapshot> pieceFromJson(const json& object) {
    const auto id = getInt(object, "id");
    const auto type = parsePieceType(getString(object, "type"));
    const auto color = parseColor(getString(object, "color"));
    const auto square = getPosition(object, "at");
    const auto target = getPosition(object, "to");
    const auto state = parseState(getString(object, "state"));
    const auto left = getInt(object, "left");
    const auto duration = getInt(object, "duration");
    if (!id || !type || !color || !square || !target || !state || !left || !duration) {
        return std::nullopt;
    }
    PieceSnapshot piece{.id = *id,
                        .type = *type,
                        .color = *color,
                        .square = *square,
                        .target = *target,
                        .state = *state,
                        .progress = 0.0f,
                        .remainingMs = *left,
                        .durationMs = *duration};
    if (*duration > 0) {
        piece.progress = 1.0f - static_cast<float>(*left) / static_cast<float>(*duration);
    }
    return piece;
}

json winnerToJson(const std::optional<Color>& winner) {
    return winner ? json(colorName(*winner)) : json(nullptr);
}

std::optional<GameSnapshot> snapshotFromJson(const json& object) {
    const json* pieces = field(object, "pieces");
    const json* over = field(object, "over");
    const auto time = getInt(object, "time");
    if (pieces == nullptr || !pieces->is_array() || over == nullptr || !over->is_boolean() || !time) {
        return std::nullopt;
    }
    GameSnapshot snapshot;
    snapshot.isGameOver = over->get<bool>();
    snapshot.winner = parseColor(getString(object, "winner"));
    snapshot.elapsedMs = *time;
    for (const json& item : *pieces) {
        const auto piece = pieceFromJson(item);
        if (!piece) return std::nullopt;
        snapshot.pieces.push_back(*piece);
    }
    return snapshot;
}

json toJson(const ServerMessage& message) {
    return std::visit(
        Overloaded{
            [](const Welcome& m) -> json { return {{"type", "welcome"}, {"color", colorName(m.color)}}; },
            [](const Waiting&) -> json { return {{"type", "waiting"}}; },
            [](const Start&) -> json { return {{"type", "start"}}; },
            [](const StateUpdate& m) -> json {
                json pieces = json::array();
                for (const PieceSnapshot& piece : m.snapshot.pieces) pieces.push_back(pieceToJson(piece));
                return {{"type", "state"},
                        {"time", m.snapshot.elapsedMs},
                        {"over", m.snapshot.isGameOver},
                        {"winner", winnerToJson(m.snapshot.winner)},
                        {"pieces", std::move(pieces)}};
            },
            [](const MoveEvent& m) -> json {
                return {{"type", "move"},
                        {"time", m.move.timeMs},
                        {"color", colorName(m.move.color)},
                        {"from", m.move.from.toString()},
                        {"to", m.move.to.toString()}};
            },
            [](const CaptureEvent& m) -> json {
                return {{"type", "capture"},
                        {"piece", std::string(1, toChar(m.capture.captured))},
                        {"by", colorName(m.capture.capturedBy)},
                        {"color", colorName(m.capture.capturedColor)}};
            },
            [](const GameOver& m) -> json {
                return {{"type", "game_over"}, {"winner", winnerToJson(m.winner)}, {"reason", m.reason}};
            },
            [](const OpponentLeft& m) -> json { return {{"type", "opponent_left"}, {"graceMs", m.graceMs}}; },
            [](const OpponentBack&) -> json { return {{"type", "opponent_back"}}; },
            [](const RematchOffer&) -> json { return {{"type", "rematch_offer"}}; },
            [](const Rejected& m) -> json { return {{"type", "rejected"}, {"reason", m.reason}}; },
            [](const RoomFull&) -> json { return {{"type", "room_full"}}; },
            [](const RoomTaken&) -> json { return {{"type", "room_taken"}}; },
            [](const NoSuchRoom&) -> json { return {{"type", "no_such_room"}}; },
            [](const Watching&) -> json { return {{"type", "watching"}}; },
            [](const RoomClosed&) -> json { return {{"type", "room_closed"}}; },
        },
        message);
}

}  // namespace

std::string encode(const ClientMessage& message) {
    const json object = std::visit(
        Overloaded{
            [](const MoveCommand& m) -> json {
                return {{"type", "move"}, {"from", m.from.toString()}, {"to", m.to.toString()}};
            },
            [](const JumpCommand& m) -> json { return {{"type", "jump"}, {"square", m.square.toString()}}; },
            [](const RematchCommand&) -> json { return {{"type", "rematch"}}; },
        },
        message);
    return object.dump();
}

std::string encode(const ServerMessage& message) { return toJson(message).dump(); }

std::optional<ClientMessage> parseClientMessage(std::string_view text) {
    const json object = json::parse(text, nullptr, false);
    const auto type = getString(object, "type");
    if (type == "move") {
        const auto from = getPosition(object, "from");
        const auto to = getPosition(object, "to");
        if (from && to) return MoveCommand{*from, *to};
    } else if (type == "jump") {
        if (const auto square = getPosition(object, "square")) return JumpCommand{*square};
    } else if (type == "rematch") {
        return RematchCommand{};
    }
    return std::nullopt;
}

std::optional<ServerMessage> parseServerMessage(std::string_view text) {
    const json object = json::parse(text, nullptr, false);
    const auto type = getString(object, "type");
    if (!type) return std::nullopt;

    if (*type == "welcome") {
        if (const auto color = parseColor(getString(object, "color"))) return Welcome{*color};
    } else if (*type == "waiting") {
        return Waiting{};
    } else if (*type == "start") {
        return Start{};
    } else if (*type == "state") {
        if (auto snapshot = snapshotFromJson(object)) return StateUpdate{std::move(*snapshot)};
    } else if (*type == "move") {
        const auto time = getInt(object, "time");
        const auto color = parseColor(getString(object, "color"));
        const auto from = getPosition(object, "from");
        const auto to = getPosition(object, "to");
        if (time && color && from && to) return MoveEvent{MoveRecord{*time, *color, *from, *to}};
    } else if (*type == "capture") {
        const auto piece = parsePieceType(getString(object, "piece"));
        const auto by = parseColor(getString(object, "by"));
        const auto color = parseColor(getString(object, "color"));
        if (piece && by && color) return CaptureEvent{CaptureRecord{*piece, *by, *color}};
    } else if (*type == "game_over") {
        if (const auto reason = getString(object, "reason")) {
            return GameOver{parseColor(getString(object, "winner")), *reason};
        }
    } else if (*type == "opponent_left") {
        if (const auto grace = getInt(object, "graceMs")) return OpponentLeft{*grace};
    } else if (*type == "opponent_back") {
        return OpponentBack{};
    } else if (*type == "rematch_offer") {
        return RematchOffer{};
    } else if (*type == "rejected") {
        if (const auto reason = getString(object, "reason")) return Rejected{*reason};
    } else if (*type == "room_full") {
        return RoomFull{};
    } else if (*type == "room_taken") {
        return RoomTaken{};
    } else if (*type == "no_such_room") {
        return NoSuchRoom{};
    } else if (*type == "watching") {
        return Watching{};
    } else if (*type == "room_closed") {
        return RoomClosed{};
    }
    return std::nullopt;
}

}  // namespace kfchess::net

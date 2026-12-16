#pragma once

#include "kfchess/engine/GameEngine.h"
#include "kfchess/model/Types.h"
#include "kfchess/net/Protocol.h"

#include <array>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <variant>
#include <vector>

namespace kfchess::net {

// One online game room: two seats, the game, and what to tell each browser.
// It knows nothing about sockets or real time: the server feeds it joins,
// messages and elapsed time, then sends what takeOutbox() returns.
class OnlineRoom {
public:
    // How long a player who dropped out of a game has to come back (as in the Java version).
    static constexpr int kGraceMs = 20000;

    struct Outgoing {
        std::optional<Color> to;  // nullopt: both players
        std::string json;
    };

    // Creating needs an empty room; joining needs one that someone created.
    enum class Intent { Create, Join };
    enum class JoinError { Full, Taken, NoSuchRoom };

    OnlineRoom() = default;
    OnlineRoom(const OnlineRoom&) = delete;  // the engine's listeners point at this room
    OnlineRoom& operator=(const OnlineRoom&) = delete;

    // Gives the newcomer a free seat, or says why not. The newcomer has no
    // seat to send to on failure, so the caller tells them (errorMessage).
    std::variant<Color, JoinError> join(Intent intent);
    static ServerMessage errorMessage(JoinError error);
    void leave(Color seat);
    void receive(Color seat, std::string_view json);
    void advance(int ms);

    // When advance() next has something to do; nullopt if only a message can change anything.
    std::optional<int> msUntilNextEvent() const;

    std::vector<Outgoing> takeOutbox();

    bool isEmpty() const { return !seat(Color::White).connected && !seat(Color::Black).connected; }

private:
    enum class Phase { Waiting, Playing, Over };

    struct Seat {
        bool connected = false;
        bool wantsRematch = false;
    };

    Seat& seat(Color color) { return seats_[color == Color::White ? 0 : 1]; }
    const Seat& seat(Color color) const { return seats_[color == Color::White ? 0 : 1]; }

    void reset();
    void startGame();
    void finish(std::optional<Color> winner, const std::string& reason);
    void handleCommand(Color seat, const ClientMessage& message);
    void sendState(bool onlyIfChanged);
    void sendGameTo(Color seat);
    void send(std::optional<Color> to, const ServerMessage& message);
    void broadcastEvent(const ServerMessage& message);

    Phase phase_ = Phase::Waiting;
    std::array<Seat, 2> seats_;
    std::unique_ptr<GameEngine> engine_;
    std::vector<std::string> history_;  // this game's moves and captures, replayed to a player who returns
    std::optional<GameOver> result_;
    std::optional<int> graceLeftMs_;
    std::optional<Color> absent_;
    std::string lastState_;  // where every piece is and what it does, to skip unchanged updates
    std::vector<Outgoing> outbox_;
};

}  // namespace kfchess::net

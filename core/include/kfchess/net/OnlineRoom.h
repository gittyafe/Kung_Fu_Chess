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

// One online game room: two seats, spectators, the game, and what to tell each browser.
// It knows nothing about sockets or real time: the server feeds it joins,
// messages and elapsed time, then sends what takeOutbox() returns.
class OnlineRoom {
public:
    // How long a player who dropped out of a game has to come back (as in the Java version).
    static constexpr int kGraceMs = 20000;

    static constexpr int kMaxSpectators = 20;

    // Who is on the other end of a connection: White, Black, or a spectator (2 and up).
    using PeerId = int;
    static constexpr PeerId kWhite = 0;
    static constexpr PeerId kBlack = 1;
    static constexpr PeerId peerOf(Color color) { return color == Color::White ? kWhite : kBlack; }

    struct Outgoing {
        std::optional<PeerId> to;  // nullopt: everyone in the room
        std::string json;
    };

    // Creating needs an empty room; joining needs one that someone created.
    enum class Intent { Create, Join };
    enum class JoinError { Full, Taken, NoSuchRoom };

    OnlineRoom() = default;
    OnlineRoom(const OnlineRoom&) = delete;  // the engine's listeners point at this room
    OnlineRoom& operator=(const OnlineRoom&) = delete;

    // Gives the newcomer a free seat, a place among the spectators, or says
    // why not. On failure there is no one to address, so the caller tells
    // the newcomer (errorMessage).
    std::variant<PeerId, JoinError> join(Intent intent);
    static ServerMessage errorMessage(JoinError error);
    void leave(PeerId peer);
    void receive(PeerId peer, std::string_view json);
    void advance(int ms);

    // When advance() next has something to do; nullopt if only a message can change anything.
    std::optional<int> msUntilNextEvent() const;

    std::vector<Outgoing> takeOutbox();

    // No players. Spectators alone don't keep a room: when the last player
    // leaves they get room_closed, and the caller should close them.
    bool isEmpty() const { return !seat(Color::White).connected && !seat(Color::Black).connected; }
    std::size_t spectatorCount() const { return spectators_.size(); }

private:
    enum class Phase { Waiting, Playing, Over };

    struct Seat {
        bool connected = false;
        bool wantsRematch = false;
    };

    Seat& seat(Color color) { return seats_[color == Color::White ? 0 : 1]; }
    const Seat& seat(Color color) const { return seats_[color == Color::White ? 0 : 1]; }

    static std::optional<Color> colorOf(PeerId peer);  // nullopt for anyone but the two players
    bool isSpectator(PeerId peer) const;
    std::optional<Color> freeSeat() const;
    std::variant<PeerId, JoinError> addSpectator();
    PeerId takeSeat(Color color);
    void leaveSeat(Color color);

    void reset();
    void startGame();
    void finish(std::optional<Color> winner, const std::string& reason);
    void handleCommand(Color color, const ClientMessage& message);
    void requestRematch(Color color);
    void sendState(bool onlyIfChanged);
    // The whole game so far, for someone who arrives in the middle.
    void sendGameTo(PeerId peer);
    void sendResultTo(PeerId peer);
    void send(std::optional<PeerId> to, const ServerMessage& message);
    void send(Color seat, const ServerMessage& message) { send(peerOf(seat), message); }
    void broadcastEvent(const ServerMessage& message);

    Phase phase_ = Phase::Waiting;
    std::array<Seat, 2> seats_;
    std::vector<PeerId> spectators_;
    PeerId nextSpectator_ = 2;  // never reused, so a stale id can't reach a newcomer
    std::unique_ptr<GameEngine> engine_;
    std::vector<std::string> history_;  // this game's moves and captures, replayed to a player who returns
    std::optional<GameOver> result_;
    std::optional<int> graceLeftMs_;
    std::optional<Color> absent_;
    std::string lastState_;  // where every piece is and what it does, to skip unchanged updates
    std::vector<Outgoing> outbox_;
};

}  // namespace kfchess::net

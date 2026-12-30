#pragma once

#include "Match.h"
#include "WebSocketClient.h"

#include "kfchess/net/Protocol.h"

#include <optional>
#include <string>

namespace kfgame {

// One side of an online game. The server runs the game; this keeps its
// latest state and moves the timers on between updates so animation stays smooth.
class OnlineMatch : public Match {
public:
    enum class Status { Connecting, Waiting, Playing, Over, RoomFull, RoomTaken, NoSuchRoom, RoomClosed, Disconnected };

    // create: open a new room with this code; otherwise join an existing one.
    OnlineMatch(std::string roomCode, bool create);

    void update(double frameMs) override;
    kfchess::GameSnapshot snapshot() const override;
    const kfchess::GameLog& log() const override { return log_; }
    std::optional<kfchess::Color> player() const override { return color_; }
    bool acceptsMoves() const override { return status_ == Status::Playing && !watching_; }
    std::optional<Outcome> outcome() const override { return outcome_; }
    int gameNumber() const override { return gameNumber_; }

    void move(kfchess::Position from, kfchess::Position to) override;
    void jump(kfchess::Position square) override;
    void playAgain() override;

    Status status() const { return status_; }
    bool watching() const { return watching_; }  // a spectator: both seats were taken
    const std::string& roomCode() const { return roomCode_; }
    // Seconds the opponent has left to reconnect, while they are away mid-game.
    std::optional<int> opponentAwaySeconds() const;
    bool opponentLeftAfterGame() const { return opponentGone_; }
    bool rematchRequested() const { return rematchRequested_; }
    bool opponentWantsRematch() const { return opponentWantsRematch_; }

private:
    void handle(const kfchess::net::ServerMessage& message);
    void startGame();
    void send(const kfchess::net::ClientMessage& message);

    std::string roomCode_;
    WebSocketClient socket_;
    Status status_ = Status::Connecting;
    std::optional<kfchess::Color> color_;
    bool watching_ = false;
    kfchess::GameSnapshot state_;
    double nowMs_ = 0;        // this client's clock
    double stateAtMs_ = 0;    // when state_ arrived, on that clock
    kfchess::GameLog log_;
    std::optional<Outcome> outcome_;
    std::optional<double> opponentDeadlineMs_;
    bool opponentGone_ = false;
    bool rematchRequested_ = false;
    bool opponentWantsRematch_ = false;
    int gameNumber_ = 0;
};

}  // namespace kfgame

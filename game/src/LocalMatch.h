#pragma once

#include "Match.h"

#include "kfchess/ai/Bot.h"
#include "kfchess/engine/GameEngine.h"

#include <memory>

namespace kfgame {

// You (White) against the bot (Black), on this computer.
class LocalMatch : public Match {
public:
    LocalMatch() { newGame(); }

    void update(double frameMs) override;
    kfchess::GameSnapshot snapshot() const override { return engine_->snapshot(); }
    const kfchess::GameLog& log() const override { return log_; }
    std::optional<kfchess::Color> player() const override { return kfchess::Color::White; }
    bool acceptsMoves() const override { return !engine_->isGameOver(); }
    std::optional<Outcome> outcome() const override;
    int gameNumber() const override { return gameNumber_; }
    const char* nameOf(kfchess::Color color) const override {
        return color == kfchess::Color::White ? "You" : "Computer";
    }

    void move(kfchess::Position from, kfchess::Position to) override { engine_->requestMove(from, to); }
    void jump(kfchess::Position square) override { engine_->requestJump(square); }
    void playAgain() override { newGame(); }

private:
    void newGame();

    std::unique_ptr<kfchess::GameEngine> engine_;
    std::unique_ptr<kfchess::Bot> bot_;
    kfchess::GameLog log_;
    double pendingMs_ = 0;  // fractions of a millisecond carried to the next frame
    int gameNumber_ = 0;
};

}  // namespace kfgame

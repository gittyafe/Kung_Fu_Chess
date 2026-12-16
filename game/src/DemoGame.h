#pragma once

#include "kfchess/engine/GameEngine.h"

#include <memory>
#include <random>

namespace kfgame {

// The game the title screen plays by itself: every half second or so one
// side makes a random legal move (captures first, now and then a jump),
// so both armies move at once, as in a real game. Starts over when a king
// falls or after a minute.
class DemoGame {
public:
    DemoGame();

    void update(double frameMs);
    kfchess::GameSnapshot snapshot() const { return engine_->snapshot(); }

private:
    void restart();
    void act();

    std::unique_ptr<kfchess::GameEngine> engine_;
    std::mt19937 random_;
    double untilNextMs_ = 0;
    double ageMs_ = 0;
    double overForMs_ = 0;
};

}  // namespace kfgame

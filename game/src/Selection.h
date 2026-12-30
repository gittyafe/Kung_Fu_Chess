#pragma once

#include "Match.h"

#include "kfchess/engine/GameEvents.h"
#include "kfchess/model/Position.h"

#include <optional>

namespace kfgame {

// Turns clicks on the board into moves and jumps of the player's own pieces.
class Selection {
public:
    const std::optional<kfchess::Position>& square() const { return square_; }
    void clear() { square_.reset(); }

    // First click picks one of your pieces, the second one sends it; clicking
    // another of your pieces picks that one instead.
    void click(kfchess::Position square, const kfchess::GameSnapshot& snapshot, Match& match);

    static void jump(kfchess::Position square, const kfchess::GameSnapshot& snapshot, Match& match);

private:
    std::optional<kfchess::Position> square_;
};

}  // namespace kfgame

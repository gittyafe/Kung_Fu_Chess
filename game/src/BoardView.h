#pragma once

#include "BoardLayout.h"
#include "SpriteLibrary.h"

#include "kfchess/engine/GameEvents.h"
#include "kfchess/model/Position.h"

#include <optional>
#include <unordered_map>

namespace kfgame {

// Draws a game on the board: squares, highlights and animated pieces.
class BoardView {
public:
    explicit BoardView(const SpriteLibrary& sprites) : sprites_(sprites) {}

    void draw(const BoardLayout& layout, const kfchess::GameSnapshot& snapshot,
              const std::optional<kfchess::Position>& selected = std::nullopt);

    // Another game is shown from now on: start its animations afresh.
    void reset() { clocks_.clear(); }

private:
    // When each piece entered its current state, to play its animation from the start.
    struct StateClock {
        kfchess::State state = kfchess::State::Idle;
        double since = 0;
    };

    void drawPiece(const BoardLayout& layout, const kfchess::PieceSnapshot& piece, double now);

    const SpriteLibrary& sprites_;
    std::unordered_map<int, StateClock> clocks_;  // by piece id
};

}  // namespace kfgame

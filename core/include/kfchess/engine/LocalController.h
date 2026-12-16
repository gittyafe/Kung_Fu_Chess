#pragma once

#include "kfchess/engine/GameEngine.h"
#include "kfchess/model/Position.h"

#include <optional>

namespace kfchess {

// Turns clicks on squares into moves: the first click selects a piece,
// the second one asks the engine to move it there.
class LocalController {
public:
    explicit LocalController(GameEngine& engine) : engine_(engine) {}

    void click(int column, int row);
    void jump(int column, int row);
    void wait(int ms) { engine_.advance(ms); }

    const std::optional<Position>& selected() const { return selected_; }
    void clearSelection() { selected_.reset(); }

private:
    GameEngine& engine_;
    std::optional<Position> selected_;
};

}  // namespace kfchess

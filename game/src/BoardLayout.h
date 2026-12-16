#pragma once

#include "kfchess/model/Position.h"

#include <raylib.h>

#include <optional>

namespace kfgame {

// Where the board sits in the window, and conversions between squares
// and pixels. Recomputed every frame, so resizing the window just works.
struct BoardLayout {
    float x = 0;      // top-left corner of the board
    float y = 0;
    float cell = 0;   // side of one square
    int columns = 8;
    int rows = 8;
    bool flipped = false;  // turned around for Black, so each player has their pieces at the bottom
    bool compact = false;  // narrow or tall window: player strips above and below instead of side panels

    static constexpr float kStripHeight = 48;
    static constexpr float kStripGap = 10;  // between a strip and the board's frame

    static BoardLayout fit(int windowWidth, int windowHeight, int columns, int rows, bool flipped = false);

    float size() const { return cell * static_cast<float>(columns); }
    Rectangle squareRect(kfchess::Position square) const;

    // The top-left corner of a square, with fractional squares allowed
    // (a moving piece is between two squares).
    Vector2 cornerAt(float row, float column) const;

    std::optional<kfchess::Position> squareAt(Vector2 point) const;
};

}  // namespace kfgame

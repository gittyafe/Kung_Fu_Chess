#include "BoardLayout.h"

#include <algorithm>
#include <cmath>

namespace kfgame {

namespace {

// Same proportions as the Java window (LayoutConstants).
constexpr float kBoardToWindowWidth = 0.55f;
constexpr float kVerticalChrome = 120.0f;
constexpr float kMinBoard = 200.0f;

}  // namespace

BoardLayout BoardLayout::fit(int windowWidth, int windowHeight, int columns, int rows) {
    const auto width = static_cast<float>(windowWidth);
    const auto height = static_cast<float>(windowHeight);
    const float board = std::max(kMinBoard, std::min(width * kBoardToWindowWidth, height - kVerticalChrome));
    const float cell = std::floor(board / static_cast<float>(std::max(columns, rows)));
    const float boardWidth = cell * static_cast<float>(columns);
    const float boardHeight = cell * static_cast<float>(rows);
    return BoardLayout{.x = std::floor((width - boardWidth) / 2),
                       .y = std::floor((height - boardHeight) / 2),
                       .cell = cell,
                       .columns = columns,
                       .rows = rows};
}

Rectangle BoardLayout::squareRect(kfchess::Position square) const {
    const Vector2 corner = cornerAt(static_cast<float>(square.row), static_cast<float>(square.column));
    return Rectangle{corner.x, corner.y, cell, cell};
}

Vector2 BoardLayout::cornerAt(float row, float column) const {
    return Vector2{x + column * cell, y + row * cell};
}

std::optional<kfchess::Position> BoardLayout::squareAt(Vector2 point) const {
    const auto column = static_cast<int>(std::floor((point.x - x) / cell));
    const auto row = static_cast<int>(std::floor((point.y - y) / cell));
    if (column < 0 || column >= columns || row < 0 || row >= rows) {
        return std::nullopt;
    }
    return kfchess::Position{row, column};
}

}  // namespace kfgame

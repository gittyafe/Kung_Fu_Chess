#include "BoardView.h"

#include "Text.h"
#include "Theme.h"

#include <raylib.h>

#include <algorithm>
#include <cmath>
#include <numbers>

namespace kfgame {

using kfchess::GameSnapshot;
using kfchess::PieceSnapshot;
using kfchess::Position;
using kfchess::State;
using namespace theme;
using text::Weight;

namespace {

constexpr float kFrameRoundness = 0.04f;

bool isInMotion(const PieceSnapshot& piece) { return piece.state == State::Moving || piece.state == State::Jumping; }

::Color stateTint(State state) {
    switch (state) {
        case State::Jumping:   return kJump;
        case State::ShortRest: return kShortRest;
        case State::LongRest:  return kLongRest;
        default:               return BLANK;
    }
}

void drawFrame(const BoardLayout& layout) {
    const Rectangle outer = layout.outerRect();
    DrawRectangleRounded(Rectangle{outer.x, outer.y + 6, outer.width, outer.height}, kFrameRoundness, 8,
                         Fade(BLACK, 0.35f));
    DrawRectangleRoundedLinesEx(Rectangle{outer.x - 6, outer.y - 6, outer.width + 12, outer.height + 12},
                                kFrameRoundness, 8, 1.5f, Fade(kGold, 0.45f));
    DrawRectangleRounded(outer, kFrameRoundness, 8, kFrame);
    DrawRectangleRoundedLinesEx(outer, kFrameRoundness, 8, 1.5f, kFrameHighlight);
}

void drawSquares(const BoardLayout& layout) {
    for (int row = 0; row < layout.rows; ++row) {
        for (int column = 0; column < layout.columns; ++column) {
            DrawRectangleRec(layout.squareRect(Position{row, column}),
                             (row + column) % 2 == 0 ? kLightSquare : kDarkSquare);
        }
    }
}

// In the frame: letters for columns, numbers for rows (row 0 is "1").
void drawCoordinates(const BoardLayout& layout) {
    const float fontSize = std::clamp(layout.cell / 5.0f, 10.0f, 16.0f);
    const float half = layout.frame() / 2;
    const auto drawAround = [fontSize](const char* label, float centerX, float centerY) {
        text::draw(label, centerX - text::width(label, fontSize, Weight::Bold) / 2, centerY - fontSize / 2 - 1,
                   fontSize, kCoordinateText, Weight::Bold);
    };
    for (int column = 0; column < layout.columns; ++column) {
        const char letter[2] = {static_cast<char>('a' + column), '\0'};
        const float x = layout.squareRect(Position{0, column}).x + layout.cell / 2;
        drawAround(letter, x, layout.y - half);
        drawAround(letter, x, layout.y + layout.height() + half);
    }
    for (int row = 0; row < layout.rows; ++row) {
        const char* number = TextFormat("%d", row + 1);
        const float y = layout.squareRect(Position{row, 0}).y + layout.cell / 2;
        drawAround(number, layout.x - half, y);
        drawAround(number, layout.x + layout.width() + half, y);
    }
}

// Tints the squares of pieces that are jumping or resting, and the selected one.
void drawHighlights(const BoardLayout& layout, const GameSnapshot& snapshot, const std::optional<Position>& selected) {
    for (const PieceSnapshot& piece : snapshot.pieces) {
        const ::Color tint = stateTint(piece.state);
        if (tint.a > 0) {
            DrawRectangleRec(layout.squareRect(piece.square), tint);
        }
    }
    if (selected) {
        const Rectangle rect = layout.squareRect(*selected);
        DrawRectangleRec(rect, kSelected);
        DrawRectangleLinesEx(rect, 3, Fade(kFrame, 0.8f));
    }
}

// Shrinks as the piece recovers.
void drawRestBar(const PieceSnapshot& piece, float x, float y, float width) {
    DrawRectangleRec(Rectangle{x, y, width, 4}, Fade(BLACK, 0.25f));
    DrawRectangleRec(Rectangle{x, y, width * (1.0f - piece.progress), 4},
                     piece.state == State::LongRest ? kLongRestBar : kShortRestBar);
}

// A moving piece is between its square and its target.
Vector2 cornerOf(const BoardLayout& layout, const PieceSnapshot& piece) {
    auto row = static_cast<float>(piece.square.row);
    auto column = static_cast<float>(piece.square.column);
    if (piece.state == State::Moving) {
        row += (static_cast<float>(piece.target.row) - row) * piece.progress;
        column += (static_cast<float>(piece.target.column) - column) * piece.progress;
    }
    return layout.cornerAt(row, column);
}

}  // namespace

void BoardView::draw(const BoardLayout& layout, const GameSnapshot& snapshot, const std::optional<Position>& selected) {
    drawFrame(layout);
    drawSquares(layout);
    drawCoordinates(layout);
    drawHighlights(layout, snapshot, selected);

    // Pieces standing still first, so moving and jumping ones pass over them.
    const double now = GetTime();
    for (const bool inMotion : {false, true}) {
        for (const PieceSnapshot& piece : snapshot.pieces) {
            if (isInMotion(piece) == inMotion) drawPiece(layout, piece, now);
        }
    }
}

void BoardView::drawPiece(const BoardLayout& layout, const PieceSnapshot& piece, double now) {
    StateClock& clock = clocks_[piece.id];
    if (clock.state != piece.state) {
        clock = StateClock{piece.state, now};
    }
    const auto secondsInState = static_cast<float>(now - clock.since);

    const float margin = layout.cell * 0.06f;
    const float side = layout.cell - 2 * margin;
    const Vector2 corner = cornerOf(layout, piece);
    const float lift = piece.state == State::Jumping
                           ? std::sin(piece.progress * std::numbers::pi_v<float>) * layout.cell * 0.25f
                           : 0;

    const Animation& animation = sprites_.get(piece.color, piece.type, piece.state);
    if (const Texture2D* texture = animation.frameAt(secondsInState, piece.progress)) {
        drawSprite(*texture, Rectangle{corner.x + margin, corner.y + margin - lift, side, side});
    }
    if (piece.state == State::ShortRest || piece.state == State::LongRest) {
        drawRestBar(piece, corner.x + margin, corner.y + layout.cell - margin - 5, side);
    }
}

}  // namespace kfgame

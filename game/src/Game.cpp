#include "Game.h"

#include "kfchess/io/BoardLoader.h"

#include <algorithm>
#include <cmath>
#include <numbers>
#include <utility>

namespace kfgame {

namespace {

using kfchess::GameSnapshot;
using kfchess::PieceSnapshot;
using kfchess::Position;
using kfchess::State;

// Colors from the Java BoardStyle / LayoutConstants.
constexpr ::Color kBackground{236, 228, 214, 255};
constexpr ::Color kLightSquare{238, 220, 190, 255};
constexpr ::Color kDarkSquare{176, 136, 101, 255};
constexpr ::Color kFrame{74, 52, 38, 255};
constexpr ::Color kFrameHighlight{110, 80, 58, 255};
constexpr ::Color kCoordinateText{234, 214, 186, 255};
constexpr ::Color kSelected{255, 214, 92, 110};
constexpr ::Color kJump{110, 170, 255, 95};
constexpr ::Color kShortRest{255, 170, 60, 70};
constexpr ::Color kLongRest{200, 60, 50, 80};

// A frame longer than this (a hidden browser tab, a debugger stop) is cut
// short, so pieces don't teleport to the end of their moves.
constexpr double kMaxFrameMs = 250.0;

float lerp(float from, float to, float t) { return from + (to - from) * t; }

::Color restColor(State state) {
    switch (state) {
        case State::Jumping:   return kJump;
        case State::ShortRest: return kShortRest;
        case State::LongRest:  return kLongRest;
        default:               return BLANK;
    }
}

}  // namespace

Game::Game(std::string assetsDir)
    : assetsDir_(std::move(assetsDir)), sprites_(assetsDir_ + "pieces") {
    newGame();
}

void Game::newGame() {
    controller_.reset();
    auto board = kfchess::loadBoardCsvFile(assetsDir_ + "board.csv");
    engine_ = std::make_unique<kfchess::GameEngine>(board ? std::move(*board) : kfchess::Board(8, 8));
    controller_ = std::make_unique<kfchess::LocalController>(*engine_);
    clocks_.clear();
}

void Game::frame() {
    const double elapsedMs = std::min(static_cast<double>(GetFrameTime()) * 1000.0, kMaxFrameMs) + pendingMs_;
    const double wholeMs = std::floor(elapsedMs);
    pendingMs_ = elapsedMs - wholeMs;
    engine_->advance(static_cast<int>(wholeMs));

    const kfchess::Board& board = engine_->board();
    const BoardLayout layout = BoardLayout::fit(GetScreenWidth(), GetScreenHeight(), board.width(), board.height());
    handleInput(layout);
    draw(layout, engine_->snapshot());
}

void Game::handleInput(const BoardLayout& layout) {
    if (engine_->isGameOver()) {
        if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) || IsKeyPressed(KEY_N)) {
            newGame();
        }
        return;
    }
    const auto square = layout.squareAt(GetMousePosition());
    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
        if (square) {
            controller_->click(square->column, square->row);
        } else {
            controller_->clearSelection();
        }
    }
    if (IsMouseButtonPressed(MOUSE_BUTTON_RIGHT) && square) {
        controller_->jump(square->column, square->row);
    }
    if (IsKeyPressed(KEY_ESCAPE)) {
        controller_->clearSelection();
    }
}

void Game::draw(const BoardLayout& layout, const GameSnapshot& snapshot) {
    BeginDrawing();
    ClearBackground(kBackground);
    drawBoard(layout, snapshot);
    drawPieces(layout, snapshot);
    if (snapshot.isGameOver) {
        drawGameOver(snapshot);
    }
    EndDrawing();
}

void Game::drawBoard(const BoardLayout& layout, const GameSnapshot& snapshot) const {
    const float frame = std::clamp(layout.cell * 0.4f, 14.0f, 24.0f);
    const float width = layout.cell * static_cast<float>(layout.columns);
    const float height = layout.cell * static_cast<float>(layout.rows);
    const Rectangle outer{layout.x - frame, layout.y - frame, width + 2 * frame, height + 2 * frame};

    DrawRectangleRounded(Rectangle{outer.x, outer.y + 5, outer.width, outer.height}, 0.04f, 8, Fade(BLACK, 0.18f));
    DrawRectangleRounded(outer, 0.04f, 8, kFrame);
    DrawRectangleRoundedLinesEx(outer, 0.04f, 8, 1.5f, kFrameHighlight);

    for (int row = 0; row < layout.rows; ++row) {
        for (int column = 0; column < layout.columns; ++column) {
            DrawRectangleRec(layout.squareRect(Position{row, column}),
                             (row + column) % 2 == 0 ? kLightSquare : kDarkSquare);
        }
    }

    // Coordinates in the frame: letters for columns, numbers for rows (row 0 is "1").
    const int fontSize = static_cast<int>(std::clamp(layout.cell / 5.0f, 10.0f, 16.0f));
    const float half = frame / 2;
    for (int column = 0; column < layout.columns; ++column) {
        const char letter[2] = {static_cast<char>('a' + column), '\0'};
        const float cx = layout.x + (static_cast<float>(column) + 0.5f) * layout.cell -
                         static_cast<float>(MeasureText(letter, fontSize)) / 2;
        DrawText(letter, static_cast<int>(cx), static_cast<int>(layout.y - half - static_cast<float>(fontSize) / 2), fontSize, kCoordinateText);
        DrawText(letter, static_cast<int>(cx), static_cast<int>(layout.y + height + half - static_cast<float>(fontSize) / 2), fontSize, kCoordinateText);
    }
    for (int row = 0; row < layout.rows; ++row) {
        const char* number = TextFormat("%d", row + 1);
        const float cy = layout.y + (static_cast<float>(row) + 0.5f) * layout.cell - static_cast<float>(fontSize) / 2;
        const float w = static_cast<float>(MeasureText(number, fontSize));
        DrawText(number, static_cast<int>(layout.x - half - w / 2), static_cast<int>(cy), fontSize, kCoordinateText);
        DrawText(number, static_cast<int>(layout.x + width + half - w / 2), static_cast<int>(cy), fontSize, kCoordinateText);
    }

    // Tint squares of pieces that are jumping or resting, and the selected one.
    for (const PieceSnapshot& piece : snapshot.pieces) {
        const ::Color tint = restColor(piece.state);
        if (tint.a > 0) {
            DrawRectangleRec(layout.squareRect(piece.square), tint);
        }
    }
    if (const auto& selected = controller_->selected()) {
        const Rectangle rect = layout.squareRect(*selected);
        DrawRectangleRec(rect, kSelected);
        DrawRectangleLinesEx(rect, 3, Fade(kFrame, 0.8f));
    }
}

void Game::drawPieces(const BoardLayout& layout, const GameSnapshot& snapshot) {
    const double now = GetTime();
    const float margin = layout.cell * 0.06f;
    const float side = layout.cell - 2 * margin;

    auto drawOne = [&](const PieceSnapshot& piece) {
        StateClock& clock = clocks_[piece.id];
        if (clock.state != piece.state) {
            clock = StateClock{piece.state, now};
        }
        const auto secondsInState = static_cast<float>(now - clock.since);

        // A moving piece is drawn between its square and its target.
        float row = static_cast<float>(piece.square.row);
        float column = static_cast<float>(piece.square.column);
        float lift = 0;
        if (piece.state == State::Moving) {
            row = lerp(row, static_cast<float>(piece.target.row), piece.progress);
            column = lerp(column, static_cast<float>(piece.target.column), piece.progress);
        } else if (piece.state == State::Jumping) {
            lift = std::sin(piece.progress * std::numbers::pi_v<float>) * layout.cell * 0.25f;
        }
        const Vector2 corner = layout.cornerAt(row, column);

        const Animation& animation = sprites_.get(piece.color, piece.type, piece.state);
        if (const Texture2D* texture = animation.frameAt(secondsInState, piece.progress)) {
            const Rectangle source{0, 0, static_cast<float>(texture->width), static_cast<float>(texture->height)};
            const Rectangle dest{corner.x + margin, corner.y + margin - lift, side, side};
            DrawTexturePro(*texture, source, dest, Vector2{0, 0}, 0, WHITE);
        }

        // Rest bar: shrinks as the piece recovers.
        if (piece.state == State::ShortRest || piece.state == State::LongRest) {
            const float barWidth = side * (1.0f - piece.progress);
            DrawRectangleRec(Rectangle{corner.x + margin, corner.y + layout.cell - margin - 5, side, 4},
                             Fade(BLACK, 0.25f));
            DrawRectangleRec(Rectangle{corner.x + margin, corner.y + layout.cell - margin - 5, barWidth, 4},
                             piece.state == State::LongRest ? ::Color{200, 60, 50, 255} : ::Color{255, 150, 40, 255});
        }
    };

    // Pieces standing still first, so moving and jumping ones pass over them.
    for (const PieceSnapshot& piece : snapshot.pieces) {
        if (piece.state != State::Moving && piece.state != State::Jumping) drawOne(piece);
    }
    for (const PieceSnapshot& piece : snapshot.pieces) {
        if (piece.state == State::Moving || piece.state == State::Jumping) drawOne(piece);
    }
}

void Game::drawGameOver(const GameSnapshot& snapshot) const {
    // The winner is the side whose king is still on the board.
    const auto king = std::ranges::find_if(snapshot.pieces, [](const PieceSnapshot& p) {
        return p.type == kfchess::PieceType::King;
    });
    const char* title = king == snapshot.pieces.end() ? "Game over"
                        : king->color == kfchess::Color::White ? "White wins!"
                                                                : "Black wins!";
    const int width = GetScreenWidth();
    const int height = GetScreenHeight();
    DrawRectangle(0, 0, width, height, Fade(BLACK, 0.45f));
    DrawText(title, (width - MeasureText(title, 56)) / 2, height / 2 - 50, 56, RAYWHITE);
    const char* hint = "Click or press N for a new game";
    DrawText(hint, (width - MeasureText(hint, 22)) / 2, height / 2 + 20, 22, RAYWHITE);
}

}  // namespace kfgame

#include "Game.h"

#include "PlayerPanel.h"
#include "Theme.h"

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
using namespace theme;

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
    : assetsDir_(std::move(assetsDir)),
      sprites_(assetsDir_ + "pieces"),
      sounds_(assetsDir_ + "sounds/") {
    newGame();
}

void Game::newGame() {
    controller_.reset();
    auto board = kfchess::loadBoardCsvFile(assetsDir_ + "board.csv");
    engine_ = std::make_unique<kfchess::GameEngine>(board ? std::move(*board) : kfchess::Board(8, 8));
    controller_ = std::make_unique<kfchess::LocalController>(*engine_);
    log_.clear();
    clocks_.clear();
    pendingMs_ = 0;

    engine_->addMoveListener([this](const kfchess::MoveRecord& move) { log_.addMove(move); });
    engine_->addCaptureListener([this](const kfchess::CaptureRecord& capture) {
        log_.addCapture(capture);
        sounds_.play(Cue::Capture);
    });
}

void Game::frame() {
    // The clock runs only while playing: the title screen doesn't eat game time.
    if (screen_ == Screen::Playing) {
        const double elapsedMs = std::min(static_cast<double>(GetFrameTime()) * 1000.0, kMaxFrameMs) + pendingMs_;
        const double wholeMs = std::floor(elapsedMs);
        pendingMs_ = elapsedMs - wholeMs;
        engine_->advance(static_cast<int>(wholeMs));
        if (engine_->isGameOver()) {
            screen_ = Screen::GameOver;
            controller_->clearSelection();
            sounds_.play(Cue::GameOver);
        }
    }

    const kfchess::Board& board = engine_->board();
    const BoardLayout layout = BoardLayout::fit(GetScreenWidth(), GetScreenHeight(), board.width(), board.height());
    handleInput(layout);
    draw(layout, engine_->snapshot());
}

void Game::handleInput(const BoardLayout& layout) {
    if (IsKeyPressed(KEY_M)) {
        sounds_.toggleMute();
    }
    const bool clicked = IsMouseButtonPressed(MOUSE_BUTTON_LEFT);

    if (screen_ == Screen::Title) {
        // The first click also unlocks sound in the browser.
        if (clicked || IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_SPACE)) {
            screen_ = Screen::Playing;
            sounds_.play(Cue::GameStart);
        }
        return;
    }
    if (screen_ == Screen::GameOver) {
        if (clicked || IsKeyPressed(KEY_N)) {
            newGame();
            screen_ = Screen::Playing;
            sounds_.play(Cue::GameStart);
        }
        return;
    }

    const auto square = layout.squareAt(GetMousePosition());
    if (clicked) {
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
    drawPanels(layout, snapshot);
    if (screen_ == Screen::Title) {
        drawTitle();
    } else if (screen_ == Screen::GameOver) {
        drawGameOver(snapshot);
    }
    if (sounds_.muted()) {
        DrawText("Muted (M)", 12, GetScreenHeight() - 26, 20, kLabel);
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

namespace {

// The side whose king is still on the board, if exactly one is.
const PieceSnapshot* survivingKing(const GameSnapshot& snapshot) {
    const auto king = std::ranges::find_if(snapshot.pieces, [](const PieceSnapshot& p) {
        return p.type == kfchess::PieceType::King;
    });
    return king == snapshot.pieces.end() ? nullptr : &*king;
}

void drawCenteredText(const char* text, int y, int size, ::Color color) {
    DrawText(text, (GetScreenWidth() - MeasureText(text, size)) / 2, y, size, color);
}

}  // namespace

void Game::drawPanels(const BoardLayout& layout, const GameSnapshot& snapshot) const {
    // Same proportions as the Java BoardLayoutCalculator; no panels if the window is too narrow.
    const float panelWidth = std::min(280.0f, static_cast<float>(GetScreenWidth()) * 0.18f);
    if (panelWidth < 150) {
        return;
    }
    const float frame = std::clamp(layout.cell * 0.4f, 14.0f, 24.0f);
    const float top = layout.y - frame;
    const float height = layout.cell * static_cast<float>(layout.rows) + 2 * frame;
    const float gap = (layout.x - frame - panelWidth) / 2;
    const float rightX = layout.x + layout.size() + frame + gap;

    const PieceSnapshot* king = screen_ == Screen::GameOver ? survivingKing(snapshot) : nullptr;
    auto isWinner = [&](kfchess::Color color) { return king != nullptr && king->color == color; };

    drawPlayerPanel(Rectangle{gap, top, panelWidth, height}, kfchess::Color::White, log_, sprites_,
                    isWinner(kfchess::Color::White));
    drawPlayerPanel(Rectangle{rightX, top, panelWidth, height}, kfchess::Color::Black, log_, sprites_,
                    isWinner(kfchess::Color::Black));
}

void Game::drawTitle() const {
    const int height = GetScreenHeight();
    DrawRectangle(0, 0, GetScreenWidth(), height, Fade(kBackground, 0.88f));

    // Shrink everything when the window is narrower than the longest line.
    const char* longest = "Real-time chess: no turns, every piece can move at any moment.";
    const float fit = std::min(1.0f, static_cast<float>(GetScreenWidth() - 40) /
                                         static_cast<float>(MeasureText(longest, 20)));
    auto size = [fit](int base) { return std::max(10, static_cast<int>(static_cast<float>(base) * fit)); };
    auto step = [fit](int base) { return static_cast<int>(static_cast<float>(base) * fit); };

    int y = height / 2 - step(150);
    drawCenteredText("KF Chess", y, size(60), kFrame);
    y += step(76);
    drawCenteredText(longest, y, size(20), kLabel);
    y += step(54);
    drawCenteredText("Left click a piece, then a square: move", y, size(20), kMoveText);
    y += step(30);
    drawCenteredText("Right click a piece: jump (dodges an attack)", y, size(20), kMoveText);
    y += step(30);
    drawCenteredText("After moving or jumping, a piece rests before it can act again", y, size(20), kMoveText);
    y += step(30);
    drawCenteredText("Capture the enemy king to win.   M: mute", y, size(20), kMoveText);
    y += step(56);
    // A gentle pulse, so the screen doesn't look frozen.
    const auto pulse = static_cast<float>(0.6 + 0.4 * std::sin(GetTime() * 3.0));
    drawCenteredText("Click to start", y, size(30), Fade(kFrame, pulse));
}

void Game::drawGameOver(const GameSnapshot& snapshot) const {
    const PieceSnapshot* king = survivingKing(snapshot);
    const char* title = king == nullptr ? "Game over"
                        : king->color == kfchess::Color::White ? "White wins!"
                                                                : "Black wins!";
    const int width = GetScreenWidth();
    const int height = GetScreenHeight();
    const Rectangle card{static_cast<float>(width) / 2 - 220, static_cast<float>(height) / 2 - 100, 440, 190};
    DrawRectangle(0, 0, width, height, Fade(BLACK, 0.35f));
    DrawRectangleRounded(card, 0.12f, 8, kCard);
    DrawRectangleRoundedLinesEx(card, 0.12f, 8, 3, kGold);

    const int top = static_cast<int>(card.y);
    drawCenteredText(title, top + 26, 50, kFrame);
    drawCenteredText(TextFormat("Score  White %d : %d Black", log_.score(kfchess::Color::White),
                                log_.score(kfchess::Color::Black)),
                     top + 92, 20, kLabel);
    drawCenteredText(TextFormat("Game time %s", kfchess::formatClock(engine_->elapsedMs()).c_str()),
                     top + 118, 20, kLabel);
    drawCenteredText("Click or press N for a new game", top + 154, 20, kTimeText);
}

}  // namespace kfgame

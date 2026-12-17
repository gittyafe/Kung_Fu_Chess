#include "Game.h"

#include "LocalMatch.h"
#include "OnlineMatch.h"
#include "PlayerPanel.h"
#include "Text.h"
#include "Theme.h"
#include "View.h"
#include "Web.h"

#include "kfchess/engine/GameEngine.h"
#include "kfchess/io/BoardLoader.h"
#include "kfchess/io/StandardBoard.h"

#include <rlgl.h>

#include <algorithm>
#include <cctype>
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
using text::Weight;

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

// The pieces drawn behind the title screen.
const GameSnapshot& startingPosition() {
    static const GameSnapshot snapshot =
        kfchess::GameEngine(kfchess::loadBoardCsv(kfchess::kStandardBoardCsv)).snapshot();
    return snapshot;
}

const PieceSnapshot* pieceOn(const GameSnapshot& snapshot, Position square) {
    const auto it = std::ranges::find(snapshot.pieces, square, &PieceSnapshot::square);
    return it == snapshot.pieces.end() ? nullptr : &*it;
}

const char* colorName(kfchess::Color color) { return color == kfchess::Color::White ? "White" : "Black"; }

// Shrinks the text if it would be wider than the window.
void drawCenteredText(const char* text, float y, float size, ::Color color, Weight weight = Weight::Regular) {
    const auto screenW = static_cast<float>(view::width());
    const float natural = text::width(text, size, weight);
    if (natural > screenW - 24) {
        size *= (screenW - 24) / natural;
    }
    text::draw(text, (screenW - text::width(text, size, weight)) / 2, y, size, color, weight);
}

void drawCenteredText(const char* text, int y, int size, ::Color color, Weight weight = Weight::Regular) {
    drawCenteredText(text, static_cast<float>(y), static_cast<float>(size), color, weight);
}

float centeredX(float width) { return (static_cast<float>(view::width()) - width) / 2; }

// Set by a hovered button; frame() turns it into the hand cursor.
bool pointerWanted = false;
// While a card is open over the title screen, the title's buttons are only drawn.
bool buttonsBlocked = false;

enum class ButtonStyle {
    Primary,  // gold: the main action of a screen
    Outline,  // the other actions
};

// Immediate-mode button: drawn every frame, true on the frame it is clicked.
// A disabled gold button is drawn as an outline.
bool button(Rectangle area, const char* label, bool enabled = true, float size = 19,
            ButtonStyle style = ButtonStyle::Outline) {
    const bool hover = enabled && !buttonsBlocked && CheckCollisionPointRec(GetMousePosition(), area);
    pointerWanted = pointerWanted || hover;
    ::Color ink = kText;
    switch (enabled ? style : ButtonStyle::Outline) {
        case ButtonStyle::Primary:
            DrawRectangleRounded(Rectangle{area.x, area.y + 3, area.width, area.height}, 0.3f, 8, Fade(BLACK, 0.25f));
            DrawRectangleRounded(area, 0.3f, 8, hover ? kGoldHover : kGold);
            ink = kGoldText;
            break;
        case ButtonStyle::Outline:
            if (hover) {
                DrawRectangleRounded(area, 0.3f, 8, Fade(kText, 0.08f));
            }
            DrawRectangleRoundedLinesEx(area, 0.3f, 8, 1.5f,
                                        Fade(kText, !enabled ? 0.15f : hover ? 0.8f : 0.4f));
            ink = enabled ? kText : Fade(kText, 0.35f);
            break;
    }
    text::draw(label, area.x + (area.width - text::width(label, size, Weight::Bold)) / 2,
               area.y + (area.height - size) / 2 - 1, size, ink, Weight::Bold);
    return hover && IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
}

// A centered card over a dimmed screen; returns its area.
Rectangle drawCard(float width, float height) {
    width = std::min(width, static_cast<float>(view::width()) - 20);
    const Rectangle card{centeredX(width), (static_cast<float>(view::height()) - height) / 2, width, height};
    DrawRectangle(0, 0, view::width(), view::height(), Fade(BLACK, 0.55f));
    DrawRectangleRounded(Rectangle{card.x, card.y + 8, card.width, card.height}, 0.08f, 8, Fade(BLACK, 0.35f));
    DrawRectangleRounded(card, 0.08f, 8, kPanel);
    DrawRectangleRoundedLinesEx(card, 0.08f, 8, 1.5f, Fade(kGold, 0.6f));
    // A thin gold line across the top, like the title's eyebrow.
    DrawRectangleRec(Rectangle{card.x + card.width / 2 - 28, card.y + 14, 56, 2}, kGold);
    return card;
}

// The backdrop of every screen: dark walnut, a faint pattern of board squares,
// and a warm glow behind the board.
void drawBackground(Vector2 glow, float glowRadius) {
    const int w = view::width();
    const int h = view::height();
    DrawRectangleGradientV(0, 0, w, h, kBackTop, kBackBottom);
    constexpr int kSquare = 84;
    for (int y = 0; y < h; y += kSquare) {
        for (int x = (y / kSquare) % 2 == 0 ? 0 : kSquare; x < w; x += 2 * kSquare) {
            DrawRectangle(x, y, kSquare, kSquare, Fade(kGold, 0.025f));
        }
    }
    DrawCircleGradient(glow, glowRadius, Fade(kGold, 0.16f), Fade(kGold, 0.0f));
}

// Two buttons side by side at the bottom of a card.
std::pair<Rectangle, Rectangle> buttonRow(const Rectangle& card) {
    const float width = std::min(180.0f, (card.width - 60) / 2);
    const float y = card.y + card.height - 64;
    const float middle = card.x + card.width / 2;
    return {Rectangle{middle - width - 10, y, width, 44}, Rectangle{middle + 10, y, width, 44}};
}

}  // namespace

Game::Game(const std::string& assetsDir)
    : fonts_(assetsDir + "fonts/"), sprites_(assetsDir + "pieces"), sounds_(assetsDir + "sounds/") {
    // A shared link (?room=K7QF) goes straight to that room.
    if (const std::string code = web::roomInAddress(); web::isRoomCode(code)) {
        startOnline(code, false);
    } else if (!code.empty()) {
        web::showRoomInAddress("");  // not a code we could have made: drop it
    }
}

Game::~Game() = default;

void Game::startLocal() {
    backToTitle();
    match_ = std::make_unique<LocalMatch>();
    screen_ = Screen::Match;
}

void Game::startOnline(std::string code, bool create) {
    backToTitle();
    auto online = std::make_unique<OnlineMatch>(code, create);
    online_ = online.get();
    match_ = std::move(online);
    screen_ = Screen::Match;
    web::showRoomInAddress(code);
}

void Game::backToTitle() {
    match_.reset();
    online_ = nullptr;
    screen_ = Screen::Title;
    selected_.reset();
    clocks_.clear();
    gameSeen_ = 0;
    capturesSeen_ = 0;
    outcomeSeen_ = false;
    web::showRoomInAddress("");
}

void Game::frame() {
    if (match_) {
        match_->update(std::min(static_cast<double>(GetFrameTime()) * 1000.0, kMaxFrameMs));
    }
    if (IsKeyPressed(KEY_M)) {
        sounds_.toggleMute();
    }
    GameSnapshot snapshot = match_ ? match_->snapshot() : startingPosition();
    if (snapshot.pieces.empty()) {
        snapshot = startingPosition();  // an online room before its game starts
    }
    if (match_) {
        reactToMatch(snapshot);
    }
    const bool flipped = match_ && match_->player() == kfchess::Color::Black;
    const BoardLayout layout = BoardLayout::fit(view::width(), view::height(), 8, 8, flipped);

    BeginDrawing();
    ClearBackground(kBackBottom);
    // Everything below is in logical pixels; the camera maps them to the canvas.
    BeginMode2D(Camera2D{Vector2{0, 0}, Vector2{0, 0}, 0, view::pixelScale});
    // Normal blending for color, but alpha only adds up: in the browser a
    // see-through canvas would let the white page show through the dimming.
    rlSetBlendFactorsSeparate(RL_SRC_ALPHA, RL_ONE_MINUS_SRC_ALPHA, RL_ONE, RL_ONE, RL_FUNC_ADD, RL_FUNC_ADD);
    BeginBlendMode(BLEND_CUSTOM_SEPARATE);
    pointerWanted = false;
    if (screen_ == Screen::Title || screen_ == Screen::JoinRoom) {
        demo_.update(std::min(static_cast<double>(GetFrameTime()) * 1000.0, kMaxFrameMs));
        buttonsBlocked = screen_ != Screen::Title;
        drawMenu();
        buttonsBlocked = false;
    } else {
        const float side = layout.size();
        drawBackground(Vector2{layout.x + side / 2, layout.y + side / 2}, side * 0.95f);
        drawBoard(layout, snapshot);
        drawPieces(layout, snapshot);
        drawPanels(layout);
    }

    // The overlays read their own clicks, so the board only gets input when none is up.
    if (screen_ == Screen::Title) {
        // drawn by drawMenu(), with its buttons
    } else if (screen_ == Screen::JoinRoom) {
        drawJoinRoom();
    } else if (online_ && (online_->status() == OnlineMatch::Status::Connecting ||
                           online_->status() == OnlineMatch::Status::Waiting)) {
        drawWaiting();
    } else if (online_ && online_->status() == OnlineMatch::Status::RoomTaken) {
        startOnline(web::newRoomCode(), true);  // the random code was in use: quietly pick another
    } else if (online_ && online_->status() == OnlineMatch::Status::RoomFull) {
        drawProblem(TextFormat("Room %s is full", online_->roomCode().c_str()),
                    "Two players are already in it.", nullptr, false);
    } else if (online_ && online_->status() == OnlineMatch::Status::NoSuchRoom) {
        drawProblem(TextFormat("No room %s", online_->roomCode().c_str()),
                    "The code is wrong, or that game has ended.", "Create it", true);
    } else if (online_ && online_->status() == OnlineMatch::Status::RoomClosed) {
        drawProblem("The game is over", "Both players left the room.", nullptr, false);
    } else if (online_ && online_->status() == OnlineMatch::Status::Disconnected) {
        drawProblem("Connection lost", "Couldn't reach the game server.", "Try again", false);
    } else if (match_ && match_->outcome()) {
        drawGameOver(snapshot);
    } else if (match_) {
        handleBoardInput(layout, snapshot);
        drawStatusLine(layout);
    }

    if (sounds_.muted()) {
        text::draw("Muted (M)", 12, static_cast<float>(view::height()) - 28, 16, kMuted, Weight::Bold);
    }
    if (pointerWanted != pointerShown_) {
        SetMouseCursor(pointerWanted ? MOUSE_CURSOR_POINTING_HAND : MOUSE_CURSOR_DEFAULT);
        pointerShown_ = pointerWanted;
    }
    EndBlendMode();
    EndMode2D();
    EndDrawing();
}

void Game::reactToMatch(const GameSnapshot&) {
    if (match_->gameNumber() != gameSeen_) {
        gameSeen_ = match_->gameNumber();
        capturesSeen_ = 0;
        outcomeSeen_ = false;
        selected_.reset();
        clocks_.clear();
        sounds_.play(Cue::GameStart);
    }
    const kfchess::GameLog& log = match_->log();
    const std::size_t captures = log.captured(kfchess::Color::White).size() + log.captured(kfchess::Color::Black).size();
    if (captures > capturesSeen_) {
        sounds_.play(Cue::Capture);
    }
    capturesSeen_ = captures;
    if (match_->outcome() && !outcomeSeen_) {
        outcomeSeen_ = true;
        selected_.reset();
        sounds_.play(Cue::GameOver);
    }
}

bool Game::controls(kfchess::Color color) const {
    const auto player = match_->player();
    return !player || *player == color;
}

void Game::handleBoardInput(const BoardLayout& layout, const GameSnapshot& snapshot) {
    if (!match_->acceptsMoves()) {
        return;
    }
    const auto square = layout.squareAt(GetMousePosition());
    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
        if (square) {
            clickSquare(*square, snapshot);
        } else {
            selected_.reset();
        }
    }
    if (IsMouseButtonPressed(MOUSE_BUTTON_RIGHT) && square) {
        if (const PieceSnapshot* piece = pieceOn(snapshot, *square); piece && controls(piece->color)) {
            match_->jump(*square);
        }
    }
    if (IsKeyPressed(KEY_ESCAPE)) {
        selected_.reset();
    }
}

// First click picks one of your pieces, the second one sends it; clicking
// another of your pieces picks that one instead.
void Game::clickSquare(Position square, const GameSnapshot& snapshot) {
    const PieceSnapshot* piece = pieceOn(snapshot, square);
    const bool mine = piece != nullptr && controls(piece->color);
    if (!selected_) {
        if (mine) selected_ = square;
        return;
    }
    const PieceSnapshot* chosen = pieceOn(snapshot, *selected_);
    if (square == *selected_) {
        selected_.reset();
    } else if (mine && chosen != nullptr && chosen->color == piece->color) {
        selected_ = square;
    } else {
        match_->move(*selected_, square);
        selected_.reset();
    }
}

void Game::drawBoard(const BoardLayout& layout, const GameSnapshot& snapshot) const {
    const float frame = std::clamp(layout.cell * 0.4f, 14.0f, 24.0f);
    const float width = layout.cell * static_cast<float>(layout.columns);
    const float height = layout.cell * static_cast<float>(layout.rows);
    const Rectangle outer{layout.x - frame, layout.y - frame, width + 2 * frame, height + 2 * frame};

    DrawRectangleRounded(Rectangle{outer.x, outer.y + 6, outer.width, outer.height}, 0.04f, 8, Fade(BLACK, 0.35f));
    DrawRectangleRoundedLinesEx(Rectangle{outer.x - 6, outer.y - 6, outer.width + 12, outer.height + 12}, 0.04f, 8,
                                1.5f, Fade(kGold, 0.45f));
    DrawRectangleRounded(outer, 0.04f, 8, kFrame);
    DrawRectangleRoundedLinesEx(outer, 0.04f, 8, 1.5f, kFrameHighlight);

    for (int row = 0; row < layout.rows; ++row) {
        for (int column = 0; column < layout.columns; ++column) {
            DrawRectangleRec(layout.squareRect(Position{row, column}),
                             (row + column) % 2 == 0 ? kLightSquare : kDarkSquare);
        }
    }

    // Coordinates in the frame: letters for columns, numbers for rows (row 0 is "1").
    const float fontSize = std::clamp(layout.cell / 5.0f, 10.0f, 16.0f);
    const float half = frame / 2;
    const auto textY = [&](float centerY) { return centerY - fontSize / 2 - 1; };
    for (int column = 0; column < layout.columns; ++column) {
        const char letter[2] = {static_cast<char>('a' + column), '\0'};
        const Rectangle square = layout.squareRect(Position{0, column});
        const float x = square.x + layout.cell / 2 - text::width(letter, fontSize, Weight::Bold) / 2;
        text::draw(letter, x, textY(layout.y - half), fontSize, kCoordinateText, Weight::Bold);
        text::draw(letter, x, textY(layout.y + height + half), fontSize, kCoordinateText, Weight::Bold);
    }
    for (int row = 0; row < layout.rows; ++row) {
        const char* number = TextFormat("%d", row + 1);
        const Rectangle square = layout.squareRect(Position{row, 0});
        const float y = textY(square.y + layout.cell / 2);
        const float w = text::width(number, fontSize, Weight::Bold);
        text::draw(number, layout.x - half - w / 2, y, fontSize, kCoordinateText, Weight::Bold);
        text::draw(number, layout.x + width + half - w / 2, y, fontSize, kCoordinateText, Weight::Bold);
    }

    // Tint squares of pieces that are jumping or resting, and the selected one.
    for (const PieceSnapshot& piece : snapshot.pieces) {
        const ::Color tint = restColor(piece.state);
        if (tint.a > 0) {
            DrawRectangleRec(layout.squareRect(piece.square), tint);
        }
    }
    if (selected_) {
        const Rectangle rect = layout.squareRect(*selected_);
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

void Game::drawPanels(const BoardLayout& layout) const {
    static const kfchess::GameLog kEmpty;
    const kfchess::GameLog& log = match_ ? match_->log() : kEmpty;
    const auto outcome = match_ ? match_->outcome() : std::nullopt;
    auto isWinner = [&](kfchess::Color color) { return outcome && outcome->winner == color; };
    // Your own side: on the left, or at the bottom in compact mode.
    const kfchess::Color mine = match_ && match_->player() ? *match_->player() : kfchess::Color::White;
    const kfchess::Color theirs = kfchess::opposite(mine);

    const float frame = std::clamp(layout.cell * 0.4f, 14.0f, 24.0f);
    if (layout.compact) {
        const float width = layout.size() + 2 * frame;
        const float x = layout.x - frame;
        const float gap = BoardLayout::kStripGap;
        const float strip = BoardLayout::kStripHeight;
        const float boardBottom = layout.y + layout.cell * static_cast<float>(layout.rows) + frame;
        drawPlayerStrip(Rectangle{x, layout.y - frame - gap - strip, width, strip}, theirs, log, sprites_,
                        isWinner(theirs));
        drawPlayerStrip(Rectangle{x, boardBottom + gap, width, strip}, mine, log, sprites_, isWinner(mine));
        return;
    }

    // Same proportions as the Java BoardLayoutCalculator.
    const float panelWidth = std::min(280.0f, static_cast<float>(view::width()) * 0.18f);
    const float top = layout.y - frame;
    const float height = layout.cell * static_cast<float>(layout.rows) + 2 * frame;
    const float gap = (layout.x - frame - panelWidth) / 2;
    const float rightX = layout.x + layout.size() + frame + gap;
    const kfchess::Color left = mine;
    const kfchess::Color right = theirs;
    drawPlayerPanel(Rectangle{gap, top, panelWidth, height}, left, log, sprites_, isWinner(left));
    drawPlayerPanel(Rectangle{rightX, top, panelWidth, height}, right, log, sprites_, isWinner(right));
}

void Game::drawStatusLine(const BoardLayout& layout) const {
    if (online_ == nullptr || (!online_->player() && !online_->watching())) {
        return;
    }
    const float frame = std::clamp(layout.cell * 0.4f, 14.0f, 24.0f);
    float top = layout.y - frame;
    if (layout.compact) {
        top -= BoardLayout::kStripGap + BoardLayout::kStripHeight;
    }
    const int y = static_cast<int>(top) - 28;
    if (const auto seconds = online_->opponentAwaySeconds()) {
        drawCenteredText(TextFormat("Opponent disconnected: %d s to come back", *seconds), y, 20,
                         kWarning);
    } else if (online_->watching()) {
        drawCenteredText(TextFormat("Watching   |   Room %s", online_->roomCode().c_str()), y, 20, kMuted);
    } else {
        drawCenteredText(TextFormat("You play %s   |   Room %s", colorName(*online_->player()),
                                    online_->roomCode().c_str()),
                         y, 20, kMuted);
    }
}

// The title screen: a live demo board beside (or above, when narrow) the
// name, a line about the game, the buttons and the three rules. Designed
// at full size and scaled by f to fit the window.
void Game::drawMenu() {
    const auto screenW = static_cast<float>(view::width());
    const auto screenH = static_cast<float>(view::height());
    const bool wide = screenW >= 860 && screenW > screenH * 1.2f;

    constexpr float kBlockW = 420;   // the text and buttons
    constexpr float kBlockH = 434;
    constexpr float kWideBoard = 520;  // the demo board with its frame
    constexpr float kWideGap = 90;
    constexpr float kNarrowBoard = 340;
    constexpr float kNarrowGap = 30;

    float f = 1;
    Rectangle board{};  // the demo board's outer square, frame included
    Vector2 block{};    // top-left of the text and buttons
    if (wide) {
        const float totalW = kBlockW + kWideGap + kWideBoard;
        f = std::min({1.0f, (screenW - 80) / totalW, (screenH - 80) / kWideBoard});
        const float left = (screenW - totalW * f) / 2;
        block = {left, (screenH - kBlockH * f) / 2};
        board = {left + (kBlockW + kWideGap) * f, (screenH - kWideBoard * f) / 2, kWideBoard * f, kWideBoard * f};
    } else {
        const float totalH = kNarrowBoard + kNarrowGap + kBlockH;
        f = std::min({1.0f, (screenW - 32) / kBlockW, (screenH - 40) / totalH});
        const float top = (screenH - totalH * f) / 2;
        board = {(screenW - kNarrowBoard * f) / 2, top, kNarrowBoard * f, kNarrowBoard * f};
        block = {(screenW - kBlockW * f) / 2, top + (kNarrowBoard + kNarrowGap) * f};
    }

    drawBackground(Vector2{board.x + board.width / 2, board.y + board.height / 2}, board.width * 0.95f);

    // The demo board: squares fill the frame, the frame is 4% of the side.
    const float frame = std::clamp(board.width * 0.045f, 12.0f, 24.0f);
    const float cell = std::floor((board.width - 2 * frame) / 8);
    const BoardLayout layout{.x = board.x + frame, .y = board.y + frame, .cell = cell};
    const GameSnapshot demo = demo_.snapshot();
    drawBoard(layout, demo);
    drawPieces(layout, demo);
    // "Live" tag: these pieces really are playing, both sides at once.
    const float tagSize = 12 * f;
    const float pulse = 0.55f + 0.45f * static_cast<float>(std::sin(GetTime() * 4.0));
    DrawCircleV(Vector2{board.x + 4 * f, board.y - 20 * f}, 4 * f, Fade(::Color{232, 80, 64, 255}, pulse));
    text::draw("LIVE  -  BOTH SIDES MOVE AT ONCE", board.x + 14 * f, board.y - 20 * f - tagSize / 2 - 1, tagSize,
               kMuted, Weight::Bold, 1.5f * f);

    // Text and buttons, left-aligned beside the board or centered under it.
    const float blockW = kBlockW * f;
    const auto startX = [&](float width) { return wide ? block.x : block.x + (blockW - width) / 2; };
    float y = block.y;

    const char* eyebrow = "REAL-TIME CHESS";
    const float eyebrowSize = 14 * f;
    text::draw(eyebrow, startX(text::width(eyebrow, eyebrowSize, Weight::Bold, 3 * f)), y, eyebrowSize, kGold,
               Weight::Bold, 3 * f);
    y += 28 * f;
    const float titleSize = 76 * f;
    text::draw("KF Chess", startX(text::width("KF Chess", titleSize, Weight::Bold, -1 * f)), y, titleSize, kText,
               Weight::Bold, -1 * f);
    y += 88 * f;
    const float taglineSize = 19 * f;
    for (const char* line : {"No turns. Every piece can move at any moment,", "so strike first, and jump to dodge."}) {
        text::draw(line, startX(text::width(line, taglineSize)), y, taglineSize, kMuted);
        y += 28 * f;
    }
    y += 30 * f;

    const bool online = web::onlineAvailable();
    if (button(Rectangle{block.x, y, blockW, 56 * f}, "Play on this computer", true, 20 * f, ButtonStyle::Primary) ||
        (screen_ == Screen::Title && IsKeyPressed(KEY_ENTER))) {
        startLocal();
        return;
    }
    y += 68 * f;
    const float half = (blockW - 12 * f) / 2;
    if (button(Rectangle{block.x, y, half, 52 * f}, "Create a room", online, 18 * f, ButtonStyle::Outline)) {
        startOnline(web::newRoomCode(), true);
        return;
    }
    if (button(Rectangle{block.x + half + 12 * f, y, half, 52 * f}, "Join a room", online, 18 * f,
               ButtonStyle::Outline)) {
        typedCode_.clear();
        screen_ = Screen::JoinRoom;
        return;
    }
    y += 86 * f;

    static constexpr std::pair<const char*, const char*> kRules[] = {
        {"LEFT CLICK", "a piece, then a square: move"},
        {"RIGHT CLICK", "a piece: jump over an attack"},
        {"WIN", "capture the enemy king"},
    };
    const float keyW = 118 * f;
    const float ruleW = keyW + 250 * f;
    const float ruleX = wide ? block.x : block.x + (blockW - ruleW) / 2;
    for (const auto& [key, rule] : kRules) {
        text::draw(key, ruleX, y + 2 * f, 12 * f, kGold, Weight::Bold, 1.5f * f);
        text::draw(rule, ruleX + keyW, y, 16 * f, kText);
        y += 26 * f;
    }

    const char* footer = online ? "M: sound on/off" : "Online play is in the browser version   |   M: sound on/off";
    const float footerSize = 13 * f;
    text::draw(footer, (screenW - text::width(footer, footerSize)) / 2, screenH - 28 * f, footerSize,
               Fade(kMuted, 0.7f));
}

void Game::drawJoinRoom() {
    for (int key = GetCharPressed(); key != 0; key = GetCharPressed()) {
        const auto c = static_cast<char>(std::toupper(key));
        if (key < 128 && web::isRoomCodeChar(c) && typedCode_.size() < 4) {
            typedCode_ += c;
        }
    }
    if (IsKeyPressed(KEY_BACKSPACE) && !typedCode_.empty()) {
        typedCode_.pop_back();
    }

    const Rectangle card = drawCard(440, 270);
    const int top = static_cast<int>(card.y);
    drawCenteredText("Join a room", top + 24, 34, kText, Weight::Bold);
    drawCenteredText("Type the code your opponent sent you", top + 74, 20, kMuted);

    const Rectangle box{centeredX(200), card.y + 108, 200, 60};
    DrawRectangleRounded(box, 0.2f, 8, Fade(BLACK, 0.3f));
    DrawRectangleRoundedLinesEx(box, 0.2f, 8, 1.5f, Fade(kGold, 0.7f));
    const bool caret = typedCode_.size() < 4 && std::fmod(GetTime(), 1.0) < 0.5;
    drawCenteredText(TextFormat("%s%s", typedCode_.c_str(), caret ? "_" : ""), box.y + 10, 38.0f, kText,
                     Weight::Bold);

    const auto [join, back] = buttonRow(card);
    const bool ready = typedCode_.size() == 4;
    if (button(join, "Join", ready, 19, ButtonStyle::Primary) || (ready && IsKeyPressed(KEY_ENTER))) {
        startOnline(typedCode_, false);
    } else if (button(back, "Back") || IsKeyPressed(KEY_ESCAPE)) {
        screen_ = Screen::Title;
    }
}

void Game::drawWaiting() {
    const Rectangle card = drawCard(560, 300);
    const int top = static_cast<int>(card.y);
    const std::string& code = online_->roomCode();
    drawCenteredText(TextFormat("Room %s", code.c_str()), top + 24, 38, kText, Weight::Bold);

    if (online_->status() == OnlineMatch::Status::Connecting) {
        drawCenteredText("Connecting...", top + 110, 22, kMuted);
    } else {
        const std::string link = web::roomLink(code);
        drawCenteredText("Send your opponent this link:", top + 80, 20, kMuted);
        drawCenteredText(link.c_str(), top + 110, 18, kGold, Weight::Bold);
        const auto pulse = static_cast<float>(0.6 + 0.4 * std::sin(GetTime() * 3.0));
        drawCenteredText("Waiting for your opponent...", top + 168, 22, Fade(kGold, pulse));

        const auto [copy, leave] = buttonRow(card);
        if (button(copy, GetTime() - copiedAt_ < 2 ? "Copied!" : "Copy link", true, 19, ButtonStyle::Primary)) {
            web::copyText(link);
            copiedAt_ = GetTime();
        }
        if (button(leave, "Leave") || IsKeyPressed(KEY_ESCAPE)) {
            backToTitle();
        }
        return;
    }
    if (button(Rectangle{centeredX(180), card.y + card.height - 64, 180, 44}, "Leave") ||
        IsKeyPressed(KEY_ESCAPE)) {
        backToTitle();
    }
}

void Game::drawGameOver(const GameSnapshot& snapshot) {
    const Outcome outcome = *match_->outcome();
    const auto player = match_->player();
    const char* title = !outcome.winner ? "Game over"
                        : player        ? (*outcome.winner == *player ? "You win!" : "You lose")
                        : *outcome.winner == kfchess::Color::White ? "White wins!"
                                                                   : "Black wins!";

    const Rectangle card = drawCard(460, 270);
    const int top = static_cast<int>(card.y);
    const bool won = player && outcome.winner == *player;
    drawCenteredText(title, top + 24, 46, won ? kGold : kText, Weight::Bold);
    if (outcome.reason == "disconnect") {
        const char* why = !player ? (outcome.winner == kfchess::Color::White ? "Black left the game"
                                                                              : "White left the game")
                          : outcome.winner == *player ? "Your opponent left the game"
                                                      : "You were away too long";
        drawCenteredText(why, top + 84, 20, kMuted);
    }
    const kfchess::GameLog& log = match_->log();
    drawCenteredText(TextFormat("Score  White %d : %d Black", log.score(kfchess::Color::White),
                                log.score(kfchess::Color::Black)),
                     top + 112, 20, kMuted);
    drawCenteredText(TextFormat("Game time %s", kfchess::formatClock(snapshot.elapsedMs).c_str()), top + 140, 20,
                     kMuted);

    const auto [again, menu] = buttonRow(card);
    if (online_ != nullptr && online_->watching()) {
        if (button(Rectangle{centeredX(180), menu.y, 180, 44}, "Menu", true, 19, ButtonStyle::Primary) ||
            IsKeyPressed(KEY_ESCAPE)) {
            backToTitle();
        }
        return;
    }
    const char* againLabel = "New game";
    bool canAgain = true;
    if (online_ != nullptr) {
        if (online_->opponentLeftAfterGame()) {
            againLabel = "Opponent left";
            canAgain = false;
        } else if (online_->rematchRequested()) {
            againLabel = "Asked...";
            canAgain = false;
        } else {
            againLabel = online_->opponentWantsRematch() ? "Accept rematch" : "Rematch";
        }
    }
    if (button(again, againLabel, canAgain, 19, ButtonStyle::Primary) || (canAgain && IsKeyPressed(KEY_N))) {
        match_->playAgain();
    } else if (button(menu, "Menu") || IsKeyPressed(KEY_ESCAPE)) {
        backToTitle();
    }
}

void Game::drawProblem(const char* title, const char* detail, const char* retryLabel, bool retryCreates) {
    const Rectangle card = drawCard(460, 220);
    const int top = static_cast<int>(card.y);
    // Smaller text on a narrow card, so each line fits.
    auto fit = [&card](const char* text, int size) {
        while (size > 12 && text::width(text, static_cast<float>(size)) > card.width - 24) {
            --size;
        }
        return size;
    };
    drawCenteredText(title, top + 28, fit(title, 34), kText, Weight::Bold);
    drawCenteredText(detail, top + 84, fit(detail, 20), kMuted);

    const auto [retry, menu] = buttonRow(card);
    if (retryLabel != nullptr && button(retry, retryLabel, true, 19, ButtonStyle::Primary)) {
        startOnline(online_->roomCode(), retryCreates);
    } else if ((retryLabel != nullptr ? button(menu, "Menu")
                                      : button(Rectangle{centeredX(180), menu.y, 180, 44}, "Menu", true, 19,
                                               ButtonStyle::Primary)) ||
               IsKeyPressed(KEY_ESCAPE)) {
        backToTitle();
    }
}

}  // namespace kfgame

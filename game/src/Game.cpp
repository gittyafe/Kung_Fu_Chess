#include "Game.h"

#include "LocalMatch.h"
#include "OnlineMatch.h"
#include "PlayerPanel.h"
#include "Theme.h"
#include "Web.h"

#include "kfchess/engine/GameEngine.h"
#include "kfchess/io/BoardLoader.h"
#include "kfchess/io/StandardBoard.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <numbers>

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

void drawCenteredText(const char* text, int y, int size, ::Color color) {
    DrawText(text, (GetScreenWidth() - MeasureText(text, size)) / 2, y, size, color);
}

float centeredX(float width) { return (static_cast<float>(GetScreenWidth()) - width) / 2; }

// Immediate-mode button: drawn every frame, true on the frame it is clicked.
bool button(Rectangle area, const char* label, bool enabled = true) {
    const bool hover = enabled && CheckCollisionPointRec(GetMousePosition(), area);
    DrawRectangleRounded(area, 0.3f, 8, !enabled ? kDivider : hover ? kFrameHighlight : kFrame);
    const int size = 20;
    DrawText(label, static_cast<int>(area.x + (area.width - static_cast<float>(MeasureText(label, size))) / 2),
             static_cast<int>(area.y + (area.height - static_cast<float>(size)) / 2), size,
             enabled ? kHeaderText : kTimeText);
    return hover && IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
}

// A centered card over a dimmed board; returns its area.
Rectangle drawCard(float width, float height) {
    width = std::min(width, static_cast<float>(GetScreenWidth()) - 20);
    const Rectangle card{centeredX(width), (static_cast<float>(GetScreenHeight()) - height) / 2, width, height};
    DrawRectangle(0, 0, GetScreenWidth(), GetScreenHeight(), Fade(BLACK, 0.35f));
    DrawRectangleRounded(card, 0.08f, 8, kCard);
    DrawRectangleRoundedLinesEx(card, 0.08f, 8, 3, kGold);
    return card;
}

// Two buttons side by side at the bottom of a card.
std::pair<Rectangle, Rectangle> buttonRow(const Rectangle& card) {
    const float width = std::min(180.0f, (card.width - 60) / 2);
    const float y = card.y + card.height - 64;
    const float middle = card.x + card.width / 2;
    return {Rectangle{middle - width - 10, y, width, 44}, Rectangle{middle + 10, y, width, 44}};
}

}  // namespace

Game::Game(const std::string& assetsDir) : sprites_(assetsDir + "pieces"), sounds_(assetsDir + "sounds/") {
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
    const BoardLayout layout = BoardLayout::fit(GetScreenWidth(), GetScreenHeight(), 8, 8, flipped);

    BeginDrawing();
    ClearBackground(kBackground);
    drawBoard(layout, snapshot);
    drawPieces(layout, snapshot);
    drawPanels(layout);

    // The overlays read their own clicks, so the board only gets input when none is up.
    if (screen_ == Screen::Title) {
        drawTitle();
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
        DrawText("Muted (M)", 12, GetScreenHeight() - 26, 20, kLabel);
    }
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
    const auto textY = [&](float centerY) { return static_cast<int>(centerY - static_cast<float>(fontSize) / 2); };
    for (int column = 0; column < layout.columns; ++column) {
        const char letter[2] = {static_cast<char>('a' + column), '\0'};
        const Rectangle square = layout.squareRect(Position{0, column});
        const auto x = static_cast<int>(square.x + layout.cell / 2 - static_cast<float>(MeasureText(letter, fontSize)) / 2);
        DrawText(letter, x, textY(layout.y - half), fontSize, kCoordinateText);
        DrawText(letter, x, textY(layout.y + height + half), fontSize, kCoordinateText);
    }
    for (int row = 0; row < layout.rows; ++row) {
        const char* number = TextFormat("%d", row + 1);
        const Rectangle square = layout.squareRect(Position{row, 0});
        const int y = textY(square.y + layout.cell / 2);
        const float w = static_cast<float>(MeasureText(number, fontSize));
        DrawText(number, static_cast<int>(layout.x - half - w / 2), y, fontSize, kCoordinateText);
        DrawText(number, static_cast<int>(layout.x + width + half - w / 2), y, fontSize, kCoordinateText);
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
    const float panelWidth = std::min(280.0f, static_cast<float>(GetScreenWidth()) * 0.18f);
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
                         ::Color{180, 50, 40, 255});
    } else if (online_->watching()) {
        drawCenteredText(TextFormat("Watching   |   Room %s", online_->roomCode().c_str()), y, 20, kLabel);
    } else {
        drawCenteredText(TextFormat("You play %s   |   Room %s", colorName(*online_->player()),
                                    online_->roomCode().c_str()),
                         y, 20, kLabel);
    }
}

void Game::drawTitle() {
    const int height = GetScreenHeight();
    DrawRectangle(0, 0, GetScreenWidth(), height, Fade(kBackground, 0.88f));

    // Shrink the text when the window is narrower than the longest line.
    const char* longest = "Real-time chess: no turns, every piece can move at any moment.";
    const float fit = std::min(1.0f, static_cast<float>(GetScreenWidth() - 40) /
                                         static_cast<float>(MeasureText(longest, 20)));
    auto size = [fit](int base) { return std::max(10, static_cast<int>(static_cast<float>(base) * fit)); };
    auto step = [fit](int base) { return static_cast<int>(static_cast<float>(base) * fit); };

    int y = height / 2 - step(230);
    drawCenteredText("KF Chess", y, size(60), kFrame);
    y += step(76);
    drawCenteredText(longest, y, size(20), kLabel);
    y += step(44);
    drawCenteredText("Left click a piece, then a square: move", y, size(20), kMoveText);
    y += step(30);
    drawCenteredText("Right click a piece: jump (dodges an attack)", y, size(20), kMoveText);
    y += step(30);
    drawCenteredText("After moving or jumping, a piece rests before it can act again", y, size(20), kMoveText);
    y += step(30);
    drawCenteredText("Capture the enemy king to win.   M: mute", y, size(20), kMoveText);
    y += step(50);

    const float width = std::min(320.0f, static_cast<float>(GetScreenWidth()) - 40);
    const bool online = web::onlineAvailable();
    if (button(Rectangle{centeredX(width), static_cast<float>(y), width, 44}, "Play on this computer") ||
        IsKeyPressed(KEY_ENTER)) {
        startLocal();
        return;
    }
    y += 56;
    if (button(Rectangle{centeredX(width), static_cast<float>(y), width, 44}, "Create an online room", online)) {
        startOnline(web::newRoomCode(), true);
        return;
    }
    y += 56;
    if (button(Rectangle{centeredX(width), static_cast<float>(y), width, 44}, "Join a room", online)) {
        typedCode_.clear();
        screen_ = Screen::JoinRoom;
        return;
    }
    if (!online) {
        drawCenteredText("Online play is in the browser version", y + 56, 18, kTimeText);
    }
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
    drawCenteredText("Join a room", top + 24, 36, kFrame);
    drawCenteredText("Type the code your opponent sent you", top + 74, 20, kLabel);

    const Rectangle box{centeredX(200), card.y + 108, 200, 60};
    DrawRectangleRounded(box, 0.2f, 8, kRowStripe);
    DrawRectangleRoundedLinesEx(box, 0.2f, 8, 2, kCardBorder);
    const bool caret = typedCode_.size() < 4 && std::fmod(GetTime(), 1.0) < 0.5;
    drawCenteredText(TextFormat("%s%s", typedCode_.c_str(), caret ? "_" : ""), static_cast<int>(box.y) + 12, 40,
                     kMoveText);

    const auto [join, back] = buttonRow(card);
    const bool ready = typedCode_.size() == 4;
    if (button(join, "Join", ready) || (ready && IsKeyPressed(KEY_ENTER))) {
        startOnline(typedCode_, false);
    } else if (button(back, "Back") || IsKeyPressed(KEY_ESCAPE)) {
        screen_ = Screen::Title;
    }
}

void Game::drawWaiting() {
    const Rectangle card = drawCard(560, 300);
    const int top = static_cast<int>(card.y);
    const std::string& code = online_->roomCode();
    drawCenteredText(TextFormat("Room %s", code.c_str()), top + 24, 40, kFrame);

    if (online_->status() == OnlineMatch::Status::Connecting) {
        drawCenteredText("Connecting...", top + 110, 22, kLabel);
    } else {
        const std::string link = web::roomLink(code);
        drawCenteredText("Send your opponent this link:", top + 80, 20, kLabel);
        drawCenteredText(link.c_str(), top + 110, 18, kMoveText);
        const auto pulse = static_cast<float>(0.6 + 0.4 * std::sin(GetTime() * 3.0));
        drawCenteredText("Waiting for your opponent...", top + 168, 22, Fade(kFrame, pulse));

        const auto [copy, leave] = buttonRow(card);
        if (button(copy, GetTime() - copiedAt_ < 2 ? "Copied!" : "Copy link")) {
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
    drawCenteredText(title, top + 24, 50, kFrame);
    if (outcome.reason == "disconnect") {
        const char* why = !player ? (outcome.winner == kfchess::Color::White ? "Black left the game"
                                                                              : "White left the game")
                          : outcome.winner == *player ? "Your opponent left the game"
                                                      : "You were away too long";
        drawCenteredText(why, top + 84, 20, kLabel);
    }
    const kfchess::GameLog& log = match_->log();
    drawCenteredText(TextFormat("Score  White %d : %d Black", log.score(kfchess::Color::White),
                                log.score(kfchess::Color::Black)),
                     top + 112, 20, kLabel);
    drawCenteredText(TextFormat("Game time %s", kfchess::formatClock(snapshot.elapsedMs).c_str()), top + 140, 20,
                     kLabel);

    const auto [again, menu] = buttonRow(card);
    if (online_ != nullptr && online_->watching()) {
        if (button(Rectangle{centeredX(180), menu.y, 180, 44}, "Menu") || IsKeyPressed(KEY_ESCAPE)) {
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
    if (button(again, againLabel, canAgain) || (canAgain && IsKeyPressed(KEY_N))) {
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
        while (size > 12 && static_cast<float>(MeasureText(text, size)) > card.width - 24) {
            --size;
        }
        return size;
    };
    drawCenteredText(title, top + 28, fit(title, 36), kFrame);
    drawCenteredText(detail, top + 84, fit(detail, 20), kLabel);

    const auto [retry, menu] = buttonRow(card);
    if (retryLabel != nullptr && button(retry, retryLabel)) {
        startOnline(online_->roomCode(), retryCreates);
    } else if (button(retryLabel != nullptr ? menu : Rectangle{centeredX(180), menu.y, 180, 44}, "Menu") ||
               IsKeyPressed(KEY_ESCAPE)) {
        backToTitle();
    }
}

}  // namespace kfgame

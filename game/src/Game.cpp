#include "Game.h"

#include "LocalMatch.h"
#include "OnlineMatch.h"
#include "PlayerPanel.h"
#include "Theme.h"
#include "View.h"
#include "Web.h"

#include "kfchess/engine/GameEngine.h"
#include "kfchess/io/StandardBoard.h"

#include <raylib.h>
#include <rlgl.h>

#include <algorithm>
#include <cmath>
#include <utility>

namespace kfgame {

using kfchess::GameSnapshot;
using text::Weight;

namespace {

// A frame longer than this (a hidden browser tab, a debugger stop) is cut
// short, so pieces don't teleport to the end of their moves.
constexpr double kMaxFrameMs = 250.0;

void beginCanvas() {
    BeginDrawing();
    ClearBackground(theme::kBackBottom);
    // Everything is drawn in logical pixels; the camera maps them to the canvas.
    BeginMode2D(Camera2D{Vector2{0, 0}, Vector2{0, 0}, 0, view::pixelScale});
    // Normal blending for color, but alpha only adds up: in the browser a
    // see-through canvas would let the white page show through the dimming.
    rlSetBlendFactorsSeparate(RL_SRC_ALPHA, RL_ONE_MINUS_SRC_ALPHA, RL_ONE, RL_ONE, RL_FUNC_ADD, RL_FUNC_ADD);
    BeginBlendMode(BLEND_CUSTOM_SEPARATE);
}

void endCanvas() {
    EndBlendMode();
    EndMode2D();
    EndDrawing();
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
    selection_.clear();
    boardView_.reset();
    gameSeen_ = 0;
    capturesSeen_ = 0;
    outcomeSeen_ = false;
    web::showRoomInAddress("");
}

void Game::frame() {
    const double frameMs = std::min(static_cast<double>(GetFrameTime()) * 1000.0, kMaxFrameMs);
    if (match_) {
        match_->update(frameMs);
        reactToMatch();
    }
    if (IsKeyPressed(KEY_M)) {
        sounds_.toggleMute();
    }

    beginCanvas();
    ui_.beginFrame();
    if (match_) {
        const GameSnapshot snapshot = matchSnapshot();
        const bool flipped = match_->player() == kfchess::Color::Black;
        matchFrame(BoardLayout::fit(view::width(), view::height(), 8, 8, flipped), snapshot);
    } else {
        titleFrame(frameMs);
    }
    if (sounds_.muted()) {
        text::draw("Muted (M)", 12, static_cast<float>(view::height()) - 28, 16, theme::kMuted, Weight::Bold);
    }
    ui_.endFrame();
    endCanvas();
}

GameSnapshot Game::matchSnapshot() const {
    GameSnapshot snapshot = match_->snapshot();
    if (snapshot.pieces.empty()) {
        static const GameSnapshot kStart = kfchess::GameEngine(kfchess::standardBoard()).snapshot();
        return kStart;
    }
    return snapshot;
}

void Game::reactToMatch() {
    if (match_->gameNumber() != gameSeen_) {
        gameSeen_ = match_->gameNumber();
        capturesSeen_ = 0;
        outcomeSeen_ = false;
        selection_.clear();
        boardView_.reset();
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
        selection_.clear();
        sounds_.play(Cue::GameOver);
    }
}

void Game::titleFrame(double frameMs) {
    switch (title_.frame(ui_, boardView_, frameMs, screen_ == Screen::Title)) {
        case TitleScreen::Action::None:
            break;
        case TitleScreen::Action::PlayLocal:
            startLocal();
            break;
        case TitleScreen::Action::CreateRoom:
            startOnline(web::newRoomCode(), true);
            break;
        case TitleScreen::Action::JoinRoom:
            joinRoomCard_.open();
            screen_ = Screen::JoinRoom;
            break;
    }
    if (screen_ == Screen::JoinRoom) {
        joinRoomFrame();
    }
}

void Game::joinRoomFrame() {
    switch (joinRoomCard_.frame(ui_)) {
        case CardAction::None:
            break;
        case CardAction::Accept:
            startOnline(joinRoomCard_.code(), false);
            break;
        case CardAction::Leave:
            screen_ = Screen::Title;
            break;
    }
}

void Game::matchFrame(const BoardLayout& layout, const GameSnapshot& snapshot) {
    const Vector2 middle{layout.x + layout.width() / 2, layout.y + layout.height() / 2};
    drawBackground(middle, layout.width() * 0.95f);
    boardView_.draw(layout, snapshot, selection_.square());
    drawPlayers(layout, *match_, sprites_);

    // The cards read their own clicks, so the board only gets input when none is up.
    if (onlineCardFrame()) {
        return;
    }
    if (match_->outcome()) {
        gameOverFrame(snapshot.elapsedMs);
    } else {
        readBoardInput(layout, snapshot);
        drawStatusLine(layout);
    }
}

bool Game::onlineCardFrame() {
    if (online_ == nullptr) {
        return false;
    }
    using Status = OnlineMatch::Status;
    switch (online_->status()) {
        case Status::Playing:
        case Status::Over:
            return false;
        case Status::Connecting:
        case Status::Waiting:
            if (waitingCard_.frame(ui_, *online_) == CardAction::Leave) {
                backToTitle();
            }
            break;
        case Status::RoomTaken:
            startOnline(web::newRoomCode(), true);  // the random code was in use: quietly pick another
            break;
        case Status::RoomFull:
            problemFrame({.title = "Room " + online_->roomCode() + " is full",
                          .detail = "Two players are already in it."},
                         false);
            break;
        case Status::NoSuchRoom:
            problemFrame({.title = "No room " + online_->roomCode(),
                          .detail = "The code is wrong, or that game has ended.",
                          .retryLabel = "Create it"},
                         true);
            break;
        case Status::RoomClosed:
            problemFrame({.title = "The game is over", .detail = "Both players left the room."}, false);
            break;
        case Status::Disconnected:
            problemFrame({.title = "Connection lost",
                          .detail = "Couldn't reach the game server.",
                          .retryLabel = "Try again"},
                         false);
            break;
    }
    return true;
}

void Game::problemFrame(const Problem& problem, bool retryCreates) {
    switch (problemCard(ui_, problem)) {
        case CardAction::None:
            break;
        case CardAction::Accept:
            startOnline(online_->roomCode(), retryCreates);
            break;
        case CardAction::Leave:
            backToTitle();
            break;
    }
}

void Game::gameOverFrame(int elapsedMs) {
    switch (gameOverCard(ui_, *match_, online_, elapsedMs)) {
        case CardAction::None:
            break;
        case CardAction::Accept:
            match_->playAgain();
            break;
        case CardAction::Leave:
            backToTitle();
            break;
    }
}

void Game::readBoardInput(const BoardLayout& layout, const GameSnapshot& snapshot) {
    if (!match_->acceptsMoves()) {
        return;
    }
    const auto square = layout.squareAt(GetMousePosition());
    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
        if (square) {
            selection_.click(*square, snapshot, *match_);
        } else {
            selection_.clear();
        }
    }
    if (IsMouseButtonPressed(MOUSE_BUTTON_RIGHT) && square) {
        Selection::jump(*square, snapshot, *match_);
    }
    if (IsKeyPressed(KEY_ESCAPE)) {
        selection_.clear();
    }
}

void Game::drawStatusLine(const BoardLayout& layout) const {
    if (online_ == nullptr || (!online_->player() && !online_->watching())) {
        return;
    }
    float top = layout.outerRect().y;
    if (layout.compact) {
        top -= BoardLayout::kStripGap + BoardLayout::kStripHeight;
    }
    const float y = std::trunc(top) - 28;
    const char* room = online_->roomCode().c_str();
    if (const auto seconds = online_->opponentAwaySeconds()) {
        drawCenteredText(TextFormat("Opponent disconnected: %d s to come back", *seconds), y, 20, theme::kWarning);
    } else if (online_->watching()) {
        drawCenteredText(TextFormat("Watching   |   Room %s", room), y, 20, theme::kMuted);
    } else {
        drawCenteredText(TextFormat("You play %s   |   Room %s", colorName(*online_->player()), room), y, 20,
                         theme::kMuted);
    }
}

}  // namespace kfgame

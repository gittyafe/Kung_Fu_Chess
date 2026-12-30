#include "LocalMatch.h"

#include "kfchess/io/StandardBoard.h"

#include <cmath>

namespace kfgame {

void LocalMatch::newGame() {
    engine_ = std::make_unique<kfchess::GameEngine>(kfchess::standardBoard());
    bot_ = std::make_unique<kfchess::Bot>(kfchess::Color::Black);
    log_.clear();
    pendingMs_ = 0;
    ++gameNumber_;
    engine_->addMoveListener([this](const kfchess::MoveRecord& move) { log_.addMove(move); });
    engine_->addCaptureListener([this](const kfchess::CaptureRecord& capture) { log_.addCapture(capture); });
}

void LocalMatch::update(double frameMs) {
    if (engine_->isGameOver()) {
        return;
    }
    const double elapsedMs = frameMs + pendingMs_;
    const double wholeMs = std::floor(elapsedMs);
    pendingMs_ = elapsedMs - wholeMs;
    const auto ms = static_cast<int>(wholeMs);
    engine_->advance(ms);
    bot_->update(*engine_, ms);
}

std::optional<Outcome> LocalMatch::outcome() const {
    if (!engine_->isGameOver()) {
        return std::nullopt;
    }
    return Outcome{engine_->winner(), "king"};
}

}  // namespace kfgame

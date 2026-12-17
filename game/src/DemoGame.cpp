#include "DemoGame.h"

#include "kfchess/io/BoardLoader.h"
#include "kfchess/io/StandardBoard.h"

#include <algorithm>
#include <vector>

namespace kfgame {

using kfchess::Color;
using kfchess::GameSnapshot;
using kfchess::MoveStatus;
using kfchess::PieceSnapshot;
using kfchess::Position;
using kfchess::State;

namespace {

constexpr double kMaxGameMs = 60000;
constexpr double kPauseAfterGameMs = 2500;

}  // namespace

DemoGame::DemoGame() : random_(std::random_device{}()) { restart(); }

void DemoGame::restart() {
    engine_ = std::make_unique<kfchess::GameEngine>(kfchess::loadBoardCsv(kfchess::kStandardBoardCsv));
    untilNextMs_ = 500;
    ageMs_ = 0;
    overForMs_ = 0;
}

void DemoGame::update(double frameMs) {
    const int ms = static_cast<int>(frameMs);
    engine_->advance(ms);
    ageMs_ += frameMs;
    if (engine_->isGameOver()) {
        overForMs_ += frameMs;
        if (overForMs_ >= kPauseAfterGameMs) {
            restart();
        }
        return;
    }
    if (ageMs_ >= kMaxGameMs) {
        restart();
        return;
    }
    untilNextMs_ -= frameMs;
    if (untilNextMs_ <= 0) {
        act();
        untilNextMs_ = std::uniform_real_distribution<double>(250, 750)(random_);
    }
}

void DemoGame::act() {
    const GameSnapshot snapshot = engine_->snapshot();
    const Color side = std::bernoulli_distribution(0.5)(random_) ? Color::White : Color::Black;

    std::vector<Position> mine;
    std::vector<Position> theirs;
    for (const PieceSnapshot& piece : snapshot.pieces) {
        if (piece.color == side && piece.state == State::Idle) {
            mine.push_back(piece.square);
        } else if (piece.color != side) {
            theirs.push_back(piece.square);
        }
    }
    std::ranges::shuffle(mine, random_);

    // Now and then a jump, the move that makes this game different.
    if (!mine.empty() && std::bernoulli_distribution(0.12)(random_) &&
        engine_->requestJump(mine.front()) == MoveStatus::Success) {
        return;
    }

    // Captures first, then any square; the engine says what is legal.
    std::vector<Position> squares;
    for (int row = 0; row < 8; ++row) {
        for (int column = 0; column < 8; ++column) {
            squares.push_back(Position{row, column});
        }
    }
    for (const Position from : mine) {
        std::ranges::shuffle(squares, random_);
        std::ranges::stable_partition(squares, [&](Position to) { return std::ranges::find(theirs, to) != theirs.end(); });
        for (const Position to : squares) {
            if (engine_->requestMove(from, to).status == MoveStatus::Success) {
                return;
            }
        }
    }
}

}  // namespace kfgame

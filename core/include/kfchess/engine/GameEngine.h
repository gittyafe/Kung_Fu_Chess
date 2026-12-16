#pragma once

#include "kfchess/engine/GameEvents.h"
#include "kfchess/model/Board.h"
#include "kfchess/model/MovingPiece.h"
#include "kfchess/model/Position.h"
#include "kfchess/model/Types.h"
#include "kfchess/realtime/RealTimeArbiter.h"

#include <functional>
#include <optional>
#include <utility>
#include <vector>

namespace kfchess {

// Runs one game: checks move and jump requests, starts their timers and
// resolves landings (captures, game over, promotion) as time advances.
// Not thread-safe: one game loop (or one server room) drives it.
class GameEngine {
public:
    explicit GameEngine(Board board) : board_(std::move(board)) {}

    const Board& board() const { return board_; }
    bool isGameOver() const { return isGameOver_; }
    std::optional<Color> winner() const { return winner_; }
    int elapsedMs() const { return elapsedMs_; }

    MoveResult requestMove(Position from, Position to);
    MoveStatus requestJump(Position square);

    // Advances the game clock and resolves every timer that ran out.
    void advance(int deltaMs);

    // How long until the next move, jump or rest ends; nullopt if nothing is running.
    std::optional<int> msUntilNextEvent() const { return arbiter_.msUntilNextTimer(); }

    GameSnapshot snapshot() const;

    using MoveListener = std::function<void(const MoveRecord&)>;
    using CaptureListener = std::function<void(const CaptureRecord&)>;
    void addMoveListener(MoveListener listener) { moveListeners_.push_back(std::move(listener)); }
    void addCaptureListener(CaptureListener listener) {
        captureListeners_.push_back(std::move(listener));
    }

private:
    MoveStatus validateMove(const Piece* piece, Position from, Position to) const;
    void finishTimer(const MovingPiece& timer);
    void land(Piece& piece, Position destination);
    void capture(Piece& victim, Color capturedBy);
    void promoteIfNeeded(Piece& piece);
    bool hasPieceInTheAir(Color color) const;

    Board board_;
    RealTimeArbiter arbiter_;
    bool isGameOver_ = false;
    std::optional<Color> winner_;
    int elapsedMs_ = 0;
    std::vector<MoveListener> moveListeners_;
    std::vector<CaptureListener> captureListeners_;
};

}  // namespace kfchess

#include "kfchess/engine/GameEngine.h"

#include "kfchess/rules/MotionValidity.h"
#include "kfchess/rules/MoveGeometry.h"

#include <algorithm>

namespace kfchess {

MoveResult GameEngine::requestMove(Position from, Position to) {
    Piece* piece = board_.pieceAt(from);
    const MoveStatus status = validateMove(piece, from, to);
    if (status == MoveStatus::Success) {
        arbiter_.startMotion(*piece, to, distanceInCells(from, to));
    }
    return MoveResult{status};
}

// Same order of checks as the Java version.
MoveStatus GameEngine::validateMove(const Piece* piece, Position from, Position to) const {
    if (isGameOver_) {
        return MoveStatus::GameOver;
    }
    if (piece != nullptr && piece->state() != State::Idle) {
        return MoveStatus::PieceAlreadyInMotion;
    }
    if (!board_.isInsideBounds(to) || !board_.isInsideBounds(from)) {
        return MoveStatus::OutOfBounds;
    }
    if (piece == nullptr) {
        return MoveStatus::InvalidMove;
    }
    const Piece* target = board_.pieceAt(to);
    if (target != nullptr && target->color() == piece->color()) {
        return MoveStatus::SameColorOccupied;
    }
    if (!isValidMove(board_, *piece, to)) {
        return MoveStatus::InvalidMove;
    }
    return MoveStatus::Success;
}

MoveStatus GameEngine::requestJump(Position square) {
    if (isGameOver_) {
        return MoveStatus::GameOver;
    }
    if (!board_.isInsideBounds(square)) {
        return MoveStatus::OutOfBounds;
    }
    Piece* piece = board_.pieceAt(square);
    if (piece == nullptr) {
        return MoveStatus::InvalidMove;
    }
    if (piece->state() != State::Idle) {
        return MoveStatus::PieceAlreadyInMotion;
    }
    if (hasPieceInTheAir(piece->color())) {
        return MoveStatus::AnotherPieceJumping;
    }
    arbiter_.startJump(*piece);
    return MoveStatus::Success;
}

void GameEngine::advance(int deltaMs) {
    elapsedMs_ += deltaMs;
    const std::vector<MovingPiece> finished = arbiter_.advance(deltaMs);

    // Moves and rests first, then jumps, as in the Java version.
    for (const MovingPiece& timer : finished) {
        if (!timer.isJump) {
            finishTimer(timer);
        }
    }
    for (const MovingPiece& timer : finished) {
        if (timer.isJump) {
            finishTimer(timer);
        }
    }
}

void GameEngine::finishTimer(const MovingPiece& timer) {
    Piece* piece = board_.pieceById(timer.pieceId);
    if (piece == nullptr || !piece->isOnBoard()) {
        return;  // captured while its timer was running
    }
    switch (piece->state()) {
        case State::Moving:
            land(*piece, *timer.destination);
            break;
        case State::Jumping:
            arbiter_.startShortRest(*piece);
            break;
        case State::ShortRest:
        case State::LongRest:
            piece->setState(State::Idle);
            break;
        case State::Idle:
        case State::Captured:
            break;
    }
}

void GameEngine::land(Piece& piece, Position destination) {
    const Position from = *piece.square();
    Piece* target = board_.pieceAt(destination);
    const bool landsOnJumper = target != nullptr && target->state() == State::Jumping;

    if (target != nullptr && !landsOnJumper) {
        capture(*target, piece.color());
    }
    board_.movePiece(piece, destination);

    const MoveRecord record{elapsedMs_, piece.color(), from, destination};
    for (const MoveListener& listener : moveListeners_) {
        listener(record);
    }

    if (landsOnJumper) {
        // The jumper dodged and lands on the attacker. Java did this when the
        // jump ended; doing it now avoids two pieces sharing a square.
        capture(piece, target->color());
        return;
    }
    promoteIfNeeded(piece);
    arbiter_.startLongRest(piece);
}

void GameEngine::capture(Piece& victim, Color capturedBy) {
    board_.removePiece(victim);
    if (victim.type() == PieceType::King) {
        isGameOver_ = true;
        winner_ = opposite(victim.color());  // even when a friend landed on it
    }
    const CaptureRecord record{victim.type(), capturedBy, victim.color()};
    for (const CaptureListener& listener : captureListeners_) {
        listener(record);
    }
}

void GameEngine::promoteIfNeeded(Piece& piece) {
    if (piece.type() == PieceType::Pawn && piece.square()->row == promotionRow(piece.color(), board_.height())) {
        piece.promote(PieceType::Queen);
    }
}

bool GameEngine::hasPieceInTheAir(Color color) const {
    return std::ranges::any_of(board_.pieces(), [color](const Piece& p) {
        return p.color() == color && p.state() == State::Jumping;
    });
}

GameSnapshot GameEngine::snapshot() const {
    GameSnapshot result{.pieces = {}, .isGameOver = isGameOver_, .winner = winner_, .elapsedMs = elapsedMs_};
    for (const Piece& piece : board_.pieces()) {
        if (!piece.isOnBoard()) {
            continue;
        }
        Position target = *piece.square();
        float progress = 0.0f;
        int remainingMs = 0;
        int durationMs = 0;
        if (const MovingPiece* timer = arbiter_.timerOf(piece.id())) {
            progress = timer->progress();
            remainingMs = timer->timeLeftMs;
            durationMs = timer->durationMs;
            if (timer->destination) {
                target = *timer->destination;
            }
        }
        result.pieces.push_back({.id = piece.id(),
                                 .type = piece.type(),
                                 .color = piece.color(),
                                 .square = *piece.square(),
                                 .target = target,
                                 .state = piece.state(),
                                 .progress = progress,
                                 .remainingMs = remainingMs,
                                 .durationMs = durationMs});
    }
    return result;
}

}  // namespace kfchess

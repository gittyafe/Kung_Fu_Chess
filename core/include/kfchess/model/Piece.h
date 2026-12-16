#pragma once

#include "kfchess/model/Position.h"
#include "kfchess/model/Types.h"

#include <optional>

namespace kfchess {

// A class (not a struct like Position): it keeps an invariant,
// "a piece has no square exactly when it is captured".
class Piece {
public:
    Piece(int id, Color color, PieceType type, Position square, State state = State::Idle)
        : id_(id), color_(color), type_(type), square_(square), state_(state) {}

    int id() const { return id_; }
    Color color() const { return color_; }
    PieceType type() const { return type_; }
    State state() const { return state_; }

    // Empty once the piece is captured (Java used null).
    const std::optional<Position>& square() const { return square_; }
    bool isOnBoard() const { return square_.has_value(); }

    void setState(State state) { state_ = state; }
    void setSquare(Position square) { square_ = square; }
    void promote(PieceType newType) { type_ = newType; }

    void capture() {
        square_.reset();
        state_ = State::Captured;
    }

private:
    int id_;
    Color color_;
    PieceType type_;
    std::optional<Position> square_;
    State state_;
};

}  // namespace kfchess

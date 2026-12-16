#pragma once

#include <iosfwd>
#include <optional>
#include <string_view>

namespace kfchess {

enum class Color {
    White,
    Black,
};

enum class PieceType {
    King,
    Queen,
    Rook,
    Bishop,
    Knight,
    Pawn,
};

enum class State {
    Captured,
    Idle,
    Moving,
    Jumping,
    LongRest,
    ShortRest,
};

enum class MoveStatus {
    Success,
    OutOfBounds,
    SameColorOccupied,
    InvalidMove,
    PieceAlreadyInMotion,
    GameOver,
    AnotherPieceJumping,  // each player may have one piece in the air
};

// The answer to a move request. In Java this was MoveRequest(reason, isValid),
// but isValid was always (reason == SUCCESS), so here it is computed instead of
// stored: two fields that must agree are a bug waiting to happen.
struct MoveResult {
    MoveStatus status = MoveStatus::InvalidMove;

    constexpr bool isValid() const { return status == MoveStatus::Success; }

    friend constexpr bool operator==(const MoveResult&, const MoveResult&) = default;
};

constexpr Color opposite(Color color) {
    return color == Color::White ? Color::Black : Color::White;
}

// Board-file letters: 'w'/'b' and 'K','Q','R','B','N','P'. Parsing ignores case.
char toChar(Color color);
char toChar(PieceType type);
std::optional<Color> colorFromChar(char c);
std::optional<PieceType> pieceTypeFromChar(char c);

// Readable names, used in logs and in test failure messages.
std::string_view toString(Color color);
std::string_view toString(PieceType type);
std::string_view toString(State state);
std::string_view toString(MoveStatus status);

std::ostream& operator<<(std::ostream& os, Color color);
std::ostream& operator<<(std::ostream& os, PieceType type);
std::ostream& operator<<(std::ostream& os, State state);
std::ostream& operator<<(std::ostream& os, MoveStatus status);

}  // namespace kfchess

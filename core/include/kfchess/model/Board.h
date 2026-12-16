#pragma once

#include "kfchess/model/Piece.h"
#include "kfchess/model/Position.h"
#include "kfchess/model/Types.h"

#include <memory>
#include <ranges>
#include <vector>

namespace kfchess {

// Owns all the pieces of one game. Pieces are created here and stay alive
// until the board is destroyed (captured ones too), so a Piece* or Piece&
// taken from the board stays valid for the whole game.
class Board {
public:
    Board(int width, int height) : width_(width), height_(height) {}

    // A board owns its pieces, so it can be moved but not copied.
    Board(const Board&) = delete;
    Board& operator=(const Board&) = delete;
    Board(Board&&) = default;
    Board& operator=(Board&&) = default;

    int width() const { return width_; }
    int height() const { return height_; }
    bool isInsideBounds(Position position) const;

    // True when no piece is on the board (captured pieces don't count).
    bool isEmpty() const;

    // Creates a piece with the next id (0, 1, 2, ... per board).
    // Returns nullptr if the square is outside the board or occupied.
    Piece* addPiece(Color color, PieceType type, Position square);

    // The piece standing on a square, or nullptr.
    Piece* pieceAt(Position position);
    const Piece* pieceAt(Position position) const;

    Piece* pieceById(int id);
    const Piece* pieceById(int id) const;

    // Captures a piece of this board. False if it isn't ours or is already captured.
    bool removePiece(Piece& piece);

    // Only relocates: whatever stands on the destination is the engine's problem.
    // False if the piece isn't on this board or the destination is outside it.
    bool movePiece(Piece& piece, Position destination);

    // Every piece ever added, captured ones included, as const Piece&.
    auto pieces() const {
        return pieces_ | std::views::transform(
                             [](const std::unique_ptr<Piece>& p) -> const Piece& { return *p; });
    }

private:
    bool owns(const Piece& piece) const;

    int width_;
    int height_;
    int nextId_ = 0;
    // unique_ptr, not Piece: when the vector grows it moves the pointers,
    // and the pieces themselves stay where they are.
    std::vector<std::unique_ptr<Piece>> pieces_;
};

}  // namespace kfchess

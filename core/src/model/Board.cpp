#include "kfchess/model/Board.h"

#include <algorithm>
#include <utility>

namespace kfchess {

bool Board::isInsideBounds(Position position) const {
    return position.row >= 0 && position.row < height_ && position.column >= 0 &&
           position.column < width_;
}

bool Board::isEmpty() const {
    return std::ranges::none_of(pieces_, [](const auto& p) { return p->isOnBoard(); });
}

Piece* Board::addPiece(Color color, PieceType type, Position square) {
    if (!isInsideBounds(square) || pieceAt(square) != nullptr) {
        return nullptr;
    }
    pieces_.push_back(std::make_unique<Piece>(nextId_++, color, type, square));
    return pieces_.back().get();
}

const Piece* Board::pieceAt(Position position) const {
    if (!isInsideBounds(position)) {
        return nullptr;
    }
    const auto it = std::ranges::find_if(pieces_, [&](const auto& p) {
        return p->square() == position;  // a captured piece has no square
    });
    return it != pieces_.end() ? it->get() : nullptr;
}

// The non-const version reuses the const one instead of duplicating it.
Piece* Board::pieceAt(Position position) {
    return const_cast<Piece*>(std::as_const(*this).pieceAt(position));
}

const Piece* Board::pieceById(int id) const {
    const auto it = std::ranges::find_if(pieces_, [id](const auto& p) { return p->id() == id; });
    return it != pieces_.end() ? it->get() : nullptr;
}

Piece* Board::pieceById(int id) {
    return const_cast<Piece*>(std::as_const(*this).pieceById(id));
}

bool Board::removePiece(Piece& piece) {
    if (!owns(piece) || !piece.isOnBoard()) {
        return false;
    }
    piece.capture();
    return true;
}

bool Board::movePiece(Piece& piece, Position destination) {
    if (!owns(piece) || !piece.isOnBoard() || !isInsideBounds(destination)) {
        return false;
    }
    piece.setSquare(destination);
    return true;
}

bool Board::owns(const Piece& piece) const {
    return std::ranges::any_of(pieces_, [&](const auto& p) { return p.get() == &piece; });
}

}  // namespace kfchess

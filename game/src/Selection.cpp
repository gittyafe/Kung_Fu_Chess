#include "Selection.h"

#include <algorithm>

namespace kfgame {

using kfchess::GameSnapshot;
using kfchess::PieceSnapshot;
using kfchess::Position;

namespace {

const PieceSnapshot* pieceOn(const GameSnapshot& snapshot, Position square) {
    const auto it = std::ranges::find(snapshot.pieces, square, &PieceSnapshot::square);
    return it == snapshot.pieces.end() ? nullptr : &*it;
}

bool controls(const Match& match, const PieceSnapshot* piece) {
    if (piece == nullptr) {
        return false;
    }
    const auto player = match.player();
    return !player || *player == piece->color;
}

}  // namespace

void Selection::click(Position square, const GameSnapshot& snapshot, Match& match) {
    const PieceSnapshot* piece = pieceOn(snapshot, square);
    const bool mine = controls(match, piece);
    if (!square_) {
        if (mine) square_ = square;
        return;
    }
    const PieceSnapshot* chosen = pieceOn(snapshot, *square_);
    if (square == *square_) {
        clear();
    } else if (mine && chosen != nullptr && chosen->color == piece->color) {
        square_ = square;
    } else {
        match.move(*square_, square);
        clear();
    }
}

void Selection::jump(Position square, const GameSnapshot& snapshot, Match& match) {
    if (controls(match, pieceOn(snapshot, square))) {
        match.jump(square);
    }
}

}  // namespace kfgame

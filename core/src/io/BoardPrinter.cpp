#include "kfchess/io/BoardPrinter.h"

namespace kfchess {

std::string boardToString(const Board& board) {
    std::string out;
    for (int row = 0; row < board.height(); ++row) {
        for (int col = 0; col < board.width(); ++col) {
            if (col > 0) {
                out += ' ';
            }
            if (const Piece* piece = board.pieceAt(Position{row, col})) {
                out += toChar(piece->color());
                out += toChar(piece->type());
            } else {
                out += '.';
            }
        }
        out += '\n';
    }
    return out;
}

}  // namespace kfchess

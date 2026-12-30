#pragma once

#include "kfchess/model/Board.h"

#include <string_view>

namespace kfchess {

// The starting position, the same as assets/board.csv. The server has no
// files to read, so it uses this copy.
inline constexpr std::string_view kStandardBoardCsv =
    "bR,bN,bB,bK,bQ,bB,bN,bR\n"
    "bP,bP,bP,bP,bP,bP,bP,bP\n"
    ",,,,,,,\n"
    ",,,,,,,\n"
    ",,,,,,,\n"
    ",,,,,,,\n"
    "wP,wP,wP,wP,wP,wP,wP,wP\n"
    "wR,wN,wB,wK,wQ,wB,wN,wR\n";

// A new board with every piece in its starting place.
Board standardBoard();

}  // namespace kfchess

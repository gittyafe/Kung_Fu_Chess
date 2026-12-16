#pragma once

#include "kfchess/model/Board.h"

#include <string>

namespace kfchess {

// The board in the parser's format, one line per row, e.g. "wK . .\n. . bQ\n".
std::string boardToString(const Board& board);

}  // namespace kfchess

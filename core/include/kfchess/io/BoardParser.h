#pragma once

#include "kfchess/model/Board.h"

#include <optional>
#include <string>
#include <string_view>

namespace kfchess {

// Result instead of an exception: the browser build has exceptions off.
struct BoardParseResult {
    std::optional<Board> board;
    std::string error;  // empty on success

    bool ok() const { return board.has_value(); }
};

// Reads a board written as rows of tokens separated by spaces:
//   wR . bK
//   .  wP .
// "." is an empty square; a piece is a lowercase color and an uppercase type.
// Errors: "ERROR ROW_WIDTH_MISMATCH", "ERROR UNKNOWN_TOKEN".
// Blank input gives an empty 0x0 board.
BoardParseResult parseBoard(std::string_view text);

bool isValidToken(std::string_view token);

}  // namespace kfchess

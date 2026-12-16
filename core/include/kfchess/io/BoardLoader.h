#pragma once

#include "kfchess/model/Board.h"

#include <optional>
#include <string>
#include <string_view>

namespace kfchess {

// Reads the starting position from CSV, as in assets/board.csv:
//   bR,bN,bB,bK,bQ,bB,bN,bR
//   ,,,,,,,
// Lenient like the Java loader: unknown cells are skipped, and rows or
// columns beyond width x height are ignored.
Board loadBoardCsv(std::string_view csv, int width = 8, int height = 8);

// nullopt if the file can't be opened.
std::optional<Board> loadBoardCsvFile(const std::string& path, int width = 8, int height = 8);

}  // namespace kfchess

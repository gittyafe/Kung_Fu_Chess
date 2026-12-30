#include "kfchess/io/StandardBoard.h"

#include "kfchess/io/BoardLoader.h"

namespace kfchess {

Board standardBoard() { return loadBoardCsv(kStandardBoardCsv); }

}  // namespace kfchess

#include "kfchess/io/BoardLoader.h"

#include "kfchess/io/BoardParser.h"
#include "TextUtil.h"

#include <fstream>
#include <sstream>

namespace kfchess {

Board loadBoardCsv(std::string_view csv, int width, int height) {
    Board board(width, height);
    int row = 0;
    for (std::string_view line : text::lines(text::stripBom(csv))) {
        if (row >= height) {
            break;
        }
        int col = 0;
        for (std::string_view cell : text::splitOn(line, ',')) {
            if (col >= width) {
                break;
            }
            cell = text::trim(cell);
            if (cell.size() == 2 && isValidToken(cell)) {
                board.addPiece(*colorFromChar(cell[0]), *pieceTypeFromChar(cell[1]),
                               Position{row, col});
            }
            ++col;
        }
        ++row;
    }
    return board;
}

std::optional<Board> loadBoardCsvFile(const std::string& path, int width, int height) {
    std::ifstream file(path, std::ios::binary);
    if (!file) {
        return std::nullopt;
    }
    std::ostringstream content;
    content << file.rdbuf();
    return loadBoardCsv(content.str(), width, height);
}

}  // namespace kfchess

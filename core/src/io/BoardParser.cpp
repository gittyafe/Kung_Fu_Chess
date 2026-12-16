#include "kfchess/io/BoardParser.h"

#include "TextUtil.h"

#include <cctype>
#include <vector>

namespace kfchess {

bool isValidToken(std::string_view token) {
    if (token == ".") {
        return true;
    }
    if (token.size() != 2 || (token[0] != 'w' && token[0] != 'b')) {
        return false;
    }
    // pieceTypeFromChar ignores case, the board format doesn't.
    const auto type = static_cast<unsigned char>(token[1]);
    return std::isupper(type) && pieceTypeFromChar(token[1]).has_value();
}

BoardParseResult parseBoard(std::string_view text) {
    std::vector<std::vector<std::string_view>> rows;
    for (std::string_view line : text::lines(text::stripBom(text))) {
        auto tokens = text::words(line);
        if (tokens.empty()) {
            continue;
        }
        if (!rows.empty() && rows.front().size() != tokens.size()) {
            return {.board = std::nullopt, .error = "ERROR ROW_WIDTH_MISMATCH"};
        }
        rows.push_back(std::move(tokens));
    }

    const int height = static_cast<int>(rows.size());
    const int width = rows.empty() ? 0 : static_cast<int>(rows.front().size());
    Board board(width, height);

    for (int row = 0; row < height; ++row) {
        for (int col = 0; col < width; ++col) {
            const std::string_view token = rows[static_cast<std::size_t>(row)][static_cast<std::size_t>(col)];
            if (!isValidToken(token)) {
                return {.board = std::nullopt, .error = "ERROR UNKNOWN_TOKEN"};
            }
            if (token != ".") {
                board.addPiece(*colorFromChar(token[0]), *pieceTypeFromChar(token[1]),
                               Position{row, col});
            }
        }
    }
    return {.board = std::move(board), .error = {}};
}

}  // namespace kfchess

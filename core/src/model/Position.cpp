#include "kfchess/model/Position.h"

#include <algorithm>
#include <charconv>
#include <cstdlib>
#include <ostream>

namespace kfchess {

std::string Position::toString() const {
    const char file = static_cast<char>('a' + column);
    return std::string(1, file) + std::to_string(row + 1);
}

std::optional<Position> Position::parse(std::string_view text) {
    if (text.size() < 2 || text.size() > 3 || text[0] < 'a' || text[0] > 'z') {
        return std::nullopt;
    }
    int number = 0;
    const char* end = text.data() + text.size();
    const auto [rest, error] = std::from_chars(text.data() + 1, end, number);
    if (error != std::errc{} || rest != end || number < 1) {
        return std::nullopt;
    }
    return Position{.row = number - 1, .column = text[0] - 'a'};
}

int distanceInCells(Position from, Position to) {
    return std::max(std::abs(to.row - from.row), std::abs(to.column - from.column));
}

std::ostream& operator<<(std::ostream& os, const Position& position) {
    return os << position.toString() << " (row " << position.row << ", col " << position.column << ")";
}

}  // namespace kfchess

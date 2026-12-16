#include "kfchess/model/Position.h"

#include <ostream>

namespace kfchess {

std::string Position::toString() const {
    const char file = static_cast<char>('a' + column);
    return std::string(1, file) + std::to_string(row + 1);
}

std::ostream& operator<<(std::ostream& os, const Position& position) {
    return os << position.toString() << " (row " << position.row << ", col " << position.column << ")";
}

}  // namespace kfchess

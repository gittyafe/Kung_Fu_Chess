#pragma once

#include <iosfwd>
#include <string>

namespace kfchess {

// A square on the board. Row 0 is the top row (black's back rank) and
// column 0 is the left column.
struct Position {
    int row = 0;
    int column = 0;

    friend constexpr bool operator==(const Position&, const Position&) = default;

    // Move-log notation
    // column letter + (row + 1), so {0, 0} -> "a1" and {7, 7} -> "h8".
    std::string toString() const;
};

// Lets GoogleTest (and std::cout) print a Position, e.g. in a failed assertion.
std::ostream& operator<<(std::ostream& os, const Position& position);

}  // namespace kfchess

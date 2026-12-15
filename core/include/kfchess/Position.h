#pragma once

#include <iosfwd>
#include <string>

namespace kfchess {

// A square on the board. Row 0 is the top row (black's back rank) and
// column 0 is the left column, as in the Java version.
//
// In Java this was a class with getters and setters. In C++ a small value
// type like this is usually a plain struct with public fields: it is copied
// by value, compared with ==, and has no invariants to protect.
struct Position {
    int row = 0;
    int column = 0;

    // C++20: "= default" asks the compiler to write == (and !=) for us,
    // comparing every field in order. Replaces Java's equals().
    friend constexpr bool operator==(const Position&, const Position&) = default;

    // Move-log notation, same as the Java toString():
    // column letter + (row + 1), so {0, 0} -> "a1" and {7, 7} -> "h8".
    std::string toString() const;
};

// Lets GoogleTest (and std::cout) print a Position, e.g. in a failed assertion.
std::ostream& operator<<(std::ostream& os, const Position& position);

}  // namespace kfchess

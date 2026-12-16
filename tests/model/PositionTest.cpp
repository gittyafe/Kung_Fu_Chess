#include "kfchess/model/Position.h"

#include <gtest/gtest.h>

using kfchess::Position;

// Ported from PositionTest.java:
// "Equals should return true for identical coordinates and false otherwise".
TEST(PositionTest, EqualityComparesRowAndColumn) {
    const Position pos1{4, 5};
    const Position pos2{4, 5};
    const Position differentRow{3, 5};
    const Position differentCol{4, 6};

    EXPECT_EQ(pos1, pos2) << "Positions with same row and column should be equal";
    EXPECT_NE(pos1, differentRow) << "Positions with different rows should not be equal";
    EXPECT_NE(pos1, differentCol) << "Positions with different columns should not be equal";
}

// New: the Java version had no test for toString(), which the move log relies on.
TEST(PositionTest, ToStringUsesColumnLetterAndOneBasedRow) {
    EXPECT_EQ(Position(0, 0).toString(), "a1");
    EXPECT_EQ(Position(7, 7).toString(), "h8");
    EXPECT_EQ(Position(4, 5).toString(), "f5");
}

TEST(PositionTest, DefaultIsTopLeftCorner) {
    const Position position;
    EXPECT_EQ(position, Position(0, 0));
}

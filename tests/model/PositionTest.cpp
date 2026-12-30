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

TEST(PositionTest, ParseIsTheReverseOfToString) {
    EXPECT_EQ(Position::parse("a1"), Position(0, 0));
    EXPECT_EQ(Position::parse("h8"), Position(7, 7));
    EXPECT_EQ(Position::parse("e7"), Position(6, 4));
    EXPECT_EQ(Position::parse("b12"), Position(11, 1));
}

TEST(PositionTest, ParseRejectsMalformedSquares) {
    for (const char* text : {"", "a", "a0", "A1", "1a", "e7x", "e-1", "e100"}) {
        EXPECT_EQ(Position::parse(text), std::nullopt) << text;
    }
}

TEST(PositionTest, DistanceIsTheLargerAxis) {
    EXPECT_EQ(distanceInCells(Position{2, 2}, Position{2, 2}), 0);
    EXPECT_EQ(distanceInCells(Position{7, 1}, Position{3, 1}), 4);
    EXPECT_EQ(distanceInCells(Position{0, 0}, Position{3, 3}), 3);
    EXPECT_EQ(distanceInCells(Position{0, 1}, Position{2, 0}), 2);
}

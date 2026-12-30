#include "kfchess/rules/MoveGeometry.h"

#include <gtest/gtest.h>

#include <ostream>

using namespace kfchess;

// Ported from MoveGeometryTest.java. Each @CsvSource row becomes one GeometryCase.

namespace {

constexpr int kBoardHeight = 8;

struct GeometryCase {
    PieceType type;
    Color color;
    Position src;
    Position dest;
    bool isCapture;
    bool expected;
};

// Makes failed cases readable, e.g. "Pawn White e7 -> e6 capture=0".
std::ostream& operator<<(std::ostream& os, const GeometryCase& c) {
    return os << c.type << ' ' << c.color << ' ' << c.src.toString() << " -> "
              << c.dest.toString() << " capture=" << c.isCapture;
}

class MoveGeometryTest : public ::testing::TestWithParam<GeometryCase> {};

TEST_P(MoveGeometryTest, IsDirectionValid) {
    const GeometryCase& c = GetParam();
    EXPECT_EQ(isDirectionValid(c.type, c.color, c.src, c.dest, c.isCapture, kBoardHeight),
              c.expected);
}

constexpr auto W = Color::White;
constexpr auto B = Color::Black;

// "Rook moves should only be horizontal or vertical"
INSTANTIATE_TEST_SUITE_P(Rook, MoveGeometryTest, ::testing::Values(
    GeometryCase{PieceType::Rook, W, {4, 4}, {4, 7}, false, true},
    GeometryCase{PieceType::Rook, W, {4, 4}, {4, 1}, false, true},
    GeometryCase{PieceType::Rook, W, {4, 4}, {7, 4}, false, true},
    GeometryCase{PieceType::Rook, W, {4, 4}, {1, 4}, false, true},
    GeometryCase{PieceType::Rook, W, {4, 4}, {5, 5}, false, false}));

// "Bishop moves should only be perfectly diagonal"
INSTANTIATE_TEST_SUITE_P(Bishop, MoveGeometryTest, ::testing::Values(
    GeometryCase{PieceType::Bishop, W, {4, 4}, {6, 6}, false, true},
    GeometryCase{PieceType::Bishop, W, {4, 4}, {2, 2}, false, true},
    GeometryCase{PieceType::Bishop, W, {4, 4}, {2, 6}, false, true},
    GeometryCase{PieceType::Bishop, W, {4, 4}, {4, 5}, false, false}));

// "Knight moves must strictly follow the L-shape (2x1 or 1x2)"
INSTANTIATE_TEST_SUITE_P(Knight, MoveGeometryTest, ::testing::Values(
    GeometryCase{PieceType::Knight, W, {4, 4}, {6, 5}, false, true},
    GeometryCase{PieceType::Knight, W, {4, 4}, {5, 6}, false, true},
    GeometryCase{PieceType::Knight, W, {4, 4}, {2, 3}, false, true},
    GeometryCase{PieceType::Knight, W, {4, 4}, {4, 6}, false, false},
    GeometryCase{PieceType::Knight, W, {4, 4}, {5, 5}, false, false}));

// "White Pawn movement logic and edge cases"
INSTANTIATE_TEST_SUITE_P(WhitePawn, MoveGeometryTest, ::testing::Values(
    GeometryCase{PieceType::Pawn, W, {6, 4}, {5, 4}, false, true},
    GeometryCase{PieceType::Pawn, W, {6, 4}, {4, 4}, false, true},
    GeometryCase{PieceType::Pawn, W, {5, 4}, {3, 4}, false, false},
    GeometryCase{PieceType::Pawn, W, {6, 4}, {5, 5}, true, true},
    GeometryCase{PieceType::Pawn, W, {6, 4}, {5, 5}, false, false},
    GeometryCase{PieceType::Pawn, W, {6, 4}, {5, 4}, true, false}));

// "Black Pawn movement logic and edge cases"
INSTANTIATE_TEST_SUITE_P(BlackPawn, MoveGeometryTest, ::testing::Values(
    GeometryCase{PieceType::Pawn, B, {1, 4}, {2, 4}, false, true},
    GeometryCase{PieceType::Pawn, B, {1, 4}, {3, 4}, false, true},
    GeometryCase{PieceType::Pawn, B, {2, 4}, {4, 4}, false, false},
    GeometryCase{PieceType::Pawn, B, {1, 4}, {2, 5}, true, true}));

// New: the Java tests had no cases for the queen and the king, or for pawns moving backwards.
INSTANTIATE_TEST_SUITE_P(QueenKingAndBackwards, MoveGeometryTest, ::testing::Values(
    GeometryCase{PieceType::Queen, W, {4, 4}, {4, 0}, false, true},
    GeometryCase{PieceType::Queen, W, {4, 4}, {1, 7}, false, true},
    GeometryCase{PieceType::Queen, W, {4, 4}, {6, 5}, false, false},
    GeometryCase{PieceType::King, B, {4, 4}, {5, 5}, false, true},
    GeometryCase{PieceType::King, B, {4, 4}, {4, 3}, false, true},
    GeometryCase{PieceType::King, B, {4, 4}, {4, 6}, false, false},
    GeometryCase{PieceType::Pawn, W, {5, 4}, {6, 4}, false, false},
    GeometryCase{PieceType::Pawn, B, {2, 4}, {1, 4}, false, false}));

}  // namespace

TEST(MoveGeometryTest, RowsOfEachColor) {
    EXPECT_EQ(homeRow(Color::White, 8), 7);
    EXPECT_EQ(homeRow(Color::Black, 8), 0);
    EXPECT_EQ(promotionRow(Color::White, 8), 0);
    EXPECT_EQ(promotionRow(Color::Black, 8), 7);
}

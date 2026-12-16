#include "kfchess/io/BoardParser.h"

#include <gtest/gtest.h>

using namespace kfchess;

// Ported from BoardParserTest.java. Errors come back in the result
// instead of as exceptions.

// "Valid board layout string should build correct board dimensions and pieces"
TEST(BoardParserTest, ValidLayoutBuildsBoard) {
    const auto result = parseBoard("wR . bK\n"
                                   ".  wP .\n"
                                   ".  .  .");

    ASSERT_TRUE(result.ok()) << result.error;
    const Board& board = *result.board;
    EXPECT_EQ(board.height(), 3);
    EXPECT_EQ(board.width(), 3);

    const Piece* whiteRook = board.pieceAt(Position{0, 0});
    ASSERT_NE(whiteRook, nullptr);
    EXPECT_EQ(whiteRook->color(), Color::White);
    EXPECT_EQ(whiteRook->type(), PieceType::Rook);

    const Piece* blackKing = board.pieceAt(Position{0, 2});
    ASSERT_NE(blackKing, nullptr);
    EXPECT_EQ(blackKing->color(), Color::Black);
    EXPECT_EQ(blackKing->type(), PieceType::King);

    EXPECT_EQ(board.pieceAt(Position{0, 1}), nullptr);
    EXPECT_NE(board.pieceAt(Position{1, 1}), nullptr);
}

// "Empty or null input should return an empty board layout"
TEST(BoardParserTest, BlankInputGivesEmptyBoard) {
    for (const char* text : {"", "   ", "\n \r\n"}) {
        const auto result = parseBoard(text);
        ASSERT_TRUE(result.ok());
        EXPECT_TRUE(result.board->isEmpty());
        EXPECT_EQ(result.board->width(), 0);
    }
}

TEST(BoardParserTest, IgnoresBlankLinesWindowsLineEndsAndBom) {
    const auto result = parseBoard("\xEF\xBB\xBFwK .\r\n\r\n. bP\r\n");

    ASSERT_TRUE(result.ok()) << result.error;
    EXPECT_EQ(result.board->height(), 2);
    EXPECT_NE(result.board->pieceAt(Position{1, 1}), nullptr);
}

// "Should throw ROW_WIDTH_MISMATCH exception if row sizes are asymmetric"
TEST(BoardParserTest, RowsOfDifferentWidthAreAnError) {
    const auto result = parseBoard("wR .\n"
                                   ". . bK");

    EXPECT_FALSE(result.ok());
    EXPECT_EQ(result.error, "ERROR ROW_WIDTH_MISMATCH");
}

// "Should throw UNKNOWN_TOKEN exception for corrupted tokens"
class UnknownTokenTest : public ::testing::TestWithParam<const char*> {};

TEST_P(UnknownTokenTest, IsAnError) {
    const auto result = parseBoard(GetParam());

    EXPECT_FALSE(result.ok());
    EXPECT_EQ(result.error, "ERROR UNKNOWN_TOKEN");
}

INSTANTIATE_TEST_SUITE_P(Corrupted, UnknownTokenTest,
                         ::testing::Values("wR x", "wR wRz", "wR Wk", "wR wX", "wR wk"));

TEST(BoardParserTest, ValidTokens) {
    EXPECT_TRUE(isValidToken("."));
    EXPECT_TRUE(isValidToken("wK"));
    EXPECT_TRUE(isValidToken("bN"));
    EXPECT_FALSE(isValidToken(""));
    EXPECT_FALSE(isValidToken("Wk"));
    EXPECT_FALSE(isValidToken("xK"));
}

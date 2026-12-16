#include "kfchess/io/BoardParser.h"
#include "kfchess/io/BoardPrinter.h"

#include <gtest/gtest.h>

using namespace kfchess;

// Ported from BoardPrinterTest.java. The printer returns a string, so the
// test doesn't need to capture stdout. (The null-board test has no C++
// counterpart: a reference can't be null.)

// "Print should output the exact structural text representation of the board"
TEST(BoardPrinterTest, PrintsTokensRowByRow) {
    Board board(3, 2);
    board.addPiece(Color::White, PieceType::King, Position{0, 0});
    board.addPiece(Color::Black, PieceType::Queen, Position{1, 2});

    EXPECT_EQ(boardToString(board), "wK . .\n"
                                    ". . bQ\n");
}

TEST(BoardPrinterTest, CapturedPiecesAreNotPrinted) {
    Board board(2, 1);
    Piece* pawn = board.addPiece(Color::White, PieceType::Pawn, Position{0, 1});
    board.removePiece(*pawn);

    EXPECT_EQ(boardToString(board), ". .\n");
}

TEST(BoardPrinterTest, OutputParsesBackToTheSameBoard) {
    const std::string text = "bR . bK\n"
                             ". wP .\n"
                             "wK . wQ\n";

    const auto parsed = parseBoard(text);

    ASSERT_TRUE(parsed.ok());
    EXPECT_EQ(boardToString(*parsed.board), text);
}

#include "kfchess/model/Board.h"

#include <gtest/gtest.h>

#include <ranges>
#include <tuple>

using namespace kfchess;

// Ported from BoardTest.java. The Java tests for null arguments
// (addPiece(null), isInsideBounds(null), movePiece(null, ...)) have no
// C++ equivalent: the parameters are references/values and can't be null.

// A "test fixture", like JUnit's @BeforeEach: every TEST_F gets a fresh board.
class BoardTest : public ::testing::Test {
protected:
    static constexpr int kWidth = 8;
    static constexpr int kHeight = 8;
    Board board{kWidth, kHeight};
};

// --- Bounds and initialization ---

TEST_F(BoardTest, NewBoardIsEmptyAndKeepsDimensions) {
    EXPECT_TRUE(board.isEmpty());
    EXPECT_EQ(board.width(), kWidth);
    EXPECT_EQ(board.height(), kHeight);
}

// Parameterized test, like JUnit's @ParameterizedTest + @CsvSource.
class BoardBoundsTest : public ::testing::TestWithParam<std::tuple<int, int, bool>> {};

TEST_P(BoardBoundsTest, IsInsideBoundsValidatesPositions) {
    const auto [row, col, expected] = GetParam();
    const Board board(8, 8);
    EXPECT_EQ(board.isInsideBounds(Position{row, col}), expected);
}

INSTANTIATE_TEST_SUITE_P(Corners_And_Outside, BoardBoundsTest,
                         ::testing::Values(std::tuple{0, 0, true}, std::tuple{7, 7, true},
                                           std::tuple{0, 7, true}, std::tuple{7, 0, true},
                                           std::tuple{-1, 4, false}, std::tuple{4, -1, false},
                                           std::tuple{8, 4, false}, std::tuple{4, 8, false}));

// --- Add piece ---

TEST_F(BoardTest, AddPieceToEmptyValidCell) {
    Piece* piece = board.addPiece(Color::White, PieceType::Pawn, Position{3, 3});

    ASSERT_NE(piece, nullptr);
    EXPECT_FALSE(board.isEmpty());
    EXPECT_EQ(board.pieceAt(Position{3, 3}), piece);
}

TEST_F(BoardTest, AddPieceOutOfBoundsFails) {
    EXPECT_EQ(board.addPiece(Color::White, PieceType::Pawn, Position{10, 10}), nullptr);
    EXPECT_TRUE(board.isEmpty());
}

TEST_F(BoardTest, AddPieceToOccupiedCellFails) {
    Piece* first = board.addPiece(Color::White, PieceType::Pawn, Position{2, 2});

    EXPECT_EQ(board.addPiece(Color::Black, PieceType::Knight, Position{2, 2}), nullptr);
    EXPECT_EQ(board.pieceAt(Position{2, 2}), first);
    EXPECT_EQ(std::ranges::distance(board.pieces()), 1);
}

// New: ids are per board and start from 0 (replaces the global PieceFactory counter).
TEST_F(BoardTest, IdsStartAtZeroForEachBoard) {
    EXPECT_EQ(board.addPiece(Color::White, PieceType::King, Position{7, 4})->id(), 0);
    EXPECT_EQ(board.addPiece(Color::Black, PieceType::King, Position{0, 4})->id(), 1);

    Board otherBoard(8, 8);
    EXPECT_EQ(otherBoard.addPiece(Color::White, PieceType::Rook, Position{7, 0})->id(), 0);
}

TEST_F(BoardTest, PieceByIdFindsPiece) {
    board.addPiece(Color::White, PieceType::King, Position{7, 4});
    Piece* queen = board.addPiece(Color::White, PieceType::Queen, Position{7, 3});

    EXPECT_EQ(board.pieceById(queen->id()), queen);
    EXPECT_EQ(board.pieceById(99), nullptr);
}

// --- Remove piece ---

TEST_F(BoardTest, RemovePieceCapturesIt) {
    Piece* piece = board.addPiece(Color::White, PieceType::Pawn, Position{4, 4});

    EXPECT_TRUE(board.removePiece(*piece));

    EXPECT_TRUE(board.isEmpty());
    EXPECT_FALSE(piece->isOnBoard()) << "Square should be cleared upon removal";
    EXPECT_EQ(piece->state(), State::Captured);
}

TEST_F(BoardTest, RemovePieceOfAnotherBoardOrTwiceFails) {
    Board otherBoard(8, 8);
    Piece* foreign = otherBoard.addPiece(Color::White, PieceType::Pawn, Position{4, 4});
    Piece* piece = board.addPiece(Color::White, PieceType::Pawn, Position{4, 4});

    EXPECT_FALSE(board.removePiece(*foreign));
    EXPECT_TRUE(board.removePiece(*piece));
    EXPECT_FALSE(board.removePiece(*piece));
}

// --- Query piece ---

TEST_F(BoardTest, PieceAtIgnoresCapturedPiece) {
    Piece* piece = board.addPiece(Color::White, PieceType::Pawn, Position{1, 1});
    board.removePiece(*piece);

    EXPECT_EQ(board.pieceAt(Position{1, 1}), nullptr);
}

// --- Move piece ---

TEST_F(BoardTest, MovePieceToEmptyDestination) {
    const Position start{0, 0};
    const Position end{0, 5};
    Piece* piece = board.addPiece(Color::Black, PieceType::Rook, start);

    EXPECT_TRUE(board.movePiece(*piece, end));

    EXPECT_EQ(piece->square(), end);
    EXPECT_EQ(board.pieceAt(start), nullptr);
    EXPECT_EQ(board.pieceAt(end), piece);
}

TEST_F(BoardTest, MovePieceToItsOwnSquareSucceeds) {
    const Position pos{3, 3};
    Piece* piece = board.addPiece(Color::White, PieceType::Queen, pos);

    EXPECT_TRUE(board.movePiece(*piece, pos));
}

TEST_F(BoardTest, MovePieceOnlyRelocatesWithoutResolvingCapture) {
    Piece* rook = board.addPiece(Color::White, PieceType::Rook, Position{0, 0});
    Piece* knight = board.addPiece(Color::Black, PieceType::Knight, Position{0, 4});

    EXPECT_TRUE(board.movePiece(*rook, Position{0, 4}));

    EXPECT_EQ(rook->square(), Position(0, 4));
    EXPECT_EQ(knight->square(), Position(0, 4)) << "Board must not silently capture";
    EXPECT_NE(knight->state(), State::Captured);
}

TEST_F(BoardTest, MovePieceOutOfBoundsFails) {
    Piece* piece = board.addPiece(Color::White, PieceType::Pawn, Position{2, 2});

    EXPECT_FALSE(board.movePiece(*piece, Position{-1, 5}));
    EXPECT_EQ(piece->square(), Position(2, 2));
}

TEST_F(BoardTest, MoveCapturedPieceFails) {
    Piece* piece = board.addPiece(Color::White, PieceType::Pawn, Position{2, 2});
    board.removePiece(*piece);

    EXPECT_FALSE(board.movePiece(*piece, Position{3, 3}));
}

// New: pointers to pieces stay valid while the board adds more pieces.
TEST_F(BoardTest, PiecePointersSurviveAddingManyPieces) {
    Piece* first = board.addPiece(Color::White, PieceType::King, Position{0, 0});

    for (int col = 1; col < kWidth; ++col) {
        for (int row = 0; row < kHeight; ++row) {
            board.addPiece(Color::Black, PieceType::Pawn, Position{row, col});
        }
    }

    EXPECT_EQ(first->type(), PieceType::King);
    EXPECT_EQ(board.pieceAt(Position{0, 0}), first);
}

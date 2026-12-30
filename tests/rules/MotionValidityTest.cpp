#include "kfchess/rules/MotionValidity.h"

#include <gtest/gtest.h>

using namespace kfchess;

// Ported from MotionValidityTest.java. The Java tests replaced Board with a
// Mockito mock; here Board is a cheap concrete class, so the tests use a real
// board with real pieces on it.

class MotionValidityTest : public ::testing::Test {
protected:
    Board board{8, 8};
};

// --- Sliding pieces: path blocking ---

TEST_F(MotionValidityTest, SlidingPieceWithClearPathIsValid) {
    const Piece* rook = board.addPiece(Color::White, PieceType::Rook, Position{0, 0});

    EXPECT_TRUE(isValidMove(board, *rook, Position{0, 4}));
}

TEST_F(MotionValidityTest, SlidingPieceWithBlockedPathIsInvalid) {
    const Piece* rook = board.addPiece(Color::White, PieceType::Rook, Position{0, 0});
    board.addPiece(Color::Black, PieceType::Pawn, Position{0, 2});

    EXPECT_FALSE(isValidMove(board, *rook, Position{0, 4}))
        << "Should be invalid because the path is blocked at (0,2)";
}

// New: the piece on the destination itself doesn't block (it would be captured).
TEST_F(MotionValidityTest, SlidingPieceMayReachOccupiedDestination) {
    const Piece* bishop = board.addPiece(Color::White, PieceType::Bishop, Position{7, 2});
    board.addPiece(Color::Black, PieceType::Knight, Position{4, 5});

    EXPECT_TRUE(isValidMove(board, *bishop, Position{4, 5}));
}

// New: a knight jumps over pieces.
TEST_F(MotionValidityTest, KnightIgnoresPiecesInBetween) {
    const Piece* knight = board.addPiece(Color::White, PieceType::Knight, Position{7, 1});
    board.addPiece(Color::White, PieceType::Pawn, Position{6, 1});
    board.addPiece(Color::White, PieceType::Pawn, Position{6, 2});

    EXPECT_TRUE(isValidMove(board, *knight, Position{5, 2}));
}

// --- Pawn contextual obstacles ---

TEST_F(MotionValidityTest, PawnDoubleStepBlockedIsInvalid) {
    const Piece* pawn = board.addPiece(Color::White, PieceType::Pawn, Position{6, 4});
    board.addPiece(Color::Black, PieceType::Pawn, Position{5, 4});

    EXPECT_FALSE(isValidMove(board, *pawn, Position{4, 4}))
        << "Pawn double-step should fail if the skipped square contains a piece";
}

TEST_F(MotionValidityTest, PawnDoubleStepClearIsValid) {
    const Piece* pawn = board.addPiece(Color::White, PieceType::Pawn, Position{6, 4});

    EXPECT_TRUE(isValidMove(board, *pawn, Position{4, 4}));
}

// New: a pawn captures diagonally only when something stands there.
TEST_F(MotionValidityTest, PawnCapturesDiagonallyOnlyOntoAPiece) {
    const Piece* pawn = board.addPiece(Color::Black, PieceType::Pawn, Position{1, 3});
    EXPECT_FALSE(isValidMove(board, *pawn, Position{2, 4}));

    board.addPiece(Color::White, PieceType::Bishop, Position{2, 4});
    EXPECT_TRUE(isValidMove(board, *pawn, Position{2, 4}));
}

// --- Invalid geometry safeguard ---

TEST_F(MotionValidityTest, InvalidGeometryIsInvalid) {
    const Piece* bishop = board.addPiece(Color::White, PieceType::Bishop, Position{0, 0});

    EXPECT_FALSE(isValidMove(board, *bishop, Position{0, 5}));
}

// New: a captured piece can't move.
TEST_F(MotionValidityTest, CapturedPieceCannotMove) {
    Piece* rook = board.addPiece(Color::White, PieceType::Rook, Position{0, 0});
    board.removePiece(*rook);

    EXPECT_FALSE(isValidMove(board, *rook, Position{0, 4}));
}

// The bot asks what a slider could reach once the piece in the way has left.
TEST_F(MotionValidityTest, PathIgnoresTheGivenSquareOnly) {
    board.addPiece(Color::White, PieceType::Pawn, Position{0, 2});

    EXPECT_FALSE(isPathClear(board, Position{0, 0}, Position{0, 4}));
    EXPECT_TRUE(isPathClear(board, Position{0, 0}, Position{0, 4}, Position{0, 2}));

    board.addPiece(Color::White, PieceType::Pawn, Position{0, 3});
    EXPECT_FALSE(isPathClear(board, Position{0, 0}, Position{0, 4}, Position{0, 2}));
}

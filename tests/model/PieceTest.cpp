#include "kfchess/model/Piece.h"

#include <gtest/gtest.h>

using namespace kfchess;

TEST(PieceTest, NewPieceIsIdleOnItsSquare) {
    const Piece piece(3, Color::White, PieceType::Pawn, Position{6, 4});

    EXPECT_EQ(piece.id(), 3);
    EXPECT_EQ(piece.color(), Color::White);
    EXPECT_EQ(piece.type(), PieceType::Pawn);
    EXPECT_EQ(piece.state(), State::Idle);
    ASSERT_TRUE(piece.isOnBoard());
    EXPECT_EQ(*piece.square(), Position(6, 4));
}

TEST(PieceTest, CaptureRemovesFromBoard) {
    Piece piece(1, Color::Black, PieceType::Knight, Position{0, 1});

    piece.capture();

    EXPECT_FALSE(piece.isOnBoard());
    EXPECT_EQ(piece.state(), State::Captured);
}

TEST(PieceTest, SetSquareMovesPiece) {
    Piece piece(1, Color::Black, PieceType::Rook, Position{0, 0});

    piece.setSquare(Position{3, 0});

    EXPECT_EQ(piece.square(), Position(3, 0));
}

TEST(PieceTest, PromoteChangesType) {
    Piece piece(5, Color::White, PieceType::Pawn, Position{0, 2});

    piece.promote(PieceType::Queen);

    EXPECT_EQ(piece.type(), PieceType::Queen);
    EXPECT_EQ(piece.color(), Color::White);
}

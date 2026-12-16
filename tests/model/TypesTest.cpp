#include "kfchess/model/Types.h"

#include <gtest/gtest.h>

using namespace kfchess;

TEST(MoveResultTest, OnlySuccessIsValid) {
    EXPECT_TRUE(MoveResult{MoveStatus::Success}.isValid());

    for (MoveStatus status : {MoveStatus::OutOfBounds, MoveStatus::SameColorOccupied,
                              MoveStatus::InvalidMove, MoveStatus::PieceAlreadyInMotion,
                              MoveStatus::GameOver, MoveStatus::AnotherPieceJumping}) {
        EXPECT_FALSE(MoveResult{status}.isValid()) << "status: " << status;
    }
}

TEST(TypesTest, EnumsHaveReadableNames) {
    EXPECT_EQ(kfchess::toString(State::LongRest), "LongRest");
    EXPECT_EQ(kfchess::toString(MoveStatus::SameColorOccupied), "SameColorOccupied");
}

TEST(TypesTest, ColorCharsRoundTripAndIgnoreCase) {
    for (Color color : {Color::White, Color::Black}) {
        EXPECT_EQ(colorFromChar(toChar(color)), color);
    }
    EXPECT_EQ(colorFromChar('W'), Color::White);
    EXPECT_EQ(colorFromChar('x'), std::nullopt);
}

TEST(TypesTest, PieceTypeCharsRoundTripAndIgnoreCase) {
    for (PieceType type : {PieceType::King, PieceType::Queen, PieceType::Rook,
                           PieceType::Bishop, PieceType::Knight, PieceType::Pawn}) {
        EXPECT_EQ(pieceTypeFromChar(toChar(type)), type) << "type: " << type;
    }
    EXPECT_EQ(pieceTypeFromChar('n'), PieceType::Knight);
    EXPECT_EQ(pieceTypeFromChar('Z'), std::nullopt);
}

TEST(TypesTest, OppositeColor) {
    EXPECT_EQ(opposite(Color::White), Color::Black);
    EXPECT_EQ(opposite(Color::Black), Color::White);
}

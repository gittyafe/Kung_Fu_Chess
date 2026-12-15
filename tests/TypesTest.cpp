#include "kfchess/Types.h"

#include <gtest/gtest.h>

using kfchess::MoveResult;
using kfchess::MoveStatus;
using kfchess::State;

TEST(MoveResultTest, OnlySuccessIsValid) {
    EXPECT_TRUE(MoveResult{MoveStatus::Success}.isValid());

    for (MoveStatus status : {MoveStatus::OutOfBounds, MoveStatus::SameColorOccupied,
                              MoveStatus::InvalidMove, MoveStatus::PieceAlreadyInMotion,
                              MoveStatus::GameOver, MoveStatus::AnotherPieceMoving}) {
        EXPECT_FALSE(MoveResult{status}.isValid()) << "status: " << status;
    }
}

TEST(TypesTest, EnumsHaveReadableNames) {
    EXPECT_EQ(kfchess::toString(State::LongRest), "LongRest");
    EXPECT_EQ(kfchess::toString(MoveStatus::SameColorOccupied), "SameColorOccupied");
}

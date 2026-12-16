#include "kfchess/model/MovingPiece.h"

#include <gtest/gtest.h>

using kfchess::MovingPiece;
using kfchess::Position;

// Ported from MovingPieceTest.java:
// "Should correctly decrement time left and recognize when time is up".
TEST(MovingPieceTest, DecrementTimeLeftUntilTimeIsUp) {
    MovingPiece movingPiece{.pieceId = 1, .destination = Position{0, 2}, .timeLeftMs = 100};

    movingPiece.decrementTimeLeft(40);
    EXPECT_EQ(movingPiece.timeLeftMs, 60);
    EXPECT_FALSE(movingPiece.isTimeUp());

    movingPiece.decrementTimeLeft(60);
    EXPECT_EQ(movingPiece.timeLeftMs, 0);
    EXPECT_TRUE(movingPiece.isTimeUp());

    movingPiece.decrementTimeLeft(10);
    EXPECT_TRUE(movingPiece.isTimeUp());
}

TEST(MovingPieceTest, RestHasNoDestination) {
    const MovingPiece rest{.pieceId = 7, .timeLeftMs = 4000};

    EXPECT_FALSE(rest.destination.has_value());
    EXPECT_FALSE(rest.isJump);
}

TEST(MovingPieceTest, ProgressGoesFromZeroToOne) {
    MovingPiece timer{.pieceId = 1, .destination = std::nullopt, .timeLeftMs = 2000,
                      .isJump = false, .durationMs = 2000};
    EXPECT_FLOAT_EQ(timer.progress(), 0.0f);

    timer.decrementTimeLeft(500);
    EXPECT_FLOAT_EQ(timer.progress(), 0.25f);

    timer.decrementTimeLeft(2000);  // past the end
    EXPECT_FLOAT_EQ(timer.progress(), 1.0f);
}

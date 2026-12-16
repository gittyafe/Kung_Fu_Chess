#include "kfchess/realtime/RealTimeArbiter.h"

#include <gtest/gtest.h>

using namespace kfchess;

// Ported from RealTimeArbiterTest.java, plus rests, piece states,
// activeMotionOf and the order of finished timers, which had no tests.

class RealTimeArbiterTest : public ::testing::Test {
protected:
    RealTimeArbiter arbiter;
    Piece piece{1, Color::White, PieceType::Pawn, Position{3, 3}};
};

// --- Motion ---

// "Setting active motion should activate state and calculate correct MS duration"
TEST_F(RealTimeArbiterTest, MotionLastsOneSecondPerCell) {
    arbiter.startMotion(piece, Position{6, 3}, 3);

    EXPECT_TRUE(arbiter.hasActiveMotion());
    EXPECT_FALSE(arbiter.hasActiveJump());

    EXPECT_TRUE(arbiter.advance(2999).empty());
    EXPECT_TRUE(arbiter.hasActiveMotion());

    const auto finished = arbiter.advance(1);
    ASSERT_EQ(finished.size(), 1u);
    EXPECT_FALSE(finished[0].isJump);
    EXPECT_EQ(finished[0].pieceId, piece.id());
    EXPECT_EQ(finished[0].destination, Position(6, 3));
    EXPECT_FALSE(arbiter.hasActiveMotion());
}

TEST_F(RealTimeArbiterTest, StartMotionSetsMovingState) {
    arbiter.startMotion(piece, Position{4, 3}, 1);

    EXPECT_EQ(piece.state(), State::Moving);
}

// --- Jump ---

// "Setting active jump should activate state and expire exactly after 1000ms"
TEST_F(RealTimeArbiterTest, JumpExpiresAfterOneSecond) {
    arbiter.startJump(piece);

    EXPECT_TRUE(arbiter.hasActiveJump());
    EXPECT_FALSE(arbiter.hasActiveMotion());
    EXPECT_EQ(piece.state(), State::Jumping);

    EXPECT_TRUE(arbiter.advance(500).empty());

    const auto finished = arbiter.advance(500);
    ASSERT_EQ(finished.size(), 1u);
    EXPECT_TRUE(finished[0].isJump);
    EXPECT_EQ(finished[0].destination, Position(3, 3)) << "A jump lands where it started";
    EXPECT_FALSE(arbiter.hasActiveJump());
}

// --- Rests ---

TEST_F(RealTimeArbiterTest, ShortRestLastsOneSecond) {
    arbiter.startShortRest(piece);
    EXPECT_EQ(piece.state(), State::ShortRest);

    EXPECT_TRUE(arbiter.advance(kShortRestMs - 1).empty());
    const auto finished = arbiter.advance(1);

    ASSERT_EQ(finished.size(), 1u);
    EXPECT_FALSE(finished[0].destination.has_value()) << "A rest has no destination";
}

TEST_F(RealTimeArbiterTest, LongRestLastsFourSeconds) {
    arbiter.startLongRest(piece);
    EXPECT_EQ(piece.state(), State::LongRest);

    EXPECT_TRUE(arbiter.advance(3999).empty());
    EXPECT_EQ(arbiter.advance(1).size(), 1u);
}

// --- Lookup ---

TEST_F(RealTimeArbiterTest, ActiveMotionOfFindsMovesAndJumpsButNotRests) {
    Piece jumper{2, Color::Black, PieceType::Knight, Position{0, 1}};
    Piece rester{3, Color::Black, PieceType::Rook, Position{0, 0}};

    arbiter.startMotion(piece, Position{4, 3}, 1);
    arbiter.startJump(jumper);
    arbiter.startLongRest(rester);

    ASSERT_NE(arbiter.activeMotionOf(piece.id()), nullptr);
    EXPECT_EQ(arbiter.activeMotionOf(piece.id())->destination, Position(4, 3));
    ASSERT_NE(arbiter.activeMotionOf(jumper.id()), nullptr);
    EXPECT_TRUE(arbiter.activeMotionOf(jumper.id())->isJump);
    EXPECT_EQ(arbiter.activeMotionOf(rester.id()), nullptr);
    EXPECT_EQ(arbiter.activeMotionOf(99), nullptr);
}

// --- Order of finished timers ---

// GameEngine relies on this order: arrivals are resolved before jumps land.
TEST_F(RealTimeArbiterTest, FinishedTimersComeMovesThenJumpsThenRests) {
    Piece jumper{2, Color::Black, PieceType::Knight, Position{0, 1}};
    Piece rester{3, Color::Black, PieceType::Rook, Position{0, 0}};

    // Started in the "wrong" order on purpose; all end at exactly 1000 ms.
    arbiter.startShortRest(rester);
    arbiter.startJump(jumper);
    arbiter.startMotion(piece, Position{4, 3}, 1);

    const auto finished = arbiter.advance(1000);

    ASSERT_EQ(finished.size(), 3u);
    EXPECT_EQ(finished[0].pieceId, piece.id());
    EXPECT_EQ(finished[1].pieceId, jumper.id());
    EXPECT_EQ(finished[2].pieceId, rester.id());
}

TEST_F(RealTimeArbiterTest, OnlyExpiredTimersAreRemoved) {
    Piece slow{2, Color::White, PieceType::Rook, Position{7, 0}};
    arbiter.startMotion(piece, Position{4, 3}, 1);
    arbiter.startMotion(slow, Position{2, 0}, 5);

    EXPECT_EQ(arbiter.advance(1000).size(), 1u);
    EXPECT_TRUE(arbiter.hasActiveMotion());
    EXPECT_NE(arbiter.activeMotionOf(slow.id()), nullptr);
    EXPECT_EQ(arbiter.activeMotionOf(piece.id()), nullptr);
}

TEST_F(RealTimeArbiterTest, TimerOfFindsRestsToo) {
    arbiter.startLongRest(piece);

    EXPECT_EQ(arbiter.activeMotionOf(piece.id()), nullptr);
    const MovingPiece* rest = arbiter.timerOf(piece.id());
    ASSERT_NE(rest, nullptr);
    EXPECT_EQ(rest->durationMs, kLongRestMs);

    arbiter.advance(kLongRestMs / 2);
    EXPECT_FLOAT_EQ(arbiter.timerOf(piece.id())->progress(), 0.5f);
}

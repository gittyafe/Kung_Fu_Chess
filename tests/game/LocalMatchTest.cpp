#include "LocalMatch.h"

#include <gtest/gtest.h>

using namespace kfgame;
using kfchess::Color;
using kfchess::Position;

namespace {

void run(LocalMatch& match, double ms, double frameMs = 20) {
    for (double t = 0; t < ms && !match.outcome(); t += frameMs) match.update(frameMs);
}

}  // namespace

TEST(LocalMatchTest, YouAreWhiteAgainstTheComputer) {
    const LocalMatch match;
    EXPECT_EQ(match.player(), Color::White);
    EXPECT_STREQ(match.nameOf(Color::White), "You");
    EXPECT_STREQ(match.nameOf(Color::Black), "Computer");
    EXPECT_TRUE(match.acceptsMoves());
}

TEST(LocalMatchTest, TheComputerMovesByItselfAndYourMovesArePlayed) {
    LocalMatch match;
    match.move(Position{6, 4}, Position{4, 4});
    run(match, 15000);
    EXPECT_FALSE(match.log().moves(Color::Black).empty());
    ASSERT_EQ(match.log().moves(Color::White).size(), 1u);
    EXPECT_EQ(match.log().moves(Color::White)[0].notation(), "e7e5");
}

// 60 frames a second are 16.67 ms each; the fractions must not be lost.
TEST(LocalMatchTest, FractionsOfAMillisecondAddUp) {
    LocalMatch match;
    for (int frame = 0; frame < 60; ++frame) match.update(1000.0 / 60);
    EXPECT_NEAR(match.snapshot().elapsedMs, 1000, 1);
}

TEST(LocalMatchTest, LosingAndPlayingAgain) {
    LocalMatch match;
    run(match, 600000);  // you never move, so the computer wins
    ASSERT_TRUE(match.outcome());
    EXPECT_EQ(match.outcome()->winner, Color::Black);
    EXPECT_EQ(match.outcome()->reason, "king");
    EXPECT_FALSE(match.acceptsMoves());

    const int before = match.gameNumber();
    match.playAgain();
    EXPECT_EQ(match.gameNumber(), before + 1);
    EXPECT_FALSE(match.outcome());
    EXPECT_TRUE(match.log().moves(Color::Black).empty());
    EXPECT_EQ(match.snapshot().pieces.size(), 32u);
    run(match, 15000);
    EXPECT_FALSE(match.log().moves(Color::Black).empty()) << "the computer plays the new game too";
}

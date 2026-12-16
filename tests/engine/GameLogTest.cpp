#include "kfchess/engine/GameEngine.h"
#include "kfchess/engine/GameLog.h"

#include <gtest/gtest.h>

using namespace kfchess;

// GameLog replaces Java's GameHistoryManager and ScoreManager, which had no tests.

TEST(GameLogTest, MovesAreKeptPerPlayer) {
    GameLog log;
    log.addMove({.timeMs = 1000, .color = Color::White, .from = {6, 4}, .to = {4, 4}});
    log.addMove({.timeMs = 1500, .color = Color::Black, .from = {1, 3}, .to = {3, 3}});
    log.addMove({.timeMs = 2000, .color = Color::White, .from = {7, 6}, .to = {5, 5}});

    ASSERT_EQ(log.moves(Color::White).size(), 2u);
    EXPECT_EQ(log.moves(Color::White)[1].notation(), "g8f6");
    ASSERT_EQ(log.moves(Color::Black).size(), 1u);
    EXPECT_EQ(log.moves(Color::Black)[0].notation(), "d2d4");
}

TEST(GameLogTest, CapturesAndScore) {
    GameLog log;
    log.addCapture({.captured = PieceType::Queen, .capturedBy = Color::White, .capturedColor = Color::Black});
    log.addCapture({.captured = PieceType::Pawn, .capturedBy = Color::White, .capturedColor = Color::Black});
    log.addCapture({.captured = PieceType::Rook, .capturedBy = Color::Black, .capturedColor = Color::White});

    EXPECT_EQ(log.captured(Color::White), (std::vector{PieceType::Queen, PieceType::Pawn}));
    EXPECT_EQ(log.score(Color::White), 10);
    EXPECT_EQ(log.score(Color::Black), 5);
}

TEST(GameLogTest, LosingAPieceToYourOwnLandingDoesNotScore) {
    GameLog log;
    log.addCapture({.captured = PieceType::Pawn, .capturedBy = Color::White, .capturedColor = Color::White});

    EXPECT_TRUE(log.captured(Color::White).empty());
    EXPECT_EQ(log.score(Color::White), 0);
}

TEST(GameLogTest, ClearEmptiesEverything) {
    GameLog log;
    log.addMove({.timeMs = 0, .color = Color::Black, .from = {1, 0}, .to = {2, 0}});
    log.addCapture({.captured = PieceType::Knight, .capturedBy = Color::Black, .capturedColor = Color::White});

    log.clear();

    EXPECT_TRUE(log.moves(Color::Black).empty());
    EXPECT_TRUE(log.captured(Color::Black).empty());
}

TEST(GameLogTest, FollowsARealGameThroughListeners) {
    Board board(8, 8);
    board.addPiece(Color::White, PieceType::Rook, Position{7, 0});
    board.addPiece(Color::Black, PieceType::Bishop, Position{5, 0});
    GameEngine engine(std::move(board));
    GameLog log;
    engine.addMoveListener([&](const MoveRecord& m) { log.addMove(m); });
    engine.addCaptureListener([&](const CaptureRecord& c) { log.addCapture(c); });

    ASSERT_TRUE(engine.requestMove(Position{7, 0}, Position{5, 0}).isValid());
    engine.advance(2000);

    ASSERT_EQ(log.moves(Color::White).size(), 1u);
    EXPECT_EQ(log.captured(Color::White), (std::vector{PieceType::Bishop}));
    EXPECT_EQ(log.score(Color::White), 3);
}

TEST(GameLogTest, PieceValues) {
    EXPECT_EQ(pieceValue(PieceType::Queen), 9);
    EXPECT_EQ(pieceValue(PieceType::Rook), 5);
    EXPECT_EQ(pieceValue(PieceType::Bishop), 3);
    EXPECT_EQ(pieceValue(PieceType::Knight), 3);
    EXPECT_EQ(pieceValue(PieceType::Pawn), 1);
    EXPECT_EQ(pieceValue(PieceType::King), 0);
}

TEST(GameLogTest, FormatClock) {
    EXPECT_EQ(formatClock(0), "00:00");
    EXPECT_EQ(formatClock(999), "00:00");
    EXPECT_EQ(formatClock(65'000), "01:05");
    EXPECT_EQ(formatClock(-5), "00:00");
}

#include "kfchess/engine/GameEngine.h"

#include <gtest/gtest.h>

#include <string>
#include <vector>

using namespace kfchess;

// Ported from GameEngineTest.java. The Java tests mocked Board and
// RealTimeArbiter; here every test drives a real 8x8 game through
// requestMove / requestJump / advance. Extra tests cover rests, the
// jump-dodge rule, listeners and snapshots.

namespace {

constexpr Position sq(int row, int column) { return Position{row, column}; }

}  // namespace

class GameEngineTest : public ::testing::Test {
protected:
    Board board{8, 8};

    // Adds pieces before the engine takes the board.
    Piece* add(Color color, PieceType type, Position square) {
        return board.addPiece(color, type, square);
    }

    GameEngine start() { return GameEngine(std::move(board)); }

    static const Piece& at(const GameEngine& engine, Position square) {
        const Piece* piece = engine.board().pieceAt(square);
        EXPECT_NE(piece, nullptr) << "no piece on " << square;
        return *piece;
    }
};

// --- Validation ---

// "A piece that is already moving/resting cannot be given a new move"
TEST_F(GameEngineTest, BusyPieceCannotMoveAgain) {
    add(Color::White, PieceType::Pawn, sq(6, 0));
    GameEngine engine = start();
    ASSERT_TRUE(engine.requestMove(sq(6, 0), sq(5, 0)).isValid());

    EXPECT_EQ(engine.requestMove(sq(6, 0), sq(4, 0)).status, MoveStatus::PieceAlreadyInMotion);
}

// "Kung-Fu chess: other pieces in motion do not block a new move"
TEST_F(GameEngineTest, OtherMovingPiecesDoNotBlock) {
    add(Color::White, PieceType::Pawn, sq(6, 0));
    add(Color::White, PieceType::Pawn, sq(6, 1));
    GameEngine engine = start();
    ASSERT_TRUE(engine.requestMove(sq(6, 1), sq(5, 1)).isValid());

    EXPECT_EQ(engine.requestMove(sq(6, 0), sq(5, 0)).status, MoveStatus::Success);
}

// "Validation fails fast once the game is over"
TEST_F(GameEngineTest, NoMovesAfterGameOver) {
    add(Color::White, PieceType::Rook, sq(0, 4));
    add(Color::Black, PieceType::King, sq(4, 4));
    add(Color::White, PieceType::Pawn, sq(6, 0));
    GameEngine engine = start();
    ASSERT_TRUE(engine.requestMove(sq(0, 4), sq(4, 4)).isValid());
    engine.advance(4000);
    ASSERT_TRUE(engine.isGameOver());

    EXPECT_EQ(engine.requestMove(sq(6, 0), sq(5, 0)).status, MoveStatus::GameOver);
    EXPECT_EQ(engine.requestJump(sq(6, 0)), MoveStatus::GameOver);
}

// "Should return OUT_OF_BOUNDS if source or destination positions are outside board dimensions"
TEST_F(GameEngineTest, OutOfBounds) {
    add(Color::White, PieceType::Rook, sq(0, 0));
    GameEngine engine = start();

    EXPECT_EQ(engine.requestMove(sq(0, 0), sq(8, 0)).status, MoveStatus::OutOfBounds);
    EXPECT_EQ(engine.requestMove(sq(-1, 0), sq(0, 0)).status, MoveStatus::OutOfBounds);
}

// "Should return SAME_COLOR_OCCUPIED if target cell contains a piece of the same team"
TEST_F(GameEngineTest, SameColorOccupied) {
    add(Color::White, PieceType::Rook, sq(0, 0));
    add(Color::White, PieceType::Pawn, sq(0, 1));
    GameEngine engine = start();

    EXPECT_EQ(engine.requestMove(sq(0, 0), sq(0, 1)).status, MoveStatus::SameColorOccupied);
}

TEST_F(GameEngineTest, EmptySourceOrIllegalShapeIsInvalid) {
    add(Color::White, PieceType::Rook, sq(0, 0));
    GameEngine engine = start();

    EXPECT_EQ(engine.requestMove(sq(3, 3), sq(4, 4)).status, MoveStatus::InvalidMove);
    EXPECT_EQ(engine.requestMove(sq(0, 0), sq(1, 1)).status, MoveStatus::InvalidMove);
    EXPECT_EQ(at(engine, sq(0, 0)).state(), State::Idle);
}

// --- Moving, landing and resting ---

TEST_F(GameEngineTest, MoveTakesOneSecondPerCellThenLongRest) {
    add(Color::White, PieceType::Rook, sq(7, 0));
    GameEngine engine = start();
    ASSERT_TRUE(engine.requestMove(sq(7, 0), sq(4, 0)).isValid());
    EXPECT_EQ(at(engine, sq(7, 0)).state(), State::Moving);

    engine.advance(2999);
    EXPECT_EQ(at(engine, sq(7, 0)).state(), State::Moving);  // still on its source square

    engine.advance(1);
    EXPECT_EQ(engine.board().pieceAt(sq(7, 0)), nullptr);
    EXPECT_EQ(at(engine, sq(4, 0)).state(), State::LongRest);

    engine.advance(kLongRestMs);
    EXPECT_EQ(at(engine, sq(4, 0)).state(), State::Idle);
}

// "When moving piece arrives at destination containing King, game should flag as over"
TEST_F(GameEngineTest, CapturingTheKingEndsTheGame) {
    const Piece* rook = add(Color::White, PieceType::Rook, sq(0, 4));
    const Piece* king = add(Color::Black, PieceType::King, sq(4, 4));
    GameEngine engine = start();
    ASSERT_TRUE(engine.requestMove(sq(0, 4), sq(4, 4)).isValid());

    engine.advance(4000);

    EXPECT_TRUE(engine.isGameOver());
    EXPECT_EQ(king->state(), State::Captured);
    EXPECT_EQ(rook->square(), sq(4, 4));
}

TEST_F(GameEngineTest, CapturingAnotherPieceDoesNotEndTheGame) {
    add(Color::White, PieceType::Rook, sq(0, 4));
    const Piece* knight = add(Color::Black, PieceType::Knight, sq(4, 4));
    GameEngine engine = start();
    ASSERT_TRUE(engine.requestMove(sq(0, 4), sq(4, 4)).isValid());

    engine.advance(4000);

    EXPECT_FALSE(engine.isGameOver());
    EXPECT_FALSE(knight->isOnBoard());
}

// "White Pawn reaching index row 0 should promote to Queen"
TEST_F(GameEngineTest, PawnsPromoteOnTheLastRow) {
    add(Color::White, PieceType::Pawn, sq(1, 5));
    add(Color::Black, PieceType::Pawn, sq(6, 2));
    GameEngine engine = start();
    ASSERT_TRUE(engine.requestMove(sq(1, 5), sq(0, 5)).isValid());
    ASSERT_TRUE(engine.requestMove(sq(6, 2), sq(7, 2)).isValid());

    engine.advance(1000);

    EXPECT_EQ(at(engine, sq(0, 5)).type(), PieceType::Queen);
    EXPECT_EQ(at(engine, sq(7, 2)).type(), PieceType::Queen);
}

TEST_F(GameEngineTest, PawnElsewhereIsNotPromoted) {
    add(Color::White, PieceType::Pawn, sq(6, 5));
    GameEngine engine = start();
    ASSERT_TRUE(engine.requestMove(sq(6, 5), sq(5, 5)).isValid());

    engine.advance(1000);

    EXPECT_EQ(at(engine, sq(5, 5)).type(), PieceType::Pawn);
}

// --- Listeners ---

// "A completed move is logged with its source and destination squares"
TEST_F(GameEngineTest, CompletedMoveIsReportedWithNotation) {
    add(Color::White, PieceType::Pawn, sq(6, 4));
    GameEngine engine = start();
    std::vector<MoveRecord> moves;
    engine.addMoveListener([&](const MoveRecord& move) { moves.push_back(move); });
    ASSERT_TRUE(engine.requestMove(sq(6, 4), sq(4, 4)).isValid());

    engine.advance(1500);
    EXPECT_TRUE(moves.empty());
    engine.advance(500);

    ASSERT_EQ(moves.size(), 1u);
    EXPECT_EQ(moves[0].notation(), "e7e5");
    EXPECT_EQ(moves[0].color, Color::White);
    EXPECT_EQ(moves[0].timeMs, 2000);
}

TEST_F(GameEngineTest, CaptureIsReported) {
    add(Color::White, PieceType::Rook, sq(0, 4));
    add(Color::Black, PieceType::Bishop, sq(2, 4));
    GameEngine engine = start();
    std::vector<CaptureRecord> captures;
    engine.addCaptureListener([&](const CaptureRecord& c) { captures.push_back(c); });
    ASSERT_TRUE(engine.requestMove(sq(0, 4), sq(2, 4)).isValid());

    engine.advance(2000);

    ASSERT_EQ(captures.size(), 1u);
    EXPECT_EQ(captures[0].captured, PieceType::Bishop);
    EXPECT_EQ(captures[0].capturedBy, Color::White);
    EXPECT_EQ(captures[0].capturedColor, Color::Black);
}

// --- Jumps ---

// "Jump request on valid idle piece should update RealTimeEngine state"
TEST_F(GameEngineTest, JumpThenShortRestThenIdle) {
    add(Color::Black, PieceType::Knight, sq(2, 2));
    GameEngine engine = start();

    EXPECT_EQ(engine.requestJump(sq(2, 2)), MoveStatus::Success);
    EXPECT_EQ(at(engine, sq(2, 2)).state(), State::Jumping);

    engine.advance(kJumpMs);
    EXPECT_EQ(at(engine, sq(2, 2)).state(), State::ShortRest);

    engine.advance(kShortRestMs);
    EXPECT_EQ(at(engine, sq(2, 2)).state(), State::Idle);
}

// Java allowed one jump on the whole board at a time ("Only one jump may be
// active at a time"), which let one player block the other's dodge.
// Now the limit is one piece in the air per player.
TEST_F(GameEngineTest, EachPlayerMayHaveOnePieceInTheAir) {
    add(Color::Black, PieceType::Knight, sq(2, 2));
    add(Color::Black, PieceType::Queen, sq(2, 3));
    add(Color::White, PieceType::Knight, sq(5, 5));
    GameEngine engine = start();
    ASSERT_EQ(engine.requestJump(sq(2, 2)), MoveStatus::Success);

    EXPECT_EQ(engine.requestJump(sq(2, 3)), MoveStatus::AnotherPieceJumping);
    EXPECT_EQ(at(engine, sq(2, 3)).state(), State::Idle);
    EXPECT_EQ(engine.requestJump(sq(5, 5)), MoveStatus::Success);  // the opponent still can
}

TEST_F(GameEngineTest, PlayerMayJumpAgainOnceTheJumpEnds) {
    add(Color::Black, PieceType::Knight, sq(2, 2));
    add(Color::Black, PieceType::Queen, sq(2, 3));
    GameEngine engine = start();
    ASSERT_EQ(engine.requestJump(sq(2, 2)), MoveStatus::Success);

    engine.advance(kJumpMs);  // the knight lands and rests

    EXPECT_EQ(engine.requestJump(sq(2, 3)), MoveStatus::Success);
}

TEST_F(GameEngineTest, JumpingPieceCannotJumpAgain) {
    add(Color::Black, PieceType::Knight, sq(2, 2));
    GameEngine engine = start();
    ASSERT_EQ(engine.requestJump(sq(2, 2)), MoveStatus::Success);

    EXPECT_EQ(engine.requestJump(sq(2, 2)), MoveStatus::PieceAlreadyInMotion);
}

// "Jumping on an empty square is invalid"
TEST_F(GameEngineTest, JumpOnEmptySquareIsInvalid) {
    GameEngine engine = start();

    EXPECT_EQ(engine.requestJump(sq(2, 2)), MoveStatus::InvalidMove);
    EXPECT_EQ(engine.requestJump(sq(9, 2)), MoveStatus::OutOfBounds);
}

TEST_F(GameEngineTest, BusyPieceCannotJump) {
    add(Color::White, PieceType::Rook, sq(7, 0));
    GameEngine engine = start();
    ASSERT_TRUE(engine.requestMove(sq(7, 0), sq(5, 0)).isValid());

    EXPECT_EQ(engine.requestJump(sq(7, 0)), MoveStatus::PieceAlreadyInMotion);
}

TEST_F(GameEngineTest, AttackerLandingOnAJumperIsCaptured) {
    const Piece* rook = add(Color::White, PieceType::Rook, sq(0, 4));
    const Piece* knight = add(Color::Black, PieceType::Knight, sq(1, 4));
    GameEngine engine = start();
    std::vector<CaptureRecord> captures;
    engine.addCaptureListener([&](const CaptureRecord& c) { captures.push_back(c); });
    ASSERT_TRUE(engine.requestMove(sq(0, 4), sq(1, 4)).isValid());
    engine.advance(500);
    ASSERT_EQ(engine.requestJump(sq(1, 4)), MoveStatus::Success);

    engine.advance(500);  // the rook lands while the knight is in the air

    EXPECT_FALSE(rook->isOnBoard());
    EXPECT_EQ(knight->square(), sq(1, 4));
    ASSERT_EQ(captures.size(), 1u);
    EXPECT_EQ(captures[0].captured, PieceType::Rook);
    EXPECT_EQ(captures[0].capturedBy, Color::Black);
}

// --- Snapshot ---

TEST_F(GameEngineTest, SnapshotShowsWhereMovingPiecesAreHeading) {
    add(Color::White, PieceType::Rook, sq(7, 0));
    add(Color::Black, PieceType::King, sq(0, 4));
    GameEngine engine = start();
    ASSERT_TRUE(engine.requestMove(sq(7, 0), sq(3, 0)).isValid());

    const GameSnapshot snap = engine.snapshot();

    EXPECT_FALSE(snap.isGameOver);
    ASSERT_EQ(snap.pieces.size(), 2u);
    EXPECT_EQ(snap.pieces[0].square, sq(7, 0));
    EXPECT_EQ(snap.pieces[0].target, sq(3, 0));
    EXPECT_EQ(snap.pieces[0].state, State::Moving);
    EXPECT_EQ(snap.pieces[1].square, sq(0, 4));
    EXPECT_EQ(snap.pieces[1].target, sq(0, 4));
}

TEST_F(GameEngineTest, SnapshotLeavesOutCapturedPieces) {
    add(Color::White, PieceType::Rook, sq(0, 4));
    add(Color::Black, PieceType::King, sq(4, 4));
    GameEngine engine = start();
    ASSERT_TRUE(engine.requestMove(sq(0, 4), sq(4, 4)).isValid());
    engine.advance(4000);

    const GameSnapshot snap = engine.snapshot();

    EXPECT_TRUE(snap.isGameOver);
    ASSERT_EQ(snap.pieces.size(), 1u);
    EXPECT_EQ(snap.pieces[0].type, PieceType::Rook);
}

TEST_F(GameEngineTest, SnapshotReportsProgressOfMovesAndRests) {
    add(Color::White, PieceType::Rook, sq(7, 0));
    GameEngine engine = start();
    ASSERT_TRUE(engine.requestMove(sq(7, 0), sq(3, 0)).isValid());

    EXPECT_FLOAT_EQ(engine.snapshot().pieces[0].progress, 0.0f);
    engine.advance(1000);
    EXPECT_FLOAT_EQ(engine.snapshot().pieces[0].progress, 0.25f);

    engine.advance(3000);  // lands; time left over in a call isn't carried into the rest
    engine.advance(kLongRestMs / 4);
    const PieceSnapshot rook = engine.snapshot().pieces[0];
    EXPECT_EQ(rook.state, State::LongRest);
    EXPECT_EQ(rook.target, sq(3, 0));
    EXPECT_FLOAT_EQ(rook.progress, 0.25f);
}

// --- Online support ---

TEST_F(GameEngineTest, CapturingTheKingNamesTheWinner) {
    add(Color::White, PieceType::Rook, sq(7, 0));
    add(Color::Black, PieceType::King, sq(4, 0));
    GameEngine engine = start();

    ASSERT_EQ(engine.requestMove(sq(7, 0), sq(4, 0)).status, MoveStatus::Success);
    engine.advance(3000);

    EXPECT_TRUE(engine.isGameOver());
    EXPECT_EQ(engine.winner(), Color::White);
    EXPECT_EQ(engine.snapshot().winner, Color::White);
}

TEST_F(GameEngineTest, NextEventIsTheSoonestTimer) {
    add(Color::White, PieceType::Rook, sq(7, 0));
    add(Color::White, PieceType::Rook, sq(7, 7));
    GameEngine engine = start();
    EXPECT_EQ(engine.msUntilNextEvent(), std::nullopt);

    engine.requestMove(sq(7, 0), sq(4, 0));  // 3000 ms
    engine.requestJump(sq(7, 7));            // 1000 ms
    EXPECT_EQ(engine.msUntilNextEvent(), 1000);

    engine.advance(400);
    EXPECT_EQ(engine.msUntilNextEvent(), 600);
}

TEST_F(GameEngineTest, SnapshotCarriesTimesForTheBrowser) {
    add(Color::White, PieceType::Rook, sq(7, 0));
    GameEngine engine = start();
    engine.requestMove(sq(7, 0), sq(4, 0));
    engine.advance(1000);

    const GameSnapshot snapshot = engine.snapshot();
    EXPECT_EQ(snapshot.elapsedMs, 1000);
    ASSERT_EQ(snapshot.pieces.size(), 1u);
    EXPECT_EQ(snapshot.pieces[0].remainingMs, 2000);
    EXPECT_EQ(snapshot.pieces[0].durationMs, 3000);
}

#include "kfchess/ai/Bot.h"

#include "kfchess/io/BoardLoader.h"
#include "kfchess/io/StandardBoard.h"

#include <gtest/gtest.h>

#include <algorithm>
#include <random>
#include <vector>

using namespace kfchess;

namespace {

constexpr Position sq(int row, int column) { return Position{row, column}; }

constexpr std::uint32_t kSeed = 7;

// Plays the bot (Black) for ms of game time, in small steps like a frame loop.
void play(GameEngine& engine, Bot& bot, int ms, int stepMs = 20) {
    for (int t = 0; t < ms && !engine.isGameOver(); t += stepMs) {
        engine.advance(stepMs);
        bot.update(engine, stepMs);
    }
}

const Piece* at(const GameEngine& engine, Position square) { return engine.board().pieceAt(square); }

}  // namespace

class BotTest : public ::testing::Test {
protected:
    Board board{8, 8};
    Bot bot{Color::Black, Bot::Settings{}, kSeed};

    GameEngine start() { return GameEngine(std::move(board)); }
};

// The jump-dodge: the attacker lands on a piece in the air and is captured.
TEST_F(BotTest, JumpsWhenAnAttackerIsAboutToLand) {
    board.addPiece(Color::Black, PieceType::Rook, sq(0, 0));
    board.addPiece(Color::Black, PieceType::King, sq(0, 7));
    board.addPiece(Color::White, PieceType::Queen, sq(1, 1));
    board.addPiece(Color::White, PieceType::King, sq(7, 7));
    GameEngine engine = start();
    ASSERT_TRUE(engine.requestMove(sq(1, 1), sq(0, 0)).isValid());

    play(engine, bot, 1500);

    const Piece* rook = at(engine, sq(0, 0));
    ASSERT_NE(rook, nullptr);
    EXPECT_EQ(rook->color(), Color::Black);
    EXPECT_TRUE(std::ranges::none_of(engine.board().pieces(), [](const Piece& p) {
        return p.type() == PieceType::Queen && p.isOnBoard();
    }));
}

// A piece that just moved rests for 4 s and can't dodge: a sure catch.
TEST_F(BotTest, TakesAPieceThatIsResting) {
    board.addPiece(Color::Black, PieceType::Knight, sq(0, 1));
    board.addPiece(Color::Black, PieceType::King, sq(0, 7));
    board.addPiece(Color::White, PieceType::Bishop, sq(5, 5));
    board.addPiece(Color::White, PieceType::King, sq(7, 0));
    GameEngine engine = start();
    ASSERT_TRUE(engine.requestMove(sq(5, 5), sq(2, 2)).isValid());

    play(engine, bot, 7000);

    const Piece* knight = at(engine, sq(2, 2));
    ASSERT_NE(knight, nullptr);
    EXPECT_EQ(knight->type(), PieceType::Knight);
    EXPECT_EQ(knight->color(), Color::Black);
}

// Taking a defended pawn with the queen would lose the queen.
TEST_F(BotTest, LeavesADefendedPawnAlone) {
    board.addPiece(Color::Black, PieceType::Queen, sq(0, 3));
    board.addPiece(Color::Black, PieceType::King, sq(0, 7));
    board.addPiece(Color::White, PieceType::Pawn, sq(4, 3));
    board.addPiece(Color::White, PieceType::Pawn, sq(5, 2));
    board.addPiece(Color::White, PieceType::King, sq(7, 7));
    GameEngine engine = start();

    play(engine, bot, 10000);

    const Piece* pawn = at(engine, sq(4, 3));
    ASSERT_NE(pawn, nullptr);
    EXPECT_EQ(pawn->color(), Color::White);
}

// A king that just moved can't get away from a rook on its row.
TEST_F(BotTest, TakesARestingKing) {
    board.addPiece(Color::Black, PieceType::Rook, sq(6, 1));
    board.addPiece(Color::Black, PieceType::King, sq(0, 7));
    board.addPiece(Color::White, PieceType::King, sq(7, 4));
    GameEngine engine = start();
    ASSERT_TRUE(engine.requestMove(sq(7, 4), sq(6, 4)).isValid());

    play(engine, bot, 6000);

    EXPECT_TRUE(engine.isGameOver());
    EXPECT_EQ(engine.winner(), Color::Black);
}

// Two attacks land together and only one piece may jump: the king jumps, and
// the knight moves away, even though the rook is already moving.
TEST_F(BotTest, EscapesWhenAnotherPieceNeedsTheJump) {
    board.addPiece(Color::Black, PieceType::King, sq(0, 7));
    board.addPiece(Color::Black, PieceType::Knight, sq(0, 0));
    board.addPiece(Color::Black, PieceType::Rook, sq(1, 4));
    board.addPiece(Color::White, PieceType::Rook, sq(3, 7));
    board.addPiece(Color::White, PieceType::Rook, sq(3, 0));
    board.addPiece(Color::White, PieceType::King, sq(7, 2));
    GameEngine engine = start();
    ASSERT_TRUE(engine.requestMove(sq(1, 4), sq(6, 4)).isValid());
    ASSERT_TRUE(engine.requestMove(sq(3, 7), sq(0, 7)).isValid());
    ASSERT_TRUE(engine.requestMove(sq(3, 0), sq(0, 0)).isValid());

    play(engine, bot, 1000);
    const Piece* knight = at(engine, sq(0, 0));
    ASSERT_NE(knight, nullptr);
    EXPECT_EQ(knight->state(), State::Moving);
    EXPECT_EQ(at(engine, sq(1, 4))->state(), State::Moving);

    play(engine, bot, 2500);
    EXPECT_FALSE(engine.isGameOver());
    EXPECT_TRUE(knight->isOnBoard());
}

// Both attacks land too soon to run from: the jump goes to the king.
TEST_F(BotTest, GivesTheJumpToTheMostValuablePiece) {
    board.addPiece(Color::Black, PieceType::Rook, sq(0, 0));
    board.addPiece(Color::Black, PieceType::King, sq(0, 7));
    board.addPiece(Color::White, PieceType::Queen, sq(1, 1));
    board.addPiece(Color::White, PieceType::Queen, sq(1, 6));
    board.addPiece(Color::White, PieceType::King, sq(7, 3));
    GameEngine engine = start();
    ASSERT_TRUE(engine.requestMove(sq(1, 1), sq(0, 0)).isValid());
    ASSERT_TRUE(engine.requestMove(sq(1, 6), sq(0, 7)).isValid());

    play(engine, bot, 1100);

    EXPECT_FALSE(engine.isGameOver());
    EXPECT_EQ(at(engine, sq(0, 7))->color(), Color::Black);
    EXPECT_EQ(at(engine, sq(0, 0))->color(), Color::White) << "the rook had no way out";
}

// It must not answer a move faster than a person could notice it.
TEST_F(BotTest, NoticesAnAttackOnlyAfterItsReactionTime) {
    board.addPiece(Color::Black, PieceType::Rook, sq(0, 0));
    board.addPiece(Color::Black, PieceType::King, sq(0, 7));
    board.addPiece(Color::White, PieceType::Queen, sq(1, 1));
    board.addPiece(Color::White, PieceType::King, sq(7, 6));
    GameEngine engine = start();
    ASSERT_TRUE(engine.requestMove(sq(1, 1), sq(0, 0)).isValid());

    const int reactionMs = Bot::Settings{}.reactionMs;
    play(engine, bot, reactionMs - 20);
    EXPECT_EQ(at(engine, sq(0, 0))->state(), State::Idle);
    play(engine, bot, 40);
    EXPECT_EQ(at(engine, sq(0, 0))->state(), State::Jumping);
}

// The rook leaves for a long move against our queen: take it before it lands.
TEST_F(BotTest, TakesAnAttackerBeforeItLands) {
    board.addPiece(Color::Black, PieceType::Queen, sq(0, 0));
    board.addPiece(Color::Black, PieceType::Bishop, sq(3, 2));
    board.addPiece(Color::Black, PieceType::King, sq(0, 7));
    board.addPiece(Color::White, PieceType::Rook, sq(5, 0));
    board.addPiece(Color::White, PieceType::King, sq(7, 6));
    GameEngine engine = start();
    ASSERT_TRUE(engine.requestMove(sq(5, 0), sq(0, 0)).isValid());

    play(engine, bot, 5500);

    ASSERT_NE(at(engine, sq(5, 0)), nullptr);
    EXPECT_EQ(at(engine, sq(5, 0))->type(), PieceType::Bishop);
    EXPECT_EQ(at(engine, sq(0, 0))->type(), PieceType::Queen);
}

// A defended queen that is idle could dodge, and then a pawn takes back; one that just jumped can't.
TEST_F(BotTest, TakesADefendedPieceOnlyWhenItCannotDodge) {
    for (const bool jumps : {false, true}) {
        Board position{8, 8};
        position.addPiece(Color::Black, PieceType::Rook, sq(3, 3));
        position.addPiece(Color::Black, PieceType::King, sq(0, 7));
        position.addPiece(Color::White, PieceType::Queen, sq(4, 3));
        position.addPiece(Color::White, PieceType::Pawn, sq(5, 2));
        position.addPiece(Color::White, PieceType::King, sq(7, 0));
        GameEngine engine(std::move(position));
        Bot player(Color::Black, Bot::Settings{}, kSeed);

        play(engine, player, 1200);
        if (jumps) {
            ASSERT_EQ(engine.requestJump(sq(4, 3)), MoveStatus::Success);
        }
        play(engine, player, 1900);  // it chooses at 2.0 s and would land at 3.0 s

        ASSERT_NE(at(engine, sq(4, 3)), nullptr);
        EXPECT_EQ(at(engine, sq(4, 3))->color(), jumps ? Color::Black : Color::White) << "jumps: " << jumps;
    }
}

TEST_F(BotTest, PlaysWhiteTooAndPromotes) {
    board.addPiece(Color::White, PieceType::Pawn, sq(1, 0));
    board.addPiece(Color::White, PieceType::King, sq(7, 0));
    board.addPiece(Color::Black, PieceType::King, sq(3, 7));
    GameEngine engine = start();
    Bot white(Color::White, Bot::Settings{}, kSeed);

    play(engine, white, 3500);

    ASSERT_NE(at(engine, sq(0, 0)), nullptr);
    EXPECT_EQ(at(engine, sq(0, 0))->type(), PieceType::Queen);
}

// The knight's only way out is where our own rook is about to land.
TEST_F(BotTest, DoesNotEscapeOntoASquareAFriendIsMovingTo) {
    board.addPiece(Color::Black, PieceType::King, sq(0, 7));
    board.addPiece(Color::Black, PieceType::Knight, sq(0, 0));
    board.addPiece(Color::Black, PieceType::Pawn, sq(1, 2));
    board.addPiece(Color::Black, PieceType::Rook, sq(2, 6));
    board.addPiece(Color::White, PieceType::Rook, sq(3, 7));
    board.addPiece(Color::White, PieceType::Rook, sq(3, 0));
    board.addPiece(Color::White, PieceType::King, sq(7, 2));
    GameEngine engine = start();
    ASSERT_TRUE(engine.requestMove(sq(2, 6), sq(2, 1)).isValid());
    ASSERT_TRUE(engine.requestMove(sq(3, 7), sq(0, 7)).isValid());
    ASSERT_TRUE(engine.requestMove(sq(3, 0), sq(0, 0)).isValid());

    play(engine, bot, 1500);

    EXPECT_EQ(at(engine, sq(0, 0))->state(), State::Idle);
}

// Two rooks can be caught on the way; only one of them is attacking something.
TEST_F(BotTest, PrefersToTakeTheAttacker) {
    board.addPiece(Color::Black, PieceType::Queen, sq(0, 0));
    board.addPiece(Color::Black, PieceType::Bishop, sq(3, 2));
    board.addPiece(Color::Black, PieceType::King, sq(0, 7));
    board.addPiece(Color::White, PieceType::Rook, sq(5, 0));
    board.addPiece(Color::White, PieceType::Rook, sq(5, 4));
    board.addPiece(Color::White, PieceType::King, sq(7, 6));
    GameEngine engine = start();
    ASSERT_TRUE(engine.requestMove(sq(5, 0), sq(0, 0)).isValid());
    ASSERT_TRUE(engine.requestMove(sq(5, 4), sq(0, 4)).isValid());

    play(engine, bot, 4500);

    ASSERT_NE(at(engine, sq(5, 0)), nullptr);
    EXPECT_EQ(at(engine, sq(5, 0))->type(), PieceType::Bishop);
}

TEST_F(BotTest, PushesPawnsForwardAsWhite) {
    board.addPiece(Color::White, PieceType::Pawn, sq(6, 0));
    board.addPiece(Color::White, PieceType::King, sq(7, 7));
    board.addPiece(Color::Black, PieceType::King, sq(0, 3));
    GameEngine engine = start();
    Bot white(Color::White, Bot::Settings{}, kSeed);

    play(engine, white, 4500);

    ASSERT_NE(at(engine, sq(4, 0)), nullptr) << "two squares are better than one";
}

TEST_F(BotTest, NeverMovesWhenTheGameIsOver) {
    board.addPiece(Color::Black, PieceType::Rook, sq(6, 1));
    board.addPiece(Color::Black, PieceType::King, sq(0, 7));
    board.addPiece(Color::White, PieceType::King, sq(7, 4));
    GameEngine engine = start();
    ASSERT_TRUE(engine.requestMove(sq(7, 4), sq(6, 4)).isValid());
    play(engine, bot, 6000);
    ASSERT_TRUE(engine.isGameOver());

    const GameSnapshot before = engine.snapshot();
    bot.update(engine, 1000);
    EXPECT_EQ(engine.snapshot().pieces.size(), before.pieces.size());
}

// With nothing to escape from: one piece at a time, and 2 to 5 seconds of rest between landing and the next move.
TEST(BotPaceTest, MovesOnePieceAtATimeAndWaitsBetweenMoves) {
    GameEngine engine(loadBoardCsv(kStandardBoardCsv));
    Bot bot(Color::Black, Bot::Settings{}, kSeed);
    constexpr int kStepMs = 20;
    int moves = 0;
    int landedAt = -1;
    bool wasMoving = false;
    for (int t = 0; t < 60000 && !engine.isGameOver(); t += kStepMs) {
        engine.advance(kStepMs);
        bot.update(engine, kStepMs);
        const GameSnapshot snapshot = engine.snapshot();
        const auto moving = std::ranges::count(snapshot.pieces, State::Moving, &PieceSnapshot::state);
        ASSERT_LE(moving, 1) << "at " << t << " ms";
        if (moving == 1 && !wasMoving) {
            ++moves;
            if (landedAt >= 0) {
                EXPECT_GE(t - landedAt, 2000 - kStepMs) << "move " << moves;
                EXPECT_LE(t - landedAt, 5300 + kStepMs) << "move " << moves;  // plus one look
            }
        } else if (moving == 0 && wasMoving) {
            landedAt = t;
        }
        wasMoving = moving == 1;
    }
    EXPECT_GE(moves, 6);
}

// Whole games between two bots: neither ever lands on its own piece.
TEST(BotGamesTest, NeverCapturesItsOwnPieces) {
    int captures = 0;
    for (std::uint32_t game = 0; game < 10; ++game) {
        GameEngine engine(loadBoardCsv(kStandardBoardCsv));
        engine.addCaptureListener([&](const CaptureRecord& capture) {
            ++captures;
            EXPECT_NE(capture.capturedBy, capture.capturedColor) << "game " << game;
        });
        Bot white(Color::White, Bot::Settings{}, game);
        Bot black(Color::Black, Bot::Settings{}, 100 + game);
        for (int t = 0; t < 120000 && !engine.isGameOver(); t += 40) {
            engine.advance(40);
            white.update(engine, 40);
            black.update(engine, 40);
        }
    }
    EXPECT_GT(captures, 20);
}

// Against a player who moves at random (captures first), the bot should win nearly always.
TEST(BotStrengthTest, BeatsARandomPlayer) {
    constexpr int kGames = 10;
    constexpr int kMaxGameMs = 300000;
    constexpr int kStepMs = 40;
    int wins = 0;
    for (int game = 0; game < kGames; ++game) {
        GameEngine engine(loadBoardCsv(kStandardBoardCsv));
        Bot bot(Color::Black, Bot::Settings{}, static_cast<std::uint32_t>(game));
        std::mt19937 random(static_cast<std::uint32_t>(1000 + game));
        int untilRandomMs = 500;

        for (int t = 0; t < kMaxGameMs && !engine.isGameOver(); t += kStepMs) {
            engine.advance(kStepMs);
            bot.update(engine, kStepMs);
            untilRandomMs -= kStepMs;
            if (untilRandomMs > 0) continue;
            untilRandomMs = std::uniform_int_distribution(250, 750)(random);

            std::vector<Position> mine;
            std::vector<Position> theirs;
            for (const PieceSnapshot& piece : engine.snapshot().pieces) {
                if (piece.color == Color::White && piece.state == State::Idle) mine.push_back(piece.square);
                if (piece.color == Color::Black) theirs.push_back(piece.square);
            }
            std::ranges::shuffle(mine, random);
            std::vector<Position> squares;
            for (int row = 0; row < 8; ++row) {
                for (int column = 0; column < 8; ++column) squares.push_back(sq(row, column));
            }
            bool moved = false;
            for (const Position from : mine) {
                std::ranges::shuffle(squares, random);
                std::ranges::stable_partition(squares, [&](Position to) {
                    return std::ranges::find(theirs, to) != theirs.end();
                });
                for (const Position to : squares) {
                    if (engine.requestMove(from, to).isValid()) {
                        moved = true;
                        break;
                    }
                }
                if (moved) break;
            }
        }
        if (engine.winner() == Color::Black) ++wins;
    }
    EXPECT_GE(wins, 9) << "the bot won " << wins << " of " << kGames;
}

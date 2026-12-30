#include "kfchess/ai/Bot.h"

#include "BotSight.h"
#include "MoveScorer.h"

#include "kfchess/realtime/RealTimeArbiter.h"
#include "kfchess/rules/MotionValidity.h"

#include <algorithm>
#include <cstdlib>
#include <functional>
#include <limits>

namespace kfchess {

using ai::Seen;
using ai::valueOf;

namespace {

// Jump this long before an attacker lands, at the latest.
constexpr int kJumpMarginMs = 120;
// Attacks landing closer together than this can't both be dodged: one piece in the air at a time.
constexpr int kJumpGapMs = 400;
// A little randomness, so equal moves aren't always played in the same order.
constexpr double kScoreNoise = 0.08;
// A best move that scores this low loses something: better not to move.
constexpr double kWorstScore = -0.3;

// An idle piece of ours that an enemy is about to land on.
struct Threat {
    const Seen* piece;
    int landsInMs;
};

// Most valuable first.
std::vector<Threat> findThreats(const std::vector<Seen>& seen, Color me) {
    std::vector<Threat> threats;
    for (const Seen& mine : seen) {
        if (mine.color != me || mine.state != State::Idle) continue;
        std::optional<int> soonest;
        for (const Seen& enemy : seen) {
            if (enemy.color != me && enemy.landsOn == mine.square) {
                soonest = std::min(soonest.value_or(enemy.landsInMs), enemy.landsInMs);
            }
        }
        if (soonest) threats.push_back({&mine, *soonest});
    }
    std::ranges::stable_sort(threats, std::ranges::greater{}, [](const Threat& t) { return valueOf(t.piece->type); });
    return threats;
}

// How long until our piece in the air is down; 0 when there is none.
int airFreeInMs(const std::vector<Seen>& seen, Color me) {
    const auto jumper = std::ranges::find_if(
        seen, [me](const Seen& s) { return s.color == me && s.state == State::Jumping; });
    return jumper == seen.end() ? 0 : jumper->stateLeftMs;
}

}  // namespace

Bot::Bot(Color color, Settings settings, std::uint32_t seed)
    : color_(color), settings_(settings), random_(seed), untilMoveMs_(settings.minGapMs) {}

void Bot::update(GameEngine& engine, int deltaMs) {
    if (engine.isGameOver()) {
        return;
    }
    const std::vector<Seen> seen = ai::look(engine.snapshot(), color_, settings_.reactionMs);
    if (dodge(engine, seen) || escape(engine, seen)) {
        return;
    }
    // One piece at a time: the wait starts when the last one has landed.
    if (std::ranges::any_of(seen, [&](const Seen& s) { return s.color == color_ && s.state == State::Moving; })) {
        return;
    }
    untilMoveMs_ -= deltaMs;
    untilThinkMs_ -= deltaMs;
    if (untilThinkMs_ > 0 || untilMoveMs_ > 0) {
        return;
    }
    untilThinkMs_ = settings_.thinkEveryMs;
    if (strike(engine, seen)) {
        untilMoveMs_ = std::uniform_int_distribution(settings_.minGapMs, settings_.maxGapMs)(random_);
    }
}

// An enemy is about to land on an idle piece of ours: jump, and it lands on us instead.
bool Bot::dodge(GameEngine& engine, const std::vector<Seen>& seen) const {
    if (ai::hasJumper(seen, color_)) {
        return false;  // one piece in the air at a time
    }
    for (const Threat& threat : findThreats(seen, color_)) {
        if (threat.landsInMs <= kJumpMs - kJumpMarginMs) {
            return engine.requestJump(threat.piece->square) == MoveStatus::Success;
        }
    }
    return false;
}

// Jumping is the better answer to an attack, but only one piece can be in the
// air. The most valuable pieces get the jump; one left without it moves away.
bool Bot::escape(GameEngine& engine, const std::vector<Seen>& seen) {
    const int airFreeMs = airFreeInMs(seen, color_);
    std::vector<int> jumps;  // when the attacks we will dodge land
    for (const Threat& threat : findThreats(seen, color_)) {
        const bool airTaken = (airFreeMs > 0 && threat.landsInMs < airFreeMs + kJumpMarginMs) ||
                              std::ranges::any_of(jumps, [&](int landsInMs) {
                                  return std::abs(landsInMs - threat.landsInMs) < kJumpGapMs;
                              });
        if (!airTaken) {
            jumps.push_back(threat.landsInMs);
        } else if (strike(engine, seen, Flight{threat.piece->square, threat.landsInMs})) {
            return true;
        }
    }
    return false;
}

bool Bot::strike(GameEngine& engine, const std::vector<Seen>& seen, std::optional<Flight> flight) {
    const Board& board = engine.board();
    const ai::MoveScorer scorer(board, seen, color_, flight.has_value());
    std::uniform_real_distribution<double> noise(0.0, kScoreNoise);
    double bestScore = std::numeric_limits<double>::lowest();
    Position bestFrom;
    Position bestTo;

    for (const Seen& piece : seen) {
        if (piece.color != color_ || piece.state != State::Idle) continue;
        if (flight && piece.square != flight->from) continue;
        const Piece& real = *board.pieceAt(piece.square);

        for (int row = 0; row < board.height(); ++row) {
            for (int column = 0; column < board.width(); ++column) {
                const Position to{row, column};
                if (!canGoTo(board, seen, real, to)) continue;
                if (flight && ai::travelMs(piece.square, to) >= flight->beforeMs) continue;  // too late

                const double score = scorer.score(piece, to) + noise(random_);
                if (score > bestScore) {
                    bestScore = score;
                    bestFrom = piece.square;
                    bestTo = to;
                }
            }
        }
    }

    return bestScore > kWorstScore && engine.requestMove(bestFrom, bestTo).isValid();
}

// Legal, and not onto a friend standing there or about to land there.
bool Bot::canGoTo(const Board& board, const std::vector<Seen>& seen, const Piece& piece, Position to) const {
    const Piece* there = board.pieceAt(to);
    if ((there != nullptr && there->color() == color_) || !isValidMove(board, piece, to)) {
        return false;
    }
    return std::ranges::none_of(seen, [&](const Seen& s) { return s.color == color_ && s.landsOn == to; });
}

}  // namespace kfchess

#include "MoveScorer.h"

#include "kfchess/realtime/RealTimeArbiter.h"
#include "kfchess/rules/MoveGeometry.h"

#include <algorithm>

namespace kfchess::ai {

namespace {

// How long a person takes to answer what they see, when the bot guesses
// whether its piece can be caught while it rests.
constexpr int kHumanReactionMs = 250;
// An idle piece may still dodge; a near capture is likelier to work.
constexpr double kChanceNear = 0.45;
constexpr double kChanceFar = 0.3;
// An idle king is a tempting target, but it dodges like any piece.
constexpr double kIdleKingValue = 12;
// The part of a piece's value still at risk when it can jump away.
constexpr double kDodgeableLoss = 0.2;
// The part of a failed attacker's value we expect to lose.
constexpr double kMissedAttackLoss = 0.5;
// How likely the opponent is to catch a resting piece they can reach.
constexpr double kCaughtChance = 0.85;
constexpr double kThreatWeight = 0.04;

constexpr double kPawnStep = 0.1;
constexpr double kPromotion = 7;
constexpr double kDevelopment = 0.35;
constexpr double kKingMovePenalty = 0.8;
constexpr double kHeavyMovePenalty = 0.1;
constexpr double kCenter = 0.15;
constexpr double kNearCenter = 0.08;

bool isWithin(Position square, int first, int last) {
    return square.row >= first && square.row <= last && square.column >= first && square.column <= last;
}

double centerBonus(Position square) {
    if (isWithin(square, 3, 4)) return kCenter;
    return isWithin(square, 2, 5) ? kNearCenter : 0;
}

}  // namespace

double MoveScorer::score(const Seen& piece, Position to) const {
    const int arriveMs = travelMs(piece.square, to);
    const Landing onArrival = landing(piece, to, arriveMs);
    return onArrival.score + rescue(piece, arriveMs) - restRisk(piece, to, arriveMs, onArrival.victimId) +
           placement(piece, to) + threats(piece, to, arriveMs + kLongRestMs, onArrival.victimId);
}

// What we take on landing, and what an enemy landing later takes from us.
MoveScorer::Landing MoveScorer::landing(const Seen& piece, Position to, int arriveMs) const {
    Landing result;
    for (const Seen& enemy : seen_) {
        if (enemy.color == me_) continue;
        if (enemy.squareAt(arriveMs) == to) {
            result.victimId = enemy.id;
            result.score += captureScore(piece, enemy, arriveMs);
        } else if (enemy.landsOn == to && enemy.landsInMs >= arriveMs) {
            result.score -= valueOf(piece.type);  // it lands on us while we rest
        }
    }
    return result;
}

double MoveScorer::captureScore(const Seen& piece, const Seen& victim, int arriveMs) const {
    if (cantDodge(victim, arriveMs)) {
        const bool stopsItsMove = victim.landsOn && arriveMs < victim.landsInMs;
        return valueOf(victim.type) + (stopsItsMove ? lossFrom(victim) : 0);
    }
    const double chance = arriveMs <= kMsPerCell ? kChanceNear : kChanceFar;
    const double prize = victim.type == PieceType::King ? kIdleKingValue : valueOf(victim.type);
    return chance * prize - (1 - chance) * kMissedAttackLoss * valueOf(piece.type);
}

// What an enemy move would cost us when it lands: the piece standing there then.
double MoveScorer::lossFrom(const Seen& enemy) const {
    for (const Seen& mine : seen_) {
        if (mine.color == me_ && mine.squareAt(enemy.landsInMs) == *enemy.landsOn) {
            const bool dodges = mine.state == State::Idle && canJump_;
            return valueOf(mine.type) * (dodges ? kDodgeableLoss : 1.0);
        }
    }
    return 0;
}

// Leaving a square an enemy is about to land on.
double MoveScorer::rescue(const Seen& piece, int arriveMs) const {
    double saved = 0;
    for (const Seen& enemy : seen_) {
        if (enemy.color != me_ && enemy.landsOn == piece.square && arriveMs < enemy.landsInMs) {
            saved += valueOf(piece.type) * (canJump_ && !fleeing_ ? kDodgeableLoss : 1.0);
        }
    }
    return saved;
}

// The risk while we rest on the new square: who could land there, and who would take back.
double MoveScorer::restRisk(const Seen& piece, Position to, int arriveMs, int victimId) const {
    const int restEndsMs = arriveMs + kLongRestMs;
    std::optional<double> cheapestAttacker;
    bool defended = false;
    for (const Seen& other : seen_) {
        if (other.id == piece.id || other.id == victimId) continue;
        const Position from = other.squareAt(other.busyMs);
        if (!reaches(board_, other, from, to, piece.square)) continue;
        if (other.color == me_) {
            defended = defended || other.busyMs < restEndsMs;
            continue;
        }
        const int theirMs = other.busyMs + kHumanReactionMs + travelMs(from, to);
        if (theirMs > arriveMs && theirMs <= restEndsMs) {
            const double value = valueOf(other.type);
            cheapestAttacker = std::min(cheapestAttacker.value_or(value), value);
        }
    }
    if (!cheapestAttacker) {
        return 0;
    }
    const double myValue = valueOf(piece.type);
    return kCaughtChance * (defended ? std::max(0.0, myValue - *cheapestAttacker) : myValue);
}

// Push pawns, bring out knights and bishops, take the center, keep the king home.
double MoveScorer::placement(const Seen& piece, Position to) const {
    double score = centerBonus(to);
    switch (piece.type) {
        case PieceType::Pawn:
            score += kPawnStep * (to.row - piece.square.row) * forwardDirection(me_);
            if (to.row == promotionRow(me_, board_.height())) score += kPromotion;
            break;
        case PieceType::Knight:
        case PieceType::Bishop:
            if (piece.square.row == homeRow(me_, board_.height())) score += kDevelopment;
            break;
        case PieceType::King:
            score -= kKingMovePenalty;
            break;
        case PieceType::Queen:
        case PieceType::Rook:
            score -= kHeavyMovePenalty;
            break;
    }
    return score;
}

// The enemies we could go for next from the new square.
double MoveScorer::threats(const Seen& piece, Position to, int atMs, int victimId) const {
    double score = 0;
    for (const Seen& enemy : seen_) {
        if (enemy.color != me_ && enemy.id != victimId &&
            reaches(board_, piece, to, enemy.squareAt(atMs), piece.square)) {
            score += kThreatWeight * std::min(valueOf(enemy.type), kIdleKingValue);
        }
    }
    return score;
}

}  // namespace kfchess::ai

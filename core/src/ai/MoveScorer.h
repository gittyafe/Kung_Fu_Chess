#pragma once

// How good a move looks to the bot. Internal to ai/: not in include/.

#include "BotSight.h"

#include "kfchess/model/Board.h"
#include "kfchess/model/Position.h"
#include "kfchess/model/Types.h"

#include <vector>

namespace kfchess::ai {

// Scores the moves of one color in one position, in pawns. Refers to the
// board and the pieces it is given, so it must not outlive them.
class MoveScorer {
public:
    // fleeing: the piece can't rely on a jump, so leaving an attacked square counts in full.
    MoveScorer(const Board& board, const std::vector<Seen>& seen, Color me, bool fleeing)
        : board_(board), seen_(seen), me_(me), canJump_(!hasJumper(seen, me)), fleeing_(fleeing) {}

    double score(const Seen& piece, Position to) const;

private:
    struct Landing {
        double score = 0;
        int victimId = -1;  // the enemy we take, if any
    };

    Landing landing(const Seen& piece, Position to, int arriveMs) const;
    double captureScore(const Seen& piece, const Seen& victim, int arriveMs) const;
    double lossFrom(const Seen& enemy) const;
    double rescue(const Seen& piece, int arriveMs) const;
    double restRisk(const Seen& piece, Position to, int arriveMs, int victimId) const;
    double placement(const Seen& piece, Position to) const;
    double threats(const Seen& piece, Position to, int atMs, int victimId) const;

    const Board& board_;
    const std::vector<Seen>& seen_;
    Color me_;
    bool canJump_;
    bool fleeing_;
};

}  // namespace kfchess::ai

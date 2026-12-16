#pragma once

#include "kfchess/engine/GameEvents.h"
#include "kfchess/model/Types.h"

#include <array>
#include <string>
#include <vector>

namespace kfchess {

// Usual chess values; the king has none (taking it ends the game).
int pieceValue(PieceType type);

// Game time as "mm:ss", e.g. 65'000 ms -> "01:05".
std::string formatClock(int ms);

// What the player panels show: each player's moves, the enemy pieces each
// one took, and a material score. Replaces Java's GameHistoryManager and
// ScoreManager. Fed by the engine's move and capture listeners.
class GameLog {
public:
    void addMove(const MoveRecord& move);
    void addCapture(const CaptureRecord& capture);
    void clear();

    const std::vector<MoveRecord>& moves(Color player) const { return moves_[index(player)]; }
    // Enemy pieces taken by this player, in order. Losing your own piece
    // to your own landing piece doesn't count.
    const std::vector<PieceType>& captured(Color player) const { return captured_[index(player)]; }
    int score(Color player) const;

private:
    static std::size_t index(Color color) { return color == Color::White ? 0 : 1; }

    std::array<std::vector<MoveRecord>, 2> moves_;
    std::array<std::vector<PieceType>, 2> captured_;
};

}  // namespace kfchess

#pragma once

#include "kfchess/engine/GameEngine.h"
#include "kfchess/model/Position.h"
#include "kfchess/model/Types.h"

#include <cstdint>
#include <optional>
#include <random>
#include <vector>

namespace kfchess {

namespace ai {
struct Seen;
}

// A computer player for one color, using the same requestMove / requestJump
// as a person. It sees an enemy move only after reactionMs, like a person.
// Each turn of thought: dodge an incoming attack by jumping, else play the
// move with the best score (capture, rescue, risk while resting, position).
class Bot {
public:
    struct Settings {
        int reactionMs = 600;   // enemy moves younger than this are not seen yet
        int thinkEveryMs = 300; // how often it looks for a move
        int minGapMs = 2000;    // once its piece lands it waits a random time
        int maxGapMs = 5000;    // between these two (dodging and escaping don't wait)
    };

    Bot(Color color, Settings settings, std::uint32_t seed);
    explicit Bot(Color color) : Bot(color, Settings{}, std::random_device{}()) {}

    Color color() const { return color_; }

    // Looks at the game and maybe moves or jumps. Call it after engine.advance().
    void update(GameEngine& engine, int deltaMs);

private:
    // A piece that must leave its square and land elsewhere in time.
    struct Flight {
        Position from;
        int beforeMs = 0;
    };

    // Each returns whether it moved or jumped. `seen`: the game as the bot sees it now.
    bool dodge(GameEngine& engine, const std::vector<ai::Seen>& seen) const;
    bool escape(GameEngine& engine, const std::vector<ai::Seen>& seen);
    // The best move of all its pieces, or only of the fleeing one.
    bool strike(GameEngine& engine, const std::vector<ai::Seen>& seen, std::optional<Flight> flight = std::nullopt);
    bool canGoTo(const Board& board, const std::vector<ai::Seen>& seen, const Piece& piece, Position to) const;

    Color color_;
    Settings settings_;
    std::mt19937 random_;
    int untilThinkMs_ = 0;
    int untilMoveMs_ = 0;
};

}  // namespace kfchess

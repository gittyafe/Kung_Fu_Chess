#pragma once

#include "kfchess/engine/GameEvents.h"
#include "kfchess/engine/GameLog.h"
#include "kfchess/model/Position.h"
#include "kfchess/model/Types.h"

#include <optional>
#include <string>

namespace kfgame {

inline const char* colorName(kfchess::Color color) { return color == kfchess::Color::White ? "White" : "Black"; }

struct Outcome {
    std::optional<kfchess::Color> winner;
    std::string reason;  // "king" or "disconnect"
};

// A game as the screen sees it: what to draw and where to send clicks.
// LocalMatch runs the engine (and the bot) here; OnlineMatch shows what the server sends.
class Match {
public:
    virtual ~Match() = default;

    virtual void update(double frameMs) = 0;
    virtual kfchess::GameSnapshot snapshot() const = 0;
    virtual const kfchess::GameLog& log() const = 0;

    // The side this screen plays; nullopt for a spectator.
    virtual std::optional<kfchess::Color> player() const = 0;
    virtual bool acceptsMoves() const = 0;
    virtual std::optional<Outcome> outcome() const = 0;
    // Goes up each time a game starts, so the screen can react (sound, selection).
    virtual int gameNumber() const = 0;
    // What the panel calls each side.
    virtual const char* nameOf(kfchess::Color color) const { return colorName(color); }

    virtual void move(kfchess::Position from, kfchess::Position to) = 0;
    virtual void jump(kfchess::Position square) = 0;
    virtual void playAgain() = 0;  // a new local game, or a rematch request online
};

}  // namespace kfgame

#pragma once

// How the bot sees the game. Internal to ai/: not in include/.

#include "kfchess/engine/GameEvents.h"
#include "kfchess/model/Board.h"
#include "kfchess/model/Position.h"
#include "kfchess/model/Types.h"

#include <optional>
#include <vector>

namespace kfchess::ai {

// A piece as the bot sees it: a young enemy move looks like an idle piece.
struct Seen {
    int id = -1;
    PieceType type = PieceType::Pawn;
    Color color = Color::White;
    State state = State::Idle;
    Position square;                  // where it stands now
    std::optional<Position> landsOn;  // a move it knows about
    int landsInMs = 0;
    int stateLeftMs = 0;              // until its jump or rest ends
    int busyMs = 0;                   // until it can take a new order

    Position squareAt(int ms) const { return landsOn && ms >= landsInMs ? *landsOn : square; }
};

// Enemy moves and jumps younger than reactionMs are not noticed yet.
std::vector<Seen> look(const GameSnapshot& snapshot, Color me, int reactionMs);

bool hasJumper(const std::vector<Seen>& seen, Color color);

// Landing on this piece in ms: is it still moving or resting, so it can't dodge?
bool cantDodge(const Seen& piece, int ms);

// Could this piece, standing on from, take a piece on to? A piece on `ignored` is not in the way.
bool reaches(const Board& board, const Seen& piece, Position from, Position to, Position ignored);

int travelMs(Position from, Position to);

// What a piece is worth to the bot (GameLog's pieceValue is the score players see).
double valueOf(PieceType type);

}  // namespace kfchess::ai

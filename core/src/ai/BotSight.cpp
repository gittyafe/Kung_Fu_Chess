#include "BotSight.h"

#include "kfchess/realtime/RealTimeArbiter.h"
#include "kfchess/rules/MotionValidity.h"
#include "kfchess/rules/MoveGeometry.h"

#include <algorithm>

namespace kfchess::ai {

double valueOf(PieceType type) {
    switch (type) {
        case PieceType::King:   return 1000;
        case PieceType::Queen:  return 9;
        case PieceType::Rook:   return 5;
        case PieceType::Bishop: return 3.2;
        case PieceType::Knight: return 3;
        case PieceType::Pawn:   return 1;
    }
    return 0;
}

int travelMs(Position from, Position to) { return distanceInCells(from, to) * kMsPerCell; }

std::vector<Seen> look(const GameSnapshot& snapshot, Color me, int reactionMs) {
    std::vector<Seen> seen;
    seen.reserve(snapshot.pieces.size());
    for (const PieceSnapshot& piece : snapshot.pieces) {
        Seen s;
        s.id = piece.id;
        s.type = piece.type;
        s.color = piece.color;
        s.state = piece.state;
        s.square = piece.square;
        const bool acting = piece.state == State::Moving || piece.state == State::Jumping;
        if (acting && piece.color != me && piece.durationMs - piece.remainingMs < reactionMs) {
            s.state = State::Idle;  // too new to have been noticed
        } else if (piece.state == State::Moving) {
            s.landsOn = piece.target;
            s.landsInMs = piece.remainingMs;
            s.busyMs = piece.remainingMs + kLongRestMs;
        } else if (piece.state != State::Idle) {
            s.stateLeftMs = piece.remainingMs;
            s.busyMs = piece.remainingMs + (piece.state == State::Jumping ? kShortRestMs : 0);
        }
        seen.push_back(s);
    }
    return seen;
}

bool hasJumper(const std::vector<Seen>& seen, Color color) {
    return std::ranges::any_of(seen, [color](const Seen& s) { return s.color == color && s.state == State::Jumping; });
}

// No move is shorter than a jump, so one in the air now is down by then.
static_assert(kMsPerCell >= kJumpMs);
bool cantDodge(const Seen& piece, int ms) {
    switch (piece.state) {
        case State::Moving:
            return true;  // on its old square until it lands, then resting
        case State::Jumping:
            return ms < piece.stateLeftMs + kShortRestMs;
        case State::ShortRest:
        case State::LongRest:
            return ms <= piece.stateLeftMs;
        case State::Idle:
        case State::Captured:
            break;
    }
    return false;
}

bool reaches(const Board& board, const Seen& piece, Position from, Position to, Position ignored) {
    if (from == to || !isDirectionValid(piece.type, piece.color, from, to, true, board.height())) {
        return false;
    }
    return !slides(piece.type) || isPathClear(board, from, to, ignored);
}

}  // namespace kfchess::ai

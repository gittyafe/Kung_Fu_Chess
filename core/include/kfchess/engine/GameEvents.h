#pragma once

#include "kfchess/model/Position.h"
#include "kfchess/model/Types.h"

#include <optional>
#include <string>
#include <vector>

namespace kfchess {

// A move that reached its destination.
struct MoveRecord {
    int timeMs = 0;  // game time when the piece landed
    Color color = Color::White;
    Position from;
    Position to;

    std::string notation() const { return from.toString() + to.toString(); }  // e.g. "e7e5"
};

struct CaptureRecord {
    PieceType captured = PieceType::Pawn;
    Color capturedBy = Color::White;
    Color capturedColor = Color::Black;  // usually the opponent; the same color when a piece lands on a friend
};

// What the renderer and the server needs to draw one frame.
struct PieceSnapshot {
    int id = -1;
    PieceType type = PieceType::Pawn;
    Color color = Color::White;
    Position square;
    Position target;  // where it is heading; equals square when it isn't moving
    State state = State::Idle;
    float progress = 0.0f;  // how far into its move, jump or rest (0..1); 0 when idle
    int remainingMs = 0;    // until that move, jump or rest ends; 0 when idle
    int durationMs = 0;
};

struct GameSnapshot {
    std::vector<PieceSnapshot> pieces;
    bool isGameOver = false;
    std::optional<Color> winner;  // set when a king was captured
    int elapsedMs = 0;
};

}  // namespace kfchess

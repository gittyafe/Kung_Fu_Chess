#include "kfchess/engine/GameLog.h"

#include <cstdio>

namespace kfchess {

int pieceValue(PieceType type) {
    switch (type) {
        case PieceType::Queen:  return 9;
        case PieceType::Rook:   return 5;
        case PieceType::Bishop: return 3;
        case PieceType::Knight: return 3;
        case PieceType::Pawn:   return 1;
        case PieceType::King:   return 0;
    }
    return 0;
}

std::string formatClock(int ms) {
    const int totalSeconds = ms < 0 ? 0 : ms / 1000;
    char text[16];
    std::snprintf(text, sizeof text, "%02d:%02d", totalSeconds / 60, totalSeconds % 60);
    return text;
}

void GameLog::addMove(const MoveRecord& move) {
    moves_[index(move.color)].push_back(move);
}

void GameLog::addCapture(const CaptureRecord& capture) {
    if (capture.capturedColor != capture.capturedBy) {
        captured_[index(capture.capturedBy)].push_back(capture.captured);
    }
}

void GameLog::clear() {
    for (auto& list : moves_) list.clear();
    for (auto& list : captured_) list.clear();
}

int GameLog::score(Color player) const {
    int total = 0;
    for (PieceType type : captured(player)) {
        total += pieceValue(type);
    }
    return total;
}

}  // namespace kfchess

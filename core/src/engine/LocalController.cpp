#include "kfchess/engine/LocalController.h"

namespace kfchess {

void LocalController::click(int column, int row) {
    const Position square{row, column};

    if (!selected_) {
        if (engine_.board().pieceAt(square) != nullptr) {
            selected_ = square;
        }
        return;
    }

    const MoveResult result = engine_.requestMove(*selected_, square);
    if (result.status == MoveStatus::SameColorOccupied) {
        selected_ = square;  // clicking another own piece switches the selection
    } else {
        selected_.reset();
    }
}

void LocalController::jump(int column, int row) {
    engine_.requestJump(Position{row, column});
}

}  // namespace kfchess

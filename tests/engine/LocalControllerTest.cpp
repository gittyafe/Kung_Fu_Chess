#include "kfchess/engine/LocalController.h"

#include <gtest/gtest.h>

using namespace kfchess;

// LocalController had no Java tests. click() takes (column, row).

class LocalControllerTest : public ::testing::Test {
protected:
    LocalControllerTest() {
        Board board(8, 8);
        board.addPiece(Color::White, PieceType::Rook, Position{7, 0});
        board.addPiece(Color::White, PieceType::Knight, Position{7, 1});
        board.addPiece(Color::Black, PieceType::Pawn, Position{1, 0});
        engine = std::make_unique<GameEngine>(std::move(board));
        controller = std::make_unique<LocalController>(*engine);
    }

    State stateAt(int row, int column) const {
        return engine->board().pieceAt(Position{row, column})->state();
    }

    std::unique_ptr<GameEngine> engine;
    std::unique_ptr<LocalController> controller;
};

TEST_F(LocalControllerTest, ClickOnEmptySquareSelectsNothing) {
    controller->click(4, 4);

    EXPECT_FALSE(controller->selected().has_value());
}

TEST_F(LocalControllerTest, SecondClickMovesTheSelectedPiece) {
    controller->click(0, 7);
    EXPECT_EQ(controller->selected(), (Position{7, 0}));

    controller->click(0, 4);

    EXPECT_FALSE(controller->selected().has_value());
    EXPECT_EQ(stateAt(7, 0), State::Moving);
}

TEST_F(LocalControllerTest, ClickingAnotherOwnPieceSwitchesSelection) {
    controller->click(0, 7);
    controller->click(1, 7);

    EXPECT_EQ(controller->selected(), (Position{7, 1}));
    EXPECT_EQ(stateAt(7, 0), State::Idle);
}

TEST_F(LocalControllerTest, InvalidMoveClearsSelection) {
    controller->click(0, 7);
    controller->click(1, 6);  // a rook can't move diagonally

    EXPECT_FALSE(controller->selected().has_value());
    EXPECT_EQ(stateAt(7, 0), State::Idle);
}

TEST_F(LocalControllerTest, JumpAndWaitReachTheEngine) {
    controller->jump(0, 1);
    EXPECT_EQ(stateAt(1, 0), State::Jumping);

    controller->wait(kJumpMs);
    EXPECT_EQ(stateAt(1, 0), State::ShortRest);
}

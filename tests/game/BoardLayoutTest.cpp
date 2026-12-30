#include "BoardLayout.h"

#include <gtest/gtest.h>

using namespace kfgame;
using kfchess::Position;

// A click on a square's middle finds that square, also when the board is turned for Black.
TEST(BoardLayoutTest, SquaresAndPixelsMatch) {
    for (const bool flipped : {false, true}) {
        const BoardLayout layout = BoardLayout::fit(1280, 760, 8, 8, flipped);
        for (int row = 0; row < 8; ++row) {
            for (int column = 0; column < 8; ++column) {
                const Rectangle rect = layout.squareRect(Position{row, column});
                const Vector2 middle{rect.x + rect.width / 2, rect.y + rect.height / 2};
                EXPECT_EQ(layout.squareAt(middle), (Position{row, column})) << "flipped: " << flipped;
            }
        }
    }
}

TEST(BoardLayoutTest, YourPiecesAreAtTheBottom) {
    const BoardLayout white = BoardLayout::fit(1280, 760, 8, 8, false);
    const BoardLayout black = BoardLayout::fit(1280, 760, 8, 8, true);
    EXPECT_GT(white.squareRect(Position{7, 0}).y, white.squareRect(Position{0, 0}).y);
    EXPECT_LT(black.squareRect(Position{7, 0}).y, black.squareRect(Position{0, 0}).y);
}

TEST(BoardLayoutTest, OutsideTheBoardIsNoSquare) {
    const BoardLayout layout = BoardLayout::fit(1280, 760, 8, 8);
    EXPECT_EQ(layout.squareAt(Vector2{layout.x - 1, layout.y + 5}), std::nullopt);
    EXPECT_EQ(layout.squareAt(Vector2{layout.x + 5, layout.y - 1}), std::nullopt);
    EXPECT_EQ(layout.squareAt(Vector2{layout.x + layout.width() + 1, layout.y + 5}), std::nullopt);
    EXPECT_EQ(layout.squareAt(Vector2{layout.x + 5, layout.y + layout.height() + 1}), std::nullopt);
}

TEST(BoardLayoutTest, FitsTheWindowWithRoomForTheStrips) {
    EXPECT_FALSE(BoardLayout::fit(1280, 760, 8, 8).compact);
    for (const auto& [width, height] : {std::pair{400, 780}, {390, 844}, {768, 1024}, {820, 600}}) {
        const BoardLayout layout = BoardLayout::fit(width, height, 8, 8);
        EXPECT_TRUE(layout.compact) << width << "x" << height;
        EXPECT_GE(layout.x, 0);
        EXPECT_LE(layout.x + layout.width(), static_cast<float>(width));
        const float strip = BoardLayout::kStripHeight + BoardLayout::kStripGap;
        EXPECT_GE(layout.y - strip, 0) << width << "x" << height;
        EXPECT_LE(layout.y + layout.height() + strip, static_cast<float>(height)) << width << "x" << height;
    }
}

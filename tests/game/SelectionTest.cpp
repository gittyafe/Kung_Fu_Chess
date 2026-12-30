#include "Selection.h"

#include <gtest/gtest.h>

#include <string>
#include <vector>

using namespace kfgame;
using kfchess::Color;
using kfchess::GameSnapshot;
using kfchess::PieceType;
using kfchess::Position;

namespace {

constexpr Position kMine{6, 4};
constexpr Position kAlsoMine{6, 3};
constexpr Position kEnemy{1, 4};
constexpr Position kEmpty{4, 4};

// Records what it is asked to do.
class FakeMatch : public Match {
public:
    void update(double) override {}
    GameSnapshot snapshot() const override { return {}; }
    const kfchess::GameLog& log() const override { return log_; }
    std::optional<Color> player() const override { return Color::White; }
    bool acceptsMoves() const override { return true; }
    std::optional<Outcome> outcome() const override { return std::nullopt; }
    int gameNumber() const override { return 1; }
    void move(Position from, Position to) override { orders.push_back(from.toString() + to.toString()); }
    void jump(Position square) override { orders.push_back("jump " + square.toString()); }
    void playAgain() override {}

    std::vector<std::string> orders;

private:
    kfchess::GameLog log_;
};

using Orders = std::vector<std::string>;

class SelectionTest : public ::testing::Test {
protected:
    SelectionTest() {
        snapshot.pieces.push_back({.id = 0, .color = Color::White, .square = kMine, .target = kMine});
        snapshot.pieces.push_back({.id = 1, .color = Color::White, .square = kAlsoMine, .target = kAlsoMine});
        snapshot.pieces.push_back({.id = 2, .color = Color::Black, .square = kEnemy, .target = kEnemy});
    }

    void click(Position square) { selection.click(square, snapshot, match); }

    GameSnapshot snapshot;
    FakeMatch match;
    Selection selection;
};

}  // namespace

TEST_F(SelectionTest, PicksAPieceThenSendsIt) {
    click(kMine);
    EXPECT_EQ(selection.square(), kMine);
    click(kEmpty);
    EXPECT_EQ(selection.square(), std::nullopt);
    EXPECT_EQ(match.orders, (Orders{"e7e5"}));
}

TEST_F(SelectionTest, OnlyYourPiecesCanBePicked) {
    click(kEnemy);
    click(kEmpty);
    EXPECT_EQ(selection.square(), std::nullopt);
    EXPECT_TRUE(match.orders.empty());
}

TEST_F(SelectionTest, AnEnemyPieceIsADestination) {
    click(kMine);
    click(kEnemy);
    EXPECT_EQ(match.orders, (Orders{"e7e2"}));
}

TEST_F(SelectionTest, AnotherOfYourPiecesReplacesTheSelection) {
    click(kMine);
    click(kAlsoMine);
    EXPECT_EQ(selection.square(), kAlsoMine);
    EXPECT_TRUE(match.orders.empty());
}

TEST_F(SelectionTest, ClickingThePieceAgainDropsIt) {
    click(kMine);
    click(kMine);
    EXPECT_EQ(selection.square(), std::nullopt);
    EXPECT_TRUE(match.orders.empty());
}

TEST_F(SelectionTest, OnlyYourPiecesJump) {
    Selection::jump(kEnemy, snapshot, match);
    Selection::jump(kEmpty, snapshot, match);
    Selection::jump(kMine, snapshot, match);
    EXPECT_EQ(match.orders, (Orders{"jump e7"}));
}

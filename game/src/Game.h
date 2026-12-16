#pragma once

#include "BoardLayout.h"
#include "Sounds.h"
#include "SpriteLibrary.h"

#include "kfchess/engine/GameEngine.h"
#include "kfchess/engine/GameLog.h"
#include "kfchess/engine/LocalController.h"

#include <memory>
#include <string>
#include <unordered_map>

namespace kfgame {

// The local two-player game: one window, both players on the same mouse.
// Left click selects a piece and then its destination; right click jumps.
class Game {
public:
    explicit Game(std::string assetsDir);

    Game(const Game&) = delete;
    Game& operator=(const Game&) = delete;

    // One frame: advance the engine by the real time that passed, read input, draw.
    void frame();

private:
    enum class Screen { Title, Playing, GameOver };

    // When each piece entered its current state, to play its animation from the start.
    struct StateClock {
        kfchess::State state = kfchess::State::Idle;
        double since = 0;
    };

    void newGame();
    void handleInput(const BoardLayout& layout);
    void draw(const BoardLayout& layout, const kfchess::GameSnapshot& snapshot);
    void drawBoard(const BoardLayout& layout, const kfchess::GameSnapshot& snapshot) const;
    void drawPieces(const BoardLayout& layout, const kfchess::GameSnapshot& snapshot);
    void drawPanels(const BoardLayout& layout, const kfchess::GameSnapshot& snapshot) const;
    void drawTitle() const;
    void drawGameOver(const kfchess::GameSnapshot& snapshot) const;

    std::string assetsDir_;
    SpriteLibrary sprites_;
    Sounds sounds_;
    Screen screen_ = Screen::Title;
    std::unique_ptr<kfchess::GameEngine> engine_;
    std::unique_ptr<kfchess::LocalController> controller_;  // refers to *engine_
    kfchess::GameLog log_;
    double pendingMs_ = 0;  // fractions of a millisecond carried to the next frame
    std::unordered_map<int, StateClock> clocks_;
};

}  // namespace kfgame

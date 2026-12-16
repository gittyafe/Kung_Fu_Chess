#pragma once

#include "BoardLayout.h"
#include "DemoGame.h"
#include "Match.h"
#include "Sounds.h"
#include "SpriteLibrary.h"
#include "Text.h"

#include "kfchess/model/Position.h"

#include <memory>
#include <optional>
#include <string>
#include <unordered_map>

namespace kfgame {

class OnlineMatch;

// The screens and the board. A Match supplies the game: local (both
// players on this mouse) or online (one side, the server runs the game).
// Left click selects a piece and then its destination; right click jumps.
class Game {
public:
    explicit Game(const std::string& assetsDir);
    ~Game();

    Game(const Game&) = delete;
    Game& operator=(const Game&) = delete;

    // One frame: advance the game by the real time that passed, read input, draw.
    void frame();

private:
    enum class Screen { Title, JoinRoom, Match };

    // When each piece entered its current state, to play its animation from the start.
    struct StateClock {
        kfchess::State state = kfchess::State::Idle;
        double since = 0;
    };

    void startLocal();
    // By value: the code often comes from the match this call replaces.
    void startOnline(std::string code, bool create);
    void backToTitle();
    void reactToMatch(const kfchess::GameSnapshot& snapshot);

    void handleBoardInput(const BoardLayout& layout, const kfchess::GameSnapshot& snapshot);
    void clickSquare(kfchess::Position square, const kfchess::GameSnapshot& snapshot);
    bool controls(kfchess::Color color) const;

    void drawBoard(const BoardLayout& layout, const kfchess::GameSnapshot& snapshot) const;
    void drawPieces(const BoardLayout& layout, const kfchess::GameSnapshot& snapshot);
    void drawPanels(const BoardLayout& layout) const;
    void drawStatusLine(const BoardLayout& layout) const;
    void drawMenu();  // the title screen, its backdrop and the demo board
    void drawJoinRoom();
    void drawWaiting();
    void drawGameOver(const kfchess::GameSnapshot& snapshot);
    // retryLabel: a second button that reconnects ("Try again", "Create it"); nullptr for none.
    void drawProblem(const char* title, const char* detail, const char* retryLabel, bool retryCreates);

    text::Fonts fonts_;
    SpriteLibrary sprites_;
    Sounds sounds_;
    Screen screen_ = Screen::Title;
    DemoGame demo_;
    std::unique_ptr<Match> match_;
    OnlineMatch* online_ = nullptr;  // match_, when it is online
    std::optional<kfchess::Position> selected_;
    std::string typedCode_;
    double copiedAt_ = -10;  // when "Copy link" was last clicked
    bool pointerShown_ = false;  // the hand cursor, over a button

    // What the screen already reacted to, so each sound plays once.
    int gameSeen_ = 0;
    std::size_t capturesSeen_ = 0;
    bool outcomeSeen_ = false;

    std::unordered_map<int, StateClock> clocks_;
};

}  // namespace kfgame

#pragma once

#include "BoardLayout.h"
#include "BoardView.h"
#include "Cards.h"
#include "Match.h"
#include "Selection.h"
#include "Sounds.h"
#include "SpriteLibrary.h"
#include "Text.h"
#include "TitleScreen.h"
#include "Ui.h"

#include <cstddef>
#include <memory>
#include <string>

namespace kfgame {

class OnlineMatch;

// Runs the screens: the title, and a Match, local (against the computer) or
// online (the server runs the game), with the cards that open over them.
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

    void startLocal();
    // By value: the code often comes from the match this call replaces.
    void startOnline(std::string code, bool create);
    void backToTitle();

    // What the match shows; the starting position before an online game begins.
    kfchess::GameSnapshot matchSnapshot() const;
    void reactToMatch();

    void titleFrame(double frameMs);
    void joinRoomFrame();
    void matchFrame(const BoardLayout& layout, const kfchess::GameSnapshot& snapshot);
    // The card for an online match with no game to show; false when there is one.
    bool onlineCardFrame();
    void problemFrame(const Problem& problem, bool retryCreates);
    void gameOverFrame(int elapsedMs);
    void readBoardInput(const BoardLayout& layout, const kfchess::GameSnapshot& snapshot);
    void drawStatusLine(const BoardLayout& layout) const;

    text::Fonts fonts_;
    SpriteLibrary sprites_;
    Sounds sounds_;
    Ui ui_;
    BoardView boardView_{sprites_};
    TitleScreen title_;
    JoinRoomCard joinRoomCard_;
    WaitingCard waitingCard_;

    Screen screen_ = Screen::Title;
    std::unique_ptr<Match> match_;   // set exactly when screen_ is Match
    OnlineMatch* online_ = nullptr;  // match_, when it is online
    Selection selection_;

    // What the screen already reacted to, so each sound plays once.
    int gameSeen_ = 0;
    std::size_t capturesSeen_ = 0;
    bool outcomeSeen_ = false;
};

}  // namespace kfgame

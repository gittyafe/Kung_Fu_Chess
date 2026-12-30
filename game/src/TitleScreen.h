#pragma once

#include "BoardView.h"
#include "DemoGame.h"
#include "Ui.h"

namespace kfgame {

// The title screen: a live demo board beside (or above, when narrow) the
// name, a line about the game, the buttons and the rules.
class TitleScreen {
public:
    enum class Action { None, PlayLocal, CreateRoom, JoinRoom };

    // Draws one frame and returns what the player chose. active: false while
    // a card is open over this screen, so it is only drawn.
    Action frame(Ui& ui, BoardView& boardView, double frameMs, bool active);

private:
    DemoGame demo_;
};

}  // namespace kfgame

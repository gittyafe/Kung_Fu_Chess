#pragma once

#include "SpriteLibrary.h"

#include "kfchess/engine/GameLog.h"

#include <raylib.h>

namespace kfgame {

// A player's card beside the board: name and score, the enemy pieces they
// took, and their latest moves (as in the Java PlayerPanelStyle).
void drawPlayerPanel(Rectangle area, kfchess::Color player, const kfchess::GameLog& log,
                     const SpriteLibrary& sprites, bool highlighted);

}  // namespace kfgame

#pragma once

#include "BoardLayout.h"
#include "Match.h"
#include "SpriteLibrary.h"

namespace kfgame {

// Both players of a match, around the board: a card on each side, or in
// compact mode a strip above and below. Each shows the name and score, the
// enemy pieces they took and their latest moves (as in the Java PlayerPanelStyle).
// This screen's own player is on the left, or at the bottom.
void drawPlayers(const BoardLayout& layout, const Match& match, const SpriteLibrary& sprites);

}  // namespace kfgame

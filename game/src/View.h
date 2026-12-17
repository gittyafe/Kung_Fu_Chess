#pragma once

#include "raylib.h"

namespace kfgame::view {

// The game lays itself out in logical pixels (CSS pixels in the browser).
// On a screen with more physical pixels per logical one (Windows at 125%,
// phones at 2 or 3), the canvas holds the physical pixels and drawing is
// zoomed by this scale, so nothing gets stretched and blurred afterwards.
inline float pixelScale = 1.0f;

inline int width() { return static_cast<int>(static_cast<float>(GetScreenWidth()) / pixelScale + 0.5f); }
inline int height() { return static_cast<int>(static_cast<float>(GetScreenHeight()) / pixelScale + 0.5f); }

}  // namespace kfgame::view

#pragma once

#include <raylib.h>

// Dark walnut and gold, on every screen. The board keeps the Java BoardStyle colors.
namespace kfgame::theme {

inline constexpr ::Color kLightSquare{238, 220, 190, 255};
inline constexpr ::Color kDarkSquare{176, 136, 101, 255};
inline constexpr ::Color kFrame{74, 52, 38, 255};
inline constexpr ::Color kFrameHighlight{110, 80, 58, 255};
inline constexpr ::Color kCoordinateText{234, 214, 186, 255};
inline constexpr ::Color kSelected{255, 214, 92, 110};
inline constexpr ::Color kJump{110, 170, 255, 95};
inline constexpr ::Color kShortRest{255, 170, 60, 70};
inline constexpr ::Color kLongRest{200, 60, 50, 80};
inline constexpr ::Color kShortRestBar{255, 150, 40, 255};
inline constexpr ::Color kLongRestBar{200, 60, 50, 255};

inline constexpr ::Color kWhitePlayer{250, 246, 238, 255};  // the disc beside a player's name
inline constexpr ::Color kWhitePlayerEdge{190, 170, 145, 255};
inline constexpr ::Color kBlackPlayer{28, 22, 18, 255};
inline constexpr ::Color kBlackPlayerEdge{120, 96, 76, 255};

inline constexpr ::Color kBackTop{46, 31, 22, 255};
inline constexpr ::Color kBackBottom{22, 15, 10, 255};
inline constexpr ::Color kPanel{36, 25, 18, 255};
inline constexpr ::Color kPanelHeader{56, 39, 28, 255};
inline constexpr ::Color kText{246, 234, 214, 255};
inline constexpr ::Color kMuted{196, 176, 150, 255};
inline constexpr ::Color kGold{226, 182, 84, 255};
inline constexpr ::Color kGoldHover{240, 198, 100, 255};
inline constexpr ::Color kGoldText{54, 36, 18, 255};  // on a gold button
inline constexpr ::Color kWarning{236, 112, 92, 255};
inline constexpr ::Color kLive{232, 80, 64, 255};

}  // namespace kfgame::theme

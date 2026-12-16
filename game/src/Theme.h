#pragma once

#include <raylib.h>

// Colors from the Java BoardStyle, LayoutConstants and PlayerPanelStyle.
namespace kfgame::theme {

inline constexpr ::Color kBackground{236, 228, 214, 255};
inline constexpr ::Color kLightSquare{238, 220, 190, 255};
inline constexpr ::Color kDarkSquare{176, 136, 101, 255};
inline constexpr ::Color kFrame{74, 52, 38, 255};
inline constexpr ::Color kFrameHighlight{110, 80, 58, 255};
inline constexpr ::Color kCoordinateText{234, 214, 186, 255};
inline constexpr ::Color kSelected{255, 214, 92, 110};
inline constexpr ::Color kJump{110, 170, 255, 95};
inline constexpr ::Color kShortRest{255, 170, 60, 70};
inline constexpr ::Color kLongRest{200, 60, 50, 80};

inline constexpr ::Color kCard{252, 249, 244, 255};
inline constexpr ::Color kCardBorder{214, 200, 180, 255};
inline constexpr ::Color kHeaderText{246, 236, 220, 255};
inline constexpr ::Color kCapturedBox{228, 212, 188, 255};
inline constexpr ::Color kLabel{92, 72, 56, 255};
inline constexpr ::Color kRowStripe{246, 239, 228, 255};
inline constexpr ::Color kDivider{228, 216, 198, 255};
inline constexpr ::Color kMoveText{34, 26, 20, 255};
inline constexpr ::Color kTimeText{104, 88, 74, 255};
inline constexpr ::Color kGold{212, 168, 64, 255};
inline constexpr ::Color kGoldText{54, 36, 18, 255};

}  // namespace kfgame::theme

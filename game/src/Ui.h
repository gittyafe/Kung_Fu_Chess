#pragma once

#include "Text.h"

#include <raylib.h>

#include <utility>

// The building blocks of the screens: centered text, cards and buttons.
namespace kfgame {

enum class ButtonStyle {
    Primary,  // gold: the main action of a screen
    Outline,  // the other actions
};

struct ButtonLook {
    bool enabled = true;  // a disabled gold button is drawn as an outline
    float size = 19;      // of the label
    ButtonStyle style = ButtonStyle::Outline;
};

// Immediate-mode buttons: drawn every frame, true on the frame they are clicked.
// Also shows the hand cursor while the mouse is over one.
class Ui {
public:
    void beginFrame() { hovering_ = false; }
    void endFrame();

    // While a card is open over a screen, the screen's buttons are only drawn.
    void setBlocked(bool blocked) { blocked_ = blocked; }

    bool button(Rectangle area, const char* label, ButtonLook look = {});

private:
    bool blocked_ = false;
    bool hovering_ = false;
    bool handShown_ = false;
};

// Shrinks the text if it would be wider than the window.
void drawCenteredText(const char* text, float y, float size, ::Color color, text::Weight weight = text::Weight::Regular);

float centeredX(float width);

// The backdrop of every screen: dark walnut, a faint pattern of board squares,
// and a warm glow behind the board.
void drawBackground(Vector2 glow, float glowRadius);

// A centered card over a dimmed screen; returns its area.
Rectangle drawCard(float width, float height);

// Where a card's buttons go, along its bottom: two side by side, or one in the middle.
std::pair<Rectangle, Rectangle> buttonRow(const Rectangle& card);
Rectangle singleButton(const Rectangle& card);

}  // namespace kfgame

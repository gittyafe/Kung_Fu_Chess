#include "Ui.h"

#include "Theme.h"
#include "View.h"

#include <algorithm>

namespace kfgame {

using namespace theme;
using text::Weight;

namespace {

constexpr float kButtonHeight = 44;
constexpr float kButtonRoundness = 0.3f;
constexpr float kCardRoundness = 0.08f;

float buttonY(const Rectangle& card) { return card.y + card.height - 64; }

}  // namespace

void Ui::endFrame() {
    if (hovering_ != handShown_) {
        SetMouseCursor(hovering_ ? MOUSE_CURSOR_POINTING_HAND : MOUSE_CURSOR_DEFAULT);
        handShown_ = hovering_;
    }
}

bool Ui::button(Rectangle area, const char* label, ButtonLook look) {
    const bool hover = look.enabled && !blocked_ && CheckCollisionPointRec(GetMousePosition(), area);
    hovering_ = hovering_ || hover;
    ::Color ink = kText;
    if (look.enabled && look.style == ButtonStyle::Primary) {
        DrawRectangleRounded(Rectangle{area.x, area.y + 3, area.width, area.height}, kButtonRoundness, 8,
                             Fade(BLACK, 0.25f));
        DrawRectangleRounded(area, kButtonRoundness, 8, hover ? kGoldHover : kGold);
        ink = kGoldText;
    } else {
        if (hover) {
            DrawRectangleRounded(area, kButtonRoundness, 8, Fade(kText, 0.08f));
        }
        const float outline = !look.enabled ? 0.15f : hover ? 0.8f : 0.4f;
        DrawRectangleRoundedLinesEx(area, kButtonRoundness, 8, 1.5f, Fade(kText, outline));
        ink = look.enabled ? kText : Fade(kText, 0.35f);
    }
    text::draw(label, area.x + (area.width - text::width(label, look.size, Weight::Bold)) / 2,
               area.y + (area.height - look.size) / 2 - 1, look.size, ink, Weight::Bold);
    return hover && IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
}

void drawCenteredText(const char* text, float y, float size, ::Color color, Weight weight) {
    const auto screenW = static_cast<float>(view::width());
    const float natural = text::width(text, size, weight);
    if (natural > screenW - 24) {
        size *= (screenW - 24) / natural;
    }
    text::draw(text, centeredX(text::width(text, size, weight)), y, size, color, weight);
}

float centeredX(float width) { return (static_cast<float>(view::width()) - width) / 2; }

void drawBackground(Vector2 glow, float glowRadius) {
    const int w = view::width();
    const int h = view::height();
    DrawRectangleGradientV(0, 0, w, h, kBackTop, kBackBottom);
    constexpr int kSquare = 84;
    for (int y = 0; y < h; y += kSquare) {
        for (int x = (y / kSquare) % 2 == 0 ? 0 : kSquare; x < w; x += 2 * kSquare) {
            DrawRectangle(x, y, kSquare, kSquare, Fade(kGold, 0.025f));
        }
    }
    DrawCircleGradient(glow, glowRadius, Fade(kGold, 0.16f), Fade(kGold, 0.0f));
}

Rectangle drawCard(float width, float height) {
    width = std::min(width, static_cast<float>(view::width()) - 20);
    const Rectangle card{centeredX(width), (static_cast<float>(view::height()) - height) / 2, width, height};
    DrawRectangle(0, 0, view::width(), view::height(), Fade(BLACK, 0.55f));
    DrawRectangleRounded(Rectangle{card.x, card.y + 8, card.width, card.height}, kCardRoundness, 8, Fade(BLACK, 0.35f));
    DrawRectangleRounded(card, kCardRoundness, 8, kPanel);
    DrawRectangleRoundedLinesEx(card, kCardRoundness, 8, 1.5f, Fade(kGold, 0.6f));
    // A thin gold line across the top, like the title's eyebrow.
    DrawRectangleRec(Rectangle{card.x + card.width / 2 - 28, card.y + 14, 56, 2}, kGold);
    return card;
}

std::pair<Rectangle, Rectangle> buttonRow(const Rectangle& card) {
    const float width = std::min(180.0f, (card.width - 60) / 2);
    const float middle = card.x + card.width / 2;
    return {Rectangle{middle - width - 10, buttonY(card), width, kButtonHeight},
            Rectangle{middle + 10, buttonY(card), width, kButtonHeight}};
}

Rectangle singleButton(const Rectangle& card) {
    return Rectangle{centeredX(180), buttonY(card), 180, kButtonHeight};
}

}  // namespace kfgame

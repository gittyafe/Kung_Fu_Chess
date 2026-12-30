#include "TitleScreen.h"

#include "BoardLayout.h"
#include "Text.h"
#include "Theme.h"
#include "View.h"
#include "Web.h"

#include <raylib.h>

#include <algorithm>
#include <cmath>
#include <utility>

namespace kfgame {

using namespace theme;
using text::Weight;

namespace {

// Designed at full size and scaled to fit the window.
constexpr float kBlockW = 420;  // the text and buttons
constexpr float kBlockH = 434;
constexpr float kWideBoard = 520;  // the demo board with its frame
constexpr float kWideGap = 90;
constexpr float kNarrowBoard = 340;
constexpr float kNarrowGap = 30;

struct TitleLayout {
    bool wide = true;   // the board is beside the text, not above it
    float scale = 1;
    Rectangle board{};  // the demo board's outer square, frame included
    Vector2 block{};    // top-left of the text and buttons

    static TitleLayout fit(float screenW, float screenH);

    float blockWidth() const { return kBlockW * scale; }
    // Text and buttons are left-aligned beside the board, centered under it.
    float startX(float width) const { return wide ? block.x : block.x + (blockWidth() - width) / 2; }
};

TitleLayout TitleLayout::fit(float screenW, float screenH) {
    TitleLayout layout{.wide = screenW >= 860 && screenW > screenH * 1.2f};
    if (layout.wide) {
        const float totalW = kBlockW + kWideGap + kWideBoard;
        const float f = std::min({1.0f, (screenW - 80) / totalW, (screenH - 80) / kWideBoard});
        const float left = (screenW - totalW * f) / 2;
        layout.scale = f;
        layout.block = {left, (screenH - kBlockH * f) / 2};
        layout.board = {left + (kBlockW + kWideGap) * f, (screenH - kWideBoard * f) / 2, kWideBoard * f, kWideBoard * f};
    } else {
        const float totalH = kNarrowBoard + kNarrowGap + kBlockH;
        const float f = std::min({1.0f, (screenW - 32) / kBlockW, (screenH - 40) / totalH});
        const float top = (screenH - totalH * f) / 2;
        layout.scale = f;
        layout.board = {(screenW - kNarrowBoard * f) / 2, top, kNarrowBoard * f, kNarrowBoard * f};
        layout.block = {(screenW - kBlockW * f) / 2, top + (kNarrowBoard + kNarrowGap) * f};
    }
    return layout;
}

BoardLayout demoBoardLayout(const Rectangle& outer) {
    const float frame = std::clamp(outer.width * 0.045f, 12.0f, BoardLayout::kMaxFrame);
    return BoardLayout{.x = outer.x + frame, .y = outer.y + frame, .cell = std::floor((outer.width - 2 * frame) / 8)};
}

// "Live" tag: these pieces really are playing, both sides at once.
void drawLiveTag(const TitleLayout& layout) {
    const float f = layout.scale;
    const float size = 12 * f;
    const float y = layout.board.y - 20 * f;
    const float pulse = 0.55f + 0.45f * static_cast<float>(std::sin(GetTime() * 4.0));
    DrawCircleV(Vector2{layout.board.x + 4 * f, y}, 4 * f, Fade(kLive, pulse));
    text::draw("LIVE  -  BOTH SIDES MOVE AT ONCE", layout.board.x + 14 * f, y - size / 2 - 1, size, kMuted,
               Weight::Bold, 1.5f * f);
}

// The name and the line under it. Returns the y below them.
float drawHeading(const TitleLayout& layout) {
    const float f = layout.scale;
    float y = layout.block.y;
    const auto line = [&](const char* text, float size, ::Color color, Weight weight, float tracking) {
        text::draw(text, layout.startX(text::width(text, size, weight, tracking)), y, size, color, weight, tracking);
    };
    line("REAL-TIME CHESS", 14 * f, kGold, Weight::Bold, 3 * f);
    y += 28 * f;
    line("KF Chess", 76 * f, kText, Weight::Bold, -1 * f);
    y += 88 * f;
    for (const char* text : {"No turns. Every piece can move at any moment,", "so strike first, and jump to dodge."}) {
        line(text, 19 * f, kMuted, Weight::Regular, 0);
        y += 28 * f;
    }
    return y + 30 * f;
}

void drawRules(const TitleLayout& layout, float y) {
    static constexpr std::pair<const char*, const char*> kRules[] = {
        {"LEFT CLICK", "a piece, then a square: move"},
        {"RIGHT CLICK", "a piece: jump over an attack"},
        {"WIN", "capture the enemy king"},
    };
    const float f = layout.scale;
    const float keyW = 118 * f;
    const float x = layout.startX(keyW + 250 * f);
    for (const auto& [key, rule] : kRules) {
        text::draw(key, x, y + 2 * f, 12 * f, kGold, Weight::Bold, 1.5f * f);
        text::draw(rule, x + keyW, y, 16 * f, kText);
        y += 26 * f;
    }
}

void drawFooter(float scale, bool online) {
    const char* footer = online ? "M: sound on/off" : "Online play is in the browser version   |   M: sound on/off";
    const float size = 13 * scale;
    text::draw(footer, centeredX(text::width(footer, size)), static_cast<float>(view::height()) - 28 * scale, size,
               Fade(kMuted, 0.7f));
}

// The three buttons, from y down.
TitleScreen::Action drawButtons(Ui& ui, const TitleLayout& layout, float y, bool online, bool active) {
    using Action = TitleScreen::Action;
    const float f = layout.scale;
    const float x = layout.block.x;
    const float width = layout.blockWidth();
    const float gap = 12 * f;
    const float half = (width - gap) / 2;

    if (ui.button(Rectangle{x, y, width, 56 * f}, "Play against the computer",
                  {.size = 20 * f, .style = ButtonStyle::Primary}) ||
        (active && IsKeyPressed(KEY_ENTER))) {
        return Action::PlayLocal;
    }
    y += 68 * f;
    const ButtonLook roomButton{.enabled = online, .size = 18 * f};
    if (ui.button(Rectangle{x, y, half, 52 * f}, "Create a room", roomButton)) {
        return Action::CreateRoom;
    }
    if (ui.button(Rectangle{x + half + gap, y, half, 52 * f}, "Join a room", roomButton)) {
        return Action::JoinRoom;
    }
    return Action::None;
}

}  // namespace

TitleScreen::Action TitleScreen::frame(Ui& ui, BoardView& boardView, double frameMs, bool active) {
    demo_.update(frameMs);

    const TitleLayout layout =
        TitleLayout::fit(static_cast<float>(view::width()), static_cast<float>(view::height()));
    const Rectangle& board = layout.board;
    drawBackground(Vector2{board.x + board.width / 2, board.y + board.height / 2}, board.width * 0.95f);
    boardView.draw(demoBoardLayout(board), demo_.snapshot());
    drawLiveTag(layout);
    const float buttonsY = drawHeading(layout);

    const bool online = web::onlineAvailable();
    ui.setBlocked(!active);
    const Action action = drawButtons(ui, layout, buttonsY, online, active);
    ui.setBlocked(false);
    if (action != Action::None) {
        return action;  // another screen takes over within this frame
    }
    drawRules(layout, buttonsY + 154 * layout.scale);
    drawFooter(layout.scale, online);
    return Action::None;
}

}  // namespace kfgame

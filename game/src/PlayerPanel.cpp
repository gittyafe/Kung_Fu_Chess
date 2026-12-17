#include "PlayerPanel.h"

#include "Text.h"
#include "Theme.h"

#include <algorithm>
#include <string>

namespace kfgame {

namespace {

// No `using kfchess::Color`: raylib's WHITE/BLACK macros expand to the bare name Color.
using kfchess::PieceType;

constexpr float kPadding = 14;
constexpr float kHeaderHeight = 58;
constexpr float kRowHeight = 28;
constexpr int kIconsPerRow = 8;
constexpr int kIconRows = 2;
constexpr float kIconGap = 4;
constexpr float kRoundness = 0.06f;

using text::Weight;

void drawTextAt(const char* text, float x, float y, float size, ::Color color, Weight weight = Weight::Regular) {
    text::draw(text, x, y, size, color, weight);
}

void drawCentered(const char* text, float centerX, float y, float size, ::Color color) {
    drawTextAt(text, centerX - text::width(text, size) / 2, y, size, color);
}

void drawHeader(Rectangle area, kfchess::Color player, int score) {
    DrawRectangleRec(Rectangle{area.x, area.y, area.width, kHeaderHeight}, theme::kPanelHeader);
    const bool white = player == kfchess::Color::White;
    const Vector2 disc{area.x + kPadding + 11, area.y + kHeaderHeight / 2};
    DrawCircleV(disc, 11, white ? ::Color{250, 246, 238, 255} : ::Color{28, 22, 18, 255});
    DrawCircleLinesV(disc, 11, white ? ::Color{190, 170, 145, 255} : ::Color{120, 96, 76, 255});
    drawTextAt(white ? "White" : "Black", area.x + kPadding + 32, area.y + 17, 21, theme::kText, Weight::Bold);

    const char* scoreText = TextFormat("%d", score);
    const float scoreWidth = text::width(scoreText, 21, Weight::Bold);
    drawTextAt(scoreText, area.x + area.width - kPadding - scoreWidth, area.y + 17, 21, theme::kGold, Weight::Bold);
}

// Returns the height used.
float drawCaptured(const std::vector<PieceType>& captured, kfchess::Color capturedColor,
                   const SpriteLibrary& sprites, float x, float y, float width) {
    const float icon = std::min(28.0f, (width - 20) / kIconsPerRow - kIconGap);
    const float step = icon + kIconGap;
    const float height = 30 + kIconRows * step + 6;
    DrawRectangleRounded(Rectangle{x, y, width, height}, 0.15f, 6, Fade(BLACK, 0.25f));
    text::draw("CAPTURED", x + 10, y + 7, 11, theme::kGold, Weight::Bold, 1.5f);

    const float top = y + 26;
    if (captured.empty()) {
        drawCentered("Nothing yet", x + width / 2, top + step / 2 - 2, 13, theme::kMuted);
        return height;
    }
    const auto shown = std::min<std::size_t>(captured.size(), kIconsPerRow * kIconRows);
    for (std::size_t i = 0; i < shown; ++i) {
        const Animation& idle = sprites.get(capturedColor, captured[i], kfchess::State::Idle);
        if (idle.frames.empty()) continue;
        const Texture2D& texture = idle.frames.front();
        const float iconX = x + 10 + static_cast<float>(i % kIconsPerRow) * step;
        const float iconY = top + static_cast<float>(i / kIconsPerRow) * step;
        // A light tile, so black pieces show on the dark panel.
        DrawRectangleRounded(Rectangle{iconX, iconY, icon, icon}, 0.25f, 6, theme::kLightSquare);
        DrawTexturePro(texture, Rectangle{0, 0, static_cast<float>(texture.width), static_cast<float>(texture.height)},
                       Rectangle{iconX, iconY, icon, icon}, Vector2{0, 0}, 0, WHITE);
    }
    return height;
}

void drawMoves(const std::vector<kfchess::MoveRecord>& moves, Rectangle area) {
    const float timeX = area.x + kPadding;
    const float moveX = area.x + area.width / 2 - 4;
    text::draw("TIME", timeX, area.y + 7, 11, theme::kGold, Weight::Bold, 1.5f);
    text::draw("MOVE", moveX, area.y + 7, 11, theme::kGold, Weight::Bold, 1.5f);
    DrawRectangleRec(Rectangle{area.x + kPadding, area.y + 24, area.width - 2 * kPadding, 1}, Fade(theme::kGold, 0.2f));

    const float top = area.y + 26;
    if (moves.empty()) {
        drawCentered("No moves yet", area.x + area.width / 2, top + 12, 13, theme::kMuted);
        return;
    }
    // The latest moves that fit, oldest at the top.
    const auto fit = static_cast<std::size_t>(std::max(0.0f, (area.height - 30) / kRowHeight));
    const std::size_t first = moves.size() > fit ? moves.size() - fit : 0;
    for (std::size_t i = first; i < moves.size(); ++i) {
        const float rowY = top + static_cast<float>(i - first) * kRowHeight;
        if ((i - first) % 2 == 1) {
            DrawRectangleRec(Rectangle{area.x, rowY, area.width, kRowHeight}, Fade(theme::kText, 0.04f));
        }
        const kfchess::MoveRecord& move = moves[i];
        drawTextAt(kfchess::formatClock(move.timeMs).c_str(), timeX, rowY + 7, 13, theme::kMuted);
        const std::string text = move.from.toString() + " -> " + move.to.toString();
        drawTextAt(text.c_str(), moveX, rowY + 4, 18, theme::kText);
    }
}

}  // namespace

void drawPlayerPanel(Rectangle area, kfchess::Color player, const kfchess::GameLog& log,
                     const SpriteLibrary& sprites, bool highlighted) {
    DrawRectangleRounded(Rectangle{area.x, area.y + 4, area.width, area.height}, kRoundness, 8, Fade(BLACK, 0.3f));
    DrawRectangleRounded(area, kRoundness, 8, theme::kPanel);

    // Header with square bottom corners: round the top, then cover the bottom.
    DrawRectangleRounded(Rectangle{area.x, area.y, area.width, kHeaderHeight * 2}, kRoundness * 2, 8, theme::kPanelHeader);
    drawHeader(area, player, log.score(player));
    DrawRectangleRec(Rectangle{area.x, area.y + kHeaderHeight, area.width, kHeaderHeight}, theme::kPanel);

    const float capturedY = area.y + kHeaderHeight + kPadding;
    const float capturedHeight = drawCaptured(log.captured(player), kfchess::opposite(player), sprites,
                                              area.x + kPadding, capturedY, area.width - 2 * kPadding);
    const float movesY = capturedY + capturedHeight + kPadding / 2;
    drawMoves(log.moves(player), Rectangle{area.x, movesY, area.width, area.y + area.height - movesY});

    DrawRectangleRoundedLinesEx(area, kRoundness, 8, highlighted ? 3.0f : 1.0f,
                                highlighted ? theme::kGold : Fade(theme::kGold, 0.3f));
}

void drawPlayerStrip(Rectangle area, kfchess::Color player, const kfchess::GameLog& log,
                     const SpriteLibrary& sprites, bool highlighted) {
    constexpr float kRound = 0.3f;
    DrawRectangleRounded(Rectangle{area.x, area.y + 3, area.width, area.height}, kRound, 8, Fade(BLACK, 0.3f));
    DrawRectangleRounded(area, kRound, 8, theme::kPanelHeader);

    const bool white = player == kfchess::Color::White;
    const float middle = area.y + area.height / 2;
    const float textY = middle - 10;
    const Vector2 disc{area.x + kPadding + 9, middle};
    DrawCircleV(disc, 9, white ? ::Color{250, 246, 238, 255} : ::Color{28, 22, 18, 255});
    DrawCircleLinesV(disc, 9, white ? ::Color{190, 170, 145, 255} : ::Color{120, 96, 76, 255});
    float x = area.x + kPadding + 26;
    const char* name = white ? "White" : "Black";
    drawTextAt(name, x, textY, 20, theme::kText, Weight::Bold);
    x += text::width(name, 20, Weight::Bold) + 12;
    const char* score = TextFormat("%d", log.score(player));
    drawTextAt(score, x, textY, 20, theme::kGold, Weight::Bold);
    x += text::width(score, 20, Weight::Bold) + 16;

    // The last move on the right, then as many captured pieces as fit between.
    float right = area.x + area.width - kPadding;
    const auto& moves = log.moves(player);
    if (!moves.empty()) {
        const std::string text = moves.back().from.toString() + " -> " + moves.back().to.toString();
        right -= text::width(text.c_str(), 18);
        drawTextAt(text.c_str(), right, textY + 1, 18, theme::kText);
        right -= 12;
    }
    const float icon = area.height - 16;
    const float step = icon * 0.7f;  // overlapping a little, like a pile
    const auto& captured = log.captured(player);
    for (std::size_t i = 0; i < captured.size() && x + icon <= right; ++i, x += step) {
        const Animation& idle = sprites.get(kfchess::opposite(player), captured[i], kfchess::State::Idle);
        if (idle.frames.empty()) continue;
        const Texture2D& texture = idle.frames.front();
        DrawCircleV(Vector2{x + icon / 2, middle}, icon / 2, theme::kLightSquare);
        DrawCircleLinesV(Vector2{x + icon / 2, middle}, icon / 2, theme::kPanelHeader);
        DrawTexturePro(texture, Rectangle{0, 0, static_cast<float>(texture.width), static_cast<float>(texture.height)},
                       Rectangle{x, middle - icon / 2, icon, icon}, Vector2{0, 0}, 0, WHITE);
    }

    DrawRectangleRoundedLinesEx(area, kRound, 8, highlighted ? 3.0f : 1.0f,
                                highlighted ? theme::kGold : Fade(theme::kGold, 0.3f));
}

}  // namespace kfgame

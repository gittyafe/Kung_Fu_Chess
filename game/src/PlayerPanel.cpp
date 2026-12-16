#include "PlayerPanel.h"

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

void drawTextAt(const char* text, float x, float y, int size, ::Color color) {
    DrawText(text, static_cast<int>(x), static_cast<int>(y), size, color);
}

void drawCentered(const char* text, float centerX, float y, int size, ::Color color) {
    drawTextAt(text, centerX - static_cast<float>(MeasureText(text, size)) / 2, y, size, color);
}

void drawHeader(Rectangle area, kfchess::Color player, int score) {
    DrawRectangleRec(Rectangle{area.x, area.y, area.width, kHeaderHeight}, theme::kFrame);
    const bool white = player == kfchess::Color::White;
    const Vector2 disc{area.x + kPadding + 11, area.y + kHeaderHeight / 2};
    DrawCircleV(disc, 11, white ? ::Color{250, 246, 238, 255} : ::Color{28, 22, 18, 255});
    DrawCircleLinesV(disc, 11, white ? ::Color{190, 170, 145, 255} : ::Color{120, 96, 76, 255});
    drawTextAt(white ? "White" : "Black", area.x + kPadding + 32, area.y + 19, 20, theme::kHeaderText);

    const char* scoreText = TextFormat("%d", score);
    const float scoreWidth = static_cast<float>(MeasureText(scoreText, 20));
    drawTextAt(scoreText, area.x + area.width - kPadding - scoreWidth, area.y + 19, 20, theme::kGold);
}

// Returns the height used.
float drawCaptured(const std::vector<PieceType>& captured, kfchess::Color capturedColor,
                   const SpriteLibrary& sprites, float x, float y, float width) {
    const float icon = std::min(28.0f, (width - 20) / kIconsPerRow - kIconGap);
    const float step = icon + kIconGap;
    const float height = 30 + kIconRows * step + 6;
    DrawRectangleRounded(Rectangle{x, y, width, height}, 0.15f, 6, theme::kCapturedBox);
    drawTextAt("Captured", x + 10, y + 8, 10, theme::kLabel);

    const float top = y + 26;
    if (captured.empty()) {
        drawCentered("Nothing yet", x + width / 2, top + step / 2, 10, theme::kTimeText);
        return height;
    }
    const auto shown = std::min<std::size_t>(captured.size(), kIconsPerRow * kIconRows);
    for (std::size_t i = 0; i < shown; ++i) {
        const Animation& idle = sprites.get(capturedColor, captured[i], kfchess::State::Idle);
        if (idle.frames.empty()) continue;
        const Texture2D& texture = idle.frames.front();
        const float iconX = x + 10 + static_cast<float>(i % kIconsPerRow) * step;
        const float iconY = top + static_cast<float>(i / kIconsPerRow) * step;
        DrawTexturePro(texture, Rectangle{0, 0, static_cast<float>(texture.width), static_cast<float>(texture.height)},
                       Rectangle{iconX, iconY, icon, icon}, Vector2{0, 0}, 0, WHITE);
    }
    return height;
}

void drawMoves(const std::vector<kfchess::MoveRecord>& moves, Rectangle area) {
    const float timeX = area.x + kPadding;
    const float moveX = area.x + area.width / 2 - 4;
    drawTextAt("Time", timeX, area.y + 8, 10, theme::kLabel);
    drawTextAt("Move", moveX, area.y + 8, 10, theme::kLabel);
    DrawRectangleRec(Rectangle{area.x + kPadding, area.y + 24, area.width - 2 * kPadding, 1}, theme::kDivider);

    const float top = area.y + 26;
    if (moves.empty()) {
        drawCentered("No moves yet", area.x + area.width / 2, top + 14, 10, theme::kTimeText);
        return;
    }
    // The latest moves that fit, oldest at the top.
    const auto fit = static_cast<std::size_t>(std::max(0.0f, (area.height - 30) / kRowHeight));
    const std::size_t first = moves.size() > fit ? moves.size() - fit : 0;
    for (std::size_t i = first; i < moves.size(); ++i) {
        const float rowY = top + static_cast<float>(i - first) * kRowHeight;
        if ((i - first) % 2 == 1) {
            DrawRectangleRec(Rectangle{area.x, rowY, area.width, kRowHeight}, theme::kRowStripe);
        }
        const kfchess::MoveRecord& move = moves[i];
        drawTextAt(kfchess::formatClock(move.timeMs).c_str(), timeX, rowY + 9, 10, theme::kTimeText);
        const std::string text = move.from.toString() + " -> " + move.to.toString();
        drawTextAt(text.c_str(), moveX, rowY + 4, 20, theme::kMoveText);
    }
}

}  // namespace

void drawPlayerPanel(Rectangle area, kfchess::Color player, const kfchess::GameLog& log,
                     const SpriteLibrary& sprites, bool highlighted) {
    DrawRectangleRounded(Rectangle{area.x, area.y + 4, area.width, area.height}, kRoundness, 8, Fade(BLACK, 0.08f));
    DrawRectangleRounded(area, kRoundness, 8, theme::kCard);

    // Header with square bottom corners: round the top, then cover the bottom.
    DrawRectangleRounded(Rectangle{area.x, area.y, area.width, kHeaderHeight * 2}, kRoundness * 2, 8, theme::kFrame);
    drawHeader(area, player, log.score(player));
    DrawRectangleRec(Rectangle{area.x, area.y + kHeaderHeight, area.width, kHeaderHeight}, theme::kCard);

    const float capturedY = area.y + kHeaderHeight + kPadding;
    const float capturedHeight = drawCaptured(log.captured(player), kfchess::opposite(player), sprites,
                                              area.x + kPadding, capturedY, area.width - 2 * kPadding);
    const float movesY = capturedY + capturedHeight + kPadding / 2;
    drawMoves(log.moves(player), Rectangle{area.x, movesY, area.width, area.y + area.height - movesY});

    DrawRectangleRoundedLinesEx(area, kRoundness, 8, highlighted ? 3.0f : 1.0f,
                                highlighted ? theme::kGold : theme::kCardBorder);
}

}  // namespace kfgame

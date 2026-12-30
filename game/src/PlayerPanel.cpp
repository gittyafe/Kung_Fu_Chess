#include "PlayerPanel.h"

#include "Text.h"
#include "Theme.h"
#include "View.h"

#include "kfchess/engine/GameLog.h"

#include <raylib.h>

#include <algorithm>
#include <string>
#include <vector>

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
constexpr float kStripRoundness = 0.3f;

using text::Weight;

// What one panel or strip shows.
struct Player {
    kfchess::Color color;
    const char* name;
    const kfchess::GameLog& log;
    bool isWinner;
};

void drawCentered(const char* text, float centerX, float y, float size, ::Color color) {
    text::draw(text, centerX - text::width(text, size) / 2, y, size, color);
}

std::string moveText(const kfchess::MoveRecord& move) { return move.from.toString() + " -> " + move.to.toString(); }

void drawColorDisc(Vector2 center, float radius, kfchess::Color player) {
    const bool white = player == kfchess::Color::White;
    DrawCircleV(center, radius, white ? theme::kWhitePlayer : theme::kBlackPlayer);
    DrawCircleLinesV(center, radius, white ? theme::kWhitePlayerEdge : theme::kBlackPlayerEdge);
}

void drawOutline(Rectangle area, float roundness, bool highlighted) {
    DrawRectangleRoundedLinesEx(area, roundness, 8, highlighted ? 3.0f : 1.0f,
                                highlighted ? theme::kGold : Fade(theme::kGold, 0.3f));
}

// The picture of a captured piece; nullptr if its sprites are missing.
const Texture2D* iconOf(const SpriteLibrary& sprites, kfchess::Color color, PieceType type) {
    const Animation& idle = sprites.get(color, type, kfchess::State::Idle);
    return idle.frames.empty() ? nullptr : &idle.frames.front();
}

void drawHeader(Rectangle area, const Player& player) {
    DrawRectangleRec(Rectangle{area.x, area.y, area.width, kHeaderHeight}, theme::kPanelHeader);
    drawColorDisc(Vector2{area.x + kPadding + 11, area.y + kHeaderHeight / 2}, 11, player.color);
    text::draw(player.name, area.x + kPadding + 32, area.y + 17, 21, theme::kText, Weight::Bold);

    const char* score = TextFormat("%d", player.log.score(player.color));
    const float scoreWidth = text::width(score, 21, Weight::Bold);
    text::draw(score, area.x + area.width - kPadding - scoreWidth, area.y + 17, 21, theme::kGold, Weight::Bold);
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
        const Texture2D* texture = iconOf(sprites, capturedColor, captured[i]);
        if (texture == nullptr) continue;
        const float iconX = x + 10 + static_cast<float>(i % kIconsPerRow) * step;
        const float iconY = top + static_cast<float>(i / kIconsPerRow) * step;
        // A light tile, so black pieces show on the dark panel.
        DrawRectangleRounded(Rectangle{iconX, iconY, icon, icon}, 0.25f, 6, theme::kLightSquare);
        drawSprite(*texture, Rectangle{iconX, iconY, icon, icon});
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
        text::draw(kfchess::formatClock(move.timeMs).c_str(), timeX, rowY + 7, 13, theme::kMuted);
        text::draw(moveText(move).c_str(), moveX, rowY + 4, 18, theme::kText);
    }
}

// A player's card beside the board.
void drawPanel(Rectangle area, const Player& player, const SpriteLibrary& sprites) {
    DrawRectangleRounded(Rectangle{area.x, area.y + 4, area.width, area.height}, kRoundness, 8, Fade(BLACK, 0.3f));
    DrawRectangleRounded(area, kRoundness, 8, theme::kPanel);

    // Header with square bottom corners: round the top, then cover the bottom.
    DrawRectangleRounded(Rectangle{area.x, area.y, area.width, kHeaderHeight * 2}, kRoundness * 2, 8, theme::kPanelHeader);
    drawHeader(area, player);
    DrawRectangleRec(Rectangle{area.x, area.y + kHeaderHeight, area.width, kHeaderHeight}, theme::kPanel);

    const float capturedY = area.y + kHeaderHeight + kPadding;
    const float capturedHeight = drawCaptured(player.log.captured(player.color), kfchess::opposite(player.color), sprites,
                                              area.x + kPadding, capturedY, area.width - 2 * kPadding);
    const float movesY = capturedY + capturedHeight + kPadding / 2;
    drawMoves(player.log.moves(player.color), Rectangle{area.x, movesY, area.width, area.y + area.height - movesY});

    drawOutline(area, kRoundness, player.isWinner);
}

// Captured pieces in a row from x, as many as fit before right.
void drawCapturedPile(const Player& player, const SpriteLibrary& sprites, float x, float right, float middle, float icon) {
    const float step = icon * 0.7f;  // overlapping a little, like a pile
    for (const PieceType type : player.log.captured(player.color)) {
        if (x + icon > right) break;
        if (const Texture2D* texture = iconOf(sprites, kfchess::opposite(player.color), type)) {
            const Vector2 center{x + icon / 2, middle};
            DrawCircleV(center, icon / 2, theme::kLightSquare);
            DrawCircleLinesV(center, icon / 2, theme::kPanelHeader);
            drawSprite(*texture, Rectangle{x, middle - icon / 2, icon, icon});
        }
        x += step;
    }
}

// The same in one row, for narrow windows: name, score, the pieces taken, and the last move.
void drawStrip(Rectangle area, const Player& player, const SpriteLibrary& sprites) {
    DrawRectangleRounded(Rectangle{area.x, area.y + 3, area.width, area.height}, kStripRoundness, 8, Fade(BLACK, 0.3f));
    DrawRectangleRounded(area, kStripRoundness, 8, theme::kPanelHeader);

    const float middle = area.y + area.height / 2;
    const float textY = middle - 10;
    drawColorDisc(Vector2{area.x + kPadding + 9, middle}, 9, player.color);
    float x = area.x + kPadding + 26;
    text::draw(player.name, x, textY, 20, theme::kText, Weight::Bold);
    x += text::width(player.name, 20, Weight::Bold) + 12;
    const char* score = TextFormat("%d", player.log.score(player.color));
    text::draw(score, x, textY, 20, theme::kGold, Weight::Bold);
    x += text::width(score, 20, Weight::Bold) + 16;

    // The last move on the right, then the captured pieces between.
    float right = area.x + area.width - kPadding;
    if (const auto& moves = player.log.moves(player.color); !moves.empty()) {
        const std::string text = moveText(moves.back());
        right -= text::width(text.c_str(), 18);
        text::draw(text.c_str(), right, textY + 1, 18, theme::kText);
        right -= 12;
    }
    drawCapturedPile(player, sprites, x, right, middle, area.height - 16);

    drawOutline(area, kStripRoundness, player.isWinner);
}

}  // namespace

void drawPlayers(const BoardLayout& layout, const Match& match, const SpriteLibrary& sprites) {
    const auto outcome = match.outcome();
    const auto playerOf = [&](kfchess::Color color) {
        return Player{color, match.nameOf(color), match.log(), outcome && outcome->winner == color};
    };
    const kfchess::Color myColor = match.player().value_or(kfchess::Color::White);
    const Player mine = playerOf(myColor);
    const Player theirs = playerOf(kfchess::opposite(myColor));

    const Rectangle board = layout.outerRect();
    if (layout.compact) {
        constexpr float kHeight = BoardLayout::kStripHeight;
        constexpr float kGap = BoardLayout::kStripGap;
        drawStrip(Rectangle{board.x, board.y - kGap - kHeight, board.width, kHeight}, theirs, sprites);
        drawStrip(Rectangle{board.x, board.y + board.height + kGap, board.width, kHeight}, mine, sprites);
        return;
    }
    const float width = BoardLayout::panelWidth(static_cast<float>(view::width()));
    const float gap = (board.x - width) / 2;
    drawPanel(Rectangle{gap, board.y, width, board.height}, mine, sprites);
    drawPanel(Rectangle{board.x + board.width + gap, board.y, width, board.height}, theirs, sprites);
}

}  // namespace kfgame

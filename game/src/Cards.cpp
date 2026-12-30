#include "Cards.h"

#include "Text.h"
#include "Theme.h"
#include "Web.h"

#include "kfchess/engine/GameLog.h"

#include <raylib.h>

#include <cctype>
#include <cmath>
#include <optional>

namespace kfgame {

using namespace theme;
using kfchess::opposite;
using text::Weight;

namespace {

constexpr ButtonLook kPrimary{.style = ButtonStyle::Primary};

const char* gameOverTitle(const Outcome& outcome, std::optional<kfchess::Color> player) {
    if (!outcome.winner) return "Game over";
    if (player) return *outcome.winner == *player ? "You win!" : "You lose";
    return TextFormat("%s wins!", colorName(*outcome.winner));
}

const char* disconnectReason(const Outcome& outcome, std::optional<kfchess::Color> player) {
    if (!player) {
        return TextFormat("%s left the game", colorName(opposite(outcome.winner.value_or(kfchess::Color::Black))));
    }
    return outcome.winner == *player ? "Your opponent left the game" : "You were away too long";
}

struct RematchButton {
    const char* label;
    bool enabled;
};

RematchButton rematchButton(const OnlineMatch* online) {
    if (online == nullptr) return {"New game", true};
    if (online->opponentLeftAfterGame()) return {"Opponent left", false};
    if (online->rematchRequested()) return {"Asked...", false};
    return {online->opponentWantsRematch() ? "Accept rematch" : "Rematch", true};
}

// The largest size, down to 12, at which the text fits the card.
float fitToCard(const char* text, float size, const Rectangle& card) {
    while (size > 12 && text::width(text, size) > card.width - 24) {
        --size;
    }
    return size;
}

}  // namespace

void JoinRoomCard::readKeys() {
    for (int key = GetCharPressed(); key != 0; key = GetCharPressed()) {
        if (key >= 128 || code_.size() >= web::kRoomCodeLength) {
            continue;
        }
        const auto c = static_cast<char>(std::toupper(key));
        if (web::isRoomCodeChar(c)) {
            code_ += c;
        }
    }
    if (IsKeyPressed(KEY_BACKSPACE) && !code_.empty()) {
        code_.pop_back();
    }
}

CardAction JoinRoomCard::frame(Ui& ui) {
    readKeys();
    const bool ready = code_.size() == web::kRoomCodeLength;

    const Rectangle card = drawCard(440, 270);
    const float top = std::trunc(card.y);
    drawCenteredText("Join a room", top + 24, 34, kText, Weight::Bold);
    drawCenteredText("Type the code your opponent sent you", top + 74, 20, kMuted);

    const Rectangle box{centeredX(200), card.y + 108, 200, 60};
    DrawRectangleRounded(box, 0.2f, 8, Fade(BLACK, 0.3f));
    DrawRectangleRoundedLinesEx(box, 0.2f, 8, 1.5f, Fade(kGold, 0.7f));
    const bool caret = !ready && std::fmod(GetTime(), 1.0) < 0.5;
    drawCenteredText(TextFormat("%s%s", code_.c_str(), caret ? "_" : ""), box.y + 10, 38, kText, Weight::Bold);

    const auto [join, back] = buttonRow(card);
    if (ui.button(join, "Join", {.enabled = ready, .style = ButtonStyle::Primary}) ||
        (ready && IsKeyPressed(KEY_ENTER))) {
        return CardAction::Accept;
    }
    if (ui.button(back, "Back") || IsKeyPressed(KEY_ESCAPE)) {
        return CardAction::Leave;
    }
    return CardAction::None;
}

CardAction WaitingCard::frame(Ui& ui, const OnlineMatch& match) {
    const Rectangle card = drawCard(560, 300);
    const float top = std::trunc(card.y);
    const std::string& code = match.roomCode();
    drawCenteredText(TextFormat("Room %s", code.c_str()), top + 24, 38, kText, Weight::Bold);

    Rectangle leave = singleButton(card);
    if (match.status() == OnlineMatch::Status::Connecting) {
        drawCenteredText("Connecting...", top + 110, 22, kMuted);
    } else {
        const std::string link = web::roomLink(code);
        drawCenteredText("Send your opponent this link:", top + 80, 20, kMuted);
        drawCenteredText(link.c_str(), top + 110, 18, kGold, Weight::Bold);
        const auto pulse = static_cast<float>(0.6 + 0.4 * std::sin(GetTime() * 3.0));
        drawCenteredText("Waiting for your opponent...", top + 168, 22, Fade(kGold, pulse));

        const auto [copy, right] = buttonRow(card);
        leave = right;
        if (ui.button(copy, GetTime() - copiedAt_ < 2 ? "Copied!" : "Copy link", kPrimary)) {
            web::copyText(link);
            copiedAt_ = GetTime();
        }
    }
    return ui.button(leave, "Leave") || IsKeyPressed(KEY_ESCAPE) ? CardAction::Leave : CardAction::None;
}

CardAction gameOverCard(Ui& ui, const Match& match, const OnlineMatch* online, int elapsedMs) {
    const Outcome outcome = *match.outcome();
    const auto player = match.player();
    const bool won = player && outcome.winner == *player;

    const Rectangle card = drawCard(460, 270);
    const float top = std::trunc(card.y);
    drawCenteredText(gameOverTitle(outcome, player), top + 24, 46, won ? kGold : kText, Weight::Bold);
    if (outcome.reason == "disconnect") {
        drawCenteredText(disconnectReason(outcome, player), top + 84, 20, kMuted);
    }
    const kfchess::GameLog& log = match.log();
    drawCenteredText(TextFormat("Score  White %d : %d Black", log.score(kfchess::Color::White),
                                log.score(kfchess::Color::Black)),
                     top + 112, 20, kMuted);
    drawCenteredText(TextFormat("Game time %s", kfchess::formatClock(elapsedMs).c_str()), top + 140, 20, kMuted);

    if (online != nullptr && online->watching()) {
        return ui.button(singleButton(card), "Menu", kPrimary) || IsKeyPressed(KEY_ESCAPE) ? CardAction::Leave
                                                                                           : CardAction::None;
    }
    const auto [again, menu] = buttonRow(card);
    const auto [label, enabled] = rematchButton(online);
    if (ui.button(again, label, {.enabled = enabled, .style = ButtonStyle::Primary}) ||
        (enabled && IsKeyPressed(KEY_N))) {
        return CardAction::Accept;
    }
    return ui.button(menu, "Menu") || IsKeyPressed(KEY_ESCAPE) ? CardAction::Leave : CardAction::None;
}

CardAction problemCard(Ui& ui, const Problem& problem) {
    const Rectangle card = drawCard(460, 220);
    const float top = std::trunc(card.y);
    const char* title = problem.title.c_str();
    drawCenteredText(title, top + 28, fitToCard(title, 34, card), kText, Weight::Bold);
    drawCenteredText(problem.detail, top + 84, fitToCard(problem.detail, 20, card), kMuted);

    bool leave = false;
    if (problem.retryLabel != nullptr) {
        const auto [retry, menu] = buttonRow(card);
        if (ui.button(retry, problem.retryLabel, kPrimary)) {
            return CardAction::Accept;
        }
        leave = ui.button(menu, "Menu");
    } else {
        leave = ui.button(singleButton(card), "Menu", kPrimary);
    }
    return leave || IsKeyPressed(KEY_ESCAPE) ? CardAction::Leave : CardAction::None;
}

}  // namespace kfgame

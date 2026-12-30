#pragma once

#include "Match.h"
#include "OnlineMatch.h"
#include "Ui.h"

#include <string>

// The cards that open over a screen. Each draws one frame and returns the player's choice.
namespace kfgame {

enum class CardAction {
    None,
    Accept,  // the card's main button
    Leave,   // back to the title
};

// Where a player types the code of the room to join.
class JoinRoomCard {
public:
    void open() { code_.clear(); }
    CardAction frame(Ui& ui);
    const std::string& code() const { return code_; }

private:
    void readKeys();

    std::string code_;
};

// Connecting to a room, then waiting in it with the link to send.
class WaitingCard {
public:
    CardAction frame(Ui& ui, const OnlineMatch& match);

private:
    double copiedAt_ = -10;  // when "Copy link" was last clicked
};

// online: the match again when it is online, else nullptr.
CardAction gameOverCard(Ui& ui, const Match& match, const OnlineMatch* online, int elapsedMs);

struct Problem {
    std::string title;
    const char* detail;
    const char* retryLabel = nullptr;  // the Accept button; nullptr for none
};
CardAction problemCard(Ui& ui, const Problem& problem);

}  // namespace kfgame

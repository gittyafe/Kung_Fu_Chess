#pragma once

#include <cstddef>
#include <string>
#include <string_view>

// The page around the game: its address, the server and the clipboard.
// On the desktop online play is off and these do nothing.
namespace kfgame::web {

bool onlineAvailable();

// The room in the address bar (?room=K7QF), or "" if there is none.
std::string roomInAddress();
// Puts the room in the address bar, so reloading the page rejoins it; "" removes it.
void showRoomInAddress(const std::string& code);

std::string roomLink(const std::string& code);  // to send to the opponent
std::string socketUrl(const std::string& code, bool create);
void copyText(const std::string& text);

// Room codes: 4 characters without look-alikes (no I, O, 0 or 1).
inline constexpr std::size_t kRoomCodeLength = 4;
std::string newRoomCode();
bool isRoomCodeChar(char c);
bool isRoomCode(std::string_view code);

}  // namespace kfgame::web

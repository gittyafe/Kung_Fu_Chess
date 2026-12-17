#include "Web.h"

#include <algorithm>
#include <cstdlib>
#include <random>
#include <string_view>

#ifdef __EMSCRIPTEN__
#include <emscripten/emscripten.h>
#endif

namespace kfgame::web {

namespace {

constexpr std::string_view kCodeChars = "ABCDEFGHJKLMNPQRSTUVWXYZ23456789";

#ifdef __EMSCRIPTEN__
// Strings returned from JavaScript are malloc'ed; this takes ownership.
std::string take(char* text) {
    std::string result(text);
    std::free(text);
    return result;
}
#endif

}  // namespace

#ifdef __EMSCRIPTEN__

EM_JS(char*, kf_room_in_address, (), {
    const room = new URLSearchParams(location.search).get('room') || "";
    return stringToNewUTF8(room.toUpperCase());
});

EM_JS(void, kf_show_room_in_address, (const char* code), {
    const url = new URL(location.href);
    const room = UTF8ToString(code);
    if (room) url.searchParams.set('room', room); else url.searchParams.delete('room');
    history.replaceState(null, "", url);
});

EM_JS(char*, kf_room_link, (const char* code), {
    return stringToNewUTF8(location.origin + location.pathname + '?room=' + UTF8ToString(code));
});

EM_JS(char*, kf_socket_url, (const char* code, bool create), {
    const scheme = location.protocol === 'https:' ? 'wss://' : 'ws://';
    return stringToNewUTF8(scheme + location.host + '/ws/' + UTF8ToString(code) + (create ? '?create' : ""));
});

EM_JS(void, kf_copy_text, (const char* text), {
    navigator.clipboard?.writeText(UTF8ToString(text));
});

bool onlineAvailable() { return true; }
std::string roomInAddress() { return take(kf_room_in_address()); }
void showRoomInAddress(const std::string& code) { kf_show_room_in_address(code.c_str()); }
std::string roomLink(const std::string& code) { return take(kf_room_link(code.c_str())); }
std::string socketUrl(const std::string& code, bool create) { return take(kf_socket_url(code.c_str(), create)); }
void copyText(const std::string& text) { kf_copy_text(text.c_str()); }

#else

bool onlineAvailable() { return false; }
std::string roomInAddress() { return ""; }
void showRoomInAddress(const std::string&) {}
std::string roomLink(const std::string& code) { return "?room=" + code; }
std::string socketUrl(const std::string&, bool) { return ""; }
void copyText(const std::string&) {}

#endif

std::string newRoomCode() {
    std::random_device random;  // crypto.getRandomValues in the browser
    std::uniform_int_distribution<std::size_t> pick(0, kCodeChars.size() - 1);
    std::string code;
    for (int i = 0; i < 4; ++i) {
        code += kCodeChars[pick(random)];
    }
    return code;
}

bool isRoomCodeChar(char c) { return kCodeChars.find(c) != std::string_view::npos; }

bool isRoomCode(std::string_view code) {
    return code.size() == 4 && std::all_of(code.begin(), code.end(), isRoomCodeChar);
}

}  // namespace kfgame::web

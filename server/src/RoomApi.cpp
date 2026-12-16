// C functions the Durable Object calls. Several rooms can share one
// WebAssembly instance, so each is addressed by a handle.

#include "kfchess/net/OnlineRoom.h"

#include <memory>
#include <string>
#include <unordered_map>
#include <variant>

using kfchess::Color;
using kfchess::net::OnlineRoom;

namespace {

std::unordered_map<int, std::unique_ptr<OnlineRoom>> rooms;
int nextHandle = 1;
std::string lastJoinError;

OnlineRoom* find(int handle) {
    const auto it = rooms.find(handle);
    return it == rooms.end() ? nullptr : it->second.get();
}

// Seats cross the boundary as 0 (white) and 1 (black).
Color seatColor(int seat) { return seat == 0 ? Color::White : Color::Black; }

}  // namespace

extern "C" {

int kf_room_new() {
    const int handle = nextHandle++;
    rooms.emplace(handle, std::make_unique<OnlineRoom>());
    return handle;
}

void kf_room_free(int handle) { rooms.erase(handle); }

// The seat, 0 or 1. On failure -1, and kf_join_error() is the message for the newcomer.
int kf_room_join(int handle, int create) {
    OnlineRoom* room = find(handle);
    if (room == nullptr) return -1;
    const auto result = room->join(create != 0 ? OnlineRoom::Intent::Create : OnlineRoom::Intent::Join);
    if (const auto* error = std::get_if<OnlineRoom::JoinError>(&result)) {
        lastJoinError = kfchess::net::encode(OnlineRoom::errorMessage(*error));
        return -1;
    }
    return std::get<Color>(result) == Color::White ? 0 : 1;
}

const char* kf_join_error() { return lastJoinError.c_str(); }

void kf_room_leave(int handle, int seat) {
    if (OnlineRoom* room = find(handle)) room->leave(seatColor(seat));
}

void kf_room_receive(int handle, int seat, const char* json) {
    if (OnlineRoom* room = find(handle)) room->receive(seatColor(seat), json);
}

void kf_room_advance(int handle, int ms) {
    if (OnlineRoom* room = find(handle)) room->advance(ms);
}

// -1 when nothing is scheduled.
int kf_room_next_event_ms(int handle) {
    OnlineRoom* room = find(handle);
    if (room == nullptr) return -1;
    return room->msUntilNextEvent().value_or(-1);
}

// The messages to send, as [{"to":"all"|"white"|"black","msg":{...}}, ...].
// Valid until the next call.
const char* kf_room_take_outbox(int handle) {
    static std::string text;
    text = "[";
    if (OnlineRoom* room = find(handle)) {
        for (const auto& message : room->takeOutbox()) {
            if (text.size() > 1) text += ',';
            const char* to = !message.to ? "all" : *message.to == Color::White ? "white" : "black";
            text += std::string(R"({"to":")") + to + R"(","msg":)" + message.json + '}';
        }
    }
    text += ']';
    return text.c_str();
}

}  // extern "C"

#include "WebSocketClient.h"

#include <utility>

#ifdef __EMSCRIPTEN__
#include <emscripten/websocket.h>
#endif

namespace kfgame {

#ifdef __EMSCRIPTEN__

WebSocketClient::WebSocketClient(const std::string& url) {
    EmscriptenWebSocketCreateAttributes attributes;
    emscripten_websocket_init_create_attributes(&attributes);
    attributes.url = url.c_str();
    socket_ = emscripten_websocket_new(&attributes);
    if (socket_ <= 0) {
        return;
    }
    status_ = Status::Connecting;
    emscripten_websocket_set_onopen_callback(
        socket_, this, [](int, const EmscriptenWebSocketOpenEvent*, void* self) -> EM_BOOL {
            static_cast<WebSocketClient*>(self)->status_ = Status::Open;
            return EM_TRUE;
        });
    emscripten_websocket_set_onmessage_callback(
        socket_, this, [](int, const EmscriptenWebSocketMessageEvent* event, void* self) -> EM_BOOL {
            if (event->isText && event->numBytes > 0) {
                // Text frames end with a '\0' that numBytes counts.
                static_cast<WebSocketClient*>(self)->inbox_.emplace_back(
                    reinterpret_cast<const char*>(event->data), event->numBytes - 1);
            }
            return EM_TRUE;
        });
    emscripten_websocket_set_onclose_callback(
        socket_, this, [](int, const EmscriptenWebSocketCloseEvent*, void* self) -> EM_BOOL {
            static_cast<WebSocketClient*>(self)->status_ = Status::Closed;
            return EM_TRUE;
        });
    emscripten_websocket_set_onerror_callback(
        socket_, this, [](int, const EmscriptenWebSocketErrorEvent*, void* self) -> EM_BOOL {
            static_cast<WebSocketClient*>(self)->status_ = Status::Closed;
            return EM_TRUE;
        });
}

WebSocketClient::~WebSocketClient() {
    if (socket_ > 0) {
        emscripten_websocket_close(socket_, 1000, "bye");
        emscripten_websocket_delete(socket_);  // also drops the callbacks that point at this object
    }
}

void WebSocketClient::send(const std::string& text) {
    if (status_ == Status::Open) {
        emscripten_websocket_send_utf8_text(socket_, text.c_str());
    }
}

#else

WebSocketClient::WebSocketClient(const std::string&) {}
WebSocketClient::~WebSocketClient() = default;
void WebSocketClient::send(const std::string&) {}

#endif

std::vector<std::string> WebSocketClient::takeMessages() { return std::exchange(inbox_, {}); }

}  // namespace kfgame

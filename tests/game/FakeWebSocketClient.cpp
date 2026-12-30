#include "FakeWebSocketClient.h"

#include "WebSocketClient.h"

#include <utility>

namespace kfgame {

WebSocketClient::WebSocketClient(const std::string&) : status_(Status::Open) {}
WebSocketClient::~WebSocketClient() = default;
void WebSocketClient::send(const std::string& text) { fake_socket::fromClient.push_back(text); }

std::vector<std::string> WebSocketClient::takeMessages() {
    if (fake_socket::closed) status_ = Status::Closed;
    return std::exchange(fake_socket::toClient, {});
}

}  // namespace kfgame

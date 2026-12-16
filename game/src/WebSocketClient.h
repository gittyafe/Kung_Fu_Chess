#pragma once

#include <string>
#include <vector>

namespace kfgame {

// A WebSocket in the browser (Emscripten). On the desktop it never connects.
// Messages are queued by the browser's callbacks and taken once per frame.
class WebSocketClient {
public:
    enum class Status { Connecting, Open, Closed };

    explicit WebSocketClient(const std::string& url);
    ~WebSocketClient();
    WebSocketClient(const WebSocketClient&) = delete;
    WebSocketClient& operator=(const WebSocketClient&) = delete;

    Status status() const { return status_; }
    void send(const std::string& text);
    std::vector<std::string> takeMessages();

private:
    int socket_ = 0;
    Status status_ = Status::Closed;
    std::vector<std::string> inbox_;
};

}  // namespace kfgame

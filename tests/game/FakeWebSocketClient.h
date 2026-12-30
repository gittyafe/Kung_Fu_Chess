#pragma once

#include <string>
#include <vector>

// Replaces WebSocketClient.cpp in the tests: the test plays the server.
namespace fake_socket {

inline std::vector<std::string> toClient;    // taken by the client's next update
inline std::vector<std::string> fromClient;  // what the client sent
inline bool closed = false;

inline void reset() {
    toClient.clear();
    fromClient.clear();
    closed = false;
}

}  // namespace fake_socket

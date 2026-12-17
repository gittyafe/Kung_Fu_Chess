#include "OnlineMatch.h"

#include "Web.h"

#include <algorithm>
#include <cmath>
#include <utility>

namespace kfgame {

namespace net = kfchess::net;

namespace {

template <class... Ts>
struct Overloaded : Ts... {
    using Ts::operator()...;
};

}  // namespace

OnlineMatch::OnlineMatch(std::string roomCode, bool create)
    : roomCode_(std::move(roomCode)), socket_(web::socketUrl(roomCode_, create)) {}

void OnlineMatch::update(double frameMs) {
    nowMs_ += frameMs;
    for (const std::string& text : socket_.takeMessages()) {
        if (const auto message = net::parseServerMessage(text)) {
            handle(*message);
        }
    }
    const bool refused = status_ == Status::RoomFull || status_ == Status::RoomTaken ||
                         status_ == Status::NoSuchRoom || status_ == Status::RoomClosed;
    if (socket_.status() == WebSocketClient::Status::Closed && !refused) {
        status_ = Status::Disconnected;
    }
}

void OnlineMatch::handle(const net::ServerMessage& message) {
    std::visit(Overloaded{
                   [&](const net::Welcome& m) { color_ = m.color; },
                   [&](const net::Waiting&) { status_ = Status::Waiting; },
                   [&](const net::Start&) {
                       status_ = Status::Playing;
                       log_.clear();
                       outcome_.reset();
                       opponentDeadlineMs_.reset();
                       opponentGone_ = false;
                       rematchRequested_ = false;
                       opponentWantsRematch_ = false;
                       ++gameNumber_;
                   },
                   [&](const net::StateUpdate& m) {
                       state_ = m.snapshot;
                       stateAtMs_ = nowMs_;
                   },
                   [&](const net::MoveEvent& m) { log_.addMove(m.move); },
                   [&](const net::CaptureEvent& m) { log_.addCapture(m.capture); },
                   [&](const net::GameOver& m) {
                       status_ = Status::Over;
                       outcome_ = Outcome{m.winner, m.reason};
                       opponentDeadlineMs_.reset();
                   },
                   [&](const net::OpponentLeft& m) {
                       if (m.graceMs > 0) {
                           opponentDeadlineMs_ = nowMs_ + m.graceMs;
                       } else {
                           opponentGone_ = true;
                           opponentWantsRematch_ = false;
                       }
                   },
                   [&](const net::OpponentBack&) { opponentDeadlineMs_.reset(); },
                   [&](const net::RematchOffer&) { opponentWantsRematch_ = true; },
                   [&](const net::Rejected&) {},  // the board simply doesn't change
                   [&](const net::RoomFull&) { status_ = Status::RoomFull; },
                   [&](const net::RoomTaken&) { status_ = Status::RoomTaken; },
                   [&](const net::NoSuchRoom&) { status_ = Status::NoSuchRoom; },
                   [&](const net::Watching&) { watching_ = true; },
                   [&](const net::RoomClosed&) { status_ = Status::RoomClosed; },
               },
               message);
}

kfchess::GameSnapshot OnlineMatch::snapshot() const {
    kfchess::GameSnapshot now = state_;
    if (status_ != Status::Playing) {
        return now;
    }
    // Run the timers forward from the last update; the server's next one corrects them.
    const int sinceMs = static_cast<int>(nowMs_ - stateAtMs_);
    now.elapsedMs += sinceMs;
    for (kfchess::PieceSnapshot& piece : now.pieces) {
        if (piece.durationMs > 0) {
            piece.remainingMs = std::max(0, piece.remainingMs - sinceMs);
            piece.progress = 1.0f - static_cast<float>(piece.remainingMs) / static_cast<float>(piece.durationMs);
        }
    }
    return now;
}

void OnlineMatch::move(kfchess::Position from, kfchess::Position to) {
    socket_.send(net::encode(net::ClientMessage{net::MoveCommand{from, to}}));
}

void OnlineMatch::jump(kfchess::Position square) {
    socket_.send(net::encode(net::ClientMessage{net::JumpCommand{square}}));
}

void OnlineMatch::playAgain() {
    if (status_ == Status::Over && !opponentGone_ && !watching_) {
        rematchRequested_ = true;
        socket_.send(net::encode(net::ClientMessage{net::RematchCommand{}}));
    }
}

std::optional<int> OnlineMatch::opponentAwaySeconds() const {
    if (!opponentDeadlineMs_) {
        return std::nullopt;
    }
    return std::max(0, static_cast<int>(std::ceil((*opponentDeadlineMs_ - nowMs_) / 1000.0)));
}

}  // namespace kfgame

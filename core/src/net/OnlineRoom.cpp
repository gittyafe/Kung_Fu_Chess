#include "kfchess/net/OnlineRoom.h"

#include "kfchess/io/StandardBoard.h"

#include <algorithm>
#include <utility>

namespace kfchess::net {

namespace {

// The part of a snapshot that only changes when something happens
// (timers counting down don't count).
std::string signature(const GameSnapshot& snapshot) {
    std::string text;
    for (const PieceSnapshot& piece : snapshot.pieces) {
        text += std::to_string(piece.id) + piece.square.toString() + piece.target.toString() +
                std::string(toString(piece.state)) + toChar(piece.type) + ';';
    }
    return text;
}

}  // namespace

std::variant<OnlineRoom::PeerId, OnlineRoom::JoinError> OnlineRoom::join(Intent intent) {
    if (intent == Intent::Create) {
        if (!isEmpty()) {
            return JoinError::Taken;
        }
        reset();
    } else if (isEmpty()) {
        return JoinError::NoSuchRoom;
    }

    if (const auto color = freeSeat()) {
        return takeSeat(*color);
    }
    return addSpectator();  // both seats are taken, so the game has started
}

std::optional<Color> OnlineRoom::colorOf(PeerId peer) {
    switch (peer) {
        case kWhite: return Color::White;
        case kBlack: return Color::Black;
        default:     return std::nullopt;
    }
}

bool OnlineRoom::isSpectator(PeerId peer) const {
    return std::ranges::find(spectators_, peer) != spectators_.end();
}

std::optional<Color> OnlineRoom::freeSeat() const {
    for (const Color color : {Color::White, Color::Black}) {
        if (!seat(color).connected) {
            return color;
        }
    }
    return std::nullopt;
}

std::variant<OnlineRoom::PeerId, OnlineRoom::JoinError> OnlineRoom::addSpectator() {
    if (spectators_.size() >= kMaxSpectators) {
        return JoinError::Full;
    }
    const PeerId id = nextSpectator_++;
    spectators_.push_back(id);
    send(id, Watching{});
    sendGameTo(id);
    sendResultTo(id);
    return id;
}

OnlineRoom::PeerId OnlineRoom::takeSeat(Color color) {
    const PeerId peer = peerOf(color);
    seat(color) = Seat{.connected = true};
    send(color, Welcome{color});

    if (phase_ == Phase::Waiting) {
        if (seat(opposite(color)).connected) {
            startGame();
        } else {
            send(color, Waiting{});
        }
        return peer;
    }

    // Coming back to a game in progress, or to one that just ended.
    sendGameTo(peer);
    if (phase_ == Phase::Playing && absent_ == color) {
        graceLeftMs_.reset();
        absent_.reset();
        send(opposite(color), OpponentBack{});
    }
    sendResultTo(peer);
    return peer;
}

ServerMessage OnlineRoom::errorMessage(JoinError error) {
    switch (error) {
        case JoinError::Full:       return RoomFull{};
        case JoinError::Taken:      return RoomTaken{};
        case JoinError::NoSuchRoom: return NoSuchRoom{};
    }
    return RoomFull{};
}

void OnlineRoom::leave(PeerId peer) {
    if (isSpectator(peer)) {
        std::erase(spectators_, peer);
    } else if (const auto color = colorOf(peer); color && seat(*color).connected) {
        leaveSeat(*color);
    }
}

void OnlineRoom::leaveSeat(Color color) {
    seat(color) = Seat{};
    const Color other = opposite(color);
    if (!seat(other).connected) {
        if (!spectators_.empty()) {
            send(std::nullopt, RoomClosed{});
            spectators_.clear();
        }
        return;
    }
    if (phase_ == Phase::Playing) {
        graceLeftMs_ = kGraceMs;
        absent_ = color;
        send(other, OpponentLeft{kGraceMs});
    } else if (phase_ == Phase::Over) {
        seat(other).wantsRematch = false;
        send(other, OpponentLeft{0});
    }
}

void OnlineRoom::receive(PeerId peer, std::string_view json) {
    if (isSpectator(peer)) {
        send(peer, Rejected{"spectator"});
        return;
    }
    const auto color = colorOf(peer);
    if (!color || !seat(*color).connected) {
        return;
    }
    if (const auto message = parseClientMessage(json)) {
        handleCommand(*color, *message);
    } else {
        send(*color, Rejected{"bad_message"});
    }
}

void OnlineRoom::requestRematch(Color color) {
    if (phase_ != Phase::Over) {
        return;
    }
    seat(color).wantsRematch = true;
    const Color other = opposite(color);
    if (seat(other).wantsRematch) {
        startGame();
    } else if (seat(other).connected) {
        send(other, RematchOffer{});
    }
}

void OnlineRoom::handleCommand(Color color, const ClientMessage& message) {
    if (std::holds_alternative<RematchCommand>(message)) {
        requestRematch(color);
        return;
    }
    if (phase_ != Phase::Playing) {
        send(color, Rejected{"not_playing"});
        return;
    }
    const auto* move = std::get_if<MoveCommand>(&message);
    const Position from = move != nullptr ? move->from : std::get<JumpCommand>(message).square;
    const Piece* piece = engine_->board().pieceAt(from);
    if (piece == nullptr || piece->color() != color) {
        send(color, Rejected{"not_your_piece"});
        return;
    }
    const MoveStatus status = move != nullptr ? engine_->requestMove(from, move->to).status : engine_->requestJump(from);
    if (status != MoveStatus::Success) {
        send(color, Rejected{std::string(toString(status))});
        return;
    }
    sendState(false);
}

void OnlineRoom::advance(int ms) {
    if (ms <= 0) {
        return;
    }
    if (phase_ == Phase::Playing) {
        engine_->advance(ms);
        if (engine_->isGameOver()) {
            finish(engine_->winner(), "king");
            return;
        }
        sendState(true);
    }
    if (graceLeftMs_) {
        *graceLeftMs_ -= ms;
        if (*graceLeftMs_ <= 0 && absent_) {
            finish(opposite(*absent_), "disconnect");
        }
    }
}

std::optional<int> OnlineRoom::msUntilNextEvent() const {
    std::optional<int> soonest = graceLeftMs_;
    if (phase_ == Phase::Playing) {
        if (const auto engineMs = engine_->msUntilNextEvent()) {
            soonest = soonest ? std::min(*soonest, *engineMs) : *engineMs;
        }
    }
    if (soonest) {
        return std::max(*soonest, 0);
    }
    return std::nullopt;
}

std::vector<OnlineRoom::Outgoing> OnlineRoom::takeOutbox() { return std::exchange(outbox_, {}); }

// Back to a new room, for a code reused after everyone left.
void OnlineRoom::reset() {
    phase_ = Phase::Waiting;
    seats_ = {};
    spectators_.clear();
    engine_.reset();
    history_.clear();
    result_.reset();
    graceLeftMs_.reset();
    absent_.reset();
    lastState_.clear();
    outbox_.clear();
}

void OnlineRoom::startGame() {
    engine_ = std::make_unique<GameEngine>(standardBoard());
    engine_->addMoveListener([this](const MoveRecord& move) { broadcastEvent(MoveEvent{move}); });
    engine_->addCaptureListener([this](const CaptureRecord& capture) { broadcastEvent(CaptureEvent{capture}); });
    phase_ = Phase::Playing;
    history_.clear();
    result_.reset();
    graceLeftMs_.reset();
    absent_.reset();
    lastState_.clear();
    for (Seat& s : seats_) {
        s.wantsRematch = false;
    }
    send(std::nullopt, Start{});
    sendState(false);
}

void OnlineRoom::finish(std::optional<Color> winner, const std::string& reason) {
    sendState(false);  // the final position and clock, the same for both players
    phase_ = Phase::Over;
    graceLeftMs_.reset();
    absent_.reset();
    result_ = GameOver{winner, reason};
    send(std::nullopt, *result_);
}

void OnlineRoom::sendState(bool onlyIfChanged) {
    GameSnapshot snapshot = engine_->snapshot();
    std::string current = signature(snapshot);
    if (onlyIfChanged && current == lastState_) {
        return;
    }
    lastState_ = std::move(current);
    send(std::nullopt, StateUpdate{std::move(snapshot)});
}

void OnlineRoom::sendGameTo(PeerId peer) {
    send(peer, Start{});
    for (const std::string& event : history_) {
        outbox_.push_back({peer, event});
    }
    send(peer, StateUpdate{engine_->snapshot()});
}

void OnlineRoom::sendResultTo(PeerId peer) {
    if (phase_ == Phase::Over && result_) {
        send(peer, *result_);
    }
}

void OnlineRoom::send(std::optional<PeerId> to, const ServerMessage& message) {
    outbox_.push_back({to, encode(message)});
}

void OnlineRoom::broadcastEvent(const ServerMessage& message) {
    std::string json = encode(message);
    history_.push_back(json);
    outbox_.push_back({std::nullopt, std::move(json)});
}

}  // namespace kfchess::net

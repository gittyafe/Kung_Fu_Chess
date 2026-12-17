#include "kfchess/net/OnlineRoom.h"

#include "kfchess/io/BoardLoader.h"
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

    std::optional<Color> free;
    for (const Color color : {Color::White, Color::Black}) {
        if (!seat(color).connected) {
            free = color;
            break;
        }
    }
    if (!free) {
        // Both seats are taken, so the game has started: watch it.
        if (spectators_.size() >= kMaxSpectators) {
            return JoinError::Full;
        }
        const PeerId id = nextSpectator_++;
        spectators_.push_back(id);
        send(id, Watching{});
        sendGameTo(id);
        if (phase_ == Phase::Over && result_) {
            send(id, *result_);
        }
        return id;
    }
    const Color color = *free;
    seat(color).connected = true;
    seat(color).wantsRematch = false;
    send(color, Welcome{color});

    if (phase_ == Phase::Waiting) {
        if (seat(opposite(color)).connected) {
            startGame();
        } else {
            send(color, Waiting{});
        }
        return peerOf(color);
    }

    // Coming back to a game in progress, or to one that just ended.
    sendGameTo(peerOf(color));
    if (phase_ == Phase::Playing && absent_ == color) {
        graceLeftMs_.reset();
        absent_.reset();
        send(opposite(color), OpponentBack{});
    }
    if (phase_ == Phase::Over && result_) {
        send(color, *result_);
    }
    return peerOf(color);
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
    if (const auto it = std::find(spectators_.begin(), spectators_.end(), peer); it != spectators_.end()) {
        spectators_.erase(it);
        return;
    }
    if (peer != kWhite && peer != kBlack) {
        return;
    }
    const Color color = peer == kWhite ? Color::White : Color::Black;
    if (!seat(color).connected) {
        return;
    }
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
    if (std::find(spectators_.begin(), spectators_.end(), peer) != spectators_.end()) {
        send(peer, Rejected{"spectator"});
        return;
    }
    if (peer != kWhite && peer != kBlack) {
        return;
    }
    const Color color = peer == kWhite ? Color::White : Color::Black;
    if (!seat(color).connected) {
        return;
    }
    const auto message = parseClientMessage(json);
    if (!message) {
        send(color, Rejected{"bad_message"});
        return;
    }
    handleCommand(color, *message);
}

void OnlineRoom::handleCommand(Color color, const ClientMessage& message) {
    if (std::holds_alternative<RematchCommand>(message)) {
        if (phase_ != Phase::Over) {
            return;
        }
        seat(color).wantsRematch = true;
        if (seat(opposite(color)).wantsRematch) {
            startGame();
        } else if (seat(opposite(color)).connected) {
            send(opposite(color), RematchOffer{});
        }
        return;
    }

    if (phase_ != Phase::Playing) {
        send(color, Rejected{"not_playing"});
        return;
    }
    const Position from = std::holds_alternative<MoveCommand>(message) ? std::get<MoveCommand>(message).from
                                                                       : std::get<JumpCommand>(message).square;
    const Piece* piece = engine_->board().pieceAt(from);
    if (piece == nullptr || piece->color() != color) {
        send(color, Rejected{"not_your_piece"});
        return;
    }
    const MoveStatus status = std::holds_alternative<MoveCommand>(message)
                                  ? engine_->requestMove(from, std::get<MoveCommand>(message).to).status
                                  : engine_->requestJump(from);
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
    engine_ = std::make_unique<GameEngine>(loadBoardCsv(kStandardBoardCsv));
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

void OnlineRoom::send(std::optional<PeerId> to, const ServerMessage& message) {
    outbox_.push_back({to, encode(message)});
}

void OnlineRoom::broadcastEvent(const ServerMessage& message) {
    std::string json = encode(message);
    history_.push_back(json);
    outbox_.push_back({std::nullopt, std::move(json)});
}

}  // namespace kfchess::net

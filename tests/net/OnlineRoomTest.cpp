#include "kfchess/net/OnlineRoom.h"

#include <gtest/gtest.h>

#include <iterator>
#include <string>
#include <variant>
#include <vector>

using namespace kfchess;
using namespace kfchess::net;

namespace {

// "welcome->white", "start->all": who gets which message type, in order.
std::vector<std::string> summary(const std::vector<OnlineRoom::Outgoing>& outbox) {
    std::vector<std::string> lines;
    for (const auto& message : outbox) {
        static constexpr const char* kNames[] = {"welcome",      "waiting", "start",         "state",
                                                 "move",         "capture", "game_over",     "opponent_left",
                                                 "opponent_back", "rematch_offer", "rejected", "room_full",
                                                 "room_taken",    "no_such_room"};
        static_assert(std::size(kNames) == std::variant_size_v<ServerMessage>);
        const auto parsed = parseServerMessage(message.json);
        const std::string type = parsed ? kNames[parsed->index()] : "unparsable";
        const std::string to = !message.to ? "all" : *message.to == Color::White ? "white" : "black";
        lines.push_back(type + "->" + to);
    }
    return lines;
}

using Lines = std::vector<std::string>;

class OnlineRoomTest : public ::testing::Test {
protected:
    OnlineRoom room;

    std::variant<Color, OnlineRoom::JoinError> create() { return room.join(OnlineRoom::Intent::Create); }
    std::variant<Color, OnlineRoom::JoinError> join() { return room.join(OnlineRoom::Intent::Join); }

    void startGame() {
        create();
        join();
        room.takeOutbox();
    }

    // White pawn e7 -> e5: two squares, 2000 ms.
    static constexpr const char* kWhitePawnMove = R"({"type":"move","from":"e7","to":"e5"})";
};

}  // namespace

TEST_F(OnlineRoomTest, FirstPlayerIsWhiteAndWaits) {
    EXPECT_EQ(create(), (std::variant<Color, OnlineRoom::JoinError>{Color::White}));
    EXPECT_EQ(summary(room.takeOutbox()), (Lines{"welcome->white", "waiting->white"}));
}

TEST_F(OnlineRoomTest, SecondPlayerIsBlackAndTheGameStarts) {
    create();
    room.takeOutbox();
    EXPECT_EQ(join(), (std::variant<Color, OnlineRoom::JoinError>{Color::Black}));
    EXPECT_EQ(summary(room.takeOutbox()), (Lines{"welcome->black", "start->all", "state->all"}));
}

TEST_F(OnlineRoomTest, ThirdPlayerIsTurnedAway) {
    startGame();
    EXPECT_EQ(join(), (std::variant<Color, OnlineRoom::JoinError>{OnlineRoom::JoinError::Full}));
    EXPECT_TRUE(room.takeOutbox().empty());
}

TEST_F(OnlineRoomTest, MoveIsSharedAndLandsLater) {
    startGame();
    room.receive(Color::White, kWhitePawnMove);
    EXPECT_EQ(summary(room.takeOutbox()), (Lines{"state->all"}));
    EXPECT_EQ(room.msUntilNextEvent(), 2000);

    room.advance(1999);
    EXPECT_TRUE(room.takeOutbox().empty()) << "nothing changes while the pawn is moving";

    room.advance(1);
    EXPECT_EQ(summary(room.takeOutbox()), (Lines{"move->all", "state->all"}));
    EXPECT_EQ(room.msUntilNextEvent(), 4000) << "then the long rest";
}

TEST_F(OnlineRoomTest, PlayersCanOnlyMoveTheirOwnPieces) {
    startGame();
    room.receive(Color::Black, kWhitePawnMove);
    EXPECT_EQ(summary(room.takeOutbox()), (Lines{"rejected->black"}));
    EXPECT_EQ(room.msUntilNextEvent(), std::nullopt);
}

TEST_F(OnlineRoomTest, IllegalMovesAndGarbageAreRejected) {
    startGame();
    room.receive(Color::White, R"({"type":"move","from":"e7","to":"e2"})");
    room.receive(Color::White, "not json");
    const auto outbox = room.takeOutbox();
    EXPECT_EQ(summary(outbox), (Lines{"rejected->white", "rejected->white"}));
    EXPECT_NE(outbox[0].json.find("InvalidMove"), std::string::npos);
    EXPECT_NE(outbox[1].json.find("bad_message"), std::string::npos);
}

TEST_F(OnlineRoomTest, NoMovesBeforeTheOpponentArrives) {
    create();
    room.takeOutbox();
    room.receive(Color::White, kWhitePawnMove);
    EXPECT_EQ(summary(room.takeOutbox()), (Lines{"rejected->white"}));
}

TEST_F(OnlineRoomTest, LeavingMidGameLosesAfterTheGracePeriod) {
    startGame();
    room.leave(Color::Black);
    EXPECT_EQ(summary(room.takeOutbox()), (Lines{"opponent_left->white"}));
    EXPECT_EQ(room.msUntilNextEvent(), OnlineRoom::kGraceMs);

    room.advance(OnlineRoom::kGraceMs);
    const auto outbox = room.takeOutbox();
    EXPECT_EQ(summary(outbox), (Lines{"state->all", "game_over->all"})) << "both get the final clock";
    EXPECT_NE(outbox[1].json.find(R"("winner":"white")"), std::string::npos);
    EXPECT_NE(outbox[1].json.find("disconnect"), std::string::npos);
    EXPECT_EQ(room.msUntilNextEvent(), std::nullopt);
}

TEST_F(OnlineRoomTest, ComingBackInTimeResumesWithTheHistory) {
    startGame();
    room.receive(Color::White, kWhitePawnMove);
    room.advance(2000);
    room.leave(Color::White);
    room.takeOutbox();

    room.advance(5000);
    room.takeOutbox();
    EXPECT_EQ(join(), (std::variant<Color, OnlineRoom::JoinError>{Color::White}));
    EXPECT_EQ(summary(room.takeOutbox()),
              (Lines{"welcome->white", "start->white", "move->white", "state->white", "opponent_back->black"}));
    EXPECT_EQ(room.msUntilNextEvent(), std::nullopt) << "the grace timer is gone";
}

TEST_F(OnlineRoomTest, RematchStartsWhenBothAsk) {
    startGame();
    room.leave(Color::Black);
    room.advance(OnlineRoom::kGraceMs);  // White wins
    join();                              // Black comes back to the finished game
    EXPECT_EQ(summary(room.takeOutbox()).back(), "game_over->black");

    room.receive(Color::White, R"({"type":"rematch"})");
    EXPECT_EQ(summary(room.takeOutbox()), (Lines{"rematch_offer->black"}));
    room.receive(Color::Black, R"({"type":"rematch"})");
    EXPECT_EQ(summary(room.takeOutbox()), (Lines{"start->all", "state->all"}));

    room.receive(Color::White, kWhitePawnMove);
    EXPECT_EQ(summary(room.takeOutbox()), (Lines{"state->all"})) << "the new game is playable";
}

TEST_F(OnlineRoomTest, EmptyWhenEveryoneLeft) {
    startGame();
    EXPECT_FALSE(room.isEmpty());
    room.leave(Color::White);
    room.leave(Color::Black);
    EXPECT_TRUE(room.isEmpty());
}

// The same short game as in the browser check: the white queen ends up taking the king on d1.
TEST_F(OnlineRoomTest, CapturingTheKingEndsTheGameForBoth) {
    startGame();
    auto play = [&](Color seat, const char* from, const char* to, int ms) {
        room.receive(seat, std::string(R"({"type":"move","from":")") + from + R"(","to":")" + to + R"("})");
        room.advance(ms);
        room.advance(4000);  // the long rest after landing
    };
    room.receive(Color::Black, R"({"type":"move","from":"d2","to":"d4"})");
    play(Color::White, "e7", "e5", 2000);
    play(Color::White, "e5", "d4", 1000);  // takes the pawn
    play(Color::White, "e8", "e2", 6000);  // the queen takes another
    room.takeOutbox();

    room.receive(Color::White, R"({"type":"move","from":"e2","to":"d1"})");
    room.advance(1000);
    const auto outbox = room.takeOutbox();
    ASSERT_GE(outbox.size(), 2u);
    EXPECT_EQ(summary(outbox).back(), "game_over->all");
    EXPECT_NE(outbox.back().json.find(R"("winner":"white")"), std::string::npos);
    EXPECT_NE(outbox.back().json.find("king"), std::string::npos);
    EXPECT_EQ(room.msUntilNextEvent(), std::nullopt) << "nothing runs after the game";

    room.receive(Color::Black, R"({"type":"move","from":"a2","to":"a3"})");
    EXPECT_EQ(summary(room.takeOutbox()), (Lines{"rejected->black"}));
}

// --- Creating and joining ---

using Result = std::variant<Color, OnlineRoom::JoinError>;

TEST_F(OnlineRoomTest, CreatingATakenCodeFails) {
    create();
    room.takeOutbox();
    EXPECT_EQ(create(), Result{OnlineRoom::JoinError::Taken}) << "someone is already waiting there";
    EXPECT_TRUE(room.takeOutbox().empty());
    EXPECT_EQ(join(), Result{Color::Black}) << "joining it still works";
}

TEST_F(OnlineRoomTest, JoiningARoomNobodyCreatedFails) {
    EXPECT_EQ(join(), Result{OnlineRoom::JoinError::NoSuchRoom});
    EXPECT_TRUE(room.isEmpty());
}

TEST_F(OnlineRoomTest, ACodeIsFreeAgainOnceEveryoneLeft) {
    startGame();
    room.receive(Color::White, kWhitePawnMove);
    room.leave(Color::White);
    room.leave(Color::Black);
    room.takeOutbox();

    EXPECT_EQ(join(), Result{OnlineRoom::JoinError::NoSuchRoom}) << "the old game is gone";
    EXPECT_EQ(create(), Result{Color::White});
    EXPECT_EQ(summary(room.takeOutbox()), (Lines{"welcome->white", "waiting->white"})) << "a fresh room";
}

TEST_F(OnlineRoomTest, ErrorsHaveMessages) {
    EXPECT_EQ(encode(OnlineRoom::errorMessage(OnlineRoom::JoinError::Full)), R"({"type":"room_full"})");
    EXPECT_EQ(encode(OnlineRoom::errorMessage(OnlineRoom::JoinError::Taken)), R"({"type":"room_taken"})");
    EXPECT_EQ(encode(OnlineRoom::errorMessage(OnlineRoom::JoinError::NoSuchRoom)), R"({"type":"no_such_room"})");
}

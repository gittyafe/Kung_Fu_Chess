#include "FakeWebSocketClient.h"
#include "OnlineMatch.h"

#include <gtest/gtest.h>

using namespace kfgame;
using namespace kfchess::net;
using kfchess::Color;
using kfchess::GameSnapshot;
using kfchess::Position;
using kfchess::State;
using Status = OnlineMatch::Status;

class OnlineMatchTest : public ::testing::Test {
protected:
    void SetUp() override { fake_socket::reset(); }

    // The server's messages, and one frame for the client to read them.
    void receive(std::initializer_list<ServerMessage> messages, double frameMs = 0) {
        for (const ServerMessage& message : messages) fake_socket::toClient.push_back(encode(message));
        match.update(frameMs);
    }
    void startAs(Color color) { receive({Welcome{color}, Start{}}); }

    OnlineMatch match{"K7QF", true};
};

TEST_F(OnlineMatchTest, WaitsThenPlays) {
    EXPECT_EQ(match.status(), Status::Connecting);
    receive({Welcome{Color::White}, Waiting{}});
    EXPECT_EQ(match.status(), Status::Waiting);
    EXPECT_FALSE(match.acceptsMoves());

    receive({Start{}});
    EXPECT_EQ(match.status(), Status::Playing);
    EXPECT_EQ(match.player(), Color::White);
    EXPECT_TRUE(match.acceptsMoves());
    EXPECT_EQ(match.gameNumber(), 1);
}

TEST_F(OnlineMatchTest, SendsMovesAndJumps) {
    startAs(Color::White);
    match.move(Position{6, 4}, Position{4, 4});
    match.jump(Position{7, 3});
    ASSERT_EQ(fake_socket::fromClient.size(), 2u);
    EXPECT_EQ(fake_socket::fromClient[0], R"({"from":"e7","to":"e5","type":"move"})");
    EXPECT_EQ(fake_socket::fromClient[1], R"({"square":"d8","type":"jump"})");
}

// Between server updates a moving piece keeps moving on the screen, but never past its target.
TEST_F(OnlineMatchTest, RunsTimersForwardBetweenUpdates) {
    startAs(Color::White);
    GameSnapshot state;
    state.elapsedMs = 5000;
    state.pieces.push_back(
        {.id = 1, .square = {6, 4}, .target = {4, 4}, .state = State::Moving, .remainingMs = 2000, .durationMs = 2000});
    receive({StateUpdate{state}});

    match.update(500);
    EXPECT_EQ(match.snapshot().elapsedMs, 5500);
    EXPECT_EQ(match.snapshot().pieces.at(0).remainingMs, 1500);
    EXPECT_FLOAT_EQ(match.snapshot().pieces.at(0).progress, 0.25f);

    match.update(9000);
    EXPECT_EQ(match.snapshot().pieces.at(0).remainingMs, 0);
    EXPECT_FLOAT_EQ(match.snapshot().pieces.at(0).progress, 1.0f);
}

TEST_F(OnlineMatchTest, CountsDownWhileTheOpponentIsAway) {
    startAs(Color::White);
    EXPECT_EQ(match.opponentAwaySeconds(), std::nullopt);
    receive({OpponentLeft{20000}});
    EXPECT_EQ(match.opponentAwaySeconds(), 20);
    match.update(1500);
    EXPECT_EQ(match.opponentAwaySeconds(), 19);
    match.update(60000);
    EXPECT_EQ(match.opponentAwaySeconds(), 0) << "never negative";
    receive({OpponentBack{}});
    EXPECT_EQ(match.opponentAwaySeconds(), std::nullopt);
}

TEST_F(OnlineMatchTest, RematchAfterTheGame) {
    startAs(Color::White);
    match.playAgain();
    EXPECT_TRUE(fake_socket::fromClient.empty()) << "not while playing";

    receive({MoveEvent{{3000, Color::White, {6, 4}, {4, 4}}}, GameOver{Color::Black, "king"}, RematchOffer{}});
    ASSERT_TRUE(match.outcome());
    EXPECT_EQ(match.outcome()->winner, Color::Black);
    EXPECT_TRUE(match.opponentWantsRematch());
    match.playAgain();
    EXPECT_TRUE(match.rematchRequested());
    ASSERT_EQ(fake_socket::fromClient.size(), 1u);

    receive({Start{}});
    EXPECT_EQ(match.gameNumber(), 2);
    EXPECT_FALSE(match.outcome());
    EXPECT_FALSE(match.rematchRequested());
    EXPECT_FALSE(match.opponentWantsRematch());
    EXPECT_TRUE(match.log().moves(Color::White).empty());
}

TEST_F(OnlineMatchTest, NoRematchOnceTheOpponentLeft) {
    startAs(Color::White);
    receive({GameOver{Color::White, "king"}, OpponentLeft{0}});
    EXPECT_TRUE(match.opponentLeftAfterGame());
    match.playAgain();
    EXPECT_FALSE(match.rematchRequested());
    EXPECT_TRUE(fake_socket::fromClient.empty());
}

TEST_F(OnlineMatchTest, SpectatorsOnlyWatch) {
    receive({Watching{}, Start{}});
    EXPECT_TRUE(match.watching());
    EXPECT_EQ(match.player(), std::nullopt);
    EXPECT_FALSE(match.acceptsMoves());
    receive({GameOver{Color::White, "king"}});
    match.playAgain();
    EXPECT_TRUE(fake_socket::fromClient.empty());
}

TEST_F(OnlineMatchTest, ALostConnectionIsNoticed) {
    startAs(Color::White);
    fake_socket::closed = true;
    match.update(16);
    EXPECT_EQ(match.status(), Status::Disconnected);
}

// The server closes the socket after refusing; the reason must stay on the screen.
TEST(OnlineMatchRefusalTest, TheReasonOutlivesTheConnection) {
    const std::pair<ServerMessage, Status> cases[] = {{RoomFull{}, Status::RoomFull},
                                                      {RoomTaken{}, Status::RoomTaken},
                                                      {NoSuchRoom{}, Status::NoSuchRoom},
                                                      {RoomClosed{}, Status::RoomClosed}};
    for (const auto& [message, status] : cases) {
        fake_socket::reset();
        OnlineMatch match("K7QF", false);
        fake_socket::toClient.push_back(encode(message));
        fake_socket::closed = true;
        match.update(16);
        match.update(16);
        EXPECT_EQ(match.status(), status) << encode(message);
    }
}

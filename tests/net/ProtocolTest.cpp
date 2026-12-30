#include "kfchess/net/Protocol.h"

#include <gtest/gtest.h>

using namespace kfchess;
using namespace kfchess::net;

TEST(ProtocolTest, ClientMessagesRoundTrip) {
    const auto move = parseClientMessage(encode(ClientMessage{MoveCommand{{6, 4}, {4, 4}}}));
    ASSERT_TRUE(move && std::holds_alternative<MoveCommand>(*move));
    EXPECT_EQ(std::get<MoveCommand>(*move).from, Position(6, 4));
    EXPECT_EQ(std::get<MoveCommand>(*move).to, Position(4, 4));

    const auto jump = parseClientMessage(encode(ClientMessage{JumpCommand{{1, 2}}}));
    ASSERT_TRUE(jump && std::holds_alternative<JumpCommand>(*jump));
    EXPECT_EQ(std::get<JumpCommand>(*jump).square, Position(1, 2));

    const auto rematch = parseClientMessage(encode(ClientMessage{RematchCommand{}}));
    ASSERT_TRUE(rematch && std::holds_alternative<RematchCommand>(*rematch));
}

TEST(ProtocolTest, MoveIsReadableJson) {
    EXPECT_EQ(encode(ClientMessage{MoveCommand{{6, 4}, {4, 4}}}), R"({"from":"e7","to":"e5","type":"move"})");
}

// The server reads whatever a browser sends, so nothing may crash it.
TEST(ProtocolTest, MalformedClientMessagesAreRejected) {
    for (const char* text : {"", "nonsense", "[]", "42", "null", R"({"type":5})", R"({"type":"fly"})",
                             R"({"type":"move","from":"e7"})", R"({"type":"move","from":5,"to":"e5"})",
                             R"({"type":"move","from":"e7","to":"z"})", R"({"type":"jump","square":["e7"]})",
                             R"({"type":"move","from":"e7","to":"e5")"}) {
        EXPECT_EQ(parseClientMessage(text), std::nullopt) << text;
    }
}

TEST(ProtocolTest, StateRoundTripsWithProgress) {
    GameSnapshot snapshot;
    snapshot.elapsedMs = 1234;
    snapshot.pieces.push_back({.id = 7,
                               .type = PieceType::Knight,
                               .color = Color::Black,
                               .square = {0, 1},
                               .target = {2, 2},
                               .state = State::Moving,
                               .progress = 0.25f,
                               .remainingMs = 1500,
                               .durationMs = 2000});

    const auto message = parseServerMessage(encode(ServerMessage{StateUpdate{snapshot}}));
    ASSERT_TRUE(message && std::holds_alternative<StateUpdate>(*message));
    const GameSnapshot& copy = std::get<StateUpdate>(*message).snapshot;
    EXPECT_EQ(copy.elapsedMs, 1234);
    EXPECT_FALSE(copy.isGameOver);
    EXPECT_EQ(copy.winner, std::nullopt);
    ASSERT_EQ(copy.pieces.size(), 1u);
    const PieceSnapshot& piece = copy.pieces[0];
    EXPECT_EQ(piece.id, 7);
    EXPECT_EQ(piece.type, PieceType::Knight);
    EXPECT_EQ(piece.color, Color::Black);
    EXPECT_EQ(piece.square, Position(0, 1));
    EXPECT_EQ(piece.target, Position(2, 2));
    EXPECT_EQ(piece.state, State::Moving);
    EXPECT_EQ(piece.remainingMs, 1500);
    EXPECT_EQ(piece.durationMs, 2000);
    EXPECT_FLOAT_EQ(piece.progress, 0.25f);
}

TEST(ProtocolTest, EventsRoundTrip) {
    const auto move = parseServerMessage(encode(ServerMessage{MoveEvent{{3000, Color::White, {6, 4}, {4, 4}}}}));
    ASSERT_TRUE(move && std::holds_alternative<MoveEvent>(*move));
    EXPECT_EQ(std::get<MoveEvent>(*move).move.notation(), "e7e5");
    EXPECT_EQ(std::get<MoveEvent>(*move).move.timeMs, 3000);

    const auto capture =
        parseServerMessage(encode(ServerMessage{CaptureEvent{{PieceType::Queen, Color::Black, Color::White}}}));
    ASSERT_TRUE(capture && std::holds_alternative<CaptureEvent>(*capture));
    EXPECT_EQ(std::get<CaptureEvent>(*capture).capture.captured, PieceType::Queen);
    EXPECT_EQ(std::get<CaptureEvent>(*capture).capture.capturedBy, Color::Black);

    const auto over = parseServerMessage(encode(ServerMessage{GameOver{Color::Black, "disconnect"}}));
    ASSERT_TRUE(over && std::holds_alternative<GameOver>(*over));
    EXPECT_EQ(std::get<GameOver>(*over).winner, Color::Black);
    EXPECT_EQ(std::get<GameOver>(*over).reason, "disconnect");

    const auto welcome = parseServerMessage(encode(ServerMessage{Welcome{Color::Black}}));
    ASSERT_TRUE(welcome && std::holds_alternative<Welcome>(*welcome));
    EXPECT_EQ(std::get<Welcome>(*welcome).color, Color::Black);

    const auto left = parseServerMessage(encode(ServerMessage{OpponentLeft{20000}}));
    ASSERT_TRUE(left && std::holds_alternative<OpponentLeft>(*left));
    EXPECT_EQ(std::get<OpponentLeft>(*left).graceMs, 20000);
}

TEST(ProtocolTest, MalformedServerMessagesAreRejected) {
    for (const char* text : {"", R"({"type":"welcome","color":"green"})", R"({"type":"state","pieces":{}})",
                             R"({"type":"state","time":0,"over":false,"pieces":[{"id":1}]})"}) {
        EXPECT_EQ(parseServerMessage(text), std::nullopt) << text;
    }
}

TEST(ProtocolTest, MessagesWithoutFieldsRoundTrip) {
    for (const ServerMessage& message :
         {ServerMessage{Waiting{}}, ServerMessage{Start{}}, ServerMessage{OpponentBack{}}, ServerMessage{RematchOffer{}},
          ServerMessage{RoomFull{}}, ServerMessage{RoomTaken{}}, ServerMessage{NoSuchRoom{}}, ServerMessage{Watching{}},
          ServerMessage{RoomClosed{}}}) {
        const auto copy = parseServerMessage(encode(message));
        ASSERT_TRUE(copy) << encode(message);
        EXPECT_EQ(copy->index(), message.index()) << encode(message);
    }
}

TEST(ProtocolTest, EveryPieceStateRoundTrips) {
    for (const State state : {State::Idle, State::Moving, State::Jumping, State::ShortRest, State::LongRest}) {
        GameSnapshot snapshot;
        snapshot.pieces.push_back({.id = 1, .square = {6, 4}, .target = {6, 4}, .state = state});
        const auto copy = parseServerMessage(encode(ServerMessage{StateUpdate{snapshot}}));
        ASSERT_TRUE(copy) << state;
        EXPECT_EQ(std::get<StateUpdate>(*copy).snapshot.pieces.at(0).state, state);
    }
}

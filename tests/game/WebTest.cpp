#include "Web.h"

#include <gtest/gtest.h>

using namespace kfgame;

TEST(RoomCodeTest, NewCodesAreValid) {
    for (int i = 0; i < 200; ++i) {
        const std::string code = web::newRoomCode();
        EXPECT_TRUE(web::isRoomCode(code)) << code;
    }
}

TEST(RoomCodeTest, RejectsAnythingElse) {
    for (const char* code : {"", "K7Q", "K7QFA", "k7qf", "K7Q ", "K7Q0", "K7QI", "K7Q1", "K7QO", "p\x7f\x01\x02"}) {
        EXPECT_FALSE(web::isRoomCode(code)) << code;
    }
}

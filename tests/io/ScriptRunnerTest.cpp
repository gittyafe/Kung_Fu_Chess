#include "kfchess/io/ScriptRunner.h"

#include <gtest/gtest.h>

#include <initializer_list>
#include <sstream>
#include <string_view>

using namespace kfchess;

// The Java test checked, with a mocked controller, that commands are passed
// on. Here scripts run on a real game and the printed board is checked.

class ScriptRunnerTest : public ::testing::Test {
protected:
    void run(std::initializer_list<std::string_view> script) {
        for (std::string_view line : script) {
            runner.handleLine(line);
        }
    }

    std::ostringstream out;
    std::ostringstream err;
    ScriptRunner runner{out, err};
};

// "ScriptRunner lifecycle should transition from reading board to
// correctly delegating controller commands"
TEST_F(ScriptRunnerTest, ReadsBoardThenRunsCommands) {
    run({"Board:", "wK .", ".  bP", "Commands:",
         "click 0 0", "click 1 0", "wait 1000", "print board"});

    EXPECT_EQ(out.str(), ". wK\n"
                         ". bP\n");
    EXPECT_EQ(err.str(), "");
}

TEST_F(ScriptRunnerTest, PieceIsStillOnItsSquareBeforeTheMoveEnds) {
    run({"Board:", "wK .", ". bP", "Commands:",
         "click 0 0", "click 1 0", "wait 999", "print board"});

    EXPECT_EQ(out.str(), "wK .\n"
                         ". bP\n");
}

TEST_F(ScriptRunnerTest, CaptureWhileTheTargetJumpsFails) {
    // The script from test_jump_protected.txt, in cell coordinates.
    run({"Board:", ". . .", "wK bR .", ". . .", "Commands:",
         "jump 0 1", "click 1 1", "click 0 1", "wait 1000", "print board"});

    EXPECT_EQ(out.str(), ". . .\n"
                         "wK . .\n"
                         ". . .\n");
}

TEST_F(ScriptRunnerTest, KeywordsIgnoreCaseAndSpaces) {
    run({"  BOARD:  ", "wK", "commands:", "PRINT Board"});

    EXPECT_EQ(out.str(), "wK\n");
}

TEST_F(ScriptRunnerTest, BadBoardPrintsTheParserError) {
    run({"Board:", "wK x", "Commands:", "print board"});

    EXPECT_EQ(out.str(), "ERROR UNKNOWN_TOKEN\n");
}

TEST_F(ScriptRunnerTest, ASecondBoardReplacesTheFirst) {
    run({"Board:", "wK", "Commands:", "Board:", "bQ", "Commands:", "print board"});

    EXPECT_EQ(out.str(), "bQ\n");
}

TEST_F(ScriptRunnerTest, BadCommandsAreReportedOnErr) {
    run({"Board:", "wK", "Commands:", "dance", "wait soon", "click a 1"});

    EXPECT_EQ(err.str(), "Unknown command: dance\n"
                         "Invalid wait time: soon\n"
                         "Invalid coordinate format in command: click a 1\n");
    EXPECT_EQ(out.str(), "");
}

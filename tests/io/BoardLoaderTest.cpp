#include "kfchess/io/BoardLoader.h"
#include "kfchess/io/BoardPrinter.h"

#include <gtest/gtest.h>

using namespace kfchess;

// BoardLoader had no Java tests.

TEST(BoardLoaderTest, ReadsPiecesAndEmptyCells) {
    const Board board = loadBoardCsv("bR,,bK\n"
                                     ",wP,\n",
                                     3, 2);

    EXPECT_EQ(boardToString(board), "bR . bK\n"
                                    ". wP .\n");
}

TEST(BoardLoaderTest, IsLenient) {
    // Unknown cells are skipped, extra rows and columns ignored.
    const Board board = loadBoardCsv("\xEF\xBB\xBF bR , xx ,wK,wQ\r\n"
                                     "wP\n"
                                     "bP,bP\n",
                                     3, 2);

    EXPECT_EQ(boardToString(board), "bR . wK\n"
                                    "wP . .\n");
}

TEST(BoardLoaderTest, MissingFileGivesNullopt) {
    EXPECT_FALSE(loadBoardCsvFile("no/such/board.csv").has_value());
}

TEST(BoardLoaderTest, LoadsTheGameStartingPosition) {
    const auto board = loadBoardCsvFile(KFCHESS_ASSETS_DIR "/board.csv");

    ASSERT_TRUE(board.has_value());
    EXPECT_EQ(boardToString(*board), "bR bN bB bK bQ bB bN bR\n"
                                     "bP bP bP bP bP bP bP bP\n"
                                     ". . . . . . . .\n"
                                     ". . . . . . . .\n"
                                     ". . . . . . . .\n"
                                     ". . . . . . . .\n"
                                     "wP wP wP wP wP wP wP wP\n"
                                     "wR wN wB wK wQ wB wN wR\n");
}

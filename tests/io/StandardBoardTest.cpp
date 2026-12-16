#include "kfchess/io/StandardBoard.h"

#include <gtest/gtest.h>

#include <fstream>
#include <sstream>
#include <string>

// The server's built-in copy must match the file the desktop game loads.
TEST(StandardBoardTest, MatchesAssetsBoardCsv) {
    std::ifstream file(std::string(KFCHESS_ASSETS_DIR) + "/board.csv");
    ASSERT_TRUE(file) << "assets/board.csv not found";
    std::stringstream lines;
    for (std::string line; std::getline(file, line);) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        lines << line << '\n';
    }
    EXPECT_EQ(lines.str(), kfchess::kStandardBoardCsv);
}

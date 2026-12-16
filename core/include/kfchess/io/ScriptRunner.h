#pragma once

#include "kfchess/engine/GameEngine.h"
#include "kfchess/engine/LocalController.h"

#include <iosfwd>
#include <memory>
#include <optional>
#include <string>
#include <string_view>

namespace kfchess {

// Plays a text script, one line at a time:
//   Board:
//   wK bR .
//   Commands:
//   click 0 1      (column row)
//   jump 1 1
//   wait 1000      (ms)
//   print board
// "Board:" starts a new board, "Commands:" starts a game on it.
class ScriptRunner {
public:
    ScriptRunner(std::ostream& out, std::ostream& err) : out_(out), err_(err) {}

    // The controller holds a reference into engine_, so no copies.
    ScriptRunner(const ScriptRunner&) = delete;
    ScriptRunner& operator=(const ScriptRunner&) = delete;

    void handleLine(std::string_view line);

private:
    void startGame();
    void runCommand(std::string_view line);

    std::ostream& out_;
    std::ostream& err_;
    bool readingBoard_ = false;
    std::string boardText_;
    std::unique_ptr<GameEngine> engine_;
    std::optional<LocalController> controller_;
};

}  // namespace kfchess

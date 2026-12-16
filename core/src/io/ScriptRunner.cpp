#include "kfchess/io/ScriptRunner.h"

#include "kfchess/io/BoardParser.h"
#include "kfchess/io/BoardPrinter.h"
#include "TextUtil.h"

#include <algorithm>
#include <cctype>
#include <charconv>
#include <ostream>

namespace kfchess {

namespace {

bool equalsIgnoreCase(std::string_view a, std::string_view b) {
    return std::ranges::equal(a, b, [](char x, char y) {
        return std::tolower(static_cast<unsigned char>(x)) ==
               std::tolower(static_cast<unsigned char>(y));
    });
}

std::optional<int> parseInt(std::string_view s) {
    int value = 0;
    const auto [end, ec] = std::from_chars(s.data(), s.data() + s.size(), value);
    if (ec != std::errc{} || end != s.data() + s.size()) {
        return std::nullopt;
    }
    return value;
}

}  // namespace

void ScriptRunner::handleLine(std::string_view line) {
    line = text::trim(text::stripBom(line));
    if (equalsIgnoreCase(line, "Board:")) {
        readingBoard_ = true;
        boardText_.clear();
        return;
    }
    if (equalsIgnoreCase(line, "Commands:")) {
        readingBoard_ = false;
        startGame();
        return;
    }
    if (readingBoard_) {
        boardText_ += line;
        boardText_ += '\n';
    } else if (!line.empty()) {
        runCommand(line);
    }
}

void ScriptRunner::startGame() {
    controller_.reset();  // it refers to the old engine
    engine_.reset();
    BoardParseResult parsed = parseBoard(boardText_);
    if (!parsed.ok()) {
        out_ << parsed.error << '\n';
        return;
    }
    engine_ = std::make_unique<GameEngine>(std::move(*parsed.board));
    controller_.emplace(*engine_);
}

void ScriptRunner::runCommand(std::string_view line) {
    const auto tokens = text::words(line);
    const std::string_view command = tokens.front();

    if (!controller_) {
        err_ << "No game yet, ignoring: " << line << '\n';
        return;
    }

    if (equalsIgnoreCase(command, "print")) {
        if (tokens.size() > 1 && equalsIgnoreCase(tokens[1], "board")) {
            out_ << boardToString(engine_->board());
        }
    } else if (equalsIgnoreCase(command, "click") || equalsIgnoreCase(command, "jump")) {
        if (tokens.size() != 3) {
            return;
        }
        const auto column = parseInt(tokens[1]);
        const auto row = parseInt(tokens[2]);
        if (!column || !row) {
            err_ << "Invalid coordinate format in command: " << line << '\n';
        } else if (equalsIgnoreCase(command, "click")) {
            controller_->click(*column, *row);
        } else {
            controller_->jump(*column, *row);
        }
    } else if (equalsIgnoreCase(command, "wait")) {
        if (tokens.size() != 2) {
            return;
        }
        const auto ms = parseInt(tokens[1]);
        if (!ms || *ms < 0) {
            err_ << "Invalid wait time: " << tokens[1] << '\n';
        } else {
            controller_->wait(*ms);
        }
    } else {
        err_ << "Unknown command: " << line << '\n';
    }
}

}  // namespace kfchess

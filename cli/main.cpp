// Runs a KF Chess script from stdin, e.g.:  kfchess_cli < game.txt

#include "kfchess/io/ScriptRunner.h"

#include <iostream>
#include <string>

int main() {
    kfchess::ScriptRunner runner(std::cout, std::cerr);
    std::string line;
    while (std::getline(std::cin, line)) {
        runner.handleLine(line);
    }
}

cmake_minimum_required(VERSION 3.20)
project(KFChess LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Unit tests run natively. The browser build doesn't need them.
if(EMSCRIPTEN)
    set(KFCHESS_TESTS_DEFAULT OFF)
else()
    set(KFCHESS_TESTS_DEFAULT ON)
endif()
option(KFCHESS_BUILD_TESTS "Build the unit tests" ${KFCHESS_TESTS_DEFAULT})

# The game engine: no graphics, no I/O, so it can run anywhere
# (desktop, browser, server).
add_subdirectory(core)

if(KFCHESS_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()

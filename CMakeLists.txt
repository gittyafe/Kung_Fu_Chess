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

# The game engine: no graphics, so it can run anywhere
# (desktop, browser, server).
add_subdirectory(core)

# The game: raylib window on the desktop, canvas in the browser.
option(KFCHESS_BUILD_GAME "Build the raylib game" ON)
if(KFCHESS_BUILD_GAME)
    add_subdirectory(game)
endif()

# The online room engine, as WebAssembly for the Cloudflare Durable Object.
if(EMSCRIPTEN)
    add_subdirectory(server)
endif()

# Plays text scripts from the terminal.
if(NOT EMSCRIPTEN)
    add_subdirectory(cli)
endif()

if(KFCHESS_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()

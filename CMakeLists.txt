cmake_minimum_required(VERSION 3.20)
project(KFChess LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Phase 0: a single "hello" program, used to check that both the native
# toolchain and Emscripten work. It is replaced by the real core in phase 1.
add_executable(hello tools/hello.cpp)

if(EMSCRIPTEN)
    # Produces hello.html + hello.js + hello.wasm, openable with emrun.
    set_target_properties(hello PROPERTIES SUFFIX ".html")
endif()

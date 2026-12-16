add_library(kfchess_core
    src/model/Board.cpp
    src/model/Position.cpp
    src/model/Types.cpp
    src/rules/MotionValidity.cpp
    src/rules/MoveGeometry.cpp
    src/realtime/RealTimeArbiter.cpp
    src/engine/GameEngine.cpp
    src/engine/GameLog.cpp
    src/engine/LocalController.cpp
    src/io/BoardLoader.cpp
    src/io/BoardParser.cpp
    src/io/BoardPrinter.cpp
    src/io/ScriptRunner.cpp
)

target_include_directories(kfchess_core PUBLIC include)

# Strict warnings: they catch many bugs before the tests do.
if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(kfchess_core PRIVATE -Wall -Wextra -Wpedantic -Wconversion)
elseif(MSVC)
    target_compile_options(kfchess_core PRIVATE /W4)
endif()

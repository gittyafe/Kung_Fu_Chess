add_library(kfchess_core
    src/Board.cpp
    src/MotionValidity.cpp
    src/MoveGeometry.cpp
    src/Position.cpp
    src/Types.cpp
)

target_include_directories(kfchess_core PUBLIC include)

# Strict warnings: they catch many bugs before the tests do.
if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(kfchess_core PRIVATE -Wall -Wextra -Wpedantic -Wconversion)
elseif(MSVC)
    target_compile_options(kfchess_core PRIVATE /W4)
endif()

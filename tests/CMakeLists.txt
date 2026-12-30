include(FetchContent)

# GoogleTest is downloaded at configure time into build/_deps (not stored in git).
# A copy downloaded by tools/fetch-deps.ps1 takes priority over downloading here.
if(EXISTS "${PROJECT_SOURCE_DIR}/.deps/googletest/CMakeLists.txt")
    set(FETCHCONTENT_SOURCE_DIR_GOOGLETEST "${PROJECT_SOURCE_DIR}/.deps/googletest")
endif()

# A release zip with a checked hash (faster than a git clone).
FetchContent_Declare(
    googletest
    URL      https://github.com/google/googletest/archive/refs/tags/v1.18.0.zip
    URL_HASH SHA256=63B9C77751A5B8F492486005F67533FDC58682B67476FCB91650BE5958D5195A
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE
)
# Keep GoogleTest from overriding our compiler settings on Windows.
set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
set(INSTALL_GTEST OFF CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(googletest)

add_executable(kfchess_tests
    model/BoardTest.cpp
    model/MovingPieceTest.cpp
    model/PieceTest.cpp
    model/PositionTest.cpp
    model/TypesTest.cpp
    rules/MotionValidityTest.cpp
    rules/MoveGeometryTest.cpp
    realtime/RealTimeArbiterTest.cpp
    engine/GameEngineTest.cpp
    engine/GameLogTest.cpp
    engine/LocalControllerTest.cpp
    io/BoardLoaderTest.cpp
    io/BoardParserTest.cpp
    io/BoardPrinterTest.cpp
    io/ScriptRunnerTest.cpp
    io/StandardBoardTest.cpp
    net/OnlineRoomTest.cpp
    net/ProtocolTest.cpp
    ai/BotTest.cpp
)
target_link_libraries(kfchess_tests PRIVATE kfchess_core GTest::gtest_main)

include(GoogleTest)
gtest_discover_tests(kfchess_tests)

# The parts of the game that need no window. The WebSocket is a fake, so the
# test plays the server.
add_executable(kfchess_game_tests
    game/FakeWebSocketClient.cpp
    game/LocalMatchTest.cpp
    game/OnlineMatchTest.cpp
    game/SelectionTest.cpp
    game/WebTest.cpp
    ../game/src/LocalMatch.cpp
    ../game/src/OnlineMatch.cpp
    ../game/src/Selection.cpp
    ../game/src/Web.cpp
)
target_include_directories(kfchess_game_tests PRIVATE ../game/src)
target_link_libraries(kfchess_game_tests PRIVATE kfchess_core GTest::gtest_main)
# BoardLayout uses raylib's Rectangle, so it needs the game's raylib.
if(TARGET raylib)
    target_sources(kfchess_game_tests PRIVATE game/BoardLayoutTest.cpp ../game/src/BoardLayout.cpp)
    target_link_libraries(kfchess_game_tests PRIVATE raylib)
endif()
gtest_discover_tests(kfchess_game_tests)

# Lets tests read the real game files, e.g. assets/board.csv.
target_compile_definitions(kfchess_tests PRIVATE KFCHESS_ASSETS_DIR="${PROJECT_SOURCE_DIR}/assets")

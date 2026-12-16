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
)
target_link_libraries(kfchess_tests PRIVATE kfchess_core GTest::gtest_main)

include(GoogleTest)
gtest_discover_tests(kfchess_tests)

# Lets tests read the real game files, e.g. assets/board.csv.
target_compile_definitions(kfchess_tests PRIVATE KFCHESS_ASSETS_DIR="${PROJECT_SOURCE_DIR}/assets")

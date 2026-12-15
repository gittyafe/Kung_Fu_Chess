include(FetchContent)

# GoogleTest is downloaded at configure time into build/_deps (not stored in git).
FetchContent_Declare(
    googletest
    GIT_REPOSITORY https://github.com/google/googletest.git
    GIT_TAG        v1.18.0
    GIT_SHALLOW    TRUE
)
# Keep GoogleTest from overriding our compiler settings on Windows.
set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
set(INSTALL_GTEST OFF CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(googletest)

add_executable(kfchess_tests
    PositionTest.cpp
    TypesTest.cpp
    PieceTest.cpp
    MovingPieceTest.cpp
    BoardTest.cpp
    MoveGeometryTest.cpp
    MotionValidityTest.cpp
)
target_link_libraries(kfchess_tests PRIVATE kfchess_core GTest::gtest_main)

include(GoogleTest)
gtest_discover_tests(kfchess_tests)

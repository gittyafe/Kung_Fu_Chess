include(FetchContent)

# nlohmann/json for the online protocol (header-only). A copy downloaded by
# tools/fetch-deps.ps1 takes priority over downloading here.
if(EXISTS "${PROJECT_SOURCE_DIR}/.deps/nlohmann_json/CMakeLists.txt")
    set(FETCHCONTENT_SOURCE_DIR_NLOHMANN_JSON "${PROJECT_SOURCE_DIR}/.deps/nlohmann_json")
endif()
FetchContent_Declare(
    nlohmann_json
    URL      https://github.com/nlohmann/json/archive/refs/tags/v3.12.0.zip
    URL_HASH SHA256=34660B5E9A407195D55E8DA705ED26CC6D175CE5A6B1FB957E701FB4D5B04022
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE
)
FetchContent_MakeAvailable(nlohmann_json)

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
    src/io/StandardBoard.cpp
    src/net/OnlineRoom.cpp
    src/net/Protocol.cpp
    src/ai/Bot.cpp
    src/ai/BotSight.cpp
    src/ai/MoveScorer.cpp
)

target_include_directories(kfchess_core PUBLIC include)
target_link_libraries(kfchess_core PRIVATE nlohmann_json::nlohmann_json)

# Strict warnings: they catch many bugs before the tests do.
if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(kfchess_core PRIVATE -Wall -Wextra -Wpedantic -Wconversion)
elseif(MSVC)
    target_compile_options(kfchess_core PRIVATE /W4)
endif()

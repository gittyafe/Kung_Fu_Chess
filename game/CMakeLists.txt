include(FetchContent)

# raylib from .deps/ when tools/fetch-deps.ps1 put it there, else downloaded.
if(EXISTS "${PROJECT_SOURCE_DIR}/.deps/raylib/CMakeLists.txt")
    set(FETCHCONTENT_SOURCE_DIR_RAYLIB "${PROJECT_SOURCE_DIR}/.deps/raylib")
endif()

if(EMSCRIPTEN)
    set(PLATFORM Web CACHE STRING "" FORCE)
endif()
set(BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(BUILD_GAMES OFF CACHE BOOL "" FORCE)

FetchContent_Declare(
    raylib
    URL https://github.com/raysan5/raylib/archive/refs/tags/6.2.zip
    URL_HASH SHA256=7A0BC2D6AD385F244FAC2947F9584520B654FB4FB7D6575856247F323CECB63A
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE
)
FetchContent_MakeAvailable(raylib)

add_executable(kfchess_game
    src/BoardLayout.cpp
    src/BoardView.cpp
    src/Cards.cpp
    src/DemoGame.cpp
    src/Game.cpp
    src/LocalMatch.cpp
    src/OnlineMatch.cpp
    src/PlayerPanel.cpp
    src/Selection.cpp
    src/Sounds.cpp
    src/SpriteLibrary.cpp
    src/Text.cpp
    src/TitleScreen.cpp
    src/Ui.cpp
    src/WebSocketClient.cpp
    src/Web.cpp
    src/main.cpp
)
set_target_properties(kfchess_game PROPERTIES OUTPUT_NAME KFChess)
target_link_libraries(kfchess_game PRIVATE kfchess_core raylib)

if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(kfchess_game PRIVATE -Wall -Wextra -Wpedantic -Wconversion)
endif()

set(ASSETS_DIR "${PROJECT_SOURCE_DIR}/assets")

if(EMSCRIPTEN)
    # Produces KFChess.html + .js + .wasm + .data (the packed assets).
    set_target_properties(kfchess_game PROPERTIES SUFFIX ".html")
    target_link_options(kfchess_game PRIVATE
        -sUSE_GLFW=3
        -sALLOW_MEMORY_GROWTH=1
        "--preload-file=${ASSETS_DIR}@/assets"
        "--shell-file=${CMAKE_CURRENT_SOURCE_DIR}/shell.html"
        -lwebsocket.js
        "-sEXPORTED_RUNTIME_METHODS=stringToNewUTF8,UTF8ToString"
    )
    set_property(TARGET kfchess_game APPEND PROPERTY LINK_DEPENDS
        "${ASSETS_DIR}/board.csv" "${CMAKE_CURRENT_SOURCE_DIR}/shell.html")

    # cmake --build <dir> --target web_dist: the site Cloudflare serves,
    # in worker/public, with the page renamed to index.html.
    set(WEB_DIST_DIR "${PROJECT_SOURCE_DIR}/worker/public")
    add_custom_target(web_dist
        COMMAND ${CMAKE_COMMAND} -E rm -rf "${WEB_DIST_DIR}"
        COMMAND ${CMAKE_COMMAND} -E make_directory "${WEB_DIST_DIR}"
        COMMAND ${CMAKE_COMMAND} -E copy "$<TARGET_FILE_DIR:kfchess_game>/KFChess.html" "${WEB_DIST_DIR}/index.html"
        COMMAND ${CMAKE_COMMAND} -E copy
            "$<TARGET_FILE_DIR:kfchess_game>/KFChess.js"
            "$<TARGET_FILE_DIR:kfchess_game>/KFChess.wasm"
            "$<TARGET_FILE_DIR:kfchess_game>/KFChess.data"
            "${WEB_DIST_DIR}"
        # The room engine for the Durable Object, in worker/src/wasm.
        COMMAND ${CMAKE_COMMAND} -E rm -rf "${PROJECT_SOURCE_DIR}/worker/src/wasm"
        COMMAND ${CMAKE_COMMAND} -E make_directory "${PROJECT_SOURCE_DIR}/worker/src/wasm"
        COMMAND ${CMAKE_COMMAND} -E copy
            "$<TARGET_FILE_DIR:kfchess_server>/kfchess_server.mjs"
            "$<TARGET_FILE_DIR:kfchess_server>/kfchess_server.wasm"
            "${PROJECT_SOURCE_DIR}/worker/src/wasm"
        DEPENDS kfchess_game kfchess_server
        COMMENT "Copying the web build to worker/public and the server engine to worker/src/wasm"
    )
else()
    # The exe looks for assets/ next to itself.
    add_custom_command(TARGET kfchess_game POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_directory "${ASSETS_DIR}" "$<TARGET_FILE_DIR:kfchess_game>/assets"
    )
    if(WIN32)
        # A window app: no console behind the game window.
        target_link_options(kfchess_game PRIVATE -mwindows)
    endif()
endif()

# A desktop tool, built only on request:
#   cmake --build build/native --target kfchess_shrink_assets
if(NOT EMSCRIPTEN)
    add_executable(kfchess_shrink_assets EXCLUDE_FROM_ALL "${PROJECT_SOURCE_DIR}/tools/shrink_assets.cpp")
    target_link_libraries(kfchess_shrink_assets PRIVATE raylib)
endif()

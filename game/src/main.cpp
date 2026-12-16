// KF Chess: real-time chess with raylib, for the desktop and the browser.

#include "Game.h"

#include <raylib.h>

#include <memory>
#include <string>

#ifdef __EMSCRIPTEN__
#include <emscripten/emscripten.h>
#endif

namespace {

// Native: assets/ is copied next to the exe. Browser: it is preloaded
// into the virtual file system under /assets.
std::string assetsDir() {
#ifdef __EMSCRIPTEN__
    return "assets/";
#else
    return std::string(GetApplicationDirectory()) + "assets/";
#endif
}

#ifdef __EMSCRIPTEN__
int browserWidth() { return EM_ASM_INT({ return window.innerWidth; }); }
int browserHeight() { return EM_ASM_INT({ return window.innerHeight; }); }

// Keeps the canvas as large as the browser window. raylib's own resize
// handling mixes in the display scale (e.g. 125%), which shifts the board
// and the mouse; this keeps canvas pixels and CSS pixels the same.
void followBrowserSize() {
    const int width = browserWidth();
    const int height = browserHeight();
    if (width != GetScreenWidth() || height != GetScreenHeight()) {
        SetWindowSize(width, height);
    }
}
#endif

}  // namespace

int main() {
    SetTraceLogLevel(LOG_WARNING);  // raylib logs every texture by default
#ifdef __EMSCRIPTEN__
    // No FLAG_WINDOW_RESIZABLE here: followBrowserSize() resizes the canvas.
    SetConfigFlags(FLAG_MSAA_4X_HINT | FLAG_VSYNC_HINT);
#else
    SetConfigFlags(FLAG_WINDOW_RESIZABLE | FLAG_MSAA_4X_HINT | FLAG_VSYNC_HINT);
#endif
#ifdef __EMSCRIPTEN__
    const int width = browserWidth();
    const int height = browserHeight();
#else
    const int width = 1100;
    const int height = 760;
#endif
    InitWindow(width, height, "KF Chess");
    SetExitKey(KEY_NULL);  // Esc clears the selection instead of quitting
    SetWindowMinSize(480, 360);

    {
        // Scoped, so its textures are freed before the window closes.
        auto game = std::make_unique<kfgame::Game>(assetsDir());
#ifdef __EMSCRIPTEN__
        // The browser owns the loop: it calls us once per animation frame.
        emscripten_set_main_loop_arg(
            [](void* arg) {
                followBrowserSize();
                static_cast<kfgame::Game*>(arg)->frame();
            },
            game.get(), 0, true);
#else
        SetTargetFPS(60);
        while (!WindowShouldClose()) {
            game->frame();
        }
#endif
    }

    CloseWindow();
}

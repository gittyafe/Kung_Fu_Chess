// KF Chess: real-time chess with raylib, for the desktop and the browser.

#include "Game.h"
#include "View.h"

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
float browserPixelRatio() { return static_cast<float>(emscripten_get_device_pixel_ratio()); }

// Keeps the canvas as large as the browser window, in the screen's real
// pixels: the canvas holds width x ratio pixels but is shown at the
// window's CSS size, and the game draws zoomed by the ratio. raylib's own
// high-DPI handling is incomplete on the web, so this does it by hand.
void followBrowserSize() {
    const float ratio = browserPixelRatio();
    const int width = static_cast<int>(static_cast<float>(browserWidth()) * ratio + 0.5f);
    const int height = static_cast<int>(static_cast<float>(browserHeight()) * ratio + 0.5f);
    if (width != GetScreenWidth() || height != GetScreenHeight() || ratio != kfgame::view::pixelScale) {
        SetWindowSize(width, height);
        EM_ASM({
            Module.canvas.style.width = window.innerWidth + 'px';
            Module.canvas.style.height = window.innerHeight + 'px';
        });
        kfgame::view::pixelScale = ratio;
        SetMouseScale(1 / ratio, 1 / ratio);  // the mouse arrives in canvas pixels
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
    const int width = browserWidth();  // followBrowserSize() switches to real pixels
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
#ifdef __EMSCRIPTEN__
        followBrowserSize();  // before the game loads its fonts at this scale
#endif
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

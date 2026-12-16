// One-off asset shrinker, run before committing new sprites or sounds:
//   kfchess_shrink_assets <assets dir>
// Sprites are scaled down to the size the game draws them at, and sounds
// become mono 22 kHz. Both cut the browser download. Safe to run again:
// files already small enough are left alone.

#include <raylib.h>

#include <cstdio>
#include <filesystem>
#include <string>

namespace fs = std::filesystem;

namespace {

constexpr int kSpriteSize = 128;  // matches kTextureSize in game/src/SpriteLibrary.cpp
constexpr int kSampleRate = 22050;

bool shrinkSprite(const fs::path& file) {
    Image image = LoadImage(file.string().c_str());
    const bool changed = image.width > kSpriteSize || image.height > kSpriteSize;
    if (changed) {
        ImageResize(&image, kSpriteSize, kSpriteSize);
        ExportImage(image, file.string().c_str());
    }
    UnloadImage(image);
    return changed;
}

bool shrinkSound(const fs::path& file) {
    Wave wave = LoadWave(file.string().c_str());
    const bool changed = static_cast<int>(wave.sampleRate) > kSampleRate || wave.channels > 1;
    if (changed) {
        WaveFormat(&wave, kSampleRate, 16, 1);
        ExportWave(wave, file.string().c_str());
    }
    UnloadWave(wave);
    return changed;
}

}  // namespace

int main(int argc, char** argv) {
    if (argc != 2) {
        std::fprintf(stderr, "usage: %s <assets dir>\n", argv[0]);
        return 1;
    }
    SetTraceLogLevel(LOG_WARNING);
    const fs::path assets = argv[1];
    int sprites = 0;
    int sounds = 0;
    for (const auto& entry : fs::recursive_directory_iterator(assets)) {
        if (!entry.is_regular_file()) continue;
        const auto extension = entry.path().extension();
        if (extension == ".png" && shrinkSprite(entry.path())) ++sprites;
        if (extension == ".wav" && shrinkSound(entry.path())) ++sounds;
    }
    std::printf("Shrunk %d sprites and %d sounds.\n", sprites, sounds);
}

#include "Text.h"

#include "View.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <map>
#include <utility>
#include <vector>

namespace kfgame::text {

namespace {

// Sharp text: each size is rasterized once at exactly the pixels it covers
// on screen (size x the screen's pixel scale) and drawn unscaled, on whole
// pixels. Scaling one big atlas down, as before, softened every letter.
struct FontFile {
    std::vector<unsigned char> bytes;
    std::map<int, Font> bySize;  // by size in screen pixels
};

std::array<FontFile, 2> files;
bool loaded = false;

FontFile& fileFor(Weight weight) { return files[weight == Weight::Bold ? 1 : 0]; }

int screenPixels(float size) { return std::max(6, static_cast<int>(std::lround(size * view::pixelScale))); }

Font fontAt(Weight weight, int pixels) {
    if (!loaded) {
        return GetFontDefault();
    }
    FontFile& file = fileFor(weight);
    const auto it = file.bySize.find(pixels);
    if (it != file.bySize.end()) {
        return it->second;
    }
    Font font = LoadFontFromMemory(".ttf", file.bytes.data(), static_cast<int>(file.bytes.size()), pixels, nullptr, 0);
    SetTextureFilter(font.texture, TEXTURE_FILTER_BILINEAR);
    file.bySize.emplace(pixels, font);
    return font;
}

// raylib's built-in font is meant to be drawn with a little letter spacing.
float spacing(float size) { return loaded ? 0.0f : size / 10.0f; }

// To the nearest screen pixel, in logical units.
float snap(float value) { return std::round(value * view::pixelScale) / view::pixelScale; }

}  // namespace

Fonts::Fonts(const std::string& fontsDir) {
    bool ok = true;
    for (const auto& [weight, name] : {std::pair{Weight::Regular, "Inter-Regular.ttf"},
                                       std::pair{Weight::Bold, "Inter-Bold.ttf"}}) {
        int size = 0;
        unsigned char* data = LoadFileData((fontsDir + name).c_str(), &size);
        if (data == nullptr) {
            ok = false;
            continue;
        }
        fileFor(weight).bytes.assign(data, data + size);
        UnloadFileData(data);
    }
    loaded = ok;
}

Fonts::~Fonts() {
    for (FontFile& file : files) {
        for (auto& [pixels, font] : file.bySize) {
            UnloadFont(font);
        }
        file = FontFile{};
    }
    loaded = false;
}

void draw(const char* text, float x, float y, float size, ::Color color, Weight weight, float tracking) {
    const int pixels = screenPixels(size);
    const float exact = static_cast<float>(pixels) / view::pixelScale;  // the size that maps to whole pixels
    DrawTextEx(fontAt(weight, pixels), text, Vector2{snap(x), snap(y)}, exact, spacing(exact) + tracking, color);
}

float width(const char* text, float size, Weight weight, float tracking) {
    const int pixels = screenPixels(size);
    const float exact = static_cast<float>(pixels) / view::pixelScale;
    return MeasureTextEx(fontAt(weight, pixels), text, exact, spacing(exact) + tracking).x;
}

}  // namespace kfgame::text

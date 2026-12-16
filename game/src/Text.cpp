#include "Text.h"

#include <array>

namespace kfgame::text {

namespace {

// Rendered once at this size and scaled; mipmaps keep small text smooth.
constexpr int kAtlasSize = 64;

std::array<Font, 2> fonts{};
bool loaded = false;

// By value: GetFontDefault() returns a copy, and Font is a small handle.
Font fontFor(Weight weight) {
    return loaded ? fonts[weight == Weight::Bold ? 1 : 0] : GetFontDefault();
}

// raylib's built-in font is meant to be drawn with a little letter spacing.
float spacing(float size) { return loaded ? 0.0f : size / 10.0f; }

Font load(const std::string& path) {
    Font font = LoadFontEx(path.c_str(), kAtlasSize, nullptr, 0);
    if (font.texture.id != 0 && font.texture.id != GetFontDefault().texture.id) {
        GenTextureMipmaps(&font.texture);
        SetTextureFilter(font.texture, TEXTURE_FILTER_TRILINEAR);
    }
    return font;
}

}  // namespace

Fonts::Fonts(const std::string& fontsDir) {
    fonts[0] = load(fontsDir + "Inter-Regular.ttf");
    fonts[1] = load(fontsDir + "Inter-Bold.ttf");
    const unsigned int fallback = GetFontDefault().texture.id;
    loaded = fonts[0].texture.id != fallback && fonts[1].texture.id != fallback;
}

Fonts::~Fonts() {
    const unsigned int fallback = GetFontDefault().texture.id;
    for (Font& font : fonts) {
        if (font.texture.id != 0 && font.texture.id != fallback) {
            UnloadFont(font);
        }
    }
    loaded = false;
}

void draw(const char* text, float x, float y, float size, ::Color color, Weight weight) {
    DrawTextEx(fontFor(weight), text, Vector2{x, y}, size, spacing(size), color);
}

float width(const char* text, float size, Weight weight) {
    return MeasureTextEx(fontFor(weight), text, size, spacing(size)).x;
}

}  // namespace kfgame::text

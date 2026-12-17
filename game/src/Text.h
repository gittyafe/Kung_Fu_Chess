#pragma once

#include "raylib.h"

#include <string>

namespace kfgame::text {

enum class Weight { Regular, Bold };

// Loads Inter (assets/fonts) for as long as it lives; one per game.
// Without the files, text falls back to raylib's built-in font.
class Fonts {
public:
    explicit Fonts(const std::string& fontsDir);
    ~Fonts();
    Fonts(const Fonts&) = delete;
    Fonts& operator=(const Fonts&) = delete;
};

// size: the font size in pixels; (x, y): the top-left corner of the text;
// tracking: extra space between letters, for small capitals.
void draw(const char* text, float x, float y, float size, ::Color color, Weight weight = Weight::Regular,
          float tracking = 0);
float width(const char* text, float size, Weight weight = Weight::Regular, float tracking = 0);

}  // namespace kfgame::text

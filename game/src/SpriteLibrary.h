#pragma once

#include "kfchess/model/Types.h"

#include <raylib.h>

#include <array>
#include <cstddef>
#include <string>
#include <vector>

namespace kfgame {

// One animation: the frames of one piece in one state, with config.json's timing.
struct Animation {
    std::vector<Texture2D> frames;
    float framesPerSecond = 1.0f;
    bool isLoop = true;

    // The frame to show `secondsInState` after the state began;
    // `progress` (0..1) drives animations that don't loop.
    const Texture2D* frameAt(float secondsInState, float progress) const;
};

// Draws the whole sprite, stretched to dest.
void drawSprite(const Texture2D& texture, Rectangle dest);

// The sprites of every piece in every state, loaded from assets/pieces.
// Needs an open window (textures live on the GPU).
class SpriteLibrary {
public:
    explicit SpriteLibrary(const std::string& piecesDir);
    ~SpriteLibrary();

    SpriteLibrary(const SpriteLibrary&) = delete;
    SpriteLibrary& operator=(const SpriteLibrary&) = delete;

    const Animation& get(kfchess::Color color, kfchess::PieceType type, kfchess::State state) const;

private:
    static constexpr int kColors = 2;
    static constexpr int kTypes = 6;
    static constexpr int kStates = 6;  // as kfchess::State; Captured stays empty

    static std::size_t index(kfchess::Color color, kfchess::PieceType type, kfchess::State state);
    static Animation loadAnimation(const std::string& dir);

    std::array<Animation, kColors * kTypes * kStates> animations_;
};

}  // namespace kfgame

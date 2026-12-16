#include "SpriteLibrary.h"

#include <cmath>
#include <cstdlib>
#include <string_view>

namespace kfgame {

namespace {

using kfchess::Color;
using kfchess::PieceType;
using kfchess::State;

// tools/shrink_assets.cpp stores sprites at this size; bigger ones are scaled down here.
constexpr int kTextureSize = 128;
constexpr int kMaxFrames = 32;

// Folder names in assets/pieces: "KW" = white king, "states/long_rest", ...
std::string pieceFolder(Color color, PieceType type) {
    return std::string{kfchess::toChar(type)} + (color == Color::White ? 'W' : 'B');
}

const char* stateFolder(State state) {
    switch (state) {
        case State::Idle:      return "idle";
        case State::Moving:    return "move";
        case State::Jumping:   return "jump";
        case State::ShortRest: return "short_rest";
        case State::LongRest:  return "long_rest";
        case State::Captured:  return nullptr;
    }
    return nullptr;
}

// Reads the two graphics fields from config.json; the file is small and fixed,
// so a full JSON parser isn't worth a dependency.
void readConfig(const std::string& path, Animation& animation) {
    char* text = LoadFileText(path.c_str());
    if (text == nullptr) {
        return;
    }
    const std::string_view json(text);
    if (const auto at = json.find("\"frames_per_sec\""); at != std::string_view::npos) {
        const auto colon = json.find(':', at);
        animation.framesPerSecond = std::strtof(text + colon + 1, nullptr);
    }
    if (const auto at = json.find("\"is_loop\""); at != std::string_view::npos) {
        const auto value = json.find_first_not_of(" \t\r\n:", json.find(':', at));
        animation.isLoop = json.substr(value, 4) == "true";
    }
    UnloadFileText(text);
}

Texture2D loadFrame(const std::string& path) {
    Image image = LoadImage(path.c_str());
    if (image.width != kTextureSize || image.height != kTextureSize) {
        ImageResize(&image, kTextureSize, kTextureSize);
    }
    Texture2D texture = LoadTextureFromImage(image);
    UnloadImage(image);
    GenTextureMipmaps(&texture);  // smooth when drawn smaller than 128px
    SetTextureFilter(texture, TEXTURE_FILTER_TRILINEAR);
    return texture;
}

constexpr int index(Color color, PieceType type, State state) {
    return (static_cast<int>(color) * 6 + static_cast<int>(type)) * 6 + static_cast<int>(state);
}

}  // namespace

const Texture2D* Animation::frameAt(float secondsInState, float progress) const {
    if (frames.empty()) {
        return nullptr;
    }
    const int count = static_cast<int>(frames.size());
    int frame = isLoop ? static_cast<int>(secondsInState * framesPerSecond) % count
                       : static_cast<int>(progress * static_cast<float>(count));
    if (frame >= count) frame = count - 1;
    if (frame < 0) frame = 0;
    return &frames[static_cast<std::size_t>(frame)];
}

SpriteLibrary::SpriteLibrary(const std::string& piecesDir) {
    for (Color color : {Color::White, Color::Black}) {
        for (int t = 0; t < kTypes; ++t) {
            const auto type = static_cast<PieceType>(t);
            for (int s = 0; s < kStates; ++s) {
                const auto state = static_cast<State>(s);
                const char* folder = stateFolder(state);
                if (folder == nullptr) {
                    continue;
                }
                const std::string dir = piecesDir + "/" + pieceFolder(color, type) + "/states/" + folder;
                Animation& animation = animations_[static_cast<std::size_t>(index(color, type, state))];
                readConfig(dir + "/config.json", animation);
                // Frames are numbered 1.png, 2.png, ...
                for (int n = 1; n <= kMaxFrames; ++n) {
                    const std::string file = dir + "/sprites/" + std::to_string(n) + ".png";
                    if (!FileExists(file.c_str())) {
                        break;
                    }
                    animation.frames.push_back(loadFrame(file));
                }
            }
        }
    }
}

SpriteLibrary::~SpriteLibrary() {
    for (Animation& animation : animations_) {
        for (const Texture2D& texture : animation.frames) {
            UnloadTexture(texture);
        }
    }
}

const Animation& SpriteLibrary::get(Color color, PieceType type, State state) const {
    const auto i = static_cast<std::size_t>(index(color, type, state));
    const Animation& wanted = animations_[i];
    // Fall back to idle if a state has no sprites.
    return wanted.frames.empty() ? animations_[static_cast<std::size_t>(index(color, type, State::Idle))]
                                 : wanted;
}

}  // namespace kfgame

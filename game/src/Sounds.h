#pragma once

#include <raylib.h>

#include <array>
#include <string>

namespace kfgame {

enum class Cue { GameStart, Capture, GameOver };

// The three game sounds from assets/sounds. M toggles mute.
// In the browser, sound starts only after the first click on the page.
class Sounds {
public:
    explicit Sounds(const std::string& soundsDir);
    ~Sounds();

    Sounds(const Sounds&) = delete;
    Sounds& operator=(const Sounds&) = delete;

    void play(Cue cue) const;
    void toggleMute() { muted_ = !muted_; }
    bool muted() const { return muted_; }

private:
    std::array<Sound, 3> sounds_{};
    bool muted_ = false;
};

}  // namespace kfgame

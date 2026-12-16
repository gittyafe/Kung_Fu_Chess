#include "Sounds.h"

namespace kfgame {

Sounds::Sounds(const std::string& soundsDir) {
    InitAudioDevice();
    sounds_[static_cast<std::size_t>(Cue::GameStart)] = LoadSound((soundsDir + "game_start.wav").c_str());
    sounds_[static_cast<std::size_t>(Cue::Capture)] = LoadSound((soundsDir + "capture.wav").c_str());
    sounds_[static_cast<std::size_t>(Cue::GameOver)] = LoadSound((soundsDir + "game_over.wav").c_str());
}

Sounds::~Sounds() {
    for (const Sound& sound : sounds_) {
        UnloadSound(sound);
    }
    CloseAudioDevice();
}

void Sounds::play(Cue cue) const {
    const Sound& sound = sounds_[static_cast<std::size_t>(cue)];
    // A missing file or no audio device just means silence.
    if (!muted_ && IsAudioDeviceReady() && IsSoundValid(sound)) {
        PlaySound(sound);
    }
}

}  // namespace kfgame

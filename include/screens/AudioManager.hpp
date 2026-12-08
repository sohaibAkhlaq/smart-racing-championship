#pragma once

#include <SFML/Audio.hpp>
#include <array>
#include <cstddef>

namespace src {

class AudioManager {
public:
    static AudioManager& instance();

    // Loads looped background music and pre-trims click SFX into RAM once at startup.
    bool init();

    // Plays preloaded button click instantaneously from a pre-bound voice pool.
    void playClick();

    // Cleanly stops streaming music & active SFX voices prior to process shutdown.
    void shutdown();

    void setMusicVolume(float volume);
    void setSfxVolume(float volume);

private:
    AudioManager() = default;
    ~AudioManager();
    AudioManager(const AudioManager&) = delete;
    AudioManager& operator=(const AudioManager&) = delete;

    static constexpr std::size_t kVoiceCount = 12;

    sf::Music bgMusic_;
    sf::SoundBuffer clickBuffer_;
    std::array<sf::Sound, kVoiceCount> clickVoices_;
    std::size_t nextVoice_{0};

    bool initialized_{false};
    bool musicLoaded_{false};
    bool clickLoaded_{false};
    float musicVolume_{40.0f};
    float sfxVolume_{95.0f};
};

} // namespace src

#include "screens/AudioManager.hpp"
#include <algorithm>
#include <cmath>
#include <iostream>
#include <vector>

namespace src {

AudioManager& AudioManager::instance() {
    static AudioManager inst;
    return inst;
}

AudioManager::~AudioManager() {
    shutdown();
}

bool AudioManager::init() {
    if (initialized_) return true;

    // 1. Preload click SFX into memory and trim any leading silent pre-roll frames
    //    so button presses fire on the acoustic transient with zero perceptible lag.
    sf::SoundBuffer rawClick;
    if (rawClick.loadFromFile("assets/audio/button_click.wav")) {
        const sf::Int16* samples = rawClick.getSamples();
        const std::size_t totalSamples = static_cast<std::size_t>(rawClick.getSampleCount());
        const unsigned int channels = std::max(1u, rawClick.getChannelCount());
        const unsigned int sampleRate = rawClick.getSampleRate();
        const std::size_t totalFrames = totalSamples / channels;

        constexpr sf::Int16 kAttackThreshold = 120;
        std::size_t onsetFrame = 0;
        for (std::size_t f = 0; f < totalFrames; ++f) {
            int framePeak = 0;
            for (unsigned int c = 0; c < channels; ++c) {
                framePeak = std::max(framePeak, std::abs(static_cast<int>(samples[f * channels + c])));
            }
            if (framePeak > kAttackThreshold) {
                onsetFrame = f;
                break;
            }
        }

        // Step ~0.8ms ahead of the threshold crossing for a pop-free zero-crossing onset
        const std::size_t guardFrames = static_cast<std::size_t>(sampleRate) / 1200;
        const std::size_t trimStartFrame = (onsetFrame > guardFrames) ? (onsetFrame - guardFrames) : 0;

        if (trimStartFrame > 0 && trimStartFrame < totalFrames) {
            const std::size_t startIdx = trimStartFrame * channels;
            std::vector<sf::Int16> trimmed(samples + startIdx, samples + totalSamples);
            if (!clickBuffer_.loadFromSamples(trimmed.data(), trimmed.size(), channels, sampleRate)) {
                clickBuffer_ = rawClick;
            }
        } else {
            clickBuffer_ = rawClick;
        }
        clickLoaded_ = true;
    } else {
        std::cerr << "Warning: Could not load button click SFX assets/audio/button_click.wav" << std::endl;
    }

    if (clickLoaded_) {
        for (auto& voice : clickVoices_) {
            voice.setBuffer(clickBuffer_);
            voice.setVolume(sfxVolume_);
        }
        // Warm OpenAL audio thread at zero volume so first real click has zero cold-start stutter
        clickVoices_[0].setVolume(0.0f);
        clickVoices_[0].play();
        clickVoices_[0].stop();
        clickVoices_[0].setVolume(sfxVolume_);
    }

    // 2. Open and loop continuous background music
    if (bgMusic_.openFromFile("assets/audio/bg_music.wav")) {
        bgMusic_.setLoop(true);
        bgMusic_.setVolume(musicVolume_);
        bgMusic_.play();
        musicLoaded_ = true;
    } else {
        std::cerr << "Warning: Could not open background music assets/audio/bg_music.wav" << std::endl;
    }

    initialized_ = true;
    return musicLoaded_ || clickLoaded_;
}

void AudioManager::playClick() {
    if (!initialized_ || !clickLoaded_) return;

    sf::Sound& voice = clickVoices_[nextVoice_];
    nextVoice_ = (nextVoice_ + 1) % kVoiceCount;
    voice.stop();
    voice.play();
}

void AudioManager::shutdown() {
    if (musicLoaded_) {
        bgMusic_.stop();
        musicLoaded_ = false;
    }
    for (auto& voice : clickVoices_) {
        voice.stop();
        voice.resetBuffer();
    }
    clickLoaded_ = false;
    initialized_ = false;
}

void AudioManager::setMusicVolume(float volume) {
    musicVolume_ = std::clamp(volume, 0.0f, 100.0f);
    if (musicLoaded_) {
        bgMusic_.setVolume(musicVolume_);
    }
}

void AudioManager::setSfxVolume(float volume) {
    sfxVolume_ = std::clamp(volume, 0.0f, 100.0f);
    if (clickLoaded_) {
        for (auto& voice : clickVoices_) {
            voice.setVolume(sfxVolume_);
        }
    }
}

} // namespace src

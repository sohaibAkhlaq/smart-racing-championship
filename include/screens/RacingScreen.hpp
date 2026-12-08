#pragma once

#include "screens/Screen.hpp"
#include "core/RaceEngine.hpp"
#include <vector>
#include <string>

namespace src {

class RacingScreen : public Screen {
public:
    RacingScreen();

    void setupRace(int trackIndex, bool isChampionship, int lapCount = 3);

    void handleEvent(const sf::Event& event) override;
    void update(double dt) override;
    void render(sf::RenderTarget& target) override;

    ScreenType getNextScreen() const override { return nextScreen_; }
    void clearNextScreen() override { nextScreen_ = ScreenType::None; }

    const std::vector<RaceResult>& getLatestResults() const { return engine_.getResults(); }
    int getCurrentTrackIndex() const { return currentTrackIndex_; }
    bool isChampionship() const { return isChampionship_; }
    int getRaceSerial() const { return raceSerial_; }

private:
    ScreenType nextScreen_{ScreenType::None};
    int currentTrackIndex_{0};
    bool isChampionship_{false};
    int raceSerial_{0};
    int lapCount_{3};

    RaceEngine engine_;
    bool isPaused_{false};
    RoutingPreset currentPreset_{RoutingPreset::Balanced};
    float overlayAnim_{0.0f};
    double overlayClock_{0.0};

    sf::Vector2i mousePos_;
};

} // namespace src

#pragma once

#include <SFML/Graphics.hpp>
#include "screens/Screen.hpp"
#include "screens/IntroScreen.hpp"
#include "screens/MainMenuScreen.hpp"
#include "screens/CircuitSelectScreen.hpp"
#include "screens/TrackExplorerScreen.hpp"
#include "screens/RacingScreen.hpp"
#include "screens/AlgorithmLabScreen.hpp"
#include "screens/ChampionshipScreen.hpp"
#include <memory>

namespace src {

class Application {
public:
    enum class GatePhase {
        Idle,
        Closing,
        Hold,
        Opening
    };

    Application();
    void run();

    static void drawGateOverlay(sf::RenderTarget& target, GatePhase phase, double gateTimer);

private:

    sf::RenderWindow window_;
    ScreenType currentScreenType_{ScreenType::Intro};

    std::unique_ptr<IntroScreen> introScreen_;
    std::unique_ptr<MainMenuScreen> mainMenuScreen_;
    std::unique_ptr<CircuitSelectScreen> circuitSelectScreen_;
    std::unique_ptr<TrackExplorerScreen> trackExplorerScreen_;
    std::unique_ptr<RacingScreen> racingScreen_;
    std::unique_ptr<AlgorithmLabScreen> algorithmLabScreen_;
    std::unique_ptr<ChampionshipScreen> championshipScreen_;

    // Hydraulic blast-gate transition state
    GatePhase gatePhase_{GatePhase::Idle};
    ScreenType pendingScreenType_{ScreenType::None};
    double gateTimer_{0.0};

    Screen* getCurrentScreen();
    void transitionTo(ScreenType next);
    void updateGateTransition(double dt);
    void renderGateTransition(sf::RenderTarget& target) const;
};

} // namespace src

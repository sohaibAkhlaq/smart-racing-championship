#pragma once

#include <SFML/Graphics.hpp>

namespace src {

enum class ScreenType {
    None,
    Intro,
    MainMenu,
    CircuitSelect,
    TrackExplorer,
    Racing,
    AlgorithmLab,
    Championship,
    Exit
};

class Screen {
public:
    virtual ~Screen() = default;
    virtual void handleEvent(const sf::Event& event) = 0;
    virtual void update(double dt) = 0;
    virtual void render(sf::RenderTarget& target) = 0;
    virtual ScreenType getNextScreen() const { return ScreenType::None; }
    virtual void clearNextScreen() {}
};

} // namespace src

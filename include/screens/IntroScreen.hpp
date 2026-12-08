#pragma once

#include "screens/Screen.hpp"
#include <SFML/Graphics.hpp>

namespace src {

class IntroScreen : public Screen {
public:
    IntroScreen() = default;

    void resetAnimation();

    void handleEvent(const sf::Event& event) override;
    void update(double dt) override;
    void render(sf::RenderTarget& target) override;

    ScreenType getNextScreen() const override { return nextScreen_; }
    void clearNextScreen() override { nextScreen_ = ScreenType::None; }

private:
    double animTime_{0.0};
    ScreenType nextScreen_{ScreenType::None};
    sf::Vector2i mousePos_;

    void drawSpacePrompt(sf::RenderTarget& target, const std::string& label, sf::Color accentCol, float alphaFrac);
};

} // namespace src

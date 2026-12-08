#pragma once

#include "screens/Screen.hpp"
#include <vector>
#include <string>

namespace src {

class MainMenuScreen : public Screen {
public:
    MainMenuScreen();

    void handleEvent(const sf::Event& event) override;
    void update(double dt) override;
    void render(sf::RenderTarget& target) override;

    ScreenType getNextScreen() const override { return nextScreen_; }
    void clearNextScreen() override { nextScreen_ = ScreenType::None; }

    int getSelectedTrackIndex() const { return selectedTrackIndex_; }
    bool isChampionshipMode() const { return isChampionshipMode_; }

private:
    struct MenuItem {
        sf::FloatRect bounds;
        std::string label;
        std::string iconKey;
        ScreenType targetScreen;
        int actionCode; // 1: Champ, 2: Quick, 3: Explorer, 4: Lab, 5: Standings, 6: Guide, 7: Exit
    };

    void activateItem(size_t index);
    void drawArcadeButton(sf::RenderTarget& target, const MenuItem& item, float hAnim, bool isHighlighted);
    void renderRulesModal(sf::RenderTarget& target);

    ScreenType nextScreen_{ScreenType::None};
    int selectedTrackIndex_{0}; // 0 = Monza, 1 = Canyon, 2 = City
    bool isChampionshipMode_{false};
    bool showInstructions_{false};
    int selectedIndex_{0};
    int hoveredIndex_{-1};
    float animTimer_{0.0f};
    std::vector<float> hoverAnim_;

    sf::Vector2i mousePos_;
    std::vector<MenuItem> menuItems_;
};

} // namespace src

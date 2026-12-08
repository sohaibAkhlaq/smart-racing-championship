#pragma once

#include "screens/Screen.hpp"
#include <SFML/Graphics.hpp>
#include <vector>
#include <string>

namespace src {

class CircuitSelectScreen : public Screen {
public:
    CircuitSelectScreen();

    void handleEvent(const sf::Event& event) override;
    void update(double dt) override;
    void render(sf::RenderTarget& target) override;

    ScreenType getNextScreen() const override { return nextScreen_; }
    void clearNextScreen() override { nextScreen_ = ScreenType::None; }

    int getSelectedCircuitIndex() const { return selectedCircuit_; }
    void setSelectedCircuitIndex(int idx) { selectedCircuit_ = ((idx % 3) + 3) % 3; }

private:
    struct MiniVert {
        float nx{0.5f};
        float ny{0.5f};
        bool isStart{false};
        bool isCheckpoint{false};
    };

    struct MiniEdge {
        size_t a{0};
        size_t b{0};
        bool isShortcut{false};
    };

    struct CircuitCardMeta {
        int index{0};
        std::string badgeCode;
        std::string title;
        std::string subtitle;
        std::string difficultyTag;
        std::string textureKey;
        std::string blurbLine1;
        std::string blurbLine2;
        sf::Color accentCol;
        int laps{3};
        int vertices{0};
        int edges{0};
        int checkpoints{0};
        int fuelStations{0};
        int nitroPickups{0};
        int intensityPips{4}; // 1..5
        std::vector<MiniVert> miniVerts;
        std::vector<MiniEdge> miniEdges;
    };

    void loadCircuitMetadata();

    ScreenType nextScreen_{ScreenType::None};
    int selectedCircuit_{0};
    int hoveredCard_{-1};
    sf::Vector2i mousePos_;
    float animTimer_{0.0f};
    float hoverAnim_[3]{0.0f, 0.0f, 0.0f};
    std::vector<CircuitCardMeta> circuits_;
};

} // namespace src

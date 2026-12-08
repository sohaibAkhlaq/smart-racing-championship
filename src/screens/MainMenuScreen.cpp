#include "screens/MainMenuScreen.hpp"
#include "screens/RenderUtils.hpp"
#include "screens/AudioManager.hpp"
#include <cmath>
#include <algorithm>

namespace src {

namespace {
    // Helper: Rounded rectangle shape
    sf::ConvexShape createRoundedRect(float x, float y, float w, float h, float radius, int pointsPerCorner = 4) {
        sf::ConvexShape shape;
        shape.setPointCount(pointsPerCorner * 4);
        const float pi = 3.14159265f;
        int pt = 0;

        // Top-Right corner
        for (int i = 0; i < pointsPerCorner; ++i) {
            float a = -pi * 0.5f + (pi * 0.5f) * (static_cast<float>(i) / (pointsPerCorner - 1));
            shape.setPoint(pt++, sf::Vector2f(x + w - radius + std::cos(a) * radius,
                                              y + radius + std::sin(a) * radius));
        }
        // Bottom-Right corner
        for (int i = 0; i < pointsPerCorner; ++i) {
            float a = (pi * 0.5f) * (static_cast<float>(i) / (pointsPerCorner - 1));
            shape.setPoint(pt++, sf::Vector2f(x + w - radius + std::cos(a) * radius,
                                              y + h - radius + std::sin(a) * radius));
        }
        // Bottom-Left corner
        for (int i = 0; i < pointsPerCorner; ++i) {
            float a = pi * 0.5f + (pi * 0.5f) * (static_cast<float>(i) / (pointsPerCorner - 1));
            shape.setPoint(pt++, sf::Vector2f(x + radius + std::cos(a) * radius,
                                              y + h - radius + std::sin(a) * radius));
        }
        // Top-Left corner
        for (int i = 0; i < pointsPerCorner; ++i) {
            float a = pi + (pi * 0.5f) * (static_cast<float>(i) / (pointsPerCorner - 1));
            shape.setPoint(pt++, sf::Vector2f(x + radius + std::cos(a) * radius,
                                              y + radius + std::sin(a) * radius));
        }
        return shape;
    }

    // Helper: Draw 3D arcade/cyber rounded button with bevel, glow, and shadow
    void drawCyberButton(sf::RenderTarget& target,
                         const sf::FloatRect& bounds,
                         const std::string& label,
                         bool hovered,
                         bool active,
                         sf::Color topCol,
                         sf::Color botCol,
                         sf::Color borderCol,
                         sf::Color textCol,
                         const sf::Font& font,
                         unsigned int charSize = 13,
                         float radius = 5.0f) {
        float x = bounds.left;
        float y = bounds.top;
        float w = bounds.width;
        float h = bounds.height;

        if (hovered) {
            topCol.r = static_cast<sf::Uint8>(std::min(255, topCol.r + 30));
            topCol.g = static_cast<sf::Uint8>(std::min(255, topCol.g + 30));
            topCol.b = static_cast<sf::Uint8>(std::min(255, topCol.b + 30));
            botCol.r = static_cast<sf::Uint8>(std::min(255, botCol.r + 30));
            botCol.g = static_cast<sf::Uint8>(std::min(255, botCol.g + 30));
            botCol.b = static_cast<sf::Uint8>(std::min(255, botCol.b + 30));
            borderCol.r = static_cast<sf::Uint8>(std::min(255, borderCol.r + 40));
            borderCol.g = static_cast<sf::Uint8>(std::min(255, borderCol.g + 40));
            borderCol.b = static_cast<sf::Uint8>(std::min(255, borderCol.b + 40));
        }

        // 1. Soft drop shadow
        sf::ConvexShape shadow = createRoundedRect(x + 1.5f, y + 2.5f, w, h, radius);
        shadow.setFillColor(sf::Color(0, 0, 0, 140));
        target.draw(shadow);

        // 2. Base Chassis
        sf::ConvexShape base = createRoundedRect(x, y, w, h, radius);
        base.setFillColor(botCol);
        base.setOutlineColor(borderCol);
        base.setOutlineThickness(1.5f);
        target.draw(base);

        // 3. Top Half 3D Bevel/Highlight
        sf::ConvexShape topHalf = createRoundedRect(x + 1.0f, y + 1.0f, w - 2.0f, (h - 2.0f) * 0.5f, radius * 0.7f);
        topHalf.setFillColor(topCol);
        target.draw(topHalf);

        // 4. Top highlight lip
        sf::RectangleShape lip(sf::Vector2f(w - radius * 2.0f, 1.2f));
        lip.setPosition(x + radius, y + 1.5f);
        lip.setFillColor(sf::Color(255, 255, 255, 90));
        target.draw(lip);

        // 5. Button Text
        sf::Text txt;
        txt.setFont(font);
        txt.setString(label);
        txt.setCharacterSize(charSize);
        txt.setStyle(sf::Text::Bold);

        sf::FloatRect tb = txt.getLocalBounds();
        float tx = x + (w - tb.width) * 0.5f - tb.left;
        float ty = y + (h - tb.height) * 0.5f - tb.top - 1.0f;

        // Shadow
        txt.setPosition(tx + 1.2f, ty + 1.2f);
        txt.setFillColor(sf::Color(0, 0, 0, 220));
        target.draw(txt);

        // Main text
        txt.setPosition(tx, ty);
        txt.setFillColor(textCol);
        target.draw(txt);
    }

    // --- Dedicated Mini Cyber Vector Icon Helpers for Game Rules Modal ---
    void drawMiniChevron(sf::RenderTarget& target, float cx, float cy, sf::Color col) {
        for (int k = 0; k < 2; ++k) {
            float ox = cx + (k == 0 ? -3.0f : 3.0f);
            sf::ConvexShape upper(4);
            upper.setPoint(0, sf::Vector2f(ox - 3.0f, cy - 6.0f));
            upper.setPoint(1, sf::Vector2f(ox + 1.0f, cy));
            upper.setPoint(2, sf::Vector2f(ox - 1.0f, cy));
            upper.setPoint(3, sf::Vector2f(ox - 5.0f, cy - 6.0f));
            upper.setFillColor(col);
            target.draw(upper);

            sf::ConvexShape lower(4);
            lower.setPoint(0, sf::Vector2f(ox + 1.0f, cy));
            lower.setPoint(1, sf::Vector2f(ox - 3.0f, cy + 6.0f));
            lower.setPoint(2, sf::Vector2f(ox - 5.0f, cy + 6.0f));
            lower.setPoint(3, sf::Vector2f(ox - 1.0f, cy));
            lower.setFillColor(col);
            target.draw(lower);
        }
    }

    void drawMiniGear(sf::RenderTarget& target, float cx, float cy, sf::Color col) {
        sf::CircleShape hub(5.0f);
        hub.setOrigin(5.0f, 5.0f);
        hub.setPosition(cx, cy);
        hub.setFillColor(col);
        target.draw(hub);

        sf::CircleShape hole(2.0f);
        hole.setOrigin(2.0f, 2.0f);
        hole.setPosition(cx, cy);
        hole.setFillColor(sf::Color(18, 26, 38));
        target.draw(hole);

        const float pi = 3.14159265f;
        for (int i = 0; i < 6; ++i) {
            float a = i * (pi / 3.0f);
            sf::RectangleShape tooth(sf::Vector2f(2.5f, 3.5f));
            tooth.setOrigin(1.25f, 1.75f);
            tooth.setPosition(cx + std::cos(a) * 5.2f, cy + std::sin(a) * 5.2f);
            tooth.setRotation(a * 180.0f / pi);
            tooth.setFillColor(col);
            target.draw(tooth);
        }
    }

    void drawMiniGraph(sf::RenderTarget& target, float cx, float cy, sf::Color col) {
        sf::Vector2f pRoot(cx - 5.0f, cy);
        sf::Vector2f pTop(cx + 5.0f, cy - 4.5f);
        sf::Vector2f pBot(cx + 5.0f, cy + 4.5f);

        auto drawEdge = [&](sf::Vector2f a, sf::Vector2f b) {
            float dx = b.x - a.x;
            float dy = b.y - a.y;
            float len = std::sqrt(dx * dx + dy * dy);
            float ang = std::atan2(dy, dx) * 180.0f / 3.14159265f;
            sf::RectangleShape edge(sf::Vector2f(len, 1.5f));
            edge.setOrigin(0.0f, 0.75f);
            edge.setPosition(a);
            edge.setRotation(ang);
            edge.setFillColor(sf::Color(col.r, col.g, col.b, 190));
            target.draw(edge);
        };
        drawEdge(pRoot, pTop);
        drawEdge(pRoot, pBot);

        auto drawDot = [&](sf::Vector2f p, float r) {
            sf::CircleShape dot(r);
            dot.setOrigin(r, r);
            dot.setPosition(p);
            dot.setFillColor(col);
            dot.setOutlineColor(sf::Color::White);
            dot.setOutlineThickness(0.8f);
            target.draw(dot);
        };
        drawDot(pRoot, 2.6f);
        drawDot(pTop, 2.2f);
        drawDot(pBot, 2.2f);
    }

    void drawMiniFlag(sf::RenderTarget& target, float cx, float cy, sf::Color col) {
        sf::RectangleShape pole(sf::Vector2f(1.6f, 13.0f));
        pole.setPosition(cx - 5.0f, cy - 6.5f);
        pole.setFillColor(sf::Color(210, 230, 250));
        target.draw(pole);

        sf::ConvexShape flag(3);
        flag.setPoint(0, sf::Vector2f(cx - 3.4f, cy - 6.5f));
        flag.setPoint(1, sf::Vector2f(cx + 5.5f, cy - 2.5f));
        flag.setPoint(2, sf::Vector2f(cx - 3.4f, cy + 1.5f));
        flag.setFillColor(col);
        target.draw(flag);

        sf::CircleShape finial(1.2f);
        finial.setOrigin(1.2f, 1.2f);
        finial.setPosition(cx - 4.2f, cy - 6.5f);
        finial.setFillColor(sf::Color(255, 220, 60));
        target.draw(finial);
    }

    void drawMiniCompass(sf::RenderTarget& target, float cx, float cy, sf::Color col) {
        sf::ConvexShape star(4);
        star.setPoint(0, sf::Vector2f(cx,        cy - 6.5f));
        star.setPoint(1, sf::Vector2f(cx + 6.0f, cy));
        star.setPoint(2, sf::Vector2f(cx,        cy + 6.5f));
        star.setPoint(3, sf::Vector2f(cx - 6.0f, cy));
        star.setFillColor(col);
        star.setOutlineColor(sf::Color(255, 255, 255, 200));
        star.setOutlineThickness(1.0f);
        target.draw(star);

        sf::CircleShape center(2.0f);
        center.setOrigin(2.0f, 2.0f);
        center.setPosition(cx, cy);
        center.setFillColor(sf::Color(18, 25, 38));
        target.draw(center);
    }

    void drawMiniFuel(sf::RenderTarget& target, float cx, float cy, sf::Color col) {
        sf::CircleShape bulb(4.2f);
        bulb.setOrigin(4.2f, 4.2f);
        bulb.setPosition(cx, cy + 2.0f);
        bulb.setFillColor(col);
        target.draw(bulb);

        sf::ConvexShape tip(3);
        tip.setPoint(0, sf::Vector2f(cx,        cy - 6.5f));
        tip.setPoint(1, sf::Vector2f(cx + 3.8f, cy + 0.5f));
        tip.setPoint(2, sf::Vector2f(cx - 3.8f, cy + 0.5f));
        tip.setFillColor(col);
        target.draw(tip);

        sf::CircleShape sheen(1.5f);
        sheen.setPosition(cx - 2.0f, cy - 0.5f);
        sheen.setFillColor(sf::Color(255, 255, 255, 180));
        target.draw(sheen);
    }

    void drawMiniNitro(sf::RenderTarget& target, float cx, float cy, sf::Color col) {
        sf::ConvexShape bolt(6);
        bolt.setPoint(0, sf::Vector2f(cx + 1.2f, cy - 7.0f));
        bolt.setPoint(1, sf::Vector2f(cx - 5.0f, cy));
        bolt.setPoint(2, sf::Vector2f(cx - 0.8f, cy));
        bolt.setPoint(3, sf::Vector2f(cx - 1.8f, cy + 7.0f));
        bolt.setPoint(4, sf::Vector2f(cx + 5.0f, cy));
        bolt.setPoint(5, sf::Vector2f(cx + 0.8f, cy));
        bolt.setFillColor(col);
        bolt.setOutlineColor(sf::Color(255, 255, 255, 180));
        bolt.setOutlineThickness(0.8f);
        target.draw(bolt);
    }

    void drawMiniHazard(sf::RenderTarget& target, float cx, float cy, sf::Color col) {
        sf::ConvexShape tri(3);
        tri.setPoint(0, sf::Vector2f(cx,        cy - 7.0f));
        tri.setPoint(1, sf::Vector2f(cx + 7.5f, cy + 6.0f));
        tri.setPoint(2, sf::Vector2f(cx - 7.5f, cy + 6.0f));
        tri.setFillColor(col);
        tri.setOutlineColor(sf::Color(255, 255, 255, 160));
        tri.setOutlineThickness(0.8f);
        target.draw(tri);

        sf::RectangleShape exLine(sf::Vector2f(1.6f, 4.2f));
        exLine.setOrigin(0.8f, 0.0f);
        exLine.setPosition(cx, cy - 3.2f);
        exLine.setFillColor(sf::Color(18, 25, 38));
        target.draw(exLine);

        sf::RectangleShape exDot(sf::Vector2f(1.6f, 1.6f));
        exDot.setOrigin(0.8f, 0.8f);
        exDot.setPosition(cx, cy + 3.2f);
        exDot.setFillColor(sf::Color(18, 25, 38));
        target.draw(exDot);
    }

    void drawMiniTrophy(sf::RenderTarget& target, float cx, float cy, sf::Color col) {
        sf::ConvexShape cup(4);
        cup.setPoint(0, sf::Vector2f(cx - 5.0f, cy - 6.0f));
        cup.setPoint(1, sf::Vector2f(cx + 5.0f, cy - 6.0f));
        cup.setPoint(2, sf::Vector2f(cx + 3.5f, cy + 0.5f));
        cup.setPoint(3, sf::Vector2f(cx - 3.5f, cy + 0.5f));
        cup.setFillColor(col);
        target.draw(cup);

        sf::RectangleShape stem(sf::Vector2f(2.0f, 3.5f));
        stem.setOrigin(1.0f, 0.0f);
        stem.setPosition(cx, cy + 0.5f);
        stem.setFillColor(col);
        target.draw(stem);

        sf::RectangleShape base(sf::Vector2f(8.0f, 2.0f));
        base.setOrigin(4.0f, 0.0f);
        base.setPosition(cx, cy + 4.0f);
        base.setFillColor(col);
        target.draw(base);

        sf::RectangleShape hL(sf::Vector2f(1.8f, 4.2f));
        hL.setPosition(cx - 6.8f, cy - 5.0f);
        hL.setFillColor(col);
        target.draw(hL);

        sf::RectangleShape hR(sf::Vector2f(1.8f, 4.2f));
        hR.setPosition(cx + 5.0f, cy - 5.0f);
        hR.setFillColor(col);
        target.draw(hR);
    }
}

MainMenuScreen::MainMenuScreen() {
    float btnW = 440.0f;
    float btnH = 52.0f;
    float gap = 11.0f;
    float startX = 420.0f;
    float startY = 175.0f;

    menuItems_.push_back({sf::FloatRect(startX, startY + 0 * (btnH + gap), btnW, btnH), "START CHAMPIONSHIP", "icon_double_car", ScreenType::Racing, 1});
    menuItems_.push_back({sf::FloatRect(startX, startY + 1 * (btnH + gap), btnW, btnH), "QUICK RACE", "icon_single_car", ScreenType::Racing, 2});
    menuItems_.push_back({sf::FloatRect(startX, startY + 2 * (btnH + gap), btnW, btnH), "TRACK EXPLORER", "icon_wrench", ScreenType::TrackExplorer, 3});
    menuItems_.push_back({sf::FloatRect(startX, startY + 3 * (btnH + gap), btnW, btnH), "ALGORITHM LAB TUNING", "icon_gears", ScreenType::AlgorithmLab, 4});
    menuItems_.push_back({sf::FloatRect(startX, startY + 4 * (btnH + gap), btnW, btnH), "CHAMPIONSHIP STANDINGS", "icon_trophy", ScreenType::Championship, 5});
    menuItems_.push_back({sf::FloatRect(startX, startY + 5 * (btnH + gap), btnW, btnH), "GAME RULES GUIDE", "icon_flag", ScreenType::None, 6});
    menuItems_.push_back({sf::FloatRect(startX, startY + 6 * (btnH + gap), btnW, btnH), "EXIT GAME", "icon_exit", ScreenType::Exit, 7});

    hoverAnim_.assign(menuItems_.size(), 0.0f);
}

void MainMenuScreen::activateItem(size_t index) {
    if (index >= menuItems_.size()) return;
    AudioManager::instance().playClick();
    const auto& item = menuItems_[index];
    if (item.actionCode == 1) {
        isChampionshipMode_ = true;
        selectedTrackIndex_ = 0;
        nextScreen_ = ScreenType::Racing;
    } else if (item.actionCode == 2) {
        isChampionshipMode_ = false;
        nextScreen_ = ScreenType::CircuitSelect;
    } else if (item.actionCode == 3) {
        nextScreen_ = ScreenType::TrackExplorer;
    } else if (item.actionCode == 4) {
        nextScreen_ = ScreenType::AlgorithmLab;
    } else if (item.actionCode == 5) {
        nextScreen_ = ScreenType::Championship;
    } else if (item.actionCode == 6) {
        showInstructions_ = true;
    } else if (item.actionCode == 7) {
        nextScreen_ = ScreenType::Exit;
    }
}

void MainMenuScreen::handleEvent(const sf::Event& event) {
    if (event.type == sf::Event::MouseMoved) {
        mousePos_ = sf::Vector2i(event.mouseMove.x, event.mouseMove.y);
        if (!showInstructions_) {
            sf::Vector2f mPos(static_cast<float>(event.mouseMove.x), static_cast<float>(event.mouseMove.y));
            hoveredIndex_ = -1;
            for (size_t i = 0; i < menuItems_.size(); ++i) {
                // Expanded hit box to account for smooth slide animation
                sf::FloatRect hitBox = menuItems_[i].bounds;
                hitBox.width += 25.0f;
                if (hitBox.contains(mPos)) {
                    hoveredIndex_ = static_cast<int>(i);
                    selectedIndex_ = static_cast<int>(i);
                    break;
                }
            }
        }
    } else if (event.type == sf::Event::KeyPressed) {
        if (showInstructions_) {
            if (event.key.code == sf::Keyboard::Escape || event.key.code == sf::Keyboard::Enter || event.key.code == sf::Keyboard::Space) {
                showInstructions_ = false;
                return;
            }
        } else {
            if (event.key.code == sf::Keyboard::T) {
                selectedTrackIndex_ = (selectedTrackIndex_ + 1) % 3;
            } else if (selectedIndex_ == 1 && (event.key.code == sf::Keyboard::Left || event.key.code == sf::Keyboard::A)) {
                selectedTrackIndex_ = (selectedTrackIndex_ + 2) % 3;
            } else if (selectedIndex_ == 1 && (event.key.code == sf::Keyboard::Right || event.key.code == sf::Keyboard::D)) {
                selectedTrackIndex_ = (selectedTrackIndex_ + 1) % 3;
            } else if (event.key.code == sf::Keyboard::Up || event.key.code == sf::Keyboard::W) {
                selectedIndex_ = (selectedIndex_ - 1 + static_cast<int>(menuItems_.size())) % static_cast<int>(menuItems_.size());
            } else if (event.key.code == sf::Keyboard::Down || event.key.code == sf::Keyboard::S) {
                selectedIndex_ = (selectedIndex_ + 1) % static_cast<int>(menuItems_.size());
            } else if (event.key.code == sf::Keyboard::Enter || event.key.code == sf::Keyboard::Space) {
                activateItem(static_cast<size_t>(selectedIndex_));
            } else if (event.key.code == sf::Keyboard::Escape) {
                nextScreen_ = ScreenType::Exit;
            }
        }
    } else if (event.type == sf::Event::MouseButtonPressed) {
        if (event.mouseButton.button == sf::Mouse::Left) {
            sf::Vector2f clickPos(static_cast<float>(event.mouseButton.x), static_cast<float>(event.mouseButton.y));

            if (showInstructions_) {
                sf::FloatRect modalCard(70.0f, 38.0f, 1140.0f, 644.0f);
                sf::FloatRect closeBtn(1062.0f, 54.0f, 128.0f, 34.0f);
                if (closeBtn.contains(clickPos) || !modalCard.contains(clickPos)) {
                    AudioManager::instance().playClick();
                    showInstructions_ = false;
                }
                return;
            }

            for (size_t i = 0; i < menuItems_.size(); ++i) {
                sf::FloatRect hitBox = menuItems_[i].bounds;
                hitBox.width += 25.0f;
                if (hitBox.contains(clickPos)) {
                    activateItem(i);
                    break;
                }
            }
        }
    }
}

void MainMenuScreen::update(double dt) {
    animTimer_ += static_cast<float>(dt);

    // Smooth hover animation interpolator
    for (size_t i = 0; i < menuItems_.size(); ++i) {
        bool isHighlighted = (hoveredIndex_ == static_cast<int>(i)) || (hoveredIndex_ == -1 && selectedIndex_ == static_cast<int>(i));
        float targetVal = isHighlighted ? 1.0f : 0.0f;
        if (i < hoverAnim_.size()) {
            hoverAnim_[i] += (targetVal - hoverAnim_[i]) * std::min(1.0f, static_cast<float>(dt) * 14.0f);
        }
    }
}

void MainMenuScreen::render(sf::RenderTarget& target) {
    auto& ru = RenderUtils::instance();

    if (showInstructions_) {
        // 1. SIMPLE BACKGROUND: Use the clean pixel-art city skyline background (game_bg.png) used in other screens
        const sf::Texture* bgTex = ru.getTexture("game_bg");
        if (bgTex) {
            sf::Sprite bgSp(*bgTex);
            bgSp.setPosition(0.0f, 0.0f);
            bgSp.setScale(1280.0f / bgTex->getSize().x, 720.0f / bgTex->getSize().y);
            target.draw(bgSp);
        } else {
            target.clear(sf::Color(12, 17, 26));
        }

        // Gentle translucent dark dimming overlay (alpha 130) matching other screens
        sf::RectangleShape bgDim(sf::Vector2f(1280.0f, 720.0f));
        bgDim.setFillColor(sf::Color(12, 17, 26, 130));
        target.draw(bgDim);

        renderRulesModal(target);
        return;
    }

    // 1. Draw Fullscreen Street Racer Pixel Skyline Background
    const sf::Texture* bgTex = ru.getTexture("menu_bg");
    if (bgTex) {
        sf::Sprite bgSp(*bgTex);
        bgSp.setPosition(0.0f, 0.0f);
        bgSp.setScale(1280.0f / bgTex->getSize().x, 720.0f / bgTex->getSize().y);
        target.draw(bgSp);
    } else {
        target.clear(sf::Color(18, 22, 30));
    }

    // 2. Draw Two Contrasting 2D Sports Cars on the Road (Positioned on upper & lower road lanes)
    // Left Car: Yellow GT3 RS, facing Right, situated on the upper lane EXACTLY ABOVE the road partition line
    const sf::Texture* leftCarTex = ru.getTexture("menu_car_yellow");
    if (!leftCarTex) leftCarTex = ru.getTexture("menu_car_coupe");

    if (leftCarTex) {
        float carScale = 0.68f;
        float carW = leftCarTex->getSize().x * carScale;
        float carH = leftCarTex->getSize().y * carScale;
        float carX = 85.0f;
        float carY = 452.0f; // Shifted up into top lane, tires resting at y~525px (above dashed partition at y=530px)

        // Subtle gentle suspension idle rumble
        float idleY = std::sin(animTimer_ * 2.8f) * 0.75f;
        float curY = carY + idleY;

        // Clean natural tire contact patches under wheels
        sf::CircleShape rearShadow(16.0f);
        rearShadow.setScale(1.5f, 0.32f);
        rearShadow.setOrigin(16.0f, 16.0f);
        rearShadow.setPosition(carX + carW * 0.22f, carY + carH + 1.0f);
        rearShadow.setFillColor(sf::Color(0, 0, 0, 125));
        target.draw(rearShadow);

        sf::CircleShape frontShadow(17.0f);
        frontShadow.setScale(1.5f, 0.32f);
        frontShadow.setOrigin(17.0f, 17.0f);
        frontShadow.setPosition(carX + carW * 0.81f, carY + carH + 1.0f);
        frontShadow.setFillColor(sf::Color(0, 0, 0, 125));
        target.draw(frontShadow);

        // Crisp 2D Sports Car Sprite facing right
        sf::Sprite leftCarSp(*leftCarTex);
        leftCarSp.setScale(carScale, carScale);
        leftCarSp.setPosition(carX, curY);
        target.draw(leftCarSp);
    }

    // Right Car: Neon Cyan Supercar, facing Left, situated on the lower lane EXACTLY BELOW the road partition line
    const sf::Texture* rightCarTex = ru.getTexture("menu_car_cyan");
    if (!rightCarTex) rightCarTex = ru.getTexture("menu_car_coupe");

    if (rightCarTex) {
        float carScale = 0.68f;
        float carW = rightCarTex->getSize().x * carScale;
        float carH = rightCarTex->getSize().y * carScale;
        float carX = 1195.0f; // Anchor at right edge, flipped horizontally to face left
        float carY = 540.0f;  // Shifted down into bottom lane, tires resting at y~605px (below dashed partition at y=530px)

        float idleY = std::sin(animTimer_ * 2.8f + 1.5f) * 0.75f;
        float curY = carY + idleY;

        // Clean natural tire contact patches under wheels (flipped coordinates)
        sf::CircleShape rearShadow(16.0f);
        rearShadow.setScale(1.5f, 0.32f);
        rearShadow.setOrigin(16.0f, 16.0f);
        rearShadow.setPosition(carX - carW * 0.22f, carY + carH + 1.0f);
        rearShadow.setFillColor(sf::Color(0, 0, 0, 125));
        target.draw(rearShadow);

        sf::CircleShape frontShadow(17.0f);
        frontShadow.setScale(1.5f, 0.32f);
        frontShadow.setOrigin(17.0f, 17.0f);
        frontShadow.setPosition(carX - carW * 0.81f, carY + carH + 1.0f);
        frontShadow.setFillColor(sf::Color(0, 0, 0, 125));
        target.draw(frontShadow);

        // Crisp 2D Sports Car Sprite facing left (scale.x = -carScale)
        sf::Sprite rightCarSp(*rightCarTex);
        rightCarSp.setScale(-carScale, carScale);
        rightCarSp.setPosition(carX, curY);
        target.draw(rightCarSp);
    }

    // 3. Smooth Procedural Animated Arcade Buttons Stack
    for (size_t i = 0; i < menuItems_.size(); ++i) {
        float hAnim = (i < hoverAnim_.size()) ? hoverAnim_[i] : 0.0f;
        bool isHighlighted = (hoveredIndex_ == static_cast<int>(i)) || (hoveredIndex_ == -1 && selectedIndex_ == static_cast<int>(i));
        drawArcadeButton(target, menuItems_[i], hAnim, isHighlighted);
    }
}

void MainMenuScreen::renderRulesModal(sf::RenderTarget& target) {
    auto& ru = RenderUtils::instance();

    // Soft drop shadow
    sf::ConvexShape shadow = createRoundedRect(74.0f, 42.0f, 1140.0f, 644.0f, 12.0f);
    shadow.setFillColor(sf::Color(0, 0, 0, 160));
    target.draw(shadow);

    // Main outer chassis
    sf::ConvexShape card = createRoundedRect(70.0f, 38.0f, 1140.0f, 644.0f, 12.0f);
    card.setFillColor(sf::Color(14, 20, 31, 248));
    card.setOutlineColor(sf::Color(0, 195, 245, 190));
    card.setOutlineThickness(2.0f);
    target.draw(card);

    // Top highlight lip line
    sf::RectangleShape cardLip(sf::Vector2f(1116.0f, 1.5f));
    cardLip.setPosition(82.0f, 39.5f);
    cardLip.setFillColor(sf::Color(255, 255, 255, 80));
    target.draw(cardLip);

    // Header bar inside modal (rounded top corners)
    sf::ConvexShape hdr = createRoundedRect(70.0f, 38.0f, 1140.0f, 64.0f, 12.0f);
    hdr.setFillColor(sf::Color(18, 26, 38));
    target.draw(hdr);

    // Double cyber accent line
    sf::RectangleShape hdrLine1(sf::Vector2f(1140.0f, 1.5f));
    hdrLine1.setPosition(70.0f, 101.0f);
    hdrLine1.setFillColor(sf::Color(22, 34, 52));
    target.draw(hdrLine1);

    sf::RectangleShape hdrLine2(sf::Vector2f(1140.0f, 1.5f));
    hdrLine2.setPosition(70.0f, 102.0f);
    hdrLine2.setFillColor(sf::Color(0, 205, 250, 190));
    target.draw(hdrLine2);

    // TOP TITLE: [FLAG] SMART RACING CHAMPIONSHIP >> RULES [GEAR] ALGORITHM GUIDE
    // Checkered Flag icon on far left
    drawMiniFlag(target, 96.0f, 63.0f, sf::Color(0, 225, 255));

    sf::Text t1("SMART RACER DELUX", ru.getArcadeFont(), 20);
    t1.setFillColor(sf::Color(0, 225, 255));
    t1.setStyle(sf::Text::Bold);
    t1.setPosition(112.0f, 52.0f);
    target.draw(t1);

    float cx1 = 112.0f + t1.getLocalBounds().width + 12.0f;
    drawMiniChevron(target, cx1 + 4.0f, 63.0f, sf::Color(0, 225, 255));

    float cx2 = cx1 + 18.0f;
    sf::Text t2("RULES", ru.getArcadeFont(), 20);
    t2.setFillColor(sf::Color(0, 225, 255));
    t2.setStyle(sf::Text::Bold);
    t2.setPosition(cx2, 52.0f);
    target.draw(t2);

    float cx3 = cx2 + t2.getLocalBounds().width + 12.0f;
    drawMiniGear(target, cx3 + 6.0f, 63.0f, sf::Color(0, 225, 255));

    float cx4 = cx3 + 20.0f;
    sf::Text t3("ALGORITHM GUIDE", ru.getArcadeFont(), 20);
    t3.setFillColor(sf::Color(0, 225, 255));
    t3.setStyle(sf::Text::Bold);
    t3.setPosition(cx4, 52.0f);
    target.draw(t3);

    // Subtitle
    sf::Text modalSub("Realistic City Dynamics | 12 Core DAA Algorithms | Deterministic Multi-Criteria Racing", ru.getMainFont(), 12);
    modalSub.setFillColor(sf::Color(150, 175, 200));
    modalSub.setPosition(96.0f, 79.0f);
    target.draw(modalSub);

    // Close button
    sf::FloatRect closeBtn(1062.0f, 54.0f, 128.0f, 34.0f);
    sf::Vector2f mPos(static_cast<float>(mousePos_.x), static_cast<float>(mousePos_.y));
    drawCyberButton(target, closeBtn, "X  CLOSE", closeBtn.contains(mPos), false,
                    sf::Color(190, 42, 36), sf::Color(115, 22, 20), sf::Color(255, 75, 70),
                    sf::Color::White, ru.getMainFont(), 12, 5.0f);

    auto drawCardShell = [&](float x, float y, float w, float h, const std::string& iconKey, sf::Color accent) {
        sf::ConvexShape cShadow = createRoundedRect(x + 2.0f, y + 3.0f, w, h, 8.0f);
        cShadow.setFillColor(sf::Color(0, 0, 0, 130));
        target.draw(cShadow);

        sf::ConvexShape box = createRoundedRect(x, y, w, h, 8.0f);
        box.setFillColor(sf::Color(18, 25, 38, 245));
        box.setOutlineColor(sf::Color(44, 64, 94));
        box.setOutlineThickness(1.4f);
        target.draw(box);

        sf::RectangleShape rLip(sf::Vector2f(w - 16.0f, 1.2f));
        rLip.setPosition(x + 8.0f, y + 1.2f);
        rLip.setFillColor(sf::Color(255, 255, 255, 60));
        target.draw(rLip);

        sf::ConvexShape bar = createRoundedRect(x + 2.0f, y + 2.0f, w - 4.0f, 4.0f, 2.0f);
        bar.setFillColor(accent);
        target.draw(bar);

        // Circular Neon Icon Badge (Replaces old block rectangle with authentic icon!)
        sf::CircleShape iconMedallion(13.0f);
        iconMedallion.setOrigin(13.0f, 13.0f);
        iconMedallion.setPosition(x + 28.0f, y + 25.0f);
        iconMedallion.setFillColor(sf::Color(12, 18, 28));
        iconMedallion.setOutlineColor(accent);
        iconMedallion.setOutlineThickness(1.5f);
        target.draw(iconMedallion);

        const sf::Texture* cardIconTex = ru.getTexture(iconKey);
        if (cardIconTex) {
            sf::Sprite iconSp(*cardIconTex);
            float maxDim = 17.0f;
            float s = std::min(maxDim / cardIconTex->getSize().x, maxDim / cardIconTex->getSize().y);
            iconSp.setOrigin(cardIconTex->getSize().x * 0.5f, cardIconTex->getSize().y * 0.5f);
            iconSp.setScale(s, s);
            iconSp.setPosition(x + 28.0f, y + 25.0f);
            target.draw(iconSp);
        }
    };

    const float col1X = 92.0f;
    const float col2X = 650.0f;
    const float cardW = 538.0f;
    const float cardH = 172.0f;
    const float row1Y = 118.0f;
    const float row2Y = 304.0f;
    const float row3Y = 490.0f;

    // CARD 1: TRACK GRAPH // CHECKPOINTS // TRAFFIC RULES
    sf::Color acc1(0, 220, 255);
    drawCardShell(col1X, row1Y, cardW, cardH, "icon_flag", acc1);
    float h1X = col1X + 48.0f;
    float h1Y = row1Y + 16.0f;

    sf::Text c1_1("TRACK GRAPH", ru.getArcadeFont(), 15);
    c1_1.setStyle(sf::Text::Bold);
    c1_1.setFillColor(acc1);
    c1_1.setPosition(h1X, h1Y);
    target.draw(c1_1);

    float ic1_1 = h1X + c1_1.getLocalBounds().width + 8.0f;
    drawMiniGraph(target, ic1_1 + 6.0f, h1Y + 9.0f, acc1);

    float h1_2 = ic1_1 + 20.0f;
    sf::Text c1_2("CHECKPOINTS", ru.getArcadeFont(), 15);
    c1_2.setStyle(sf::Text::Bold);
    c1_2.setFillColor(acc1);
    c1_2.setPosition(h1_2, h1Y);
    target.draw(c1_2);

    float ic1_2 = h1_2 + c1_2.getLocalBounds().width + 8.0f;
    drawMiniFlag(target, ic1_2 + 6.0f, h1Y + 9.0f, acc1);

    float h1_3 = ic1_2 + 20.0f;
    sf::Text c1_3("TRAFFIC RULES", ru.getArcadeFont(), 15);
    c1_3.setStyle(sf::Text::Bold);
    c1_3.setFillColor(acc1);
    c1_3.setPosition(h1_3, h1Y);
    target.draw(c1_3);

    sf::Text b1(
        "- Each circuit is a graph G = (V, E) with flyover bridges & roundabouts.\n"
        "- Racers must clear checkpoints 1 -> 2 -> ... -> 10 in strict order,\n"
        "  then cross the checkered Start/Finish line to complete each lap.\n"
        "- Progressive Checkpoints: Active checkpoints shift to the color of the\n"
        "  most recent car that crossed and vanish once all 4 cars clear them.\n"
        "- Real Dynamics: One-way CCW roundabouts & No-U-Turn rules enforced.",
        ru.getMainFont(), 13);
    b1.setFillColor(sf::Color(210, 222, 238));
    b1.setLineSpacing(1.22f);
    b1.setPosition(col1X + 16.0f, row1Y + 46.0f);
    target.draw(b1);

    // CARD 2: MULTI-CRITERIA ROUTING PRESETS
    sf::Color acc2(255, 205, 50);
    drawCardShell(col2X, row1Y, cardW, cardH, "icon_speedometer", acc2);
    float h2X = col2X + 48.0f;
    float h2Y = row1Y + 16.0f;

    sf::Text c2_1("MULTI", ru.getArcadeFont(), 15);
    c2_1.setStyle(sf::Text::Bold);
    c2_1.setFillColor(acc2);
    c2_1.setPosition(h2X, h2Y);
    target.draw(c2_1);

    float ic2_1 = h2X + c2_1.getLocalBounds().width + 8.0f;
    drawMiniCompass(target, ic2_1 + 6.0f, h2Y + 9.0f, acc2);

    float h2_2 = ic2_1 + 20.0f;
    sf::Text c2_2("CRITERIA ROUTING PRESETS", ru.getArcadeFont(), 15);
    c2_2.setStyle(sf::Text::Bold);
    c2_2.setFillColor(acc2);
    c2_2.setPosition(h2_2, h2Y);
    target.draw(c2_2);

    sf::Text formula("cost(e) = w_d*D + w_t*T + w_f*F + w_r*R + w_o*O", ru.getMonoFont(), 12);
    formula.setFillColor(sf::Color(255, 225, 95));
    formula.setStyle(sf::Text::Bold);
    formula.setPosition(col2X + 16.0f, row1Y + 46.0f);
    target.draw(formula);

    sf::Text b2(
        "[1] BALANCED : Equal trade-off across distance, time, fuel & risk.\n"
        "[2] SPEED    : Heavily weights travel time (w_t = 0.70) for top pace.\n"
        "[3] ECONOMY  : Minimizes fuel burn (w_f = 0.55) & targets pit stops.\n"
        "[4] SAFETY   : Avoids high difficulty roads, oil spills & hazards.\n"
        "Switch presets live during races via keys [1-4] or sidebar pills.",
        ru.getMainFont(), 13);
    b2.setFillColor(sf::Color(210, 222, 238));
    b2.setLineSpacing(1.22f);
    b2.setPosition(col2X + 16.0f, row1Y + 70.0f);
    target.draw(b2);

    // CARD 3: THE 4 ALGORITHMIC RACERS
    sf::Color acc3(255, 95, 95);
    drawCardShell(col1X, row2Y, cardW, cardH, "icon_double_car", acc3);
    float h3X = col1X + 48.0f;
    float h3Y = row2Y + 16.0f;

    sf::Text c3_1("THE 4 ALGORITHMIC RACERS", ru.getArcadeFont(), 15);
    c3_1.setStyle(sf::Text::Bold);
    c3_1.setFillColor(acc3);
    c3_1.setPosition(h3X, h3Y);
    target.draw(c3_1);

    float ic3_1 = h3X + c3_1.getLocalBounds().width + 10.0f;
    drawMiniChevron(target, ic3_1 + 4.0f, h3Y + 9.0f, acc3);

    struct RacerRowInfo { const char* name; const char* desc; const char* texKey; sf::Color col; };
    const RacerRowInfo rRows[4] = {
        {"P1: PLAYER (RED)",       "Interactive Dijkstra (Multi-Criteria Presets 1-4)", "car_red",    sf::Color(255, 85, 85)},
        {"APEX CRUISER (BLUE)",    "BFS Min-Edge Search (Prefers Outer Boulevards)",  "car_blue",   sf::Color(65, 175, 255)},
        {"SHORTCUT FOX (YELLOW)",  "A* Heuristic Search (Speed Preset + Shortcuts)",  "car_yellow", sf::Color(255, 215, 50)},
        {"ECO OPTIMIZER (GREEN)",  "Dijkstra + Refueling DP (Economy + Pit Planner)", "car_green",  sf::Color(55, 235, 130)}
    };

    for (int i = 0; i < 4; ++i) {
        float ry = row2Y + 46.0f + i * 29.0f;

        // Circular neon racer medallion (NO solid block rectangle!)
        sf::CircleShape racerBadge(9.5f);
        racerBadge.setOrigin(9.5f, 9.5f);
        racerBadge.setPosition(col1X + 28.0f, ry + 10.0f);
        racerBadge.setFillColor(sf::Color(10, 16, 26, 230));
        racerBadge.setOutlineColor(rRows[i].col);
        racerBadge.setOutlineThickness(1.4f);
        target.draw(racerBadge);

        // Authentic top-down racing car sprite rotated horizontally (facing right)
        const sf::Texture* carTex = ru.getTexture(rRows[i].texKey);
        if (carTex) {
            sf::Sprite carSp(*carTex);
            carSp.setOrigin(carTex->getSize().x * 0.5f, carTex->getSize().y * 0.5f);
            carSp.setRotation(90.0f);
            float s = 14.0f / static_cast<float>(carTex->getSize().x);
            carSp.setScale(s, s);
            carSp.setPosition(col1X + 28.0f, ry + 10.0f);
            target.draw(carSp);
        }

        sf::Text rn(rRows[i].name, ru.getMonoFont(), 11);
        rn.setStyle(sf::Text::Bold);
        rn.setFillColor(rRows[i].col);
        rn.setPosition(col1X + 48.0f, ry + 2.0f);
        target.draw(rn);

        sf::Text rd(rRows[i].desc, ru.getMainFont(), 12);
        rd.setFillColor(sf::Color(205, 218, 235));
        rd.setPosition(col1X + 214.0f, ry + 1.0f);
        target.draw(rd);
    }

    // CARD 4: FUEL // NITRO // PIT REFUELING
    sf::Color acc4(0, 235, 140);
    drawCardShell(col2X, row2Y, cardW, cardH, "pickup_fuel", acc4);
    float h4X = col2X + 48.0f;
    float h4Y = row2Y + 16.0f;

    sf::Text c4_1("FUEL", ru.getArcadeFont(), 15);
    c4_1.setStyle(sf::Text::Bold);
    c4_1.setFillColor(acc4);
    c4_1.setPosition(h4X, h4Y);
    target.draw(c4_1);

    float ic4_1 = h4X + c4_1.getLocalBounds().width + 8.0f;
    drawMiniFuel(target, ic4_1 + 5.0f, h4Y + 9.0f, acc4);

    float h4_2 = ic4_1 + 18.0f;
    sf::Text c4_2("NITRO", ru.getArcadeFont(), 15);
    c4_2.setStyle(sf::Text::Bold);
    c4_2.setFillColor(acc4);
    c4_2.setPosition(h4_2, h4Y);
    target.draw(c4_2);

    float ic4_2 = h4_2 + c4_2.getLocalBounds().width + 8.0f;
    drawMiniNitro(target, ic4_2 + 5.0f, h4Y + 9.0f, sf::Color(190, 120, 255));

    float h4_3 = ic4_2 + 18.0f;
    sf::Text c4_3("PIT REFUELING", ru.getArcadeFont(), 15);
    c4_3.setStyle(sf::Text::Bold);
    c4_3.setFillColor(acc4);
    c4_3.setPosition(h4_3, h4Y);
    target.draw(c4_3);

    sf::Text b4(
        "- Full Tank Capacity: 100 fuel units. Running out of fuel = DNF!\n"
        "- Decorated Emerald Pit Stations automatically refuel cars (+50u)\n"
        "  whenever passing through below 75% fuel capacity.\n"
        "- Nitro Boost [SPACE]: 1.5x speed burst for 4.0 seconds (uses 2x\n"
        "  fuel burn while active). Replenish charges at purple N2 vaults.\n"
        "- Difficulty multiplier: tougher roads burn 10%-40% extra fuel.",
        ru.getMainFont(), 13);
    b4.setFillColor(sf::Color(210, 222, 238));
    b4.setLineSpacing(1.22f);
    b4.setPosition(col2X + 16.0f, row2Y + 46.0f);
    target.draw(b4);

    // CARD 5: DYNAMIC RACE EVENTS // BINARY MIN-HEAP
    sf::Color acc5(255, 155, 45);
    drawCardShell(col1X, row3Y, cardW, cardH, "icon_gears", acc5);
    float h5X = col1X + 48.0f;
    float h5Y = row3Y + 16.0f;

    sf::Text c5_1("DYNAMIC RACE EVENTS", ru.getArcadeFont(), 15);
    c5_1.setStyle(sf::Text::Bold);
    c5_1.setFillColor(acc5);
    c5_1.setPosition(h5X, h5Y);
    target.draw(c5_1);

    float ic5_1 = h5X + c5_1.getLocalBounds().width + 8.0f;
    drawMiniHazard(target, ic5_1 + 6.0f, h5Y + 9.0f, acc5);

    float h5_2 = ic5_1 + 20.0f;
    sf::Text c5_2("BINARY MIN HEAP", ru.getArcadeFont(), 15);
    c5_2.setStyle(sf::Text::Bold);
    c5_2.setFillColor(acc5);
    c5_2.setPosition(h5_2, h5Y);
    target.draw(c5_2);

    sf::Text b5(
        "- All track hazards trigger deterministically from a BinaryMinHeap\n"
        "  ordered by (triggerTime, priority, insertionSequence):\n"
        "  1. Road Blockage  : Striped construction barricade closes road.\n"
        "  2. Shortcut Toggle: Opens/closes strategic infield shortcuts.\n"
        "  3. Oil Spill      : Caps speed to 65% & raises difficulty (+2).\n"
        "  4. Speed Cap / Station Toggle: Temporary speed & station states.",
        ru.getMainFont(), 13);
    b5.setFillColor(sf::Color(210, 222, 238));
    b5.setLineSpacing(1.22f);
    b5.setPosition(col1X + 16.0f, row3Y + 46.0f);
    target.draw(b5);

    // CARD 6: CONTROLS // CHAMPIONSHIP SCORING
    sf::Color acc6(190, 120, 255);
    drawCardShell(col2X, row3Y, cardW, cardH, "trophy_gold", acc6);
    float h6X = col2X + 48.0f;
    float h6Y = row3Y + 16.0f;

    sf::Text c6_1("CONTROLS", ru.getArcadeFont(), 15);
    c6_1.setStyle(sf::Text::Bold);
    c6_1.setFillColor(acc6);
    c6_1.setPosition(h6X, h6Y);
    target.draw(c6_1);

    float ic6_1 = h6X + c6_1.getLocalBounds().width + 8.0f;
    drawMiniTrophy(target, ic6_1 + 6.0f, h6Y + 9.0f, sf::Color(255, 215, 50));

    float h6_2 = ic6_1 + 20.0f;
    sf::Text c6_2("CHAMPIONSHIP SCORING", ru.getArcadeFont(), 15);
    c6_2.setStyle(sf::Text::Bold);
    c6_2.setFillColor(acc6);
    c6_2.setPosition(h6_2, h6Y);
    target.draw(c6_2);

    sf::Text b6(
        "CONTROLS:\n"
        "  [1-4] Switch Preset  |  [SPACE] Nitro  |  [P] Pause  |  [R] Restart\n"
        "  [ESC] Return to Menu |  Mouse Click: Sidebar Buttons & Map Targets\n\n"
        "F1 POINTS: 25 - 18 - 15 - 12 - 10 - 8 - 6 - 4 - 2 - 1\n"
        "TIE-BREAKER: Points(desc) > Wins > SumPos > FastestLap > RacerID",
        ru.getMonoFont(), 12);
    b6.setFillColor(sf::Color(215, 225, 240));
    b6.setLineSpacing(1.28f);
    b6.setPosition(col2X + 16.0f, row3Y + 48.0f);
    target.draw(b6);
}

void MainMenuScreen::drawArcadeButton(sf::RenderTarget& target, const MenuItem& item, float hAnim, bool isHighlighted) {
    auto& ru = RenderUtils::instance();

    // Smooth horizontal glide on hover: +14px to the right
    float curX = item.bounds.left + hAnim * 14.0f;
    float curY = item.bounds.top;
    float w = item.bounds.width;
    float h = item.bounds.height;
    float r = 5.0f; // Rounded corner radius

    // 1. Soft Ambient Drop Shadow with rounded corners
    sf::ConvexShape dropShadow = createRoundedRect(curX + 2.5f, curY + 3.5f, w, h, r);
    dropShadow.setFillColor(sf::Color(0, 0, 0, 120));
    target.draw(dropShadow);

    // 2. Animated Ambient Neon Glow behind the button when hovered
    if (hAnim > 0.01f) {
        float pulse = 0.5f + 0.5f * std::sin(animTimer_ * 6.0f);
        sf::ConvexShape glow = createRoundedRect(curX - 4.0f, curY - 4.0f, w + 8.0f, h + 8.0f, r + 3.0f);
        sf::Uint8 glowAlpha = static_cast<sf::Uint8>(hAnim * (40.0f + 30.0f * pulse));
        glow.setFillColor(sf::Color(255, 195, 30, glowAlpha));
        target.draw(glow);
    }

    auto lerp = [](sf::Color c1, sf::Color c2, float t) -> sf::Color {
        return sf::Color(
            static_cast<sf::Uint8>(c1.r + (c2.r - c1.r) * t),
            static_cast<sf::Uint8>(c1.g + (c2.g - c1.g) * t),
            static_cast<sf::Uint8>(c1.b + (c2.b - c1.b) * t),
            static_cast<sf::Uint8>(c1.a + (c2.a - c1.a) * t)
        );
    };

    // 3. Rounded Outer Arcade Bezel / Chassis Frame (Blended into button color, NO harsh black)
    sf::ConvexShape chassis = createRoundedRect(curX, curY, w, h, r);
    sf::Color chassisDefault(22, 56, 96);    // Saturated deep ocean blue that naturally blends into button
    sf::Color chassisHover(105, 62, 10);     // Warm glowing amber base on hover
    chassis.setFillColor(lerp(chassisDefault, chassisHover, hAnim));

    // Outer Neon Beveled Rounded Stroke
    sf::Color strokeDefault(74, 154, 214);  // Smooth marine cyan border
    sf::Color strokeHover(255, 218, 65);    // Radiant gold #facc15
    chassis.setOutlineThickness(1.8f);
    chassis.setOutlineColor(lerp(strokeDefault, strokeHover, hAnim));
    target.draw(chassis);

    // 4. Inner Dual-Tone Beveled Glass Face with Rounded Corners
    sf::ConvexShape innerPlate = createRoundedRect(curX + 2.0f, curY + 2.0f, w - 4.0f, h - 4.0f, r - 1.2f);
    sf::Color lowDef(44, 98, 156);          // Exact sampled #2c629c ocean base
    sf::Color lowHov(55, 116, 175);
    innerPlate.setFillColor(lerp(lowDef, lowHov, hAnim));
    target.draw(innerPlate);

    // Upper Specular Half (Top 46%) with rounded top corners
    float upperH = std::floor((h - 4.0f) * 0.46f);
    sf::ConvexShape upperPlate;
    upperPlate.setPointCount(10);
    const float pi = 3.14159265f;
    int uPt = 0;
    float ir = r - 1.2f;
    float ix0 = curX + 2.0f;
    float iy0 = curY + 2.0f;
    float iw0 = w - 4.0f;

    // Top-Right arc (angles -pi/2 to 0)
    for (int i = 0; i < 4; ++i) {
        float a = -pi * 0.5f + (pi * 0.5f) * (static_cast<float>(i) / 3.0f);
        upperPlate.setPoint(uPt++, sf::Vector2f(ix0 + iw0 - ir + std::cos(a) * ir,
                                                iy0 + ir + std::sin(a) * ir));
    }
    // Right bottom of upper plate
    upperPlate.setPoint(uPt++, sf::Vector2f(ix0 + iw0, iy0 + upperH));
    // Left bottom of upper plate
    upperPlate.setPoint(uPt++, sf::Vector2f(ix0, iy0 + upperH));
    // Top-Left arc (angles pi to 3*pi/2)
    for (int i = 0; i < 4; ++i) {
        float a = pi + (pi * 0.5f) * (static_cast<float>(i) / 3.0f);
        upperPlate.setPoint(uPt++, sf::Vector2f(ix0 + ir + std::cos(a) * ir,
                                                iy0 + ir + std::sin(a) * ir));
    }
    sf::Color upDef(72, 154, 195);          // Exact sampled #489ac3 periwinkle cyan
    sf::Color upHov(96, 175, 218);
    upperPlate.setFillColor(lerp(upDef, upHov, hAnim));
    target.draw(upperPlate);

    // Top Specular Highlight Line (Glossy arcade reflection)
    sf::RectangleShape glossLine(sf::Vector2f(w - 18.0f, 1.5f));
    glossLine.setPosition(curX + 9.0f, curY + 3.5f);
    sf::Color glossDef(140, 215, 245, 205); // Light cyan shine
    sf::Color glossHov(255, 245, 180, 230); // Pure gold shine
    glossLine.setFillColor(lerp(glossDef, glossHov, hAnim));
    target.draw(glossLine);

    // Bevel Split Groove Line between upper and lower plates
    sf::RectangleShape splitLine(sf::Vector2f(w - 6.0f, 1.0f));
    splitLine.setPosition(curX + 3.0f, curY + 2.0f + upperH);
    sf::Color splitDef(22, 58, 96, 180);
    sf::Color splitHov(32, 75, 125, 200);
    splitLine.setFillColor(lerp(splitDef, splitHov, hAnim));
    target.draw(splitLine);

    // 5. Crisp Action Icon drawn directly on the button face (NO dark container block!)
    const sf::Texture* iconTex = ru.getTexture(item.iconKey);
    if (iconTex) {
        float maxDim = 32.0f;
        float s = std::min(maxDim / iconTex->getSize().x, maxDim / iconTex->getSize().y);
        if (hAnim > 0.05f) s *= (1.0f + 0.08f * hAnim); // Smooth interactive scale pop
        float ix = curX + 16.0f;
        float iy = curY + (h - iconTex->getSize().y * s) * 0.5f;

        // Soft ambient shadow underneath icon
        sf::Sprite iconShadow(*iconTex);
        iconShadow.setScale(s, s);
        iconShadow.setPosition(ix + 1.5f, iy + 1.5f);
        iconShadow.setColor(sf::Color(0, 0, 0, 140));
        target.draw(iconShadow);

        // Vibrant crisp icon sprite
        sf::Sprite iconSp(*iconTex);
        iconSp.setScale(s, s);
        iconSp.setPosition(ix, iy);
        target.draw(iconSp);
    }

    // 6. Typography in Arcade Classic (ARCADECLASSIC.TTF)
    {
        sf::Text labelText;
        labelText.setFont(ru.getArcadeFont());
        labelText.setString(item.label);
        labelText.setCharacterSize(22);

        float tx = curX + 58.0f;
        float ty = curY + (h - 22.0f) * 0.5f - 4.0f;

        // Crisp 3D Arcade Text Drop Shadows
        labelText.setPosition(tx + 2.5f, ty + 2.5f);
        labelText.setFillColor(sf::Color(0, 0, 0, 240));
        target.draw(labelText);

        labelText.setPosition(tx + 1.2f, ty + 1.2f);
        sf::Color txtShadowDef(6, 22, 45, 210);
        sf::Color txtShadowHov(85, 35, 4, 220);
        labelText.setFillColor(lerp(txtShadowDef, txtShadowHov, hAnim));
        target.draw(labelText);

        sf::Color txtDef(245, 250, 255);       // Arctic White
        sf::Color txtHov(255, 235, 95);        // Radiant Sun Gold
        labelText.setPosition(tx, ty);
        labelText.setFillColor(lerp(txtDef, txtHov, hAnim));
        target.draw(labelText);
    }

    // 7. Animated Retro Arcade Pointer Chevron triangle on the right when hovered (Procedural, NO text blocks!)
    if (hAnim > 0.05f) {
        float arrowOffset = std::sin(animTimer_ * 8.0f) * 3.5f;
        float ax = curX + w - 24.0f + arrowOffset;
        float ay = curY + h * 0.5f;

        // Drop shadow for pointer
        sf::ConvexShape arrowShadow(3);
        arrowShadow.setPoint(0, sf::Vector2f(ax - 3.0f, ay - 6.0f + 1.5f));
        arrowShadow.setPoint(1, sf::Vector2f(ax + 6.0f, ay + 1.5f));
        arrowShadow.setPoint(2, sf::Vector2f(ax - 3.0f, ay + 6.0f + 1.5f));
        arrowShadow.setFillColor(sf::Color(0, 0, 0, static_cast<sf::Uint8>(hAnim * 200.0f)));
        target.draw(arrowShadow);

        // Gold pointer triangle
        sf::ConvexShape arrow(3);
        arrow.setPoint(0, sf::Vector2f(ax - 3.0f, ay - 6.0f));
        arrow.setPoint(1, sf::Vector2f(ax + 6.0f, ay));
        arrow.setPoint(2, sf::Vector2f(ax - 3.0f, ay + 6.0f));
        arrow.setFillColor(sf::Color(255, 235, 95, static_cast<sf::Uint8>(hAnim * 255.0f)));
        target.draw(arrow);
    }
}

} // namespace src

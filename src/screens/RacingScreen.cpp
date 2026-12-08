#include "screens/RacingScreen.hpp"
#include "screens/RenderUtils.hpp"
#include "screens/AudioManager.hpp"
#include <iostream>
#include <sstream>
#include <iomanip>
#include <algorithm>
#include <cctype>
#include <cmath>

namespace src {

namespace {
    // Sidebar layout button hitboxes (Left Sidebar: X = 0..400, Y = 0..720)
    const sf::FloatRect kPresetBalRect(22.0f, 212.0f, 84.0f, 26.0f);
    const sf::FloatRect kPresetSpdRect(112.0f, 212.0f, 84.0f, 26.0f);
    const sf::FloatRect kPresetEcoRect(202.0f, 212.0f, 84.0f, 26.0f);
    const sf::FloatRect kPresetSafRect(292.0f, 212.0f, 84.0f, 26.0f);

    const sf::FloatRect kMenuBtnRect(14.0f, 664.0f, 86.0f, 44.0f);
    const sf::FloatRect kPauseBtnRect(108.0f, 664.0f, 88.0f, 44.0f);
    const sf::FloatRect kRestartBtnRect(204.0f, 664.0f, 88.0f, 44.0f);
    const sf::FloatRect kNitroBtnRect(300.0f, 664.0f, 86.0f, 44.0f);

    // Post-race Win/Lose Overlay Action Buttons (Centered in Right Arena X: 520..1160)
    const sf::FloatRect kOverlayRematchBtnRect(520.0f, 568.0f, 188.0f, 50.0f);
    const sf::FloatRect kStandingsBtnRect(724.0f, 568.0f, 232.0f, 50.0f);
    const sf::FloatRect kOverlayMenuBtnRect(972.0f, 568.0f, 188.0f, 50.0f);

    std::string algoTagForRacerId(int id) {
        switch (id) {
            case 1: return "DIJKSTRA (MULTI-CRITERIA)";
            case 2: return "BFS (MIN TURNS)";
            case 3: return "A* (SPEED HEURISTIC)";
            case 4: return "DIJKSTRA + REFUEL DP";
            default: return "AUTONOMOUS AI";
        }
    }

    std::string spriteForRacerId(int id) {
        switch (id) {
            case 1: return "car_red";
            case 2: return "car_blue";
            case 3: return "car_yellow";
            case 4: return "car_green";
            default: return "car_cyan";
        }
    }

    std::string findRacerSprite(const RaceEngine& eng, int id) {
        for (const auto& r : eng.getRacers()) {
            if (r.id == id && !r.carSprite.empty()) return r.carSprite;
        }
        return spriteForRacerId(id);
    }

    std::string shortRacerName(const std::string& fullName) {
        auto pos = fullName.find(" (");
        return (pos != std::string::npos) ? fullName.substr(0, pos) : fullName;
    }

    sf::Color colorForRacerId(int id) {
        switch (id) {
            case 1: return sf::Color(255, 85, 85);
            case 2: return sf::Color(0, 220, 255);
            case 3: return sf::Color(255, 210, 40);
            case 4: return sf::Color(45, 245, 125);
            default: return sf::Color(160, 185, 220);
        }
    }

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

    // Helper: Draw 3D arcade/cyber rounded button with bevel, glow, shadow, and vector icon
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
                         float radius = 5.0f,
                         const std::string& iconType = "") {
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

        // 5. Button Text & Vector Icon
        sf::Text txt;
        txt.setFont(font);
        txt.setString(label);
        txt.setCharacterSize(charSize);
        txt.setStyle(sf::Text::Bold);
        sf::FloatRect tb = txt.getLocalBounds();

        if (!iconType.empty()) {
            float iconSize = static_cast<float>(charSize) * 0.95f;
            float totalW = iconSize + (label.empty() ? 0.0f : (5.0f + tb.width));
            float startX = x + (w - totalW) * 0.5f;
            float iconX = startX + iconSize * 0.5f;
            float iconY = y + h * 0.5f;
            RenderUtils::drawVectorIcon(target, iconType, iconX, iconY, iconSize, textCol);

            if (!label.empty()) {
                float tx = startX + iconSize + 5.0f;
                float ty = y + (h - tb.height) * 0.5f - tb.top - 1.0f;
                txt.setPosition(tx + 1.2f, ty + 1.2f);
                txt.setFillColor(sf::Color(0, 0, 0, 220));
                target.draw(txt);

                txt.setPosition(tx, ty);
                txt.setFillColor(textCol);
                target.draw(txt);
            }
        } else {
            float tx = x + (w - tb.width) * 0.5f - tb.left;
            float ty = y + (h - tb.height) * 0.5f - tb.top - 1.0f;

            txt.setPosition(tx + 1.2f, ty + 1.2f);
            txt.setFillColor(sf::Color(0, 0, 0, 220));
            target.draw(txt);

            txt.setPosition(tx, ty);
            txt.setFillColor(textCol);
            target.draw(txt);
        }
    }

    // Helper: Draw Mini Wifi Signal Icon (3 curved broadcast arcs)
    void drawWifiSignal(sf::RenderTarget& target, float cx, float cy, sf::Color col) {
        // Base dot
        sf::CircleShape dot(1.8f);
        dot.setOrigin(1.8f, 1.8f);
        dot.setPosition(cx, cy + 5.0f);
        dot.setFillColor(col);
        target.draw(dot);

        // Arc 1 (inner)
        for (int i = -3; i <= 3; ++i) {
            float ang = -3.14159f * 0.5f + (i * 0.22f);
            sf::CircleShape p(1.1f);
            p.setOrigin(1.1f, 1.1f);
            p.setPosition(cx + std::cos(ang) * 5.5f, cy + 5.0f + std::sin(ang) * 5.5f);
            p.setFillColor(col);
            target.draw(p);
        }

        // Arc 2 (outer)
        for (int i = -4; i <= 4; ++i) {
            float ang = -3.14159f * 0.5f + (i * 0.22f);
            sf::CircleShape p(1.1f);
            p.setOrigin(1.1f, 1.1f);
            p.setPosition(cx + std::cos(ang) * 9.5f, cy + 5.0f + std::sin(ang) * 9.5f);
            p.setFillColor(col);
            target.draw(p);
        }
    }

    // Helper: Draw Mini Gas Pump Dispenser Icon
    void drawGasPumpIcon(sf::RenderTarget& target, float x, float y, sf::Color col) {
        // Pump body
        sf::RectangleShape body(sf::Vector2f(9.0f, 12.0f));
        body.setPosition(x, y + 2.0f);
        body.setFillColor(col);
        target.draw(body);

        // Screen
        sf::RectangleShape screen(sf::Vector2f(5.0f, 4.0f));
        screen.setPosition(x + 2.0f, y + 4.0f);
        screen.setFillColor(sf::Color(14, 24, 34));
        target.draw(screen);

        // Base plate
        sf::RectangleShape basePlate(sf::Vector2f(11.0f, 2.0f));
        basePlate.setPosition(x - 1.0f, y + 14.0f);
        basePlate.setFillColor(col);
        target.draw(basePlate);

        // Hose line & nozzle on right
        sf::Vertex hose[] = {
            sf::Vertex(sf::Vector2f(x + 9.0f, y + 4.0f), col),
            sf::Vertex(sf::Vector2f(x + 12.0f, y + 7.0f), col),
            sf::Vertex(sf::Vector2f(x + 12.0f, y + 11.0f), col),
            sf::Vertex(sf::Vector2f(x + 10.0f, y + 12.0f), col)
        };
        target.draw(hose, 4, sf::LineStrip);
    }

    // Helper: Draw sleek titanium chassis corner rivet
    void drawChassisRivet(sf::RenderTarget& target, float cx, float cy) {
        sf::CircleShape rim(3.5f);
        rim.setOrigin(3.5f, 3.5f);
        rim.setPosition(cx, cy);
        rim.setFillColor(sf::Color(20, 28, 40));
        rim.setOutlineColor(sf::Color(75, 105, 140));
        rim.setOutlineThickness(1.0f);
        target.draw(rim);

        sf::CircleShape dot(1.8f);
        dot.setOrigin(1.8f, 1.8f);
        dot.setPosition(cx - 0.5f, cy - 0.5f);
        dot.setFillColor(sf::Color(165, 195, 230));
        target.draw(dot);
    }
}

RacingScreen::RacingScreen() {
    setupRace(0, false, 3);
}

void RacingScreen::setupRace(int trackIndex, bool isChampionship, int lapCount) {
    currentTrackIndex_ = trackIndex;
    isChampionship_ = isChampionship;
    ++raceSerial_;
    lapCount_ = lapCount;
    isPaused_ = false;
    currentPreset_ = RoutingPreset::Balanced;
    overlayAnim_ = 0.0f;
    overlayClock_ = 0.0;

    std::string trackFile = (trackIndex == 0) ? "config/circuits/track1_monza.json" :
                            (trackIndex == 1) ? "config/circuits/track2_canyon.json" :
                                                "config/circuits/track3_city.json";
    std::string eventFile = (trackIndex == 0) ? "config/events/events_track1.json" :
                            (trackIndex == 1) ? "config/events/events_track2.json" :
                                                "config/events/events_track3.json";

    CircuitInfo circuit;
    CircuitLoader::loadCircuit(trackFile, eventFile, circuit);

    CostNormalization norm;
    PresetWeights wB, wSp, wE, wSf;
    CircuitLoader::loadGameRules("config/game_rules.json", norm, wB, wSp, wE, wSf);

    engine_.setAllPresetWeights(wB, wSp, wE, wSf);
    engine_.initializeRace(circuit, lapCount, currentPreset_, wB, norm);
}

void RacingScreen::handleEvent(const sf::Event& event) {
    if (event.type == sf::Event::MouseMoved) {
        mousePos_ = sf::Vector2i(event.mouseMove.x, event.mouseMove.y);
    } else if (event.type == sf::Event::KeyPressed) {
        if (event.key.code == sf::Keyboard::Space) {
            engine_.activatePlayerNitro();
        } else if (event.key.code == sf::Keyboard::Num1) {
            currentPreset_ = RoutingPreset::Balanced;
            engine_.setPlayerDesiredPreset(currentPreset_);
            engine_.addNotification("Preset switched: BALANCED", "event");
        } else if (event.key.code == sf::Keyboard::Num2) {
            currentPreset_ = RoutingPreset::Speed;
            engine_.setPlayerDesiredPreset(currentPreset_);
            engine_.addNotification("Preset switched: SPEED", "event");
        } else if (event.key.code == sf::Keyboard::Num3) {
            currentPreset_ = RoutingPreset::Economy;
            engine_.setPlayerDesiredPreset(currentPreset_);
            engine_.addNotification("Preset switched: ECONOMY", "event");
        } else if (event.key.code == sf::Keyboard::Num4) {
            currentPreset_ = RoutingPreset::Safety;
            engine_.setPlayerDesiredPreset(currentPreset_);
            engine_.addNotification("Preset switched: SAFETY", "event");
        } else if (event.key.code == sf::Keyboard::P) {
            isPaused_ = !isPaused_;
        } else if (event.key.code == sf::Keyboard::R) {
            setupRace(currentTrackIndex_, isChampionship_, lapCount_);
        } else if (event.key.code == sf::Keyboard::Escape) {
            nextScreen_ = ScreenType::MainMenu;
        } else if (event.key.code == sf::Keyboard::Enter && engine_.isRaceOver()) {
            AudioManager::instance().playClick();
            nextScreen_ = ScreenType::Championship;
        }
    } else if (event.type == sf::Event::MouseButtonPressed && event.mouseButton.button == sf::Mouse::Left) {
        sf::Vector2f mPos(static_cast<float>(event.mouseButton.x), static_cast<float>(event.mouseButton.y));

        // Post-race Win/Lose Overlay action buttons take priority when race finished
        if (engine_.isRaceOver()) {
            if (kOverlayRematchBtnRect.contains(mPos)) {
                AudioManager::instance().playClick();
                setupRace(currentTrackIndex_, isChampionship_, lapCount_);
                return;
            }
            if (kStandingsBtnRect.contains(mPos)) {
                AudioManager::instance().playClick();
                nextScreen_ = ScreenType::Championship;
                return;
            }
            if (kOverlayMenuBtnRect.contains(mPos)) {
                AudioManager::instance().playClick();
                nextScreen_ = ScreenType::MainMenu;
                return;
            }
        }

        // Sidebar preset pills
        if (kPresetBalRect.contains(mPos)) {
            AudioManager::instance().playClick();
            currentPreset_ = RoutingPreset::Balanced;
            engine_.setPlayerDesiredPreset(currentPreset_);
            engine_.addNotification("Preset switched: BALANCED", "event");
            return;
        }
        if (kPresetSpdRect.contains(mPos)) {
            AudioManager::instance().playClick();
            currentPreset_ = RoutingPreset::Speed;
            engine_.setPlayerDesiredPreset(currentPreset_);
            engine_.addNotification("Preset switched: SPEED", "event");
            return;
        }
        if (kPresetEcoRect.contains(mPos)) {
            AudioManager::instance().playClick();
            currentPreset_ = RoutingPreset::Economy;
            engine_.setPlayerDesiredPreset(currentPreset_);
            engine_.addNotification("Preset switched: ECONOMY", "event");
            return;
        }
        if (kPresetSafRect.contains(mPos)) {
            AudioManager::instance().playClick();
            currentPreset_ = RoutingPreset::Safety;
            engine_.setPlayerDesiredPreset(currentPreset_);
            engine_.addNotification("Preset switched: SAFETY", "event");
            return;
        }

        // Sidebar footer action buttons
        if (kMenuBtnRect.contains(mPos)) {
            AudioManager::instance().playClick();
            nextScreen_ = ScreenType::MainMenu;
            return;
        }
        if (kPauseBtnRect.contains(mPos)) {
            AudioManager::instance().playClick();
            isPaused_ = !isPaused_;
            return;
        }
        if (kRestartBtnRect.contains(mPos)) {
            AudioManager::instance().playClick();
            setupRace(currentTrackIndex_, isChampionship_, lapCount_);
            return;
        }
        if (kNitroBtnRect.contains(mPos)) {
            AudioManager::instance().playClick();
            engine_.activatePlayerNitro();
            return;
        }
    }
}

void RacingScreen::update(double dt) {
    if (!isPaused_) {
        double clampedDt = std::min(dt, 0.05);
        engine_.update(clampedDt);
    }
    if (engine_.isRaceOver()) {
        overlayClock_ += dt;
        if (overlayAnim_ < 1.0f) {
            overlayAnim_ = std::min(1.0f, overlayAnim_ + static_cast<float>(dt / 0.35));
        }
    }
}

void RacingScreen::render(sf::RenderTarget& target) {
    auto& ru = RenderUtils::instance();
    const auto& graph = engine_.getGraph();
    const sf::View defaultView = target.getDefaultView();
    const float winW = 1280.0f;
    const float winH = 720.0f;
    const float sidebarW = 400.0f;
    const float arenaW = winW - sidebarW; // 880.0f
    const float arenaAspect = arenaW / winH;
    const float animTime = static_cast<float>(engine_.getCurrentTime());
    sf::Vector2f mPos(static_cast<float>(mousePos_.x), static_cast<float>(mousePos_.y));
    const Racer* player = engine_.getPlayer();

    // =========================================================================
    // 1. GLOBAL BACKGROUND: CLEAN PIXEL-ART CITY SKYLINE (game_bg.png)
    // =========================================================================
    target.setView(defaultView);
    target.clear(sf::Color(14, 20, 30));

    const sf::Texture* bgTex = ru.getTexture("game_bg");
    if (bgTex) {
        sf::Sprite bgSp(*bgTex);
        bgSp.setPosition(0.0f, 0.0f);
        target.draw(bgSp);
    }

    // Soft atmospheric backdrop on right arena to elevate track focus
    sf::RectangleShape arenaBackdrop(sf::Vector2f(arenaW, winH));
    arenaBackdrop.setPosition(sidebarW, 0.0f);
    arenaBackdrop.setFillColor(sf::Color(10, 16, 26, 60));
    target.draw(arenaBackdrop);

    // Map rectangle framing the racing simulation ground
    const float mapX = 482.0f;
    const float mapY = 12.0f;
    const float mapW = 716.0f;
    const float mapH = 696.0f;
    const float mapRadius = 24.0f;

    // =========================================================================
    // 2. ZONE 1: RACING SIMULATION GROUND (Rendered inside Viewport)
    // =========================================================================
    sf::View mapView;
    const float worldViewH = 656.0f;
    mapView.setCenter(640.35f, 380.0f);
    mapView.setSize(worldViewH * arenaAspect, worldViewH);
    mapView.setViewport(sf::FloatRect(sidebarW / winW, 0.0f, arenaW / winW, 1.0f));
    target.setView(mapView);

    // 0. Draw City Track Background Map
    ru.drawTrackBackground(target);

    // 1. Draw all active racing roads & roadblocks
    for (const auto& edge : graph.getAllEdges()) {
        if (edge.id == 54) continue;
        const Vertex* v1 = graph.getVertex(edge.from);
        const Vertex* v2 = graph.getVertex(edge.to);
        if (v1 && v2) {
            bool hasOil = false;
            bool hasSpeedCap = false;
            for (const auto& eff : graph.getActiveEffects()) {
                if (eff.isEdgeTarget && eff.targetId == edge.id) {
                    if (eff.type == EventType::OilSpill) hasOil = true;
                    if (eff.type == EventType::SpeedRestriction) hasSpeedCap = true;
                }
            }
            if (!(edge.isShortcut && edge.status == EdgeStatus::Blocked)) {
                ru.drawRoadEdge(target, v1->x, v1->y, v2->x, v2->y, edge, false, sf::Color::Cyan, hasOil, hasSpeedCap);
            }

            if (!edge.isShortcut && edge.status == EdgeStatus::Blocked) {
                ru.drawPermanentRoadBlockage(target, v1->x, v1->y, v2->x, v2->y, animTime);
            }
        }
    }

    auto isOverpassEdge = [](int edgeId) -> bool {
        return edgeId == 16 || edgeId == 17 || edgeId == 18 || edgeId == 19 || // West Flyover Deck (horizontal)
               edgeId == 32 || edgeId == 33 ||                                 // Southeast Flyover Deck (vertical)
               edgeId == 50 || edgeId == 51;                                   // North Flyover Deck (horizontal, edges 50 & 51 only; edge 55 is vertical underpass)
    };

    auto drawSingleRacer = [&](const Racer& racer) {
        if (racer.finished || racer.isDNF) return;

        const Edge* currE = graph.getEdge(racer.currentEdgeId);
        if (currE) {
            const Vertex* v1 = graph.getVertex(currE->from);
            const Vertex* v2 = graph.getVertex(currE->to);
            if (v1 && v2) {
                if (currE->to == racer.nextTargetVertex) {
                    ru.drawCar(target, racer, v1->x, v1->y, v2->x, v2->y, racer.edgeProgress, currE->id, graph);
                } else {
                    ru.drawCar(target, racer, v2->x, v2->y, v1->x, v1->y, racer.edgeProgress, currE->id, graph);
                }
            }
        } else {
            const Vertex* v = graph.getVertex(racer.currentVertex);
            if (v) {
                ru.drawCar(target, racer, v->x, v->y, v->x, v->y, 0.0, -1, graph);
            }
        }
    };

    auto drawCheckpointOrNode = [&](const Vertex& v) {
        if (v.type == VertexType::DeadEnd) return;
        if (v.checkpointOrder > 0) {
            CheckpointVisualInfo cpInfo = engine_.getCheckpointVisualInfo(v.checkpointOrder);
            if (cpInfo.visible) {
                ru.drawDecoratedCheckpoint(target, v, cpInfo.isPrimaryNext,
                                           cpInfo.lastRacerId, cpInfo.clearedCount,
                                           cpInfo.totalActiveRacers, cpInfo.clearedByIds, animTime);
            }
        } else if (v.type == VertexType::Start || v.type == VertexType::Finish ||
                   v.type == VertexType::FuelStation || v.type == VertexType::NitroPickup) {
            ru.drawVertexNode(target, v, v.type == VertexType::Start, v.type == VertexType::Finish, false, animTime);
        }
    };

    // 2. Draw Ground-Level Checkpoints, Fuel Stations, Nitro Boosters, and Start/Finish Line
    // (CP7 on the elevated bridge deck is deferred to step 5 so bridge and ground racers layer correctly)
    for (const auto& v : graph.getAllVertices()) {
        if (v.checkpointOrder == 7) continue;
        drawCheckpointOrNode(v);
    }

    // 3. Draw Ground-Level Racers (Cars move cleanly OVER ground checkpoint flags!)
    for (const auto& racer : engine_.getRacers()) {
        if (!isOverpassEdge(racer.currentEdgeId)) {
            drawSingleRacer(racer);
        }
    }

    // 4. Draw Flyover Bridge Decks (drawn over ground roads and underpass cars)
    ru.drawFlyoverBridges(target);

    // 5. Draw Elevated Checkpoints (CP 7 on flyover bridge deck)
    for (const auto& v : graph.getAllVertices()) {
        if (v.checkpointOrder == 7) {
            drawCheckpointOrNode(v);
        }
    }

    // 6. Draw Elevated Flyover Racers (Elevated cars move cleanly OVER CP 7 flag!)
    for (const auto& racer : engine_.getRacers()) {
        if (isOverpassEdge(racer.currentEdgeId)) {
            drawSingleRacer(racer);
        }
    }

    // Reset view to default screen coordinates for HUD / sidebar rendering
    target.setView(defaultView);

    // Mask map corners with seamless background and draw sleek rounded perimeter (Zero extra outer border!)
    RenderUtils::drawRoundedMapBorderAndMask(target, mapX, mapY, mapW, mapH, mapRadius, bgTex, sf::Color(0, 185, 235, 140), 1.8f);

    // =========================================================================
    // 5. ZONE 2: HIGH-TECH CYBERNETIC LEFT SIDEBAR (X: 0..400)
    // =========================================================================
    // A. Clean Slate Navy Background
    sf::RectangleShape sidebarBg(sf::Vector2f(sidebarW, winH));
    sidebarBg.setPosition(0.0f, 0.0f);
    sidebarBg.setFillColor(sf::Color(14, 20, 32));
    target.draw(sidebarBg);

    // B. Clean High-Tech Double Divider Line on Right (No crude yellow tabs!)
    sf::RectangleShape divOuter(sf::Vector2f(3.0f, winH));
    divOuter.setPosition(sidebarW - 3.0f, 0.0f);
    divOuter.setFillColor(sf::Color(22, 34, 52));
    target.draw(divOuter);

    sf::RectangleShape divInner(sf::Vector2f(1.8f, winH));
    divInner.setPosition(sidebarW - 2.0f, 0.0f);
    divInner.setFillColor(sf::Color(0, 205, 250, 190));
    target.draw(divInner);

    // Generic Card Background Helper
    auto drawCard = [&](float x, float y, float w, float h, sf::Color outline = sf::Color(0, 160, 215, 175)) {
        sf::ConvexShape shadow = createRoundedRect(x + 2.0f, y + 3.0f, w, h, 6.0f);
        shadow.setFillColor(sf::Color(0, 0, 0, 130));
        target.draw(shadow);

        sf::ConvexShape card = createRoundedRect(x, y, w, h, 6.0f);
        card.setFillColor(sf::Color(16, 25, 38, 240));
        card.setOutlineColor(outline);
        card.setOutlineThickness(1.5f);
        target.draw(card);

        // Top 1px cyan highlight lip
        sf::RectangleShape lip(sf::Vector2f(w - 12.0f, 1.2f));
        lip.setPosition(x + 6.0f, y + 1.2f);
        lip.setFillColor(sf::Color(0, 220, 255, 80));
        target.draw(lip);
    };

    // -------------------------------------------------------------------------
    // CARD 1: RACE STATUS & PROGRESS (Y: 10..106)
    // -------------------------------------------------------------------------
    drawCard(14.0f, 10.0f, 372.0f, 96.0f, sf::Color(0, 185, 235, 180));

    sf::Text trackTitle;
    trackTitle.setFont(ru.getMainFont());
    std::string tName = engine_.getCircuitInfo().name;
    if (tName.size() > 22) tName = tName.substr(0, 21) + "...";
    trackTitle.setString(tName);
    trackTitle.setCharacterSize(14);
    trackTitle.setFillColor(sf::Color(0, 225, 255));
    trackTitle.setStyle(sf::Text::Bold);
    trackTitle.setPosition(24.0f, 17.0f);
    target.draw(trackTitle);

    // Status Beacon: Clean vector icon + live status indicator (no crude text bracket block)
    {
        sf::Color beaconCol = engine_.isRaceOver() ? sf::Color(255, 220, 40) :
                              isPaused_ ? sf::Color(255, 170, 40) : sf::Color(55, 245, 120);

        if (engine_.isRaceOver()) {
            RenderUtils::drawVectorIcon(target, "flag", 314.0f, 22.0f, 12.0f, beaconCol);
            sf::Text stateBadge;
            stateBadge.setFont(ru.getMainFont());
            stateBadge.setCharacterSize(11);
            stateBadge.setStyle(sf::Text::Bold);
            stateBadge.setString("FINISH");
            stateBadge.setFillColor(beaconCol);
            stateBadge.setPosition(324.0f, 16.0f);
            target.draw(stateBadge);
        } else if (isPaused_) {
            RenderUtils::drawVectorIcon(target, "pause", 314.0f, 22.0f, 10.0f, beaconCol);
            sf::Text stateBadge;
            stateBadge.setFont(ru.getMainFont());
            stateBadge.setCharacterSize(11);
            stateBadge.setStyle(sf::Text::Bold);
            stateBadge.setString("PAUSED");
            stateBadge.setFillColor(beaconCol);
            stateBadge.setPosition(324.0f, 16.0f);
            target.draw(stateBadge);
        } else {
            RenderUtils::drawVectorIcon(target, "antenna", 318.0f, 22.0f, 12.0f, sf::Color(0, 225, 255));
            float pulse = 0.5f + 0.5f * std::sin(animTime * 6.0f);
            sf::CircleShape liveDot(3.2f);
            liveDot.setOrigin(3.2f, 3.2f);
            liveDot.setPosition(332.0f, 22.0f);
            liveDot.setFillColor(sf::Color(255, 45, 60, static_cast<sf::Uint8>(180 + pulse * 75.0f)));
            target.draw(liveDot);

            sf::Text stateBadge;
            stateBadge.setFont(ru.getMainFont());
            stateBadge.setCharacterSize(11);
            stateBadge.setStyle(sf::Text::Bold);
            stateBadge.setString("LIVE");
            stateBadge.setFillColor(beaconCol);
            stateBadge.setPosition(340.0f, 16.0f);
            target.draw(stateBadge);
        }
    }

    // 3 Segmented Digital Metric Boxes
    auto drawMetricTile = [&](float x, const std::string& label, const std::string& val, sf::Color valColor, sf::Color borderCol) {
        sf::ConvexShape tile = createRoundedRect(x, 44.0f, 114.0f, 52.0f, 4.0f);
        tile.setFillColor(sf::Color(10, 15, 24));
        tile.setOutlineColor(borderCol);
        tile.setOutlineThickness(1.2f);
        target.draw(tile);

        sf::Text lTxt;
        lTxt.setFont(ru.getMainFont());
        lTxt.setString(label);
        lTxt.setCharacterSize(10);
        lTxt.setFillColor(sf::Color(140, 162, 188));
        lTxt.setStyle(sf::Text::Bold);
        lTxt.setPosition(x + 8.0f, 49.0f);
        target.draw(lTxt);

        sf::Text vTxt;
        vTxt.setFont(ru.getMonoFont());
        vTxt.setString(val);
        vTxt.setCharacterSize(16);
        vTxt.setFillColor(valColor);
        vTxt.setStyle(sf::Text::Bold);
        vTxt.setPosition(x + 8.0f, 69.0f);
        target.draw(vTxt);
    };

    int dispLap = player ? std::min(player->currentLap, lapCount_) : 1;
    int dispCP = player ? std::min(player->nextCheckpointOrder, 10) : 1;
    double elapsed = engine_.getCurrentTime();
    int mins = static_cast<int>(elapsed) / 60;
    double secs = elapsed - mins * 60;
    std::stringstream ssTime;
    ssTime << std::setfill('0') << std::setw(2) << mins << ":"
           << std::fixed << std::setprecision(1) << std::setw(4) << secs;

    drawMetricTile(22.0f,  "LAP",        std::to_string(dispLap) + " / " + std::to_string(lapCount_), sf::Color::White, sf::Color(35, 52, 75));
    drawMetricTile(142.0f, "CHECKPOINT", std::to_string(dispCP) + " / 10",                            sf::Color(0, 225, 255), sf::Color(0, 150, 200, 180));
    drawMetricTile(262.0f, "RACE TIME",  ssTime.str(),                                                sf::Color(255, 215, 65), sf::Color(110, 85, 25));

    // -------------------------------------------------------------------------
    // CARD 2: PLAYER TELEMETRY & ROUTING (Y: 114..246)
    // -------------------------------------------------------------------------
    drawCard(14.0f, 114.0f, 372.0f, 132.0f, sf::Color(0, 160, 215, 175));

    sf::Text telTitle;
    telTitle.setFont(ru.getMainFont());
    telTitle.setString("PLAYER TELEMETRY & ROUTING");
    telTitle.setCharacterSize(12);
    telTitle.setFillColor(sf::Color(0, 220, 255));
    telTitle.setStyle(sf::Text::Bold);
    telTitle.setPosition(24.0f, 121.0f);
    target.draw(telTitle);

    // Fuel Gauge: Green Segmented Bar + Gas Pump Icon
    float fuelPct = player ? static_cast<float>(std::max(0.0, player->fuel / player->maxFuel)) : 1.0f;
    sf::Text fuelLbl;
    fuelLbl.setFont(ru.getMainFont());
    fuelLbl.setString("FUEL");
    fuelLbl.setCharacterSize(11);
    fuelLbl.setFillColor(sf::Color(210, 228, 248));
    fuelLbl.setStyle(sf::Text::Bold);
    fuelLbl.setPosition(24.0f, 142.0f);
    target.draw(fuelLbl);

    // Fuel Track
    sf::ConvexShape fuelTrack = createRoundedRect(72.0f, 142.0f, 205.0f, 16.0f, 3.0f);
    fuelTrack.setFillColor(sf::Color(12, 18, 28));
    fuelTrack.setOutlineColor(sf::Color(45, 65, 90));
    fuelTrack.setOutlineThickness(1.2f);
    target.draw(fuelTrack);

    // Fuel Fill with Segment Ticks
    if (fuelPct > 0.01f) {
        float fW = std::max(6.0f, 201.0f * fuelPct);
        sf::ConvexShape fuelFill = createRoundedRect(74.0f, 144.0f, fW, 12.0f, 2.5f);
        sf::Color fuelCol = (fuelPct > 0.5f) ? sf::Color(35, 235, 135) :
                            (fuelPct > 0.25f) ? sf::Color(245, 185, 35) : sf::Color(240, 60, 60);
        fuelFill.setFillColor(fuelCol);
        target.draw(fuelFill);

        // Segment notches
        for (int i = 1; i < 8; ++i) {
            float sx = 74.0f + i * (201.0f / 8.0f);
            if (sx < 74.0f + fW - 2.0f) {
                sf::RectangleShape notch(sf::Vector2f(1.0f, 12.0f));
                notch.setPosition(sx, 144.0f);
                notch.setFillColor(sf::Color(10, 16, 24, 180));
                target.draw(notch);
            }
        }
    }

    // Gas Pump Icon
    drawGasPumpIcon(target, 286.0f, 142.0f, sf::Color(35, 235, 135));

    sf::Text fuelVal;
    fuelVal.setFont(ru.getMonoFont());
    fuelVal.setString(std::to_string(static_cast<int>(fuelPct * 100.0f)) + "%");
    fuelVal.setCharacterSize(12);
    fuelVal.setStyle(sf::Text::Bold);
    fuelVal.setFillColor(sf::Color(180, 245, 255));
    fuelVal.setPosition(336.0f, 142.0f);
    target.draw(fuelVal);

    // Nitro Plasma Beam
    sf::Text nitroLbl;
    nitroLbl.setFont(ru.getMainFont());
    nitroLbl.setString("NITRO");
    nitroLbl.setCharacterSize(11);
    nitroLbl.setFillColor(sf::Color(210, 228, 248));
    nitroLbl.setStyle(sf::Text::Bold);
    nitroLbl.setPosition(24.0f, 168.0f);
    target.draw(nitroLbl);

    sf::ConvexShape nitroTrack = createRoundedRect(72.0f, 168.0f, 205.0f, 17.0f, 3.0f);
    nitroTrack.setFillColor(sf::Color(12, 18, 28));
    nitroTrack.setOutlineColor(sf::Color(45, 65, 90));
    nitroTrack.setOutlineThickness(1.2f);
    target.draw(nitroTrack);

    int curNitro = player ? player->nitroCharges : 0;
    int maxNitro = player ? player->maxNitro : 3;
    float nitroRatio = static_cast<float>(curNitro) / std::max(1, maxNitro);

    if (nitroRatio > 0.05f) {
        float nW = 201.0f * nitroRatio;
        int steps = static_cast<int>(nW);
        for (int i = 0; i < steps; ++i) {
            float t = static_cast<float>(i) / 201.0f;
            sf::Uint8 r = static_cast<sf::Uint8>(std::min(255.0f, (t < 0.5f) ? (50.0f + 50.0f * (t * 2.0f)) : (100.0f + 155.0f * ((t - 0.5f) * 2.0f))));
            sf::Uint8 g = static_cast<sf::Uint8>(std::min(255.0f, (t < 0.6f) ? (140.0f + 115.0f * t) : (255.0f - 80.0f * (t - 0.6f))));
            sf::Uint8 b = static_cast<sf::Uint8>(std::min(255.0f, (t < 0.4f) ? 255.0f : (255.0f - 255.0f * ((t - 0.4f) / 0.6f))));

            sf::RectangleShape seg(sf::Vector2f(1.0f, 13.0f));
            seg.setPosition(74.0f + i, 170.0f);
            seg.setFillColor(sf::Color(r, g, b));
            target.draw(seg);
        }

        if (curNitro > 0) {
            float sparkX = 74.0f + nW;
            float sparkY = 176.0f + std::sin(animTime * 12.0f) * 2.5f;
            sf::CircleShape spark(2.5f);
            spark.setOrigin(2.5f, 2.5f);
            spark.setPosition(sparkX, sparkY);
            spark.setFillColor(sf::Color(255, 240, 90));
            target.draw(spark);
        }
    }

    // High-tech illuminated Boost Capsule
    bool isBoosting = player && player->nitroActive;
    sf::ConvexShape spacePill = createRoundedRect(286.0f, 167.0f, 86.0f, 19.0f, 4.0f);
    spacePill.setFillColor(isBoosting ? sf::Color(220, 80, 20) : sf::Color(16, 26, 42));
    spacePill.setOutlineColor(isBoosting ? sf::Color(255, 215, 60) : sf::Color(0, 185, 240));
    spacePill.setOutlineThickness(1.2f);
    target.draw(spacePill);

    // Vector lightning bolt icon + BOOST text
    RenderUtils::drawVectorIcon(target, "lightning", 298.0f, 176.5f, 10.0f, isBoosting ? sf::Color::White : sf::Color(0, 220, 255));

    sf::Text spaceTxt;
    spaceTxt.setFont(ru.getMonoFont());
    spaceTxt.setString(isBoosting ? "BOOST!" : "BOOST");
    spaceTxt.setCharacterSize(10);
    spaceTxt.setStyle(sf::Text::Bold);
    spaceTxt.setFillColor(isBoosting ? sf::Color::White : sf::Color(0, 220, 255));
    spaceTxt.setPosition(308.0f, 170.0f);
    target.draw(spaceTxt);

    // Dijkstra Preset Pills (1:BAL, 2:SPD, 3:ECO, 4:SAF)
    sf::Text prLbl;
    prLbl.setFont(ru.getMainFont());
    prLbl.setString("DIJKSTRA ROUTE PRESET (KEYS 1-4 OR CLICK)");
    prLbl.setCharacterSize(10);
    prLbl.setFillColor(sf::Color(140, 165, 195));
    prLbl.setPosition(24.0f, 194.0f);
    target.draw(prLbl);

    auto drawPresetBtn = [&](const sf::FloatRect& bounds, const std::string& name, bool isActive, bool isHov, const std::string& icon) {
        sf::Color topC = isActive ? sf::Color(245, 150, 20) : sf::Color(20, 32, 50);
        sf::Color botC = isActive ? sf::Color(185, 95, 10)  : sf::Color(12, 20, 32);
        sf::Color bdrC = isActive ? sf::Color(255, 215, 60) : sf::Color(0, 155, 215);
        sf::Color txtC = isActive ? sf::Color::White        : sf::Color(0, 220, 255);
        drawCyberButton(target, bounds, name, isHov, isActive, topC, botC, bdrC, txtC, ru.getMainFont(), 11, 4.0f, icon);
    };

    drawPresetBtn(kPresetBalRect, "1:BAL", currentPreset_ == RoutingPreset::Balanced, kPresetBalRect.contains(mPos), "scale");
    drawPresetBtn(kPresetSpdRect, "2:SPD", currentPreset_ == RoutingPreset::Speed,    kPresetSpdRect.contains(mPos), "speed");
    drawPresetBtn(kPresetEcoRect, "3:ECO", currentPreset_ == RoutingPreset::Economy,  kPresetEcoRect.contains(mPos), "leaf");
    drawPresetBtn(kPresetSafRect, "4:SAF", currentPreset_ == RoutingPreset::Safety,   kPresetSafRect.contains(mPos), "shield");

    // -------------------------------------------------------------------------
    // CARD 3: LIVE ALGORITHM STANDINGS (Y: 254..486)
    // -------------------------------------------------------------------------
    drawCard(14.0f, 254.0f, 372.0f, 232.0f, sf::Color(0, 160, 215, 175));

    sf::Text stTitle;
    stTitle.setFont(ru.getMainFont());
    stTitle.setString("LIVE ALGORITHM TELEMETRY");
    stTitle.setCharacterSize(12);
    stTitle.setFillColor(sf::Color(0, 220, 255));
    stTitle.setStyle(sf::Text::Bold);
    stTitle.setPosition(24.0f, 261.0f);
    target.draw(stTitle);

    float rowY = 280.0f;
    for (const auto& r : engine_.getRacers()) {
        std::string algoName = r.isHuman ? "Dijkstra (Multi-criteria)" :
                               (r.strategy == RacerStrategy::Opponent1_MainRoute) ? "BFS (Min Turns)" :
                               (r.strategy == RacerStrategy::Opponent2_Shortcut) ? "A* (Speed Heuristic)" :
                               "Dijkstra + Refuel DP";

        sf::Color cardGradTop = (r.id == 1) ? sf::Color(125, 26, 26, 230) :
                                (r.id == 2) ? sf::Color(14, 75, 115, 230) :
                                (r.id == 3) ? sf::Color(115, 85, 15, 230) : sf::Color(15, 95, 45, 230);
        sf::Color cardGradBot = (r.id == 1) ? sf::Color(65, 12, 12, 240) :
                                (r.id == 2) ? sf::Color(8, 38, 60, 240)   :
                                (r.id == 3) ? sf::Color(55, 40, 8, 240)   : sf::Color(8, 45, 22, 240);
        sf::Color cardBorder  = (r.id == 1) ? sf::Color(230, 50, 50, 180) :
                                (r.id == 2) ? sf::Color(0, 185, 235, 180) :
                                (r.id == 3) ? sf::Color(235, 180, 20, 180) : sf::Color(35, 210, 95, 180);
        sf::Color cardAccent  = (r.id == 1) ? sf::Color(255, 60, 60) :
                                (r.id == 2) ? sf::Color(0, 220, 255) :
                                (r.id == 3) ? sf::Color(255, 210, 30) : sf::Color(45, 245, 115);
        sf::Color nameCol     = (r.id == 1) ? sf::Color(255, 200, 200) :
                                (r.id == 2) ? sf::Color(0, 225, 255) :
                                (r.id == 3) ? sf::Color(255, 220, 70) : sf::Color(65, 250, 135);
        sf::Color subCol      = (r.id == 1) ? sf::Color(220, 160, 160) :
                                (r.id == 2) ? sf::Color(140, 195, 225) :
                                (r.id == 3) ? sf::Color(215, 190, 140) : sf::Color(150, 225, 180);

        // 1. Frosted Card Body
        sf::ConvexShape rCard = createRoundedRect(22.0f, rowY, 356.0f, 45.0f, 4.0f);
        rCard.setFillColor(cardGradBot);
        rCard.setOutlineColor(cardBorder);
        rCard.setOutlineThickness(1.2f);
        target.draw(rCard);

        // Top half gradient
        sf::ConvexShape rTopHalf = createRoundedRect(23.0f, rowY + 1.0f, 354.0f, 21.0f, 3.0f);
        rTopHalf.setFillColor(cardGradTop);
        target.draw(rTopHalf);

        // 2. Left Accent Bar
        sf::RectangleShape accBar(sf::Vector2f(4.0f, 45.0f));
        accBar.setPosition(22.0f, rowY);
        accBar.setFillColor(cardAccent);
        target.draw(accBar);

        // 3. Racer Name
        sf::Text rName;
        rName.setFont(ru.getMainFont());
        rName.setString(r.name);
        rName.setCharacterSize(12);
        rName.setFillColor(nameCol);
        rName.setStyle(sf::Text::Bold);
        rName.setPosition(32.0f, rowY + 4.0f);
        target.draw(rName);

        // 4. Subtitle Algorithm
        sf::Text rAlgo;
        rAlgo.setFont(ru.getMonoFont());
        rAlgo.setString(algoName);
        rAlgo.setCharacterSize(10);
        rAlgo.setFillColor(subCol);
        rAlgo.setPosition(32.0f, rowY + 23.0f);
        target.draw(rAlgo);

        // 5. Wifi Broadcast Signal Icon
        drawWifiSignal(target, 195.0f, rowY + 12.0f, sf::Color(0, 215, 255));

        // 6. Checkpoint Progress text
        std::stringstream ssProg;
        if (r.finished) ssProg << "FINISHED";
        else if (r.isDNF) ssProg << "DNF";
        else if (r.inPitStop) ssProg << "PIT " << std::fixed << std::setprecision(1) << r.pitStopDwellTimer << "s";
        else ssProg << "L" << std::min(r.currentLap, lapCount_) << " CP " << std::min(r.nextCheckpointOrder, 10) << "/10";

        sf::Text rProg;
        rProg.setFont(ru.getMonoFont());
        rProg.setString(ssProg.str());
        rProg.setCharacterSize(11);
        rProg.setStyle(sf::Text::Bold);
        rProg.setFillColor(r.finished ? sf::Color(55, 245, 120) : sf::Color::White);
        sf::FloatRect pb = rProg.getLocalBounds();
        rProg.setPosition(370.0f - pb.width, rowY + 4.0f);
        target.draw(rProg);

        // 7. Mini Green Fuel Bar + Percentage
        float rFuel = static_cast<float>(std::max(0.0, r.fuel / r.maxFuel));
        sf::RectangleShape mfBg(sf::Vector2f(56.0f, 6.0f));
        mfBg.setPosition(280.0f, rowY + 27.0f);
        mfBg.setFillColor(sf::Color(18, 24, 34));
        target.draw(mfBg);

        sf::RectangleShape mfFill(sf::Vector2f(56.0f * rFuel, 6.0f));
        mfFill.setPosition(280.0f, rowY + 27.0f);
        mfFill.setFillColor(rFuel > 0.35f ? sf::Color(45, 235, 125) : sf::Color(245, 145, 40));
        target.draw(mfFill);

        sf::Text mfTxt;
        mfTxt.setFont(ru.getMonoFont());
        mfTxt.setString(std::to_string(static_cast<int>(rFuel * 100.0f)) + "%");
        mfTxt.setCharacterSize(10);
        mfTxt.setFillColor(sf::Color(180, 235, 255));
        mfTxt.setPosition(342.0f, rowY + 23.0f);
        target.draw(mfTxt);

        rowY += 49.0f;
    }

    // -------------------------------------------------------------------------
    // CARD 4: RACE EVENTS LOG (Y: 494..654) - Clean, Uncluttered, No Fire Clipart!
    // -------------------------------------------------------------------------
    drawCard(14.0f, 494.0f, 372.0f, 160.0f, sf::Color(0, 160, 215, 175));

    sf::Text evTitle;
    evTitle.setFont(ru.getMainFont());
    evTitle.setString("RACE EVENTS LOG");
    evTitle.setCharacterSize(12);
    evTitle.setFillColor(sf::Color(0, 220, 255));
    evTitle.setStyle(sf::Text::Bold);
    evTitle.setPosition(24.0f, 501.0f);
    target.draw(evTitle);

    const auto& notes = engine_.getNotifications();
    int startIdx = std::max(0, static_cast<int>(notes.size()) - 6);
    for (size_t i = startIdx; i < notes.size(); ++i) {
        std::string msg = notes[i].message;
        if (msg.size() > 46) {
            msg = msg.substr(0, 43) + "...";
        }
        sf::Text nTxt;
        nTxt.setFont(ru.getMonoFont());
        nTxt.setString(msg);
        nTxt.setCharacterSize(11);
        if (notes[i].type == "finish") nTxt.setFillColor(sf::Color(55, 245, 120));
        else if (notes[i].type == "warning") nTxt.setFillColor(sf::Color(255, 85, 85));
        else if (notes[i].type == "event") nTxt.setFillColor(sf::Color(255, 215, 50));
        else if (notes[i].type == "lap") nTxt.setFillColor(sf::Color(0, 220, 255));
        else nTxt.setFillColor(sf::Color(200, 218, 238));

        nTxt.setPosition(24.0f, 524.0f + static_cast<float>(i - startIdx) * 20.0f);
        target.draw(nTxt);
    }

    // -------------------------------------------------------------------------
    // FOOTER ACTION CONTROLS (Y: 664..708)
    // -------------------------------------------------------------------------
    // 1. MENU (Electric Marine Blue with Left Arrow Icon)
    drawCyberButton(target, kMenuBtnRect, "MENU", kMenuBtnRect.contains(mPos), false,
                    sf::Color(24, 95, 160), sf::Color(12, 52, 95), sf::Color(0, 210, 255),
                    sf::Color::White, ru.getMainFont(), 13, 5.0f, "arrow_left");

    // 2. PAUSE [P] (Emerald Green with Pause / Play Icon)
    drawCyberButton(target, kPauseBtnRect, isPaused_ ? "RESUME" : "PAUSE", kPauseBtnRect.contains(mPos), isPaused_,
                    sf::Color(26, 130, 72), sf::Color(14, 78, 45), sf::Color(45, 240, 125),
                    sf::Color::White, ru.getMainFont(), 12, 5.0f, isPaused_ ? "play" : "pause");

    // 3. RESTART (Warm Amber / Bronze with Circular Refresh Icon)
    drawCyberButton(target, kRestartBtnRect, "RESTART", kRestartBtnRect.contains(mPos), false,
                    sf::Color(200, 110, 20), sf::Color(120, 65, 12), sf::Color(255, 210, 40),
                    sf::Color::White, ru.getMainFont(), 13, 5.0f, "restart");

    // 4. NITRO (Blazing Crimson with Supersonic Bolt Icon)
    drawCyberButton(target, kNitroBtnRect, "NITRO", kNitroBtnRect.contains(mPos), isBoosting,
                    sf::Color(225, 50, 30), sf::Color(140, 25, 25), sf::Color(255, 120, 30),
                    sf::Color::White, ru.getMainFont(), 13, 5.0f, "lightning");

    // -------------------------------------------------------------------------
    // POST-RACE WIN / LOSE OVERLAY (Centered inside Right Map Arena)
    // -------------------------------------------------------------------------
    if (engine_.isRaceOver()) {
        const auto& results = engine_.getResults();
        const int humanId = player ? player->id : 1;
        const RaceResult* playerRes = nullptr;
        const RaceResult* winRes = results.empty() ? nullptr : &results.front();
        for (const auto& res : results) {
            if (res.racerId == humanId) {
                playerRes = &res;
                break;
            }
        }

        const bool playerWon = (playerRes && !playerRes->isDNF && playerRes->finishPosition == 1);
        const float rawT = std::clamp(overlayAnim_, 0.0f, 1.0f);
        const float invT = 1.0f - rawT;
        const float ease = 1.0f - invT * invT * invT;
        const float slideY = (1.0f - ease) * 14.0f;
        const float pulse = 0.5f + 0.5f * std::sin(static_cast<float>(overlayClock_) * 4.2f);

        const sf::Color themeAccent   = playerWon ? sf::Color(255, 215, 55)  : sf::Color(255, 76, 92);
        const sf::Color themeSub      = playerWon ? sf::Color(0, 222, 255)   : sf::Color(145, 178, 218);
        const sf::Color themeHeroBg   = playerWon ? sf::Color(48, 38, 16, 248) : sf::Color(54, 18, 26, 248);

        // 1. Arena Dimming Veil (preserves live left telemetry sidebar)
        sf::RectangleShape arenaVeil(sf::Vector2f(arenaW, winH));
        arenaVeil.setPosition(sidebarW, 0.0f);
        arenaVeil.setFillColor(sf::Color(7, 11, 19, static_cast<sf::Uint8>(175.0f * (0.35f + 0.65f * ease))));
        target.draw(arenaVeil);

        const float ox = 500.0f;
        const float oy = 76.0f + slideY;
        const float ow = 680.0f;
        const float oh = 568.0f;

        // 2. Ambient Outer Glow & Chassis Drop Shadow
        sf::ConvexShape outerAura = createRoundedRect(ox - 6.0f, oy - 6.0f, ow + 12.0f, oh + 12.0f, 15.0f);
        outerAura.setFillColor(sf::Color(themeAccent.r, themeAccent.g, themeAccent.b,
                                         static_cast<sf::Uint8>(26 + 22 * pulse)));
        target.draw(outerAura);

        sf::ConvexShape cardShadow = createRoundedRect(ox + 4.0f, oy + 7.0f, ow, oh, 12.0f);
        cardShadow.setFillColor(sf::Color(0, 0, 0, 200));
        target.draw(cardShadow);

        // 3. Main Obsidian Chassis Panel
        sf::ConvexShape cardShell = createRoundedRect(ox, oy, ow, oh, 12.0f);
        cardShell.setFillColor(sf::Color(13, 19, 31, 252));
        cardShell.setOutlineColor(sf::Color(themeAccent.r, themeAccent.g, themeAccent.b, 225));
        cardShell.setOutlineThickness(2.2f);
        target.draw(cardShell);

        // Inner top specular edge
        sf::RectangleShape topSpec(sf::Vector2f(ow - 28.0f, 1.5f));
        topSpec.setPosition(ox + 14.0f, oy + 1.5f);
        topSpec.setFillColor(sf::Color(255, 255, 255, 95));
        target.draw(topSpec);

        // 4. Hero Victory / Defeat Header Banner (Y: oy .. oy + 128)
        sf::ConvexShape heroBg = createRoundedRect(ox + 2.0f, oy + 3.0f, ow - 4.0f, 125.0f, 10.0f);
        heroBg.setFillColor(themeHeroBg);
        target.draw(heroBg);

        // Checkered motorsport accent bar across hero header base
        const float checkY = oy + 124.0f;
        const int checkCols = 42;
        const float checkW = (ow - 8.0f) / static_cast<float>(checkCols);
        for (int c = 0; c < checkCols; ++c) {
            sf::RectangleShape sq(sf::Vector2f(checkW, 4.0f));
            sq.setPosition(ox + 4.0f + c * checkW, checkY);
            const bool lit = (c % 2 == 0);
            sq.setFillColor(lit ? sf::Color(themeAccent.r, themeAccent.g, themeAccent.b, 210)
                                : sf::Color(18, 25, 38, 225));
            target.draw(sq);
        }

        // Corner chassis rivets
        drawChassisRivet(target, ox + 12.0f,      oy + 12.0f);
        drawChassisRivet(target, ox + ow - 12.0f, oy + 12.0f);
        drawChassisRivet(target, ox + 12.0f,      oy + oh - 12.0f);
        drawChassisRivet(target, ox + ow - 12.0f, oy + oh - 12.0f);

        // Left Illuminated Crest Medallion
        const float crestX = ox + 66.0f;
        const float crestY = oy + 64.0f;

        sf::CircleShape haloOuter(46.0f);
        haloOuter.setOrigin(46.0f, 46.0f);
        haloOuter.setPosition(crestX, crestY);
        haloOuter.setFillColor(sf::Color(themeAccent.r, themeAccent.g, themeAccent.b,
                                         static_cast<sf::Uint8>(22 + 18 * pulse)));
        target.draw(haloOuter);

        sf::CircleShape crestRing(36.0f);
        crestRing.setOrigin(36.0f, 36.0f);
        crestRing.setPosition(crestX, crestY);
        crestRing.setFillColor(sf::Color(12, 18, 29, 245));
        crestRing.setOutlineColor(themeAccent);
        crestRing.setOutlineThickness(2.4f);
        target.draw(crestRing);

        if (playerWon) {
            const sf::Texture* trophyTex = ru.getTexture("trophy_gold");
            if (trophyTex) {
                sf::Sprite tsp(*trophyTex);
                const float ts = std::min(48.0f / static_cast<float>(trophyTex->getSize().x),
                                          48.0f / static_cast<float>(trophyTex->getSize().y));
                tsp.setOrigin(trophyTex->getSize().x * 0.5f, trophyTex->getSize().y * 0.5f);
                tsp.setScale(ts * (1.0f + 0.04f * pulse), ts * (1.0f + 0.04f * pulse));
                tsp.setPosition(crestX, crestY);
                target.draw(tsp);
            } else {
                RenderUtils::drawVectorIcon(target, "trophy", crestX, crestY, 34.0f, themeAccent);
            }
        } else {
            const std::string rankBadge = (playerRes && !playerRes->isDNF)
                ? ("P" + std::to_string(playerRes->finishPosition))
                : "DNF";
            sf::Text rEmblem(rankBadge, ru.getArcadeFont(), rankBadge == "DNF" ? 20 : 26);
            rEmblem.setStyle(sf::Text::Bold);
            rEmblem.setFillColor(themeAccent);
            sf::FloatRect rb = rEmblem.getLocalBounds();
            rEmblem.setOrigin(rb.left + rb.width * 0.5f, rb.top + rb.height * 0.5f);
            rEmblem.setPosition(crestX, crestY - 8.0f);
            target.draw(rEmblem);

            RenderUtils::drawVectorIcon(target, "flag", crestX, crestY + 18.0f, 13.0f, sf::Color(180, 200, 225));
        }

        // Center Title & Context Stack
        std::string circuitUpper = engine_.getCircuitInfo().name;
        for (char& ch : circuitUpper) ch = static_cast<char>(std::toupper(static_cast<unsigned char>(ch)));
        if (circuitUpper.size() > 24) circuitUpper = circuitUpper.substr(0, 22) + "..";

        const std::string modeTag = (isChampionship_ ? "CHAMPIONSHIP ROUND  |  " : "QUICK RACE FINISH  |  ") + circuitUpper;
        sf::Text modeTxt(modeTag, ru.getMonoFont(), 10);
        modeTxt.setStyle(sf::Text::Bold);
        modeTxt.setFillColor(themeSub);

        const float pillW = std::clamp(modeTxt.getLocalBounds().width + 24.0f, 180.0f, 362.0f);
        sf::ConvexShape modePill = createRoundedRect(ox + 120.0f, oy + 16.0f, pillW, 22.0f, 11.0f);
        modePill.setFillColor(sf::Color(10, 15, 25, 225));
        modePill.setOutlineColor(sf::Color(themeSub.r, themeSub.g, themeSub.b, 145));
        modePill.setOutlineThickness(1.0f);
        target.draw(modePill);

        modeTxt.setPosition(ox + 132.0f, oy + 20.0f);
        target.draw(modeTxt);

        const std::string headlineStr = playerWon ? "VICTORY!" : "DEFEAT";
        sf::Text heroTitle(headlineStr, ru.getArcadeFont(), 40);
        heroTitle.setStyle(sf::Text::Bold);
        heroTitle.setPosition(ox + 123.0f, oy + 43.0f);
        heroTitle.setFillColor(sf::Color(0, 0, 0, 235));
        target.draw(heroTitle);

        heroTitle.setPosition(ox + 120.0f, oy + 40.0f);
        heroTitle.setFillColor(themeAccent);
        target.draw(heroTitle);

        const std::string winShort = winRes ? shortRacerName(winRes->racerName) : "OPPONENT";
        std::stringstream subSS;
        if (playerWon) {
            subSS << "P1 CHAMPION  |  DIJKSTRA OUTPACED EVERY RIVAL";
        } else if (playerRes && playerRes->isDNF) {
            subSS << "RETIRED (DNF)  |  P1 WINNER: " << winShort;
        } else if (playerRes && winRes) {
            double gap = std::max(0.0, playerRes->finishTime - winRes->finishTime);
            subSS << "FINISHED P" << playerRes->finishPosition << "  (+"
                  << std::fixed << std::setprecision(2) << gap << "s BEHIND " << winShort << ")";
        } else {
            subSS << "RACE COMPLETE";
        }

        sf::Text subTxt(subSS.str(), ru.getMainFont(), 12);
        subTxt.setStyle(sf::Text::Bold);
        subTxt.setFillColor(sf::Color(228, 238, 252));
        subTxt.setPosition(ox + 120.0f, oy + 93.0f);
        target.draw(subTxt);

        // Right Car & Points Showcase Pod
        const float podX = ox + 494.0f;
        const float podY = oy + 18.0f;
        const float podW = 166.0f;
        const float podH = 92.0f;

        sf::ConvexShape pod = createRoundedRect(podX, podY, podW, podH, 8.0f);
        pod.setFillColor(sf::Color(11, 16, 26, 238));
        pod.setOutlineColor(sf::Color(themeAccent.r, themeAccent.g, themeAccent.b, 175));
        pod.setOutlineThickness(1.4f);
        target.draw(pod);

        const int showRacerId = playerWon ? humanId : (winRes ? winRes->racerId : humanId);
        const sf::Color podColor = colorForRacerId(showRacerId);

        sf::RectangleShape podTop(sf::Vector2f(podW - 12.0f, 2.5f));
        podTop.setPosition(podX + 6.0f, podY + 2.0f);
        podTop.setFillColor(podColor);
        target.draw(podTop);

        sf::Text podLbl(playerWon ? "CHAMPION MACHINE" : ("P1: " + winShort), ru.getMonoFont(), 10);
        podLbl.setStyle(sf::Text::Bold);
        podLbl.setFillColor(podColor);
        sf::FloatRect plb = podLbl.getLocalBounds();
        podLbl.setOrigin(plb.left + plb.width * 0.5f, 0.0f);
        podLbl.setPosition(podX + podW * 0.5f, podY + 9.0f);
        target.draw(podLbl);

        // Soft car underglow pad
        sf::CircleShape underglow(26.0f);
        underglow.setOrigin(26.0f, 26.0f);
        underglow.setScale(1.8f, 0.55f);
        underglow.setPosition(podX + podW * 0.5f, podY + 49.0f);
        underglow.setFillColor(sf::Color(podColor.r, podColor.g, podColor.b, 55));
        target.draw(underglow);

        const sf::Texture* winCarTex = ru.getTexture(findRacerSprite(engine_, showRacerId));
        if (winCarTex) {
            sf::Sprite carSp(*winCarTex);
            carSp.setOrigin(winCarTex->getSize().x * 0.5f, winCarTex->getSize().y * 0.5f);
            carSp.setPosition(podX + podW * 0.5f, podY + 46.0f);
            carSp.setRotation(90.0f);
            carSp.setScale(0.38f, 0.38f);
            target.draw(carSp);
        }

        const int earnedPts = playerRes ? playerRes->pointsAwarded : 0;
        sf::Text podPts("YOUR PTS: +" + std::to_string(earnedPts), ru.getMonoFont(), 11);
        podPts.setStyle(sf::Text::Bold);
        podPts.setFillColor(themeAccent);
        sf::FloatRect ppb = podPts.getLocalBounds();
        podPts.setOrigin(ppb.left + ppb.width * 0.5f, 0.0f);
        podPts.setPosition(podX + podW * 0.5f, podY + 70.0f);
        target.draw(podPts);

        // 5. 4-Card Player KPI Telemetry Strip (Y: oy + 142, H = 58)
        auto drawOverlayKpi = [&](float kx, const std::string& label, const std::string& val, sf::Color vc) {
            sf::ConvexShape chip = createRoundedRect(kx, oy + 142.0f, 151.0f, 58.0f, 6.0f);
            chip.setFillColor(sf::Color(11, 16, 26));
            chip.setOutlineColor(sf::Color(44, 62, 90));
            chip.setOutlineThickness(1.2f);
            target.draw(chip);

            sf::ConvexShape bar = createRoundedRect(kx + 1.5f, oy + 147.0f, 3.5f, 48.0f, 1.5f);
            bar.setFillColor(vc);
            target.draw(bar);

            sf::Text lT(label, ru.getMainFont(), 10);
            lT.setStyle(sf::Text::Bold);
            lT.setFillColor(sf::Color(148, 170, 198));
            lT.setPosition(kx + 12.0f, oy + 149.0f);
            target.draw(lT);

            sf::Text vT(val, ru.getMonoFont(), 16);
            vT.setStyle(sf::Text::Bold);
            vT.setFillColor(vc);
            vT.setPosition(kx + 12.0f, oy + 168.0f);
            target.draw(vT);
        };

        auto fmtRaceTime = [](double sec) -> std::string {
            int m = static_cast<int>(sec) / 60;
            double s = sec - m * 60.0;
            std::stringstream ss;
            if (m > 0) {
                ss << m << ":" << std::setfill('0') << std::setw(5) << std::fixed << std::setprecision(2) << s;
            } else {
                ss << std::fixed << std::setprecision(2) << sec << "s";
            }
            return ss.str();
        };

        const std::string rankStr = (playerRes && !playerRes->isDNF)
            ? ("P" + std::to_string(playerRes->finishPosition) + " / " + std::to_string(results.size()))
            : "DNF";
        const std::string timeStr = (playerRes && !playerRes->isDNF) ? fmtRaceTime(playerRes->finishTime) : "RETIRED";
        const std::string lapStr  = (playerRes && std::isfinite(playerRes->fastestLap) && playerRes->fastestLap < 9999.0)
            ? (fmtRaceTime(playerRes->fastestLap))
            : "--.--";
        const int fuelRemainPct = player ? static_cast<int>(std::clamp(player->fuel / player->maxFuel, 0.0, 1.0) * 100.0) : 0;

        drawOverlayKpi(ox + 20.0f,  "FINAL RANK",   rankStr, themeAccent);
        drawOverlayKpi(ox + 183.0f, "TOTAL TIME",   timeStr, sf::Color::White);
        drawOverlayKpi(ox + 346.0f, "BEST LAP",     lapStr,  sf::Color(0, 225, 255));
        drawOverlayKpi(ox + 509.0f, "FUEL & SCORE", std::to_string(fuelRemainPct) + "% | +" + std::to_string(earnedPts),
                       fuelRemainPct > 30 ? sf::Color(55, 240, 145) : sf::Color(255, 165, 55));

        // 6. Official Standings & Algorithmic Comparison Table (Y: oy + 214, W = 640, H = 258)
        const float tx = ox + 20.0f;
        const float ty = oy + 214.0f;
        const float tw = 640.0f;
        const float th = 258.0f;

        sf::ConvexShape tblCard = createRoundedRect(tx, ty, tw, th, 8.0f);
        tblCard.setFillColor(sf::Color(11, 16, 26, 245));
        tblCard.setOutlineColor(sf::Color(44, 66, 98));
        tblCard.setOutlineThickness(1.4f);
        target.draw(tblCard);

        sf::ConvexShape tblHdr = createRoundedRect(tx, ty, tw, 32.0f, 8.0f);
        tblHdr.setFillColor(sf::Color(17, 26, 42));
        target.draw(tblHdr);

        sf::RectangleShape tblDiv(sf::Vector2f(tw, 1.2f));
        tblDiv.setPosition(tx, ty + 32.0f);
        tblDiv.setFillColor(sf::Color(themeSub.r, themeSub.g, themeSub.b, 140));
        target.draw(tblDiv);

        sf::Text tblTitle("FINAL RACE CLASSIFICATION & ALGORITHMIC TELEMETRY", ru.getMainFont(), 11);
        tblTitle.setStyle(sf::Text::Bold);
        tblTitle.setFillColor(themeSub);
        tblTitle.setPosition(tx + 12.0f, ty + 9.0f);
        target.draw(tblTitle);

        auto drawHdr = [&](float hx, const std::string& label) {
            sf::Text h(label, ru.getMonoFont(), 10);
            h.setStyle(sf::Text::Bold);
            h.setFillColor(sf::Color(135, 160, 192));
            h.setPosition(hx, ty + 39.0f);
            target.draw(h);
        };
        drawHdr(tx + 14.0f,  "POS");
        drawHdr(tx + 68.0f,  "DRIVER & ALGORITHM");
        drawHdr(tx + 286.0f, "CAR");
        drawHdr(tx + 356.0f, "TIME / GAP");
        drawHdr(tx + 462.0f, "FAST LAP");
        drawHdr(tx + 536.0f, "FUEL");
        drawHdr(tx + 596.0f, "PTS");

        for (size_t i = 0; i < results.size() && i < 4; ++i) {
            const auto& r = results[i];
            const bool isPlayerRow = (r.racerId == humanId);
            const float ry = ty + 58.0f + static_cast<float>(i) * 48.0f;
            const sf::Color rCol = colorForRacerId(r.racerId);

            sf::ConvexShape rowCard = createRoundedRect(tx + 8.0f, ry, tw - 16.0f, 43.0f, 6.0f);
            rowCard.setFillColor(isPlayerRow ? sf::Color(20, 32, 50, 245) : sf::Color(15, 22, 34, 225));
            rowCard.setOutlineColor(isPlayerRow ? sf::Color(themeAccent.r, themeAccent.g, themeAccent.b, 200)
                                                : sf::Color(36, 52, 76, 160));
            rowCard.setOutlineThickness(isPlayerRow ? 1.5f : 1.0f);
            target.draw(rowCard);

            // Medal position pill
            const sf::Color posCol = r.isDNF ? sf::Color(245, 75, 85) :
                                     (r.finishPosition == 1) ? sf::Color(255, 215, 55) :
                                     (r.finishPosition == 2) ? sf::Color(200, 214, 232) :
                                     (r.finishPosition == 3) ? sf::Color(225, 145, 75) :
                                                               sf::Color(130, 152, 182);

            sf::ConvexShape posPill = createRoundedRect(tx + 14.0f, ry + 8.0f, 40.0f, 27.0f, 5.0f);
            posPill.setFillColor(sf::Color(posCol.r, posCol.g, posCol.b, 35));
            posPill.setOutlineColor(posCol);
            posPill.setOutlineThickness(1.2f);
            target.draw(posPill);

            sf::Text posT(r.isDNF ? "DNF" : ("P" + std::to_string(r.finishPosition)), ru.getMonoFont(), 12);
            posT.setStyle(sf::Text::Bold);
            posT.setFillColor(posCol);
            sf::FloatRect pb = posT.getLocalBounds();
            posT.setOrigin(pb.left + pb.width * 0.5f, pb.top + pb.height * 0.5f);
            posT.setPosition(tx + 34.0f, ry + 21.5f);
            target.draw(posT);

            // Driver name + YOU tag
            sf::Text nameT(r.racerName, ru.getMainFont(), 12);
            nameT.setStyle(sf::Text::Bold);
            nameT.setFillColor(isPlayerRow ? sf::Color::White : sf::Color(220, 232, 246));
            nameT.setPosition(tx + 68.0f, ry + 5.0f);
            target.draw(nameT);

            if (isPlayerRow) {
                float youX = tx + 68.0f + nameT.getLocalBounds().width + 8.0f;
                sf::ConvexShape youPill = createRoundedRect(youX, ry + 6.0f, 32.0f, 15.0f, 4.0f);
                youPill.setFillColor(sf::Color(themeAccent.r, themeAccent.g, themeAccent.b, 45));
                youPill.setOutlineColor(themeAccent);
                youPill.setOutlineThickness(1.0f);
                target.draw(youPill);

                sf::Text youT("YOU", ru.getMonoFont(), 9);
                youT.setStyle(sf::Text::Bold);
                youT.setFillColor(themeAccent);
                youT.setPosition(youX + 6.0f, ry + 7.0f);
                target.draw(youT);
            }

            // Algorithm label
            sf::Text algoT(algoTagForRacerId(r.racerId), ru.getMonoFont(), 10);
            algoT.setFillColor(rCol);
            algoT.setPosition(tx + 68.0f, ry + 24.0f);
            target.draw(algoT);

            // Mini parked car sprite
            const sf::Texture* cTex = ru.getTexture(findRacerSprite(engine_, r.racerId));
            if (cTex) {
                sf::Sprite sp(*cTex);
                sp.setOrigin(cTex->getSize().x * 0.5f, cTex->getSize().y * 0.5f);
                sp.setPosition(tx + 300.0f, ry + 21.5f);
                sp.setRotation(90.0f);
                sp.setScale(0.24f, 0.24f);
                target.draw(sp);
            }

            // Time / Gap column
            if (r.isDNF) {
                sf::Text dnfT("DNF", ru.getMonoFont(), 12);
                dnfT.setStyle(sf::Text::Bold);
                dnfT.setFillColor(sf::Color(255, 85, 85));
                dnfT.setPosition(tx + 356.0f, ry + 13.0f);
                target.draw(dnfT);
            } else {
                sf::Text tMain(fmtRaceTime(r.finishTime), ru.getMonoFont(), 12);
                tMain.setStyle(sf::Text::Bold);
                tMain.setFillColor(sf::Color::White);
                tMain.setPosition(tx + 356.0f, ry + 6.0f);
                target.draw(tMain);

                std::string gapLine = "LEADER";
                sf::Color gapCol(55, 240, 145);
                if (i > 0 && winRes) {
                    double dGap = std::max(0.0, r.finishTime - winRes->finishTime);
                    std::stringstream gs;
                    gs << "+" << std::fixed << std::setprecision(2) << dGap << "s";
                    gapLine = gs.str();
                    gapCol = sf::Color(255, 190, 70);
                }
                sf::Text gapT(gapLine, ru.getMonoFont(), 10);
                gapT.setFillColor(gapCol);
                gapT.setPosition(tx + 356.0f, ry + 23.0f);
                target.draw(gapT);
            }

            // Best Lap
            std::string bLapStr = (std::isfinite(r.fastestLap) && r.fastestLap < 9999.0)
                ? fmtRaceTime(r.fastestLap) : "--.--";
            sf::Text bLapT(bLapStr, ru.getMonoFont(), 11);
            bLapT.setFillColor(sf::Color(175, 215, 245));
            bLapT.setPosition(tx + 462.0f, ry + 14.0f);
            target.draw(bLapT);

            // Fuel remaining % from Racer state
            double fuelVal = 0.0;
            for (const auto& rc : engine_.getRacers()) {
                if (rc.id == r.racerId) {
                    fuelVal = std::clamp(rc.fuel / rc.maxFuel, 0.0, 1.0);
                    break;
                }
            }
            sf::RectangleShape fBg(sf::Vector2f(42.0f, 6.0f));
            fBg.setPosition(tx + 536.0f, ry + 26.0f);
            fBg.setFillColor(sf::Color(18, 26, 38));
            target.draw(fBg);

            sf::RectangleShape fFill(sf::Vector2f(static_cast<float>(42.0 * fuelVal), 6.0f));
            fFill.setPosition(tx + 536.0f, ry + 26.0f);
            fFill.setFillColor(fuelVal > 0.35 ? sf::Color(45, 235, 130) : sf::Color(245, 150, 45));
            target.draw(fFill);

            sf::Text fPctT(std::to_string(static_cast<int>(fuelVal * 100.0)) + "%", ru.getMonoFont(), 11);
            fPctT.setStyle(sf::Text::Bold);
            fPctT.setFillColor(sf::Color(200, 235, 250));
            fPctT.setPosition(tx + 536.0f, ry + 8.0f);
            target.draw(fPctT);

            // Points
            sf::Text ptsT("+" + std::to_string(r.pointsAwarded), ru.getMonoFont(), 13);
            ptsT.setStyle(sf::Text::Bold);
            ptsT.setFillColor(posCol);
            ptsT.setPosition(tx + 596.0f, ry + 13.0f);
            target.draw(ptsT);
        }

        // 7. Three Beveled Action Buttons
        sf::FloatRect rematchR = kOverlayRematchBtnRect;
        rematchR.top += slideY;
        drawCyberButton(target, rematchR, "REMATCH", rematchR.contains(mPos), false,
                        sf::Color(205, 118, 22), sf::Color(122, 66, 12), sf::Color(255, 208, 52),
                        sf::Color::White, ru.getMainFont(), 14, 7.0f, "restart");

        sf::FloatRect standR = kStandingsBtnRect;
        standR.top += slideY;
        const std::string standLabel = isChampionship_ ? "CHAMPIONSHIP >" : "VIEW STANDINGS >";
        drawCyberButton(target, standR, standLabel, standR.contains(mPos), false,
                        playerWon ? sf::Color(26, 165, 86)  : sf::Color(0, 155, 225),
                        playerWon ? sf::Color(14, 98, 50)   : sf::Color(0, 92, 152),
                        playerWon ? sf::Color(75, 250, 155) : sf::Color(0, 225, 255),
                        sf::Color::White, ru.getMainFont(), 14, 7.0f, "trophy");

        sf::FloatRect menuR = kOverlayMenuBtnRect;
        menuR.top += slideY;
        drawCyberButton(target, menuR, "MAIN MENU", menuR.contains(mPos), false,
                        sf::Color(28, 92, 158), sf::Color(14, 52, 96), sf::Color(0, 210, 255),
                        sf::Color::White, ru.getMainFont(), 14, 7.0f, "arrow_left");
    }
}

} // namespace src

#include "screens/ChampionshipScreen.hpp"
#include "algorithms/ordering/MergeSort.hpp"
#include "algorithms/ordering/QuickSort.hpp"
#include "algorithms/ordering/HeapSort.hpp"
#include "algorithms/ordering/TopK.hpp"
#include "screens/RenderUtils.hpp"
#include "screens/AudioManager.hpp"
#include <sstream>
#include <iomanip>
#include <algorithm>

namespace src {

namespace {
    const sf::FloatRect kMenuBtn(20.0f, 16.0f, 118.0f, 36.0f);
    const sf::FloatRect kMergeBtn(162.0f, 16.0f, 138.0f, 36.0f);
    const sf::FloatRect kQuickBtn(308.0f, 16.0f, 138.0f, 36.0f);
    const sf::FloatRect kHeapBtn(454.0f, 16.0f, 138.0f, 36.0f);

    const sf::FloatRect kTop3Btn(624.0f, 16.0f, 84.0f, 36.0f);
    const sf::FloatRect kTop5Btn(716.0f, 16.0f, 84.0f, 36.0f);
    const sf::FloatRect kAllBtn(808.0f, 16.0f, 84.0f, 36.0f);

    const sf::FloatRect kNextRaceBtn(1090.0f, 16.0f, 170.0f, 36.0f);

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

    sf::Color colorForRacerId(int id) {
        switch (id) {
            case 1:  return sf::Color(255, 85, 85);   // Player (Red)
            case 2:  return sf::Color(65, 175, 255);  // BFS (Blue)
            case 3:  return sf::Color(255, 215, 50);  // A* (Yellow)
            case 4:  return sf::Color(55, 235, 130);  // Refuel DP (Green)
            default: return sf::Color(0, 215, 255);
        }
    }

    std::string spriteForRacerId(int id) {
        switch (id) {
            case 1:  return "car_red";
            case 2:  return "car_blue";
            case 3:  return "car_yellow";
            case 4:  return "car_green";
            default: return "car_cyan";
        }
    }

    std::string algoTagForRacerId(int id) {
        switch (id) {
            case 1:  return "Dijkstra (Multi-Criteria)";
            case 2:  return "BFS (Min-Edge Hops)";
            case 3:  return "A* (Speed Heuristic)";
            case 4:  return "Dijkstra + Refuel DP";
            default: return "Autonomous AI";
        }
    }
}

ChampionshipScreen::ChampionshipScreen() {
    startChampionship(0, true);
}

void ChampionshipScreen::startChampionship(int firstCircuitIndex, bool championshipMode) {
    firstCircuit_ = ((firstCircuitIndex % kCircuitCount) + kCircuitCount) % kCircuitCount;
    championshipMode_ = championshipMode;
    totalRaces_ = championshipMode ? kCircuitCount : 1;
    racesCompleted_ = 0;
    lastRecordedSerial_ = -1;
    // Every championship starts from zero points: no pre-seeded results.
    standings_ = {
        {1, "Player (Human)",     0, 0, 0, std::numeric_limits<double>::infinity()},
        {2, "Apex Cruiser (BFS)", 0, 0, 0, std::numeric_limits<double>::infinity()},
        {3, "Shortcut Fox (A*)",  0, 0, 0, std::numeric_limits<double>::infinity()},
        {4, "Eco Optimizer (DP)", 0, 0, 0, std::numeric_limits<double>::infinity()}
    };
    sortStandings();
}

void ChampionshipScreen::updateStandings(const std::vector<RaceResult>& raceResults, int raceSerial) {
    if (raceSerial == lastRecordedSerial_ || raceResults.empty()) return; // already counted
    if (racesCompleted_ >= totalRaces_) return;                          // championship already decided
    lastRecordedSerial_ = raceSerial;
    ++racesCompleted_;
    for (const auto& res : raceResults) {
        bool found = false;
        for (auto& entry : standings_) {
            if (entry.racerId == res.racerId) {
                entry.name = res.racerName;
                entry.totalPoints += res.pointsAwarded;
                if (res.finishPosition == 1 && !res.isDNF) entry.wins++;
                entry.sumOfFinishPositions += res.finishPosition;
                if (res.fastestLap < entry.bestFastestLap) {
                    entry.bestFastestLap = res.fastestLap;
                }
                found = true;
                break;
            }
        }
        if (!found) {
            ChampionshipEntry entry;
            entry.racerId = res.racerId;
            entry.name = res.racerName;
            entry.totalPoints = res.pointsAwarded;
            entry.wins = (res.finishPosition == 1 && !res.isDNF) ? 1 : 0;
            entry.sumOfFinishPositions = res.finishPosition;
            entry.bestFastestLap = res.fastestLap;
            standings_.push_back(entry);
        }
    }
    sortStandings();
}

void ChampionshipScreen::sortStandings() {
    lastSortStats_.reset();
    if (sortingAlgorithm_ == "MERGE_SORT") {
        MergeSort::sort(standings_, &lastSortStats_);
    } else if (sortingAlgorithm_ == "QUICK_SORT") {
        QuickSort::sort(standings_, &lastSortStats_);
    } else if (sortingAlgorithm_ == "HEAP_SORT") {
        HeapSort::sort(standings_, &lastSortStats_);
    }
}

void ChampionshipScreen::handleEvent(const sf::Event& event) {
    if (event.type == sf::Event::MouseMoved) {
        mousePos_ = sf::Vector2i(event.mouseMove.x, event.mouseMove.y);
    } else if (event.type == sf::Event::KeyPressed) {
        if (event.key.code == sf::Keyboard::Escape) {
            nextScreen_ = ScreenType::MainMenu;
        }
    } else if (event.type == sf::Event::MouseButtonPressed && event.mouseButton.button == sf::Mouse::Left) {
        sf::Vector2f mPos(static_cast<float>(event.mouseButton.x), static_cast<float>(event.mouseButton.y));

        if (kMenuBtn.contains(mPos)) {
            AudioManager::instance().playClick();
            nextScreen_ = ScreenType::MainMenu;
            return;
        }
        if (kMergeBtn.contains(mPos)) {
            AudioManager::instance().playClick();
            sortingAlgorithm_ = "MERGE_SORT";
            sortStandings();
            return;
        }
        if (kQuickBtn.contains(mPos)) {
            AudioManager::instance().playClick();
            sortingAlgorithm_ = "QUICK_SORT";
            sortStandings();
            return;
        }
        if (kHeapBtn.contains(mPos)) {
            AudioManager::instance().playClick();
            sortingAlgorithm_ = "HEAP_SORT";
            sortStandings();
            return;
        }
        if (kTop3Btn.contains(mPos)) { AudioManager::instance().playClick(); topKValue_ = 3; return; }
        if (kTop5Btn.contains(mPos)) { AudioManager::instance().playClick(); topKValue_ = 5; return; }
        if (kAllBtn.contains(mPos))  { AudioManager::instance().playClick(); topKValue_ = 10; return; }

        if (kNextRaceBtn.contains(mPos)) {
            AudioManager::instance().playClick();
            nextScreen_ = isChampionshipComplete() ? ScreenType::MainMenu : ScreenType::Racing;
            return;
        }
    }
}

void ChampionshipScreen::update(double dt) {}

void ChampionshipScreen::render(sf::RenderTarget& target) {
    target.clear(sf::Color(15, 19, 27));

    auto& ru = RenderUtils::instance();
    sf::Vector2f mPos(static_cast<float>(mousePos_.x), static_cast<float>(mousePos_.y));

    // Fullscreen clean skyline background
    const sf::Texture* bgTex = ru.getTexture("game_bg");
    if (bgTex) {
        sf::Sprite bgSp(*bgTex);
        bgSp.setPosition(0.0f, 0.0f);
        target.draw(bgSp);
    }
    // High-tech translucent overlay so podium and standings remain high-contrast while city skyline is visible
    sf::RectangleShape bgDim(sf::Vector2f(1280.0f, 720.0f));
    bgDim.setFillColor(sf::Color(12, 17, 26, 130));
    target.draw(bgDim);

    // Subtle telemetry grid backdrop
    sf::VertexArray grid(sf::Lines);
    for (float x = 0.0f; x < 1280.0f; x += 40.0f) {
        grid.append(sf::Vertex(sf::Vector2f(x, 68.0f), sf::Color(28, 36, 50, 70)));
        grid.append(sf::Vertex(sf::Vector2f(x, 720.0f), sf::Color(28, 36, 50, 70)));
    }
    for (float y = 68.0f; y < 720.0f; y += 40.0f) {
        grid.append(sf::Vertex(sf::Vector2f(0.0f, y), sf::Color(28, 36, 50, 70)));
        grid.append(sf::Vertex(sf::Vector2f(1280.0f, y), sf::Color(28, 36, 50, 70)));
    }
    target.draw(grid);

    // Top Navigation & Sorting Controls Bar
    sf::RectangleShape topBar(sf::Vector2f(1280.0f, 68.0f));
    topBar.setFillColor(sf::Color(13, 18, 26, 245));
    target.draw(topBar);

    // Double cyber accent line
    sf::RectangleShape topAccent1(sf::Vector2f(1280.0f, 1.5f));
    topAccent1.setPosition(0.0f, 66.5f);
    topAccent1.setFillColor(sf::Color(22, 34, 52));
    target.draw(topAccent1);

    sf::RectangleShape topAccent2(sf::Vector2f(1280.0f, 1.5f));
    topAccent2.setPosition(0.0f, 67.5f);
    topAccent2.setFillColor(sf::Color(0, 205, 250, 190));
    target.draw(topAccent2);

    // MENU Button (Left Arrow)
    drawCyberButton(target, kMenuBtn, "MENU", kMenuBtn.contains(mPos), false,
                    sf::Color(28, 75, 130), sf::Color(14, 45, 82), sf::Color(0, 180, 240),
                    sf::Color::White, ru.getMainFont(), 13, 5.0f, "arrow_left");

    // Sorting Algorithm Filter Tabs (with Bar Chart Icon)
    auto drawSortBtn = [&](const sf::FloatRect& btnRect, const std::string& label, const std::string& algoKey) {
        bool active = (sortingAlgorithm_ == algoKey);
        bool hovered = btnRect.contains(mPos);
        sf::Color topCol = active ? sf::Color(240, 145, 20) : sf::Color(26, 36, 52);
        sf::Color botCol = active ? sf::Color(175, 90, 10)  : sf::Color(15, 22, 34);
        sf::Color bdrCol = active ? sf::Color(255, 205, 60) : sf::Color(55, 76, 106);
        sf::Color txtCol = active ? sf::Color::White        : sf::Color(185, 205, 230);
        drawCyberButton(target, btnRect, label, hovered, active,
                        topCol, botCol, bdrCol, txtCol, ru.getMainFont(), 12, 5.0f, "bars");
    };

    drawSortBtn(kMergeBtn, "MERGE SORT", "MERGE_SORT");
    drawSortBtn(kQuickBtn, "QUICK SORT", "QUICK_SORT");
    drawSortBtn(kHeapBtn,  "HEAP SORT",  "HEAP_SORT");

    // View Filter Tabs (Top-K with Trophy Icon)
    auto drawFilterBtn = [&](const sf::FloatRect& btnRect, const std::string& label, int kVal) {
        bool active = (topKValue_ == kVal);
        bool hovered = btnRect.contains(mPos);
        sf::Color topCol = active ? sf::Color(0, 160, 225) : sf::Color(26, 36, 52);
        sf::Color botCol = active ? sf::Color(0, 95, 150)  : sf::Color(15, 22, 34);
        sf::Color bdrCol = active ? sf::Color(0, 225, 255) : sf::Color(55, 76, 106);
        sf::Color txtCol = active ? sf::Color::White       : sf::Color(185, 205, 230);
        drawCyberButton(target, btnRect, label, hovered, active,
                        topCol, botCol, bdrCol, txtCol, ru.getMainFont(), 12, 5.0f, "trophy");
    };

    drawFilterBtn(kTop3Btn, "TOP 3", 3);
    drawFilterBtn(kTop5Btn, "TOP 5", 5);
    drawFilterBtn(kAllBtn,  "ALL",   10);

    // Next Race Button (Right Arrow)
    drawCyberButton(target, kNextRaceBtn, isChampionshipComplete() ? "NEW GAME" : "NEXT RACE", kNextRaceBtn.contains(mPos), false,
                    sf::Color(26, 145, 78), sf::Color(14, 85, 45), sf::Color(60, 235, 130),
                    sf::Color::White, ru.getMainFont(), 13, 5.0f, "arrow_right");

    // =========================================================================
    // PODIUM STAGE (Y: 84..256) — 3 TIERED CARDS WITH VECTOR TROPHY & CAR SPRITES
    // =========================================================================
    auto drawVectorTrophy = [&](float cx, float cy, sf::Color col, float s) {
        // Cup bowl
        sf::ConvexShape cup(4);
        cup.setPoint(0, sf::Vector2f(cx - 11.0f * s, cy - 12.0f * s));
        cup.setPoint(1, sf::Vector2f(cx + 11.0f * s, cy - 12.0f * s));
        cup.setPoint(2, sf::Vector2f(cx + 6.5f * s,  cy + 2.0f * s));
        cup.setPoint(3, sf::Vector2f(cx - 6.5f * s,  cy + 2.0f * s));
        cup.setFillColor(col);
        target.draw(cup);

        // Handles
        for (float side : {-1.0f, 1.0f}) {
            sf::CircleShape h(5.0f * s);
            h.setOrigin(5.0f * s, 5.0f * s);
            h.setPosition(cx + side * 11.0f * s, cy - 6.5f * s);
            h.setFillColor(sf::Color::Transparent);
            h.setOutlineColor(col);
            h.setOutlineThickness(2.0f * s);
            target.draw(h);
        }

        // Stem & pedestal base
        sf::RectangleShape stem(sf::Vector2f(4.0f * s, 8.0f * s));
        stem.setOrigin(2.0f * s, 0.0f);
        stem.setPosition(cx, cy + 2.0f * s);
        stem.setFillColor(col);
        target.draw(stem);

        sf::RectangleShape base(sf::Vector2f(16.0f * s, 4.5f * s));
        base.setOrigin(8.0f * s, 0.0f);
        base.setPosition(cx, cy + 9.5f * s);
        base.setFillColor(col);
        target.draw(base);
    };

    auto drawPodiumCard = [&](int rankIdx, float x, float y, float w, float h,
                              const std::string& rankTitle, sf::Color medalCol) {
        if (rankIdx >= static_cast<int>(standings_.size())) return;
        const auto& e = standings_[rankIdx];
        const sf::Color racerCol = colorForRacerId(e.racerId);

        // Soft drop shadow
        sf::ConvexShape shadow = createRoundedRect(x + 3.0f, y + 5.0f, w, h, 10.0f);
        shadow.setFillColor(sf::Color(0, 0, 0, 150));
        target.draw(shadow);

        // Card container
        sf::ConvexShape card = createRoundedRect(x, y, w, h, 10.0f);
        card.setFillColor(sf::Color(18, 26, 39, 245));
        card.setOutlineColor(medalCol);
        card.setOutlineThickness(rankIdx == 0 ? 2.5f : 1.8f);
        target.draw(card);

        // Top highlight lip line
        sf::RectangleShape lip(sf::Vector2f(w - 20.0f, 1.5f));
        lip.setPosition(x + 10.0f, y + 1.5f);
        lip.setFillColor(sf::Color(255, 255, 255, 80));
        target.draw(lip);

        // Top glowing rank bar
        sf::ConvexShape topStripe = createRoundedRect(x + 2.0f, y + 2.0f, w - 4.0f, 4.0f, 2.0f);
        topStripe.setFillColor(medalCol);
        target.draw(topStripe);

        // Vector Trophy on left
        drawVectorTrophy(x + 42.0f, y + 50.0f, medalCol, rankIdx == 0 ? 1.3f : 1.05f);

        // Rank badge text
        sf::Text rTxt(rankTitle, ru.getMonoFont(), rankIdx == 0 ? 13 : 11);
        rTxt.setStyle(sf::Text::Bold);
        rTxt.setFillColor(medalCol);
        rTxt.setPosition(x + 82.0f, y + 18.0f);
        target.draw(rTxt);

        // Racer name
        sf::Text nTxt(e.name, ru.getMainFont(), rankIdx == 0 ? 20 : 17);
        nTxt.setStyle(sf::Text::Bold);
        nTxt.setFillColor(sf::Color::White);
        nTxt.setPosition(x + 82.0f, y + 38.0f);
        target.draw(nTxt);

        // Algorithm subtitle
        sf::Text aTxt(algoTagForRacerId(e.racerId), ru.getMonoFont(), 11);
        aTxt.setFillColor(racerCol);
        aTxt.setPosition(x + 82.0f, y + 68.0f);
        target.draw(aTxt);

        // Points & Wins bottom pod inside card
        sf::ConvexShape foot = createRoundedRect(x + 14.0f, y + h - 48.0f, w - 28.0f, 36.0f, 5.0f);
        foot.setFillColor(sf::Color(13, 19, 29));
        foot.setOutlineColor(sf::Color(44, 62, 88));
        foot.setOutlineThickness(1.0f);
        target.draw(foot);

        sf::Text ptsTxt(std::to_string(e.totalPoints) + " PTS", ru.getMonoFont(), 16);
        ptsTxt.setStyle(sf::Text::Bold);
        ptsTxt.setFillColor(medalCol);
        ptsTxt.setPosition(x + 26.0f, y + h - 40.0f);
        target.draw(ptsTxt);

        sf::Text winTxt("WINS: " + std::to_string(e.wins), ru.getMonoFont(), 12);
        winTxt.setFillColor(sf::Color(185, 205, 225));
        winTxt.setPosition(x + 140.0f, y + h - 37.0f);
        target.draw(winTxt);

        // Car sprite preview parked horizontally inside the podium card!
        const sf::Texture* cTex = ru.getTexture(spriteForRacerId(e.racerId));
        if (cTex) {
            sf::Sprite sp(*cTex);
            sp.setOrigin(cTex->getSize().x * 0.5f, cTex->getSize().y * 0.5f);
            sp.setPosition(x + w - 48.0f, y + h - 30.0f);
            sp.setRotation(90.0f);
            sp.setScale(0.34f, 0.34f);
            target.draw(sp);
        }
    };

    if (standings_.size() >= 3) {
        // 2nd Place (Silver) — Left
        drawPodiumCard(1, 45.0f,  106.0f, 365.0f, 148.0f, "2ND PLACE  |  SILVER", sf::Color(195, 210, 228));
        // 1st Place (Gold) — Center Elevated
        drawPodiumCard(0, 435.0f,  84.0f, 410.0f, 170.0f,
                       (isChampionshipComplete() && championshipMode_) ? "1ST PLACE  |  CHAMPION" : "1ST PLACE  |  LEADER",
                       sf::Color(255, 215, 50));
        // 3rd Place (Bronze) — Right
        drawPodiumCard(2, 870.0f, 114.0f, 365.0f, 140.0f, "3RD PLACE  |  BRONZE", sf::Color(225, 145, 75));
    }

    // =========================================================================
    // CHAMPIONSHIP STANDINGS TABLE (Y: 272..636)
    // =========================================================================
    sf::ConvexShape tableShadow = createRoundedRect(47.0f, 275.0f, 1190.0f, 364.0f, 8.0f);
    tableShadow.setFillColor(sf::Color(0, 0, 0, 140));
    target.draw(tableShadow);

    sf::ConvexShape tableCard = createRoundedRect(45.0f, 272.0f, 1190.0f, 364.0f, 8.0f);
    tableCard.setFillColor(sf::Color(18, 25, 37, 245));
    tableCard.setOutlineColor(sf::Color(0, 175, 230, 160));
    tableCard.setOutlineThickness(1.6f);
    target.draw(tableCard);

    // Top highlight lip
    sf::RectangleShape tableLip(sf::Vector2f(1170.0f, 1.2f));
    tableLip.setPosition(55.0f, 273.2f);
    tableLip.setFillColor(sf::Color(255, 255, 255, 70));
    target.draw(tableLip);

    // Table Header Bar (rounded top corners)
    sf::ConvexShape headerRow = createRoundedRect(45.0f, 272.0f, 1190.0f, 42.0f, 8.0f);
    headerRow.setFillColor(sf::Color(13, 19, 29));
    target.draw(headerRow);

    sf::RectangleShape headerBorder(sf::Vector2f(1190.0f, 1.5f));
    headerBorder.setPosition(45.0f, 313.0f);
    headerBorder.setFillColor(sf::Color(0, 195, 240, 140));
    target.draw(headerBorder);

    auto drawColText = [&](float x, float y, const std::string& s, unsigned int sz, sf::Color c, bool bold, bool mono) {
        sf::Text t(s, mono ? ru.getMonoFont() : ru.getMainFont(), sz);
        t.setFillColor(c);
        if (bold) t.setStyle(sf::Text::Bold);
        t.setPosition(x, y);
        target.draw(t);
    };

    const sf::Color hdrCol(0, 215, 255);
    drawColText(68.0f,   284.0f, "POS",          13, hdrCol, true, false);
    drawColText(140.0f,  284.0f, "RACER NAME",   13, hdrCol, true, false);
    drawColText(405.0f,  284.0f, "ALGORITHM",    13, hdrCol, true, false);
    drawColText(665.0f,  284.0f, "POINTS",       13, hdrCol, true, false);
    drawColText(855.0f,  284.0f, "WINS",         13, hdrCol, true, false);
    drawColText(935.0f,  284.0f, "SUM POS",      13, hdrCol, true, false);
    drawColText(1040.0f, 284.0f, "FASTEST LAP",  13, hdrCol, true, false);
    drawColText(1170.0f, 284.0f, "ID",           13, hdrCol, true, false);

    // Get display entries (Top-K via Min-Heap or full sorted standings)
    std::vector<ChampionshipEntry> displayEntries;
    if (topKValue_ < static_cast<int>(standings_.size())) {
        displayEntries = TopK::getTopK(standings_, topKValue_);
    } else {
        displayEntries = standings_;
    }

    int maxPts = 1;
    for (const auto& e : standings_) maxPts = std::max(maxPts, e.totalPoints);

    float rowY = 326.0f;
    for (size_t i = 0; i < displayEntries.size() && i < 6; ++i) {
        const auto& e = displayEntries[i];
        const sf::Color rCol = colorForRacerId(e.racerId);

        sf::ConvexShape row = createRoundedRect(57.0f, rowY, 1166.0f, 44.0f, 5.0f);
        row.setFillColor(i == 0 ? sf::Color(28, 38, 52) : (i % 2 == 0 ? sf::Color(15, 21, 31) : sf::Color(20, 27, 39)));
        row.setOutlineColor(i == 0 ? sf::Color(255, 215, 50, 160) : sf::Color(38, 52, 74));
        row.setOutlineThickness(1.0f);
        target.draw(row);

        // Colored car accent stripe on left edge of row (rounded)
        sf::ConvexShape stripe = createRoundedRect(57.0f, rowY, 5.0f, 44.0f, 2.0f);
        stripe.setFillColor(rCol);
        target.draw(stripe);

        sf::Color rankCol = (i == 0) ? sf::Color(255, 220, 55) :
                            (i == 1) ? sf::Color(200, 215, 232) :
                            (i == 2) ? sf::Color(230, 150, 80) : sf::Color(170, 185, 205);

        drawColText(72.0f,  rowY + 12.0f, "P" + std::to_string(i + 1), 16, rankCol, true, true);
        drawColText(140.0f, rowY + 12.0f, e.name, 15, sf::Color::White, true, false);
        drawColText(405.0f, rowY + 14.0f, algoTagForRacerId(e.racerId), 13, rCol, false, true);

        // Points bar + numeric points
        float ptsFrac = static_cast<float>(e.totalPoints) / static_cast<float>(maxPts);
        sf::ConvexShape pBg = createRoundedRect(665.0f, rowY + 17.0f, 95.0f, 10.0f, 3.0f);
        pBg.setFillColor(sf::Color(11, 16, 24));
        target.draw(pBg);

        float pw = 95.0f * ptsFrac;
        if (pw > 4.0f) {
            sf::ConvexShape pFill = createRoundedRect(665.0f, rowY + 17.0f, pw, 10.0f, 3.0f);
            pFill.setFillColor(i == 0 ? sf::Color(255, 215, 50) : rCol);
            target.draw(pFill);
        }

        drawColText(770.0f, rowY + 12.0f, std::to_string(e.totalPoints) + " pts", 14, rankCol, true, true);
        drawColText(865.0f, rowY + 13.0f, std::to_string(e.wins), 14, sf::Color::White, false, true);
        drawColText(952.0f, rowY + 13.0f, std::to_string(e.sumOfFinishPositions), 14, sf::Color(195, 210, 228), false, true);

        std::stringstream lapSS;
        if (e.bestFastestLap < 1e5) {
            lapSS << std::fixed << std::setprecision(2) << e.bestFastestLap << " s";
        } else {
            lapSS << "--";
        }
        drawColText(1045.0f, rowY + 13.0f, lapSS.str(), 14, sf::Color(80, 235, 165), false, true);
        drawColText(1170.0f, rowY + 13.0f, "#" + std::to_string(e.racerId), 13, sf::Color(150, 170, 195), false, true);

        rowY += 50.0f;
    }

    // =========================================================================
    // BOTTOM LIVE SORTING TELEMETRY BAR (Y: 650..702)
    // =========================================================================
    sf::ConvexShape footShadow = createRoundedRect(47.0f, 652.0f, 1190.0f, 52.0f, 6.0f);
    footShadow.setFillColor(sf::Color(0, 0, 0, 140));
    target.draw(footShadow);

    sf::ConvexShape footBar = createRoundedRect(45.0f, 650.0f, 1190.0f, 52.0f, 6.0f);
    footBar.setFillColor(sf::Color(14, 20, 30));
    footBar.setOutlineColor(sf::Color(0, 175, 230, 150));
    footBar.setOutlineThickness(1.4f);
    target.draw(footBar);

    // Top highlight lip
    sf::RectangleShape footLip(sf::Vector2f(1170.0f, 1.0f));
    footLip.setPosition(55.0f, 651.0f);
    footLip.setFillColor(sf::Color(255, 255, 255, 50));
    target.draw(footLip);

    std::string algoDesc = (sortingAlgorithm_ == "MERGE_SORT") ? "MERGE SORT (Stable, O(n log n))" :
                           (sortingAlgorithm_ == "QUICK_SORT") ? "QUICK SORT (3-Way DNF Partition)" :
                                                                 "HEAP SORT (In-Place O(1) Space)";
    std::stringstream fss;
    fss << "ACTIVE RANKER: " << algoDesc
        << "   |   COMPS: " << lastSortStats_.comparisons
        << "   |   RUNTIME: " << std::fixed << std::setprecision(1) << lastSortStats_.executionTimeUs << " us"
        << "   |   VIEW: " << (topKValue_ >= 10 ? "ALL RACERS" : ("TOP-" + std::to_string(topKValue_) + " MIN-HEAP"));
    drawColText(65.0f, 661.0f, fss.str(), 12, sf::Color(0, 220, 255), true, true);

    std::stringstream prog;
    if (championshipMode_) {
        prog << "RACE " << racesCompleted_ << "/" << totalRaces_ << " COMPLETE";
        if (isChampionshipComplete() && !standings_.empty())
            prog << "  |  CHAMPION: " << standings_.front().name << " (" << standings_.front().totalPoints << " pts)";
    } else {
        prog << "QUICK RACE RESULT";
    }
    drawColText(65.0f, 679.0f, prog.str() + "   |   TIE-BREAK: Points > Wins > Sum Pos > Fastest Lap > Racer ID",
                11, sf::Color(255, 215, 50), false, true);
}

} // namespace src

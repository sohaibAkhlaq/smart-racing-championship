#include "screens/CircuitSelectScreen.hpp"
#include "screens/RenderUtils.hpp"
#include "screens/AudioManager.hpp"
#include "core/CircuitLoader.hpp"
#include <algorithm>
#include <cmath>
#include <unordered_map>

namespace src {

namespace {
    const sf::FloatRect kBackMenuBtn(22.0f, 16.0f, 128.0f, 36.0f);
    const sf::FloatRect kStartRaceBtn(1062.0f, 16.0f, 196.0f, 36.0f);

    sf::FloatRect getCardRect(int idx) {
        // Original 3 balanced cards spanning X: 34 .. 1246
        const float w = 386.0f;
        const float gap = 27.0f;
        return sf::FloatRect(34.0f + idx * (w + gap), 92.0f, w, 548.0f);
    }

    sf::FloatRect getCardActionBtnRect(int idx) {
        sf::FloatRect c = getCardRect(idx);
        return sf::FloatRect(c.left + 16.0f, c.top + c.height - 54.0f, c.width - 32.0f, 40.0f);
    }

    void drawCyberButton(sf::RenderTarget& target,
                         const sf::FloatRect& bounds,
                         const std::string& label,
                         bool hovered,
                         sf::Color topCol,
                         sf::Color botCol,
                         sf::Color borderCol,
                         sf::Color textCol,
                         const sf::Font& font,
                         unsigned int charSize = 13,
                         float radius = 5.0f,
                         const std::string& iconType = "") {
        float x = bounds.left, y = bounds.top, w = bounds.width, h = bounds.height;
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

        sf::ConvexShape shadow = RenderUtils::createRoundedRect(x + 2.0f, y + 3.0f, w, h, radius);
        shadow.setFillColor(sf::Color(0, 0, 0, 145));
        target.draw(shadow);

        sf::ConvexShape base = RenderUtils::createRoundedRect(x, y, w, h, radius);
        base.setFillColor(botCol);
        base.setOutlineColor(borderCol);
        base.setOutlineThickness(1.5f);
        target.draw(base);

        sf::ConvexShape topHalf = RenderUtils::createRoundedRect(x + 1.0f, y + 1.0f, w - 2.0f, (h - 2.0f) * 0.5f, radius * 0.7f);
        topHalf.setFillColor(topCol);
        target.draw(topHalf);

        sf::RectangleShape lip(sf::Vector2f(w - radius * 2.0f, 1.2f));
        lip.setPosition(x + radius, y + 1.5f);
        lip.setFillColor(sf::Color(255, 255, 255, 85));
        target.draw(lip);

        sf::Text txt(label, font, charSize);
        txt.setStyle(sf::Text::Bold);
        sf::FloatRect tb = txt.getLocalBounds();

        if (!iconType.empty()) {
            float iconSize = static_cast<float>(charSize) * 0.95f;
            float totalW = iconSize + (label.empty() ? 0.0f : (6.0f + tb.width));
            float startX = x + (w - totalW) * 0.5f;
            RenderUtils::drawVectorIcon(target, iconType, startX + iconSize * 0.5f, y + h * 0.5f, iconSize, textCol);
            if (!label.empty()) {
                float tx = startX + iconSize + 6.0f;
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

    void drawMiniSegment(sf::RenderTarget& target, sf::Vector2f a, sf::Vector2f b, float th, sf::Color col) {
        float dx = b.x - a.x, dy = b.y - a.y, len = std::hypot(dx, dy);
        if (len < 1e-3f) return;
        sf::RectangleShape seg(sf::Vector2f(len, th));
        seg.setOrigin(0.0f, th * 0.5f);
        seg.setPosition(a);
        seg.setRotation(std::atan2(dy, dx) * 180.0f / 3.14159265f);
        seg.setFillColor(col);
        target.draw(seg);
    }
} // namespace

CircuitSelectScreen::CircuitSelectScreen() {
    loadCircuitMetadata();
}

void CircuitSelectScreen::loadCircuitMetadata() {
    circuits_.clear();
    struct Spec {
        const char* circuitPath;
        const char* eventsPath;
        const char* badge;
        const char* subtitle;
        const char* diff;
        const char* texKey;
        const char* b1;
        const char* b2;
        sf::Color accent;
        int intensity;
    };
    const Spec specs[3] = {
        {
            "config/circuits/track1_monza.json", "config/events/events_track1.json",
            "CIRCUIT 01", "HIGH-SPEED GRAND PRIX RING", "BALANCED PRO", "circuit_monza",
            "Multi-tier flyover overpasses & dual roundabouts.",
            "Fast outer straights reward A* and Economy tuning.",
            sf::Color(0, 215, 255), 3
        },
        {
            "config/circuits/track2_canyon.json", "config/events/events_track2.json",
            "CIRCUIT 02", "SWITCHBACK BRIDGE ARENA", "TECHNICAL", "circuit_canyon",
            "Blocked risk shortcuts with steep bridge detours.",
            "Strategic refuel timing separates winners cleanly.",
            sf::Color(255, 170, 50), 4
        },
        {
            "config/circuits/track3_city.json", "config/events/events_track3.json",
            "CIRCUIT 03", "NEON METROPOLIS STREET GP", "HIGH TEMPO", "circuit_city",
            "Dense urban grid intersections & rapid blockages.",
            "Dynamic Dijkstra rerouting shines under pressure.",
            sf::Color(55, 235, 145), 5
        }
    };

    for (int i = 0; i < 3; ++i) {
        CircuitCardMeta meta;
        meta.index = i;
        meta.badgeCode = specs[i].badge;
        meta.subtitle = specs[i].subtitle;
        meta.difficultyTag = specs[i].diff;
        meta.textureKey = specs[i].texKey;
        meta.blurbLine1 = specs[i].b1;
        meta.blurbLine2 = specs[i].b2;
        meta.accentCol = specs[i].accent;
        meta.intensityPips = specs[i].intensity;

        CircuitInfo info;
        if (CircuitLoader::loadCircuit(specs[i].circuitPath, specs[i].eventsPath, info)) {
            meta.title = info.name;
            meta.laps = info.laps;
            meta.vertices = info.graph.getVertexCount();
            meta.edges = info.graph.getEdgeCount();

            const auto& vs = info.graph.getAllVertices();
            double mnX = 1e18, mxX = -1e18, mnY = 1e18, mxY = -1e18;
            for (const auto& v : vs) {
                mnX = std::min(mnX, v.x); mxX = std::max(mxX, v.x);
                mnY = std::min(mnY, v.y); mxY = std::max(mxY, v.y);
            }
            double span = std::max({1.0, mxX - mnX, mxY - mnY});
            double offX = (span - (mxX - mnX)) * 0.5;
            double offY = (span - (mxY - mnY)) * 0.5;

            std::unordered_map<int, size_t> vToIdx;
            for (const auto& v : vs) {
                if (v.checkpointOrder >= 1) ++meta.checkpoints;
                if (v.type == VertexType::FuelStation) ++meta.fuelStations;
                if (v.type == VertexType::NitroPickup) ++meta.nitroPickups;
                vToIdx[v.id] = meta.miniVerts.size();
                meta.miniVerts.push_back({
                    static_cast<float>((v.x - mnX + offX) / span),
                    static_cast<float>((v.y - mnY + offY) / span),
                    v.type == VertexType::Start,
                    v.checkpointOrder >= 1
                });
            }
            for (const auto& e : info.graph.getAllEdges()) {
                auto a = vToIdx.find(e.from), b = vToIdx.find(e.to);
                if (a != vToIdx.end() && b != vToIdx.end()) {
                    meta.miniEdges.push_back({a->second, b->second, e.isShortcut});
                }
            }
        } else {
            meta.title = (i == 0) ? "Monza Grand Prix Ring" : (i == 1 ? "Canyon Ridge Raceway" : "Cyber City GP");
        }
        circuits_.push_back(std::move(meta));
    }
}

void CircuitSelectScreen::handleEvent(const sf::Event& event) {
    if (event.type == sf::Event::MouseMoved) {
        mousePos_ = sf::Vector2i(event.mouseMove.x, event.mouseMove.y);
        sf::Vector2f mPos(static_cast<float>(mousePos_.x), static_cast<float>(mousePos_.y));
        hoveredCard_ = -1;
        for (int i = 0; i < 3; ++i) {
            if (getCardRect(i).contains(mPos)) {
                hoveredCard_ = i;
                break;
            }
        }
    } else if (event.type == sf::Event::KeyPressed) {
        if (event.key.code == sf::Keyboard::Escape) {
            nextScreen_ = ScreenType::MainMenu;
        } else if (event.key.code == sf::Keyboard::Left || event.key.code == sf::Keyboard::A) {
            selectedCircuit_ = (selectedCircuit_ + 2) % 3;
        } else if (event.key.code == sf::Keyboard::Right || event.key.code == sf::Keyboard::D) {
            selectedCircuit_ = (selectedCircuit_ + 1) % 3;
        } else if (event.key.code == sf::Keyboard::Num1) {
            selectedCircuit_ = 0;
        } else if (event.key.code == sf::Keyboard::Num2) {
            selectedCircuit_ = 1;
        } else if (event.key.code == sf::Keyboard::Num3) {
            selectedCircuit_ = 2;
        } else if (event.key.code == sf::Keyboard::Enter || event.key.code == sf::Keyboard::Space) {
            nextScreen_ = ScreenType::Racing;
        }
    } else if (event.type == sf::Event::MouseButtonPressed && event.mouseButton.button == sf::Mouse::Left) {
        sf::Vector2f mPos(static_cast<float>(event.mouseButton.x), static_cast<float>(event.mouseButton.y));
        if (kBackMenuBtn.contains(mPos)) {
            AudioManager::instance().playClick();
            nextScreen_ = ScreenType::MainMenu;
            return;
        }
        if (kStartRaceBtn.contains(mPos)) {
            AudioManager::instance().playClick();
            nextScreen_ = ScreenType::Racing;
            return;
        }
        for (int i = 0; i < 3; ++i) {
            if (getCardActionBtnRect(i).contains(mPos)) {
                AudioManager::instance().playClick();
                selectedCircuit_ = i;
                nextScreen_ = ScreenType::Racing;
                return;
            }
            if (getCardRect(i).contains(mPos)) {
                AudioManager::instance().playClick();
                if (selectedCircuit_ == i) {
                    nextScreen_ = ScreenType::Racing;
                } else {
                    selectedCircuit_ = i;
                }
                return;
            }
        }
    }
}

void CircuitSelectScreen::update(double dt) {
    animTimer_ += static_cast<float>(dt);
    for (int i = 0; i < 3; ++i) {
        bool hot = (i == selectedCircuit_ || i == hoveredCard_);
        float target = hot ? 1.0f : 0.0f;
        hoverAnim_[i] += (target - hoverAnim_[i]) * std::min(1.0f, static_cast<float>(dt) * 10.0f);
    }
}

void CircuitSelectScreen::render(sf::RenderTarget& target) {
    target.clear(sf::Color(15, 19, 27));
    auto& ru = RenderUtils::instance();
    sf::Vector2f mPos(static_cast<float>(mousePos_.x), static_cast<float>(mousePos_.y));

    const sf::Texture* bgTex = ru.getTexture("game_bg");
    if (bgTex) {
        sf::Sprite bgSp(*bgTex);
        bgSp.setPosition(0.0f, 0.0f);
        target.draw(bgSp);
    }
    sf::RectangleShape bgDim(sf::Vector2f(1280.0f, 720.0f));
    bgDim.setFillColor(sf::Color(11, 16, 25, 155));
    target.draw(bgDim);

    // Subtle telemetry grid (original screen theme)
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

    // Top Navigation Bar (original UI preserved)
    sf::RectangleShape topBar(sf::Vector2f(1280.0f, 68.0f));
    topBar.setFillColor(sf::Color(13, 18, 26, 245));
    target.draw(topBar);
    sf::RectangleShape topAccent(sf::Vector2f(1280.0f, 2.0f));
    topAccent.setPosition(0.0f, 66.0f);
    topAccent.setFillColor(sf::Color(0, 205, 250, 200));
    target.draw(topAccent);

    drawCyberButton(target, kBackMenuBtn, "MAIN MENU", kBackMenuBtn.contains(mPos),
                    sf::Color(28, 75, 130), sf::Color(14, 45, 82), sf::Color(0, 180, 240),
                    sf::Color::White, ru.getMainFont(), 12, 5.0f, "arrow_left");

    sf::Text header("QUICK RACE: SELECT YOUR CIRCUIT", ru.getMainFont(), 24);
    header.setStyle(sf::Text::Bold);
    header.setFillColor(sf::Color(235, 248, 255));
    sf::FloatRect hb = header.getLocalBounds();
    header.setPosition(640.0f - (hb.width * 0.5f + hb.left), 19.0f);
    target.draw(header);

    drawCyberButton(target, kStartRaceBtn, "LAUNCH RACE", kStartRaceBtn.contains(mPos),
                    sf::Color(26, 155, 82), sf::Color(14, 92, 48), sf::Color(60, 245, 140),
                    sf::Color::White, ru.getMainFont(), 13, 5.0f, "arrow_right");

    // -------------------------------------------------------------------------
    // Restyled 3 Balanced Cyber-Motorsport Circuit Cards (Original Positions)
    // -------------------------------------------------------------------------
    for (int i = 0; i < 3 && i < static_cast<int>(circuits_.size()); ++i) {
        const auto& c = circuits_[i];
        const bool isSel = (i == selectedCircuit_);
        const bool isHov = (i == hoveredCard_);
        const float hAmt = hoverAnim_[i];
        const float lift = hAmt * 6.0f;
        sf::FloatRect rect = getCardRect(i);
        const float cx = rect.left;
        const float cy = rect.top - lift;
        const float cw = rect.width;
        const float ch = rect.height;

        // 1. Ambient pulsing neon selection aura + deep drop shadow
        if (isSel || isHov) {
            float pulse = isSel ? (0.65f + 0.35f * std::sin(animTimer_ * 4.0f)) : 0.45f;
            sf::ConvexShape aura = RenderUtils::createRoundedRect(cx - 4.0f, cy - 4.0f, cw + 8.0f, ch + 8.0f, 13.0f);
            aura.setFillColor(sf::Color(c.accentCol.r, c.accentCol.g, c.accentCol.b,
                                        static_cast<sf::Uint8>((isSel ? 46.0f : 26.0f) * pulse)));
            target.draw(aura);
        }
        sf::ConvexShape shadow = RenderUtils::createRoundedRect(cx + 4.0f, cy + 8.0f + lift, cw, ch, 11.0f);
        shadow.setFillColor(sf::Color(0, 0, 0, 170));
        target.draw(shadow);

        // 2. Card Beveled Obsidian Chassis & Specular Lip
        sf::ConvexShape card = RenderUtils::createRoundedRect(cx, cy, cw, ch, 11.0f);
        card.setFillColor(isSel ? sf::Color(17, 26, 42, 250) : sf::Color(13, 19, 31, 238));
        card.setOutlineColor(isSel ? c.accentCol : (isHov ? sf::Color(86, 118, 158) : sf::Color(46, 64, 94)));
        card.setOutlineThickness(isSel ? 2.4f : 1.4f);
        target.draw(card);

        // Soft tinted header gradient zone inside card top
        sf::ConvexShape hdrTint = RenderUtils::createRoundedRect(cx + 1.5f, cy + 1.5f, cw - 3.0f, 44.0f, 9.5f);
        hdrTint.setFillColor(sf::Color(c.accentCol.r, c.accentCol.g, c.accentCol.b, isSel ? 26 : 12));
        target.draw(hdrTint);

        // Top glossy bar + bright specular reflection line
        sf::ConvexShape stripe = RenderUtils::createRoundedRect(cx + 10.0f, cy + 3.0f, cw - 20.0f, 4.0f, 2.0f);
        stripe.setFillColor(isSel ? c.accentCol : sf::Color(c.accentCol.r, c.accentCol.g, c.accentCol.b, 125));
        target.draw(stripe);

        sf::RectangleShape topSpec(sf::Vector2f(cw - 24.0f, 1.0f));
        topSpec.setPosition(cx + 12.0f, cy + 1.2f);
        topSpec.setFillColor(sf::Color(255, 255, 255, isSel ? 120 : 55));
        target.draw(topSpec);

        // 3. Top Badges Row (CIRCUIT XX badge + Intensity Pips + Difficulty Pill)
        sf::ConvexShape codePill = RenderUtils::createRoundedRect(cx + 14.0f, cy + 14.0f, 98.0f, 24.0f, 5.0f);
        codePill.setFillColor(isSel ? sf::Color(c.accentCol.r / 5, c.accentCol.g / 5, c.accentCol.b / 5, 240) : sf::Color(10, 15, 24));
        codePill.setOutlineColor(c.accentCol);
        codePill.setOutlineThickness(1.3f);
        target.draw(codePill);
        sf::Text codeTxt(c.badgeCode, ru.getMonoFont(), 11);
        codeTxt.setStyle(sf::Text::Bold);
        codeTxt.setFillColor(c.accentCol);
        codeTxt.setPosition(cx + 22.0f, cy + 18.0f);
        target.draw(codeTxt);

        // Sleek 5-pip intensity rating next to CIRCUIT badge
        for (int p = 0; p < 5; ++p) {
            sf::RectangleShape pip(sf::Vector2f(8.0f, 6.0f));
            pip.setPosition(cx + 122.0f + p * 11.0f, cy + 23.0f);
            pip.setFillColor(p < c.intensityPips ? c.accentCol : sf::Color(32, 46, 68));
            target.draw(pip);
        }

        // Right Difficulty Pill
        sf::Text diffTxt(c.difficultyTag, ru.getMonoFont(), 10);
        diffTxt.setStyle(sf::Text::Bold);
        sf::FloatRect db = diffTxt.getLocalBounds();
        float dpW = db.width + 16.0f;
        sf::ConvexShape diffPill = RenderUtils::createRoundedRect(cx + cw - dpW - 14.0f, cy + 14.0f, dpW, 24.0f, 5.0f);
        diffPill.setFillColor(isSel ? sf::Color(44, 34, 14, 225) : sf::Color(12, 18, 28, 220));
        diffPill.setOutlineColor(isSel ? sf::Color(255, 210, 65) : sf::Color(60, 82, 114));
        diffPill.setOutlineThickness(1.1f);
        target.draw(diffPill);
        diffTxt.setFillColor(isSel ? sf::Color(255, 225, 85) : sf::Color(168, 192, 220));
        diffTxt.setPosition(cx + cw - dpW - 14.0f + 8.0f, cy + 19.0f);
        target.draw(diffTxt);

        // 4. Stylized 16:9 Artwork Frame with Vignette + Mini Track Radar Overlay
        const float imgX = cx + 12.0f, imgY = cy + 48.0f, imgW = cw - 24.0f, imgH = 198.0f;
        sf::RectangleShape imgBg(sf::Vector2f(imgW, imgH));
        imgBg.setPosition(imgX, imgY);
        imgBg.setFillColor(sf::Color(8, 12, 20));
        target.draw(imgBg);

        if (const sf::Texture* artTex = ru.getTexture(c.textureKey)) {
            sf::Sprite sp(*artTex);
            float tw = static_cast<float>(artTex->getSize().x);
            float th = static_cast<float>(artTex->getSize().y);
            float zoom = 1.0f + 0.03f * hAmt;
            float scale = std::max(imgW / tw, imgH / th) * zoom;
            int cropW = std::min(static_cast<int>(tw), static_cast<int>(imgW / scale));
            int cropH = std::min(static_cast<int>(th), static_cast<int>(imgH / scale));
            int cropX = std::max(0, static_cast<int>((tw - cropW) * 0.5f));
            int cropY = std::max(0, static_cast<int>((th - cropH) * 0.5f));
            sp.setTextureRect(sf::IntRect(cropX, cropY, std::max(1, cropW), std::max(1, cropH)));
            sp.setScale(imgW / std::max(1.0f, static_cast<float>(cropW)),
                        imgH / std::max(1.0f, static_cast<float>(cropH)));
            sp.setPosition(imgX, imgY);
            if (!isSel && !isHov) sp.setColor(sf::Color(218, 224, 236));
            target.draw(sp);
        }

        // Smooth multi-band bottom vignette blending art seamlessly into card title
        for (int b = 0; b < 4; ++b) {
            float bh = 18.0f;
            sf::RectangleShape band(sf::Vector2f(imgW, bh));
            band.setPosition(imgX, imgY + imgH - (4 - b) * bh);
            band.setFillColor(sf::Color(11, 16, 26, static_cast<sf::Uint8>(38 * (b + 1))));
            target.draw(band);
        }

        // Mini Translucent Vector Graph Blueprint Stamp in Upper-Right of Photo
        const float mmSize = 58.0f;
        const float mmX = imgX + imgW - mmSize - 8.0f;
        const float mmY = imgY + 8.0f;
        sf::ConvexShape mmBox = RenderUtils::createRoundedRect(mmX, mmY, mmSize, mmSize, 6.0f);
        mmBox.setFillColor(sf::Color(8, 13, 24, 212));
        mmBox.setOutlineColor(c.accentCol);
        mmBox.setOutlineThickness(1.1f);
        target.draw(mmBox);

        auto mapMini = [&](float nx, float ny) -> sf::Vector2f {
            const float pad = 8.0f;
            const float in = mmSize - 2.0f * pad;
            return sf::Vector2f(mmX + pad + nx * in, mmY + pad + ny * in);
        };
        for (const auto& e : c.miniEdges) {
            if (e.a >= c.miniVerts.size() || e.b >= c.miniVerts.size()) continue;
            drawMiniSegment(target, mapMini(c.miniVerts[e.a].nx, c.miniVerts[e.a].ny),
                            mapMini(c.miniVerts[e.b].nx, c.miniVerts[e.b].ny),
                            1.1f, e.isShortcut ? sf::Color(200, 110, 255, 195) : sf::Color(135, 175, 215, 185));
        }
        for (const auto& v : c.miniVerts) {
            if (!v.isStart && !v.isCheckpoint) continue;
            sf::CircleShape nd(v.isStart ? 2.4f : 1.7f);
            nd.setOrigin(nd.getRadius(), nd.getRadius());
            nd.setPosition(mapMini(v.nx, v.ny));
            nd.setFillColor(v.isStart ? sf::Color(65, 240, 130) : c.accentCol);
            target.draw(nd);
        }

        sf::RectangleShape imgFrame(sf::Vector2f(imgW, imgH));
        imgFrame.setPosition(imgX, imgY);
        imgFrame.setFillColor(sf::Color::Transparent);
        imgFrame.setOutlineColor(isSel ? c.accentCol : sf::Color(60, 82, 114));
        imgFrame.setOutlineThickness(1.6f);
        target.draw(imgFrame);

        // 5. Crisp Title & Subtitle Plaque + Glowing Divider Line
        sf::Text titleT(c.title, ru.getMainFont(), 21);
        titleT.setStyle(sf::Text::Bold);
        titleT.setFillColor(sf::Color::White);
        titleT.setPosition(cx + 16.0f, cy + 256.0f);
        target.draw(titleT);

        sf::Text subT(c.subtitle, ru.getMonoFont(), 11);
        subT.setStyle(sf::Text::Bold);
        subT.setFillColor(c.accentCol);
        subT.setPosition(cx + 16.0f, cy + 284.0f);
        target.draw(subT);

        sf::RectangleShape titleRule(sf::Vector2f(cw - 32.0f, 1.2f));
        titleRule.setPosition(cx + 16.0f, cy + 305.0f);
        titleRule.setFillColor(sf::Color(c.accentCol.r, c.accentCol.g, c.accentCol.b, isSel ? 120 : 55));
        target.draw(titleRule);

        // 6. Styled 2x2 Frosted Telemetry Chips with Colored Left Accent Bars
        auto drawStat = [&](float sx, float sy, float sw, const std::string& lbl, const std::string& val, sf::Color vc) {
            sf::ConvexShape b = RenderUtils::createRoundedRect(sx, sy, sw, 46.0f, 5.0f);
            b.setFillColor(sf::Color(11, 16, 26));
            b.setOutlineColor(sf::Color(42, 60, 88));
            b.setOutlineThickness(1.0f);
            target.draw(b);

            sf::ConvexShape bar = RenderUtils::createRoundedRect(sx + 1.5f, sy + 5.0f, 3.5f, 36.0f, 1.5f);
            bar.setFillColor(vc);
            target.draw(bar);

            sf::Text l(lbl, ru.getMainFont(), 9);
            l.setFillColor(sf::Color(148, 170, 198));
            l.setPosition(sx + 12.0f, sy + 6.0f);
            target.draw(l);

            sf::Text v(val, ru.getMonoFont(), 14);
            v.setStyle(sf::Text::Bold);
            v.setFillColor(vc);
            v.setPosition(sx + 12.0f, sy + 21.0f);
            target.draw(v);
        };

        const float chipW = (cw - 44.0f) * 0.5f;
        drawStat(cx + 16.0f,         cy + 314.0f, chipW, "RACE FORMAT",    std::to_string(c.laps) + " Laps", sf::Color::White);
        drawStat(cx + 28.0f + chipW, cy + 314.0f, chipW, "CHECKPOINTS",    std::to_string(c.checkpoints) + " Gates", c.accentCol);
        drawStat(cx + 16.0f,         cy + 368.0f, chipW, "GRAPH TOPOLOGY", std::to_string(c.vertices) + "V / " + std::to_string(c.edges) + "E", sf::Color(255, 210, 60));
        drawStat(cx + 28.0f + chipW, cy + 368.0f, chipW, "PIT & NITRO",    std::to_string(c.fuelStations) + " Pit / " + std::to_string(c.nitroPickups) + " Boost", sf::Color(70, 240, 150));

        // 7. Recessed Circuit Briefing Card
        sf::ConvexShape briefBox = RenderUtils::createRoundedRect(cx + 16.0f, cy + 424.0f, cw - 32.0f, 56.0f, 6.0f);
        briefBox.setFillColor(sf::Color(10, 15, 24));
        briefBox.setOutlineColor(sf::Color(c.accentCol.r, c.accentCol.g, c.accentCol.b, isSel ? 95 : 42));
        briefBox.setOutlineThickness(1.0f);
        target.draw(briefBox);

        sf::Text d1(c.blurbLine1, ru.getMainFont(), 12);
        d1.setFillColor(sf::Color(215, 228, 244));
        d1.setPosition(cx + 26.0f, cy + 432.0f);
        target.draw(d1);

        sf::Text d2(c.blurbLine2, ru.getMainFont(), 12);
        d2.setFillColor(sf::Color(156, 182, 208));
        d2.setPosition(cx + 26.0f, cy + 452.0f);
        target.draw(d2);

        // 8. Glowing 3D Beveled Card Action Button
        sf::FloatRect btnR = getCardActionBtnRect(i);
        btnR.top -= lift;
        bool btnHovered = btnR.contains(mPos);
        if (isSel) {
            sf::ConvexShape btnAura = RenderUtils::createRoundedRect(btnR.left - 2.0f, btnR.top - 2.0f,
                                                                      btnR.width + 4.0f, btnR.height + 4.0f, 7.0f);
            btnAura.setFillColor(sf::Color(70, 250, 150, btnHovered ? 90 : 42));
            target.draw(btnAura);
        }
        drawCyberButton(target, btnR, isSel ? "RACE THIS CIRCUIT" : "SELECT CIRCUIT", btnHovered,
                        isSel ? sf::Color(28, 165, 86) : sf::Color(28, 56, 92),
                        isSel ? sf::Color(14, 96, 50) : sf::Color(15, 32, 56),
                        isSel ? sf::Color(75, 250, 155) : c.accentCol,
                        sf::Color::White, ru.getMainFont(), 13, 6.0f, isSel ? "play" : "flag");
    }

    // Footer instruction bar (original layout & theme preserved)
    sf::ConvexShape foot = RenderUtils::createRoundedRect(34.0f, 656.0f, 1212.0f, 40.0f, 6.0f);
    foot.setFillColor(sf::Color(14, 20, 32, 235));
    foot.setOutlineColor(sf::Color(40, 58, 84));
    foot.setOutlineThickness(1.2f);
    target.draw(foot);

    sf::Text fTxt("Click any circuit card to preview & select (double-click or LAUNCH RACE to start)   |   Keys: [LEFT / RIGHT] or [1 / 2 / 3]   |   [ENTER] Race   |   [ESC] Menu",
                  ru.getMainFont(), 12);
    fTxt.setFillColor(sf::Color(180, 208, 232));
    sf::FloatRect fb = fTxt.getLocalBounds();
    fTxt.setPosition(640.0f - (fb.width * 0.5f + fb.left), 668.0f);
    target.draw(fTxt);
}

} // namespace src

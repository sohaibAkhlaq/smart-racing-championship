#include "screens/RenderUtils.hpp"
#include <iostream>
#include <cmath>
#include <sstream>
#include <iomanip>

namespace src {

RenderUtils& RenderUtils::instance() {
    static RenderUtils inst;
    return inst;
}

sf::ConvexShape RenderUtils::createRoundedRect(float x, float y, float w, float h, float radius, int pointsPerCorner) {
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

void RenderUtils::drawRoundedMapBorderAndMask(sf::RenderTarget& target, float x, float y, float w, float h, float r,
                                              const sf::Texture* bgTex, sf::Color borderColor, float borderThick) {
    const int segments = 16;
    sf::Color tint(255, 255, 255, 255);
    sf::RenderStates states;
    if (bgTex) states.texture = bgTex;

    // Helper for a single corner outside wedge
    auto drawCornerWedge = [&](float cornerX, float cornerY, float centerX, float centerY, float startAngleRad, float endAngleRad) {
        sf::VertexArray va(sf::TriangleFan, segments + 2);
        va[0].position = sf::Vector2f(cornerX, cornerY);
        va[0].texCoords = sf::Vector2f(cornerX, cornerY);
        va[0].color = tint;

        for (int i = 0; i <= segments; ++i) {
            float frac = static_cast<float>(i) / static_cast<float>(segments);
            float angle = startAngleRad + frac * (endAngleRad - startAngleRad);
            float px = centerX + r * std::cos(angle);
            float py = centerY + r * std::sin(angle);
            va[i + 1].position = sf::Vector2f(px, py);
            va[i + 1].texCoords = sf::Vector2f(px, py);
            va[i + 1].color = tint;
        }
        target.draw(va, states);

        // Soft arena tint matching arenaBackdrop
        sf::VertexArray vaTint(sf::TriangleFan, segments + 2);
        sf::Color dim(10, 16, 26, 60);
        vaTint[0].position = sf::Vector2f(cornerX, cornerY);
        vaTint[0].color = dim;
        for (int i = 0; i <= segments; ++i) {
            float frac = static_cast<float>(i) / static_cast<float>(segments);
            float angle = startAngleRad + frac * (endAngleRad - startAngleRad);
            float px = centerX + r * std::cos(angle);
            float py = centerY + r * std::sin(angle);
            vaTint[i + 1].position = sf::Vector2f(px, py);
            vaTint[i + 1].color = dim;
        }
        target.draw(vaTint);
    };

    const float PI = 3.14159265358979323846f;
    drawCornerWedge(x, y, x + r, y + r, PI, 1.5f * PI);
    drawCornerWedge(x + w, y, x + w - r, y + r, 1.5f * PI, 2.0f * PI);
    drawCornerWedge(x + w, y + h, x + w - r, y + h - r, 0.0f, 0.5f * PI);
    drawCornerWedge(x, y + h, x + r, y + h - r, 0.5f * PI, PI);

    // Sleek perimeter rounded border hugging map
    sf::ConvexShape border = createRoundedRect(x, y, w, h, r);
    border.setFillColor(sf::Color::Transparent);
    border.setOutlineColor(borderColor);
    border.setOutlineThickness(borderThick);
    target.draw(border);
}

void RenderUtils::drawVectorIcon(sf::RenderTarget& target, const std::string& iconType, float cx, float cy, float size, sf::Color color) {
    float s = size * 0.5f;

    if (iconType == "arrow_left" || iconType == "back") {
        sf::ConvexShape arrow(3);
        arrow.setPoint(0, sf::Vector2f(cx - s * 0.8f, cy));
        arrow.setPoint(1, sf::Vector2f(cx + s * 0.5f, cy - s * 0.7f));
        arrow.setPoint(2, sf::Vector2f(cx + s * 0.5f, cy + s * 0.7f));
        arrow.setFillColor(color);
        target.draw(arrow);
    } else if (iconType == "arrow_right" || iconType == "next") {
        sf::ConvexShape arrow(3);
        arrow.setPoint(0, sf::Vector2f(cx + s * 0.8f, cy));
        arrow.setPoint(1, sf::Vector2f(cx - s * 0.5f, cy - s * 0.7f));
        arrow.setPoint(2, sf::Vector2f(cx - s * 0.5f, cy + s * 0.7f));
        arrow.setFillColor(color);
        target.draw(arrow);
    } else if (iconType == "pause") {
        float bw = s * 0.45f;
        float bh = s * 1.5f;
        sf::RectangleShape b1(sf::Vector2f(bw, bh));
        b1.setOrigin(bw * 0.5f, bh * 0.5f);
        b1.setPosition(cx - s * 0.45f, cy);
        b1.setFillColor(color);
        target.draw(b1);

        sf::RectangleShape b2(sf::Vector2f(bw, bh));
        b2.setOrigin(bw * 0.5f, bh * 0.5f);
        b2.setPosition(cx + s * 0.45f, cy);
        b2.setFillColor(color);
        target.draw(b2);
    } else if (iconType == "play") {
        sf::ConvexShape tri(3);
        tri.setPoint(0, sf::Vector2f(cx - s * 0.6f, cy - s * 0.8f));
        tri.setPoint(1, sf::Vector2f(cx + s * 0.8f, cy));
        tri.setPoint(2, sf::Vector2f(cx - s * 0.6f, cy + s * 0.8f));
        tri.setFillColor(color);
        target.draw(tri);
    } else if (iconType == "restart" || iconType == "refresh") {
        const int arcPts = 12;
        const float r = s * 0.75f;
        sf::VertexArray arc(sf::LineStrip, arcPts + 1);
        for (int i = 0; i <= arcPts; ++i) {
            float a = -0.5f * 3.14159f + (1.65f * 3.14159f) * (static_cast<float>(i) / arcPts);
            arc[i].position = sf::Vector2f(cx + r * std::cos(a), cy + r * std::sin(a));
            arc[i].color = color;
        }
        target.draw(arc);

        sf::ConvexShape tip(3);
        tip.setPoint(0, sf::Vector2f(cx + r + s * 0.4f, cy - s * 0.3f));
        tip.setPoint(1, sf::Vector2f(cx + r, cy + s * 0.4f));
        tip.setPoint(2, sf::Vector2f(cx + r - s * 0.4f, cy - s * 0.3f));
        tip.setFillColor(color);
        target.draw(tip);
    } else if (iconType == "lightning" || iconType == "nitro" || iconType == "astar") {
        sf::ConvexShape bolt(6);
        bolt.setPoint(0, sf::Vector2f(cx + s * 0.15f, cy - s * 0.95f));
        bolt.setPoint(1, sf::Vector2f(cx - s * 0.65f, cy + s * 0.05f));
        bolt.setPoint(2, sf::Vector2f(cx - s * 0.1f,  cy + s * 0.05f));
        bolt.setPoint(3, sf::Vector2f(cx - s * 0.2f,  cy + s * 0.95f));
        bolt.setPoint(4, sf::Vector2f(cx + s * 0.65f, cy - s * 0.05f));
        bolt.setPoint(5, sf::Vector2f(cx + s * 0.1f,  cy - s * 0.05f));
        bolt.setFillColor(color);
        target.draw(bolt);
    } else if (iconType == "star" || iconType == "dijkstra") {
        sf::ConvexShape star(10);
        const float rOut = s * 0.9f;
        const float rIn = s * 0.42f;
        const float pi = 3.14159265f;
        for (int i = 0; i < 10; ++i) {
            float r = (i % 2 == 0) ? rOut : rIn;
            float a = -pi * 0.5f + static_cast<float>(i) * (pi / 5.0f);
            star.setPoint(i, sf::Vector2f(cx + r * std::cos(a), cy + r * std::sin(a)));
        }
        star.setFillColor(color);
        target.draw(star);
    } else if (iconType == "branch" || iconType == "bfs") {
        sf::CircleShape root(s * 0.3f);
        root.setOrigin(s * 0.3f, s * 0.3f);
        root.setPosition(cx - s * 0.5f, cy);
        root.setFillColor(color);
        target.draw(root);

        sf::CircleShape topLeaf(s * 0.25f);
        topLeaf.setOrigin(s * 0.25f, s * 0.25f);
        topLeaf.setPosition(cx + s * 0.5f, cy - s * 0.55f);
        topLeaf.setFillColor(color);
        target.draw(topLeaf);

        sf::CircleShape botLeaf(s * 0.25f);
        botLeaf.setOrigin(s * 0.25f, s * 0.25f);
        botLeaf.setPosition(cx + s * 0.5f, cy + s * 0.55f);
        botLeaf.setFillColor(color);
        target.draw(botLeaf);

        sf::VertexArray l1(sf::Lines, 2);
        l1[0].position = sf::Vector2f(cx - s * 0.5f, cy);
        l1[1].position = sf::Vector2f(cx + s * 0.5f, cy - s * 0.55f);
        l1[0].color = l1[1].color = color;
        target.draw(l1);

        sf::VertexArray l2(sf::Lines, 2);
        l2[0].position = sf::Vector2f(cx - s * 0.5f, cy);
        l2[1].position = sf::Vector2f(cx + s * 0.5f, cy + s * 0.55f);
        l2[0].color = l2[1].color = color;
        target.draw(l2);
    } else if (iconType == "tree" || iconType == "dfs") {
        sf::CircleShape rNode(s * 0.3f);
        rNode.setOrigin(s * 0.3f, s * 0.3f);
        rNode.setPosition(cx, cy - s * 0.6f);
        rNode.setFillColor(color);
        target.draw(rNode);

        sf::CircleShape c1(s * 0.25f);
        c1.setOrigin(s * 0.25f, s * 0.25f);
        c1.setPosition(cx - s * 0.55f, cy + s * 0.55f);
        c1.setFillColor(color);
        target.draw(c1);

        sf::CircleShape c2(s * 0.25f);
        c2.setOrigin(s * 0.25f, s * 0.25f);
        c2.setPosition(cx + s * 0.55f, cy + s * 0.55f);
        c2.setFillColor(color);
        target.draw(c2);

        sf::VertexArray lines(sf::Lines, 4);
        lines[0].position = sf::Vector2f(cx, cy - s * 0.6f);
        lines[1].position = sf::Vector2f(cx - s * 0.55f, cy + s * 0.55f);
        lines[2].position = sf::Vector2f(cx, cy - s * 0.6f);
        lines[3].position = sf::Vector2f(cx + s * 0.55f, cy + s * 0.55f);
        for (int i = 0; i < 4; ++i) lines[i].color = color;
        target.draw(lines);
    } else if (iconType == "fuel" || iconType == "refuel") {
        sf::CircleShape drop(s * 0.6f);
        drop.setOrigin(s * 0.6f, s * 0.6f);
        drop.setPosition(cx, cy + s * 0.25f);
        drop.setFillColor(color);
        target.draw(drop);

        sf::ConvexShape tip(3);
        tip.setPoint(0, sf::Vector2f(cx - s * 0.55f, cy + s * 0.2f));
        tip.setPoint(1, sf::Vector2f(cx + s * 0.55f, cy + s * 0.2f));
        tip.setPoint(2, sf::Vector2f(cx, cy - s * 0.85f));
        tip.setFillColor(color);
        target.draw(tip);
    } else if (iconType == "scale" || iconType == "bal") {
        sf::RectangleShape post(sf::Vector2f(2.0f, s * 1.5f));
        post.setOrigin(1.0f, s * 0.75f);
        post.setPosition(cx, cy + s * 0.15f);
        post.setFillColor(color);
        target.draw(post);

        sf::RectangleShape beam(sf::Vector2f(s * 1.6f, 2.0f));
        beam.setOrigin(s * 0.8f, 1.0f);
        beam.setPosition(cx, cy - s * 0.45f);
        beam.setFillColor(color);
        target.draw(beam);

        sf::ConvexShape panL(3);
        panL.setPoint(0, sf::Vector2f(cx - s * 0.95f, cy + s * 0.4f));
        panL.setPoint(1, sf::Vector2f(cx - s * 0.45f, cy + s * 0.4f));
        panL.setPoint(2, sf::Vector2f(cx - s * 0.7f, cy + s * 0.75f));
        panL.setFillColor(color);
        target.draw(panL);

        sf::ConvexShape panR(3);
        panR.setPoint(0, sf::Vector2f(cx + s * 0.45f, cy + s * 0.4f));
        panR.setPoint(1, sf::Vector2f(cx + s * 0.95f, cy + s * 0.4f));
        panR.setPoint(2, sf::Vector2f(cx + s * 0.7f, cy + s * 0.75f));
        panR.setFillColor(color);
        target.draw(panR);
    } else if (iconType == "speed" || iconType == "spd") {
        const int pts = 10;
        const float r = s * 0.8f;
        sf::VertexArray dial(sf::LineStrip, pts + 1);
        for (int i = 0; i <= pts; ++i) {
            float a = 0.75f * 3.14159f + (1.5f * 3.14159f) * (static_cast<float>(i) / pts);
            dial[i].position = sf::Vector2f(cx + r * std::cos(a), cy + r * std::sin(a) + s * 0.2f);
            dial[i].color = color;
        }
        target.draw(dial);

        sf::VertexArray needle(sf::Lines, 2);
        needle[0].position = sf::Vector2f(cx, cy + s * 0.2f);
        needle[1].position = sf::Vector2f(cx + s * 0.6f, cy - s * 0.4f);
        needle[0].color = needle[1].color = color;
        target.draw(needle);
    } else if (iconType == "leaf" || iconType == "eco") {
        sf::ConvexShape leaf(4);
        leaf.setPoint(0, sf::Vector2f(cx - s * 0.7f, cy + s * 0.7f));
        leaf.setPoint(1, sf::Vector2f(cx - s * 0.4f, cy - s * 0.4f));
        leaf.setPoint(2, sf::Vector2f(cx + s * 0.8f, cy - s * 0.8f));
        leaf.setPoint(3, sf::Vector2f(cx + s * 0.4f, cy + s * 0.4f));
        leaf.setFillColor(color);
        target.draw(leaf);
    } else if (iconType == "shield" || iconType == "saf") {
        sf::ConvexShape sh(5);
        sh.setPoint(0, sf::Vector2f(cx - s * 0.7f, cy - s * 0.8f));
        sh.setPoint(1, sf::Vector2f(cx + s * 0.7f, cy - s * 0.8f));
        sh.setPoint(2, sf::Vector2f(cx + s * 0.7f, cy));
        sh.setPoint(3, sf::Vector2f(cx, cy + s * 0.9f));
        sh.setPoint(4, sf::Vector2f(cx - s * 0.7f, cy));
        sh.setFillColor(color);
        target.draw(sh);
    } else if (iconType == "flag") {
        sf::RectangleShape pole(sf::Vector2f(2.0f, s * 1.8f));
        pole.setOrigin(1.0f, s * 0.9f);
        pole.setPosition(cx - s * 0.5f, cy);
        pole.setFillColor(color);
        target.draw(pole);

        sf::ConvexShape pennant(3);
        pennant.setPoint(0, sf::Vector2f(cx - s * 0.5f, cy - s * 0.85f));
        pennant.setPoint(1, sf::Vector2f(cx + s * 0.8f, cy - s * 0.4f));
        pennant.setPoint(2, sf::Vector2f(cx - s * 0.5f, cy + s * 0.05f));
        pennant.setFillColor(color);
        target.draw(pennant);
    } else if (iconType == "antenna" || iconType == "live") {
        sf::CircleShape mastTip(s * 0.28f);
        mastTip.setOrigin(s * 0.28f, s * 0.28f);
        mastTip.setPosition(cx, cy - s * 0.35f);
        mastTip.setFillColor(color);
        target.draw(mastTip);

        sf::VertexArray tower(sf::Lines, 4);
        tower[0].position = sf::Vector2f(cx, cy - s * 0.35f);
        tower[1].position = sf::Vector2f(cx - s * 0.5f, cy + s * 0.8f);
        tower[2].position = sf::Vector2f(cx, cy - s * 0.35f);
        tower[3].position = sf::Vector2f(cx + s * 0.5f, cy + s * 0.8f);
        for (int i = 0; i < 4; ++i) tower[i].color = color;
        target.draw(tower);
    } else if (iconType == "bars" || iconType == "sort") {
        float bw = s * 0.35f;
        sf::RectangleShape b1(sf::Vector2f(bw, s * 0.6f));
        b1.setPosition(cx - s * 0.8f, cy + s * 0.8f - s * 0.6f);
        b1.setFillColor(color);
        target.draw(b1);

        sf::RectangleShape b2(sf::Vector2f(bw, s * 1.0f));
        b2.setPosition(cx - s * 0.2f, cy + s * 0.8f - s * 1.0f);
        b2.setFillColor(color);
        target.draw(b2);

        sf::RectangleShape b3(sf::Vector2f(bw, s * 1.5f));
        b3.setPosition(cx + s * 0.4f, cy + s * 0.8f - s * 1.5f);
        b3.setFillColor(color);
        target.draw(b3);
    } else if (iconType == "knapsack" || iconType == "bag") {
        sf::ConvexShape bag = createRoundedRect(cx - s * 0.7f, cy - s * 0.6f, s * 1.4f, s * 1.4f, s * 0.3f);
        bag.setFillColor(color);
        target.draw(bag);

        sf::RectangleShape handle(sf::Vector2f(s * 0.6f, 2.0f));
        handle.setOrigin(s * 0.3f, 1.0f);
        handle.setPosition(cx, cy - s * 0.75f);
        handle.setFillColor(color);
        target.draw(handle);
    } else if (iconType == "mst" || iconType == "network") {
        sf::CircleShape n1(s * 0.3f); n1.setOrigin(s * 0.3f, s * 0.3f); n1.setPosition(cx, cy - s * 0.6f); n1.setFillColor(color); target.draw(n1);
        sf::CircleShape n2(s * 0.3f); n2.setOrigin(s * 0.3f, s * 0.3f); n2.setPosition(cx - s * 0.6f, cy + s * 0.6f); n2.setFillColor(color); target.draw(n2);
        sf::CircleShape n3(s * 0.3f); n3.setOrigin(s * 0.3f, s * 0.3f); n3.setPosition(cx + s * 0.6f, cy + s * 0.6f); n3.setFillColor(color); target.draw(n3);
        sf::VertexArray l(sf::Lines, 4);
        l[0].position = n1.getPosition(); l[1].position = n2.getPosition();
        l[2].position = n1.getPosition(); l[3].position = n3.getPosition();
        for (int i = 0; i < 4; ++i) l[i].color = color;
        target.draw(l);
    } else if (iconType == "trophy") {
        sf::ConvexShape cup(4);
        cup.setPoint(0, sf::Vector2f(cx - s * 0.6f, cy - s * 0.7f));
        cup.setPoint(1, sf::Vector2f(cx + s * 0.6f, cy - s * 0.7f));
        cup.setPoint(2, sf::Vector2f(cx + s * 0.35f, cy + s * 0.2f));
        cup.setPoint(3, sf::Vector2f(cx - s * 0.35f, cy + s * 0.2f));
        cup.setFillColor(color);
        target.draw(cup);

        sf::RectangleShape stem(sf::Vector2f(2.5f, s * 0.4f));
        stem.setOrigin(1.25f, 0.0f);
        stem.setPosition(cx, cy + s * 0.2f);
        stem.setFillColor(color);
        target.draw(stem);

        sf::RectangleShape base(sf::Vector2f(s * 1.0f, s * 0.3f));
        base.setOrigin(s * 0.5f, 0.0f);
        base.setPosition(cx, cy + s * 0.55f);
        base.setFillColor(color);
        target.draw(base);
    }
}

void RenderUtils::loadTexture(const std::string& name, const std::string& path, bool repeated) {
    sf::Texture tex;
    if (tex.loadFromFile(path)) {
        tex.setSmooth(true);
        if (repeated) {
            tex.setRepeated(true);
        }
        textures_[name] = tex;
    } else {
        std::cerr << "Warning: Failed to load texture: " << path << std::endl;
    }
}

bool RenderUtils::init() {
    // Load fonts
    if (!mainFont_.loadFromFile("assets/fonts/main_font.ttf")) {
        std::cerr << "Warning: Failed to load main_font.ttf" << std::endl;
    }
    if (!monoFont_.loadFromFile("assets/fonts/mono_font.ttf")) {
        monoFont_ = mainFont_;
    }
    if (!arcadeFont_.loadFromFile("assets/fonts/arcade_classic.ttf")) {
        arcadeFont_ = mainFont_;
    }

    // Load authentic city track map background
    loadTexture("track_city", "assets/tracks/track_city.png");

    // Load extracted flyover bridge decks for multi-tier overpass rendering
    loadTexture("bridge_north", "assets/tracks/bridges/bridge_north.png");
    loadTexture("bridge_west", "assets/tracks/bridges/bridge_west.png");
    loadTexture("bridge_southeast", "assets/tracks/bridges/bridge_southeast.png");

    // Load core active racer sprites
    loadTexture("car_red", "assets/sprites/car_red.png");
    loadTexture("car_yellow", "assets/sprites/car_yellow.png");
    loadTexture("car_green", "assets/sprites/car_green.png");
    loadTexture("car_blue", "assets/sprites/car_blue.png");
    loadTexture("car_cyan", "assets/sprites/car_cyan.png");

    // Load Main Menu & Intro UI assets
    loadTexture("intro_track", "assets/ui/intro_track.jpg");
    loadTexture("menu_bg", "assets/ui/menu/menu_bg.png");
    loadTexture("game_bg", "assets/ui/game_bg.png");
    loadTexture("menu_car_coupe", "assets/ui/menu/menu_car_coupe.png");
    loadTexture("menu_car_cyan", "assets/ui/menu/menu_car_cyan.png");
    loadTexture("menu_car_yellow", "assets/ui/menu/menu_car_yellow.png");
    loadTexture("icon_double_car", "assets/ui/menu/icon_double_car.png");
    loadTexture("icon_single_car", "assets/ui/menu/icon_single_car.png");
    loadTexture("icon_wrench", "assets/ui/menu/icon_wrench.png");
    loadTexture("icon_gears", "assets/ui/menu/icon_gears.png");
    loadTexture("icon_trophy", "assets/ui/menu/icon_trophy.png");
    loadTexture("icon_flag", "assets/ui/menu/icon_flag.png");
    loadTexture("icon_exit", "assets/ui/menu/icon_exit.png");
    loadTexture("icon_speedometer", "assets/ui/menu/icon_speedometer.png");
    loadTexture("pickup_fuel", "assets/sprites/pickup_fuel.png");
    loadTexture("trophy_gold", "assets/ui/trophy_gold.png");
    loadTexture("circuit_monza", "assets/ui/circuits/monza_preview.png");
    loadTexture("circuit_canyon", "assets/ui/circuits/canyon_preview.png");
    loadTexture("circuit_city", "assets/ui/circuits/city_preview.png");
    loadTexture("gate_left", "assets/ui/gate_left.png");
    loadTexture("gate_right", "assets/ui/gate_right.png");

    return true;
}

const sf::Texture* RenderUtils::getTexture(const std::string& name) const {
    auto it = textures_.find(name);
    if (it != textures_.end()) {
        return &it->second;
    }
    return nullptr;
}

void RenderUtils::drawTrackBackground(sf::RenderTarget& target, float offsetX, float offsetY, float scale) {
    const sf::Texture* mapTex = getTexture("track_city");
    if (mapTex) {
        sf::Sprite mapSprite(*mapTex);
        mapSprite.setPosition(offsetX, offsetY);
        mapSprite.setScale(scale, scale);
        target.draw(mapSprite);
    }
}

void RenderUtils::drawFlyoverBridges(sf::RenderTarget& target, float offsetX, float offsetY, float scale) {
    const sf::Texture* bNorth = getTexture("bridge_north");
    if (bNorth) {
        sf::Sprite s(*bNorth);
        s.setPosition(offsetX + 230.0f * scale, offsetY + 150.0f * scale);
        s.setScale(scale, scale);
        target.draw(s);
    }
    const sf::Texture* bWest = getTexture("bridge_west");
    if (bWest) {
        sf::Sprite s(*bWest);
        s.setPosition(offsetX + 75.0f * scale, offsetY + 305.0f * scale);
        s.setScale(scale, scale);
        target.draw(s);
    }
    const sf::Texture* bSE = getTexture("bridge_southeast");
    if (bSE) {
        sf::Sprite s(*bSE);
        s.setPosition(offsetX + 465.0f * scale, offsetY + 438.0f * scale);
        s.setScale(scale, scale);
        target.draw(s);
    }
}

void RenderUtils::drawRoundaboutMarkers(sf::RenderTarget& target, float animTime) {
    // East Roundabout center: (780, 378), West Roundabout center: (500, 519) in screen/world coords
    struct RoundaboutInfo {
        float cx;
        float cy;
        const char* name;
        const char* sub;
        sf::Color themeColor;
    };
    RoundaboutInfo roundabouts[] = {
        { 780.0f, 378.0f, "EAST", "ROUNDABOUT", sf::Color(0, 235, 205) },
        { 500.0f, 519.0f, "WEST", "ROUNDABOUT", sf::Color(65, 190, 255) },
    };

    for (const auto& ra : roundabouts) {
        // 1. Outer island curb perimeter (r = 29.0f)
        sf::CircleShape curbBase(29.0f);
        curbBase.setOrigin(29.0f, 29.0f);
        curbBase.setPosition(ra.cx, ra.cy);
        curbBase.setFillColor(sf::Color(24, 30, 38));
        curbBase.setOutlineColor(sf::Color(55, 68, 85));
        curbBase.setOutlineThickness(2.0f);
        target.draw(curbBase);

        // 2. Alternating high-contrast motorsport rumble curb notches around the perimeter
        const int numNotches = 16;
        for (int i = 0; i < numNotches; ++i) {
            float deg = static_cast<float>(i) * (360.0f / numNotches);
            float rad = deg * 3.14159265f / 180.0f;
            float nx = ra.cx + 27.5f * std::cos(rad);
            float ny = ra.cy + 27.5f * std::sin(rad);

            sf::RectangleShape notch(sf::Vector2f(4.0f, 2.2f));
            notch.setOrigin(2.0f, 1.1f);
            notch.setPosition(nx, ny);
            notch.setRotation(deg + 90.0f);
            bool isWhite = (i % 2 == 0);
            notch.setFillColor(isWhite ? sf::Color(240, 245, 252, 230) : ra.themeColor);
            target.draw(notch);
        }

        // 3. Counter-Clockwise flow directional indicators (one-way CCW arrows at r = 22.5f)
        float spinOffset = animTime * 22.0f; // Subtle continuous rotation
        for (int i = 0; i < 4; ++i) {
            float deg = spinOffset + static_cast<float>(i) * 90.0f;
            float rad = deg * 3.14159265f / 180.0f;
            float px = ra.cx + 22.5f * std::cos(rad);
            float py = ra.cy + 22.5f * std::sin(rad);

            // Sleek arrowhead pointing CCW (tangent to circle = deg - 90)
            sf::ConvexShape arrow(3);
            arrow.setPoint(0, sf::Vector2f( 3.2f,  0.0f));
            arrow.setPoint(1, sf::Vector2f(-2.8f, -2.4f));
            arrow.setPoint(2, sf::Vector2f(-2.8f,  2.4f));
            arrow.setOrigin(0.0f, 0.0f);
            arrow.setPosition(px, py);
            arrow.setRotation(deg - 90.0f); // Points along CCW tangent
            sf::Color arrCol = ra.themeColor;
            arrCol.a = 210;
            arrow.setFillColor(arrCol);
            target.draw(arrow);
        }

        // 4. Central Hub Disc (r = 17.5f) - deep dark metallic slate with glowing neon rim
        sf::CircleShape hubShadow(19.0f);
        hubShadow.setOrigin(19.0f, 19.0f);
        hubShadow.setPosition(ra.cx + 1.5f, ra.cy + 2.0f);
        hubShadow.setFillColor(sf::Color(0, 0, 0, 140));
        target.draw(hubShadow);

        sf::CircleShape hubDisc(17.5f);
        hubDisc.setOrigin(17.5f, 17.5f);
        hubDisc.setPosition(ra.cx, ra.cy);
        hubDisc.setFillColor(sf::Color(12, 18, 28, 250));
        hubDisc.setOutlineColor(ra.themeColor);
        hubDisc.setOutlineThickness(2.0f);
        target.draw(hubDisc);

        // Concentric inner micro accent ring
        sf::CircleShape innerAccent(14.5f);
        innerAccent.setOrigin(14.5f, 14.5f);
        innerAccent.setPosition(ra.cx, ra.cy);
        sf::Color accFill = ra.themeColor;
        accFill.a = 25;
        innerAccent.setFillColor(accFill);
        sf::Color accOut = ra.themeColor;
        accOut.a = 90;
        innerAccent.setOutlineColor(accOut);
        innerAccent.setOutlineThickness(1.0f);
        target.draw(innerAccent);

        // 5. Centered Typography completely contained inside the hub island!
        // Line 1: "EAST" / "WEST"
        sf::Text tName;
        tName.setFont(mainFont_);
        tName.setString(ra.name);
        tName.setCharacterSize(10);
        tName.setStyle(sf::Text::Bold);
        tName.setFillColor(sf::Color(250, 252, 255));
        sf::FloatRect nb = tName.getLocalBounds();
        tName.setOrigin(nb.left + nb.width * 0.5f, nb.top + nb.height * 0.5f);
        tName.setPosition(ra.cx, ra.cy - 5.0f);
        target.draw(tName);

        // Line 2: "ROUNDABOUT"
        sf::Text tSub;
        tSub.setFont(mainFont_);
        tSub.setString(ra.sub);
        tSub.setCharacterSize(6);
        tSub.setStyle(sf::Text::Bold);
        tSub.setFillColor(ra.themeColor);
        sf::FloatRect sb = tSub.getLocalBounds();
        tSub.setOrigin(sb.left + sb.width * 0.5f, sb.top + sb.height * 0.5f);
        tSub.setPosition(ra.cx, ra.cy + 5.2f);
        target.draw(tSub);
    }
}

void RenderUtils::drawPermanentRoadBlockage(sf::RenderTarget& target, double x1, double y1, double x2, double y2, float animTime) {
    double dx = x2 - x1;
    double dy = y2 - y1;
    double len = std::hypot(dx, dy);
    if (len < 1e-4) return;

    // Unit road direction (ux, uy) and perpendicular across-road axis (nx, ny)
    double ux = dx / len;
    double uy = dy / len;
    double nx = -uy;
    double ny =  ux;
    double midX = (x1 + x2) * 0.5;
    double midY = (y1 + y2) * 0.5;
    double angleDeg = std::atan2(dy, dx) * 180.0 / 3.14159265358979323846;

    const float barLen = 56.0f;
    const float barThick = 11.5f;
    const float rotDeg = static_cast<float>(angleDeg + 90.0);

    // 1. Soft ground drop shadow under barricade
    sf::RectangleShape shadow(sf::Vector2f(barLen + 6.0f, barThick + 4.0f));
    shadow.setOrigin((barLen + 6.0f) * 0.5f, (barThick + 4.0f) * 0.5f);
    shadow.setPosition(static_cast<float>(midX + ux * 2.5 + nx * 1.5), static_cast<float>(midY + uy * 2.5 + ny * 1.5));
    shadow.setRotation(rotDeg);
    shadow.setFillColor(sf::Color(0, 0, 0, 130));
    target.draw(shadow);

    // 2. Heavy concrete / steel Jersey base footings at both ends
    for (float side : {-1.0f, 1.0f}) {
        float px = static_cast<float>(midX + nx * (side * (barLen * 0.5f - 2.5f)));
        float py = static_cast<float>(midY + ny * (side * (barLen * 0.5f - 2.5f)));

        sf::RectangleShape foot(sf::Vector2f(7.5f, barThick + 7.0f));
        foot.setOrigin(3.75f, (barThick + 7.0f) * 0.5f);
        foot.setPosition(px, py);
        foot.setRotation(rotDeg);
        foot.setFillColor(sf::Color(44, 50, 60));
        foot.setOutlineColor(sf::Color(140, 155, 175));
        foot.setOutlineThickness(1.2f);
        target.draw(foot);

        // Mounting bolts on footings
        for (float bOffset : {-4.0f, 4.0f}) {
            sf::CircleShape bolt(1.2f);
            bolt.setOrigin(1.2f, 1.2f);
            bolt.setPosition(static_cast<float>(px + ux * bOffset), static_cast<float>(py + uy * bOffset));
            bolt.setFillColor(sf::Color(180, 195, 210));
            target.draw(bolt);
        }
    }

    // 3. Lower dark gunmetal crash reinforcement rail
    sf::RectangleShape lowerRail(sf::Vector2f(barLen - 4.0f, 4.0f));
    lowerRail.setOrigin((barLen - 4.0f) * 0.5f, 2.0f);
    lowerRail.setPosition(static_cast<float>(midX + ux * 4.0), static_cast<float>(midY + uy * 4.0));
    lowerRail.setRotation(rotDeg);
    lowerRail.setFillColor(sf::Color(32, 38, 48));
    lowerRail.setOutlineColor(sf::Color(90, 102, 118));
    lowerRail.setOutlineThickness(1.0f);
    target.draw(lowerRail);

    // 4. Main high-visibility dual-tier impact beam
    sf::RectangleShape bar(sf::Vector2f(barLen, barThick));
    bar.setOrigin(barLen * 0.5f, barThick * 0.5f);
    bar.setPosition(static_cast<float>(midX), static_cast<float>(midY));
    bar.setRotation(rotDeg);
    bar.setFillColor(sf::Color(218, 28, 36));
    bar.setOutlineColor(sf::Color(20, 24, 32));
    bar.setOutlineThickness(1.8f);
    target.draw(bar);

    // Top specular highlight line on the beam
    sf::RectangleShape highlight(sf::Vector2f(barLen - 2.0f, 1.8f));
    highlight.setOrigin((barLen - 2.0f) * 0.5f, 0.9f);
    highlight.setPosition(static_cast<float>(midX - ux * (barThick * 0.5f - 1.2f)),
                         static_cast<float>(midY - uy * (barThick * 0.5f - 1.2f)));
    highlight.setRotation(rotDeg);
    highlight.setFillColor(sf::Color(255, 255, 255, 120));
    target.draw(highlight);

    // 5. Precision angled diagonal white hazard chevrons across the beam
    const float halfH = (barThick - 2.0f) * 0.5f;
    const float skew = 3.6f;
    for (float offset = -22.0f; offset <= 22.0f; offset += 9.0f) {
        float wStripe = 4.2f;
        float a0 = offset - wStripe * 0.5f;
        float a1 = offset + wStripe * 0.5f;

        auto toWorld = [&](float alongBar, float acrossBar) -> sf::Vector2f {
            return sf::Vector2f(
                static_cast<float>(midX + nx * alongBar + ux * acrossBar),
                static_cast<float>(midY + ny * alongBar + uy * acrossBar)
            );
        };

        sf::VertexArray chevron(sf::Quads, 4);
        chevron[0].position = toWorld(a0 - skew, -halfH);
        chevron[1].position = toWorld(a1 - skew, -halfH);
        chevron[2].position = toWorld(a1 + skew,  halfH);
        chevron[3].position = toWorld(a0 + skew,  halfH);
        sf::Color white(250, 252, 255);
        for (int i = 0; i < 4; ++i) chevron[i].color = white;
        target.draw(chevron);
    }

    // 6. Fluorescent Traffic Cones on road approaches (at +/- 18px along road)
    for (float distAlong : {-18.0f, 18.0f}) {
        for (float side : {-1.0f, 1.0f}) {
            float cx = static_cast<float>(midX + ux * distAlong + nx * (side * 20.0f));
            float cy = static_cast<float>(midY + uy * distAlong + ny * (side * 20.0f));

            // Square black rubber base
            sf::RectangleShape coneBase(sf::Vector2f(6.0f, 6.0f));
            coneBase.setOrigin(3.0f, 3.0f);
            coneBase.setPosition(cx, cy);
            coneBase.setFillColor(sf::Color(25, 28, 34));
            target.draw(coneBase);

            // Orange cone body
            sf::CircleShape cone(2.6f);
            cone.setOrigin(2.6f, 2.6f);
            cone.setPosition(cx, cy);
            cone.setFillColor(sf::Color(255, 95, 0));
            target.draw(cone);

            // Reflective white center collar
            sf::CircleShape collar(1.4f);
            collar.setOrigin(1.4f, 1.4f);
            collar.setPosition(cx, cy);
            collar.setFillColor(sf::Color(250, 252, 255));
            target.draw(collar);
        }
    }

    // 7. Dual flashing / pulsing amber LED beacons on barricade ends
    float pulse = 0.5f + 0.5f * std::sin(animTime * 10.0f);
    for (float side : {-1.0f, 1.0f}) {
        float bx = static_cast<float>(midX + nx * (side * (barLen * 0.5f - 2.5f)));
        float by = static_cast<float>(midY + ny * (side * (barLen * 0.5f - 2.5f)));

        sf::CircleShape halo(9.0f + 2.0f * pulse);
        halo.setOrigin(9.0f + 2.0f * pulse, 9.0f + 2.0f * pulse);
        halo.setPosition(bx, by);
        sf::Color hCol(255, 175, 20);
        hCol.a = static_cast<sf::Uint8>(70 + 55 * pulse);
        halo.setFillColor(hCol);
        target.draw(halo);

        sf::CircleShape lamp(3.8f);
        lamp.setOrigin(3.8f, 3.8f);
        lamp.setPosition(bx, by);
        lamp.setFillColor(sf::Color(255, 215, 55));
        lamp.setOutlineColor(sf::Color(255, 120, 0));
        lamp.setOutlineThickness(1.2f);
        target.draw(lamp);

        sf::CircleShape filament(1.6f);
        filament.setOrigin(1.6f, 1.6f);
        filament.setPosition(bx, by);
        filament.setFillColor(sf::Color(255, 255, 230));
        target.draw(filament);
    }

    // 8. Iconic circular "NO ENTRY" road sign medallion mounted right on the barricade center
    // (Clean international symbol replacing bulky text blocks)
    const float signR = 10.5f;
    sf::CircleShape signShadow(signR + 1.2f);
    signShadow.setOrigin(signR + 1.2f, signR + 1.2f);
    signShadow.setPosition(static_cast<float>(midX + 1.5), static_cast<float>(midY + 1.5));
    signShadow.setFillColor(sf::Color(0, 0, 0, 160));
    target.draw(signShadow);

    sf::CircleShape signDisc(signR);
    signDisc.setOrigin(signR, signR);
    signDisc.setPosition(static_cast<float>(midX), static_cast<float>(midY));
    signDisc.setFillColor(sf::Color(218, 26, 36));
    signDisc.setOutlineColor(sf::Color(250, 252, 255));
    signDisc.setOutlineThickness(1.8f);
    target.draw(signDisc);

    sf::RectangleShape noEntryBar(sf::Vector2f(13.0f, 3.8f));
    noEntryBar.setOrigin(6.5f, 1.9f);
    noEntryBar.setPosition(static_cast<float>(midX), static_cast<float>(midY));
    noEntryBar.setRotation(rotDeg);
    noEntryBar.setFillColor(sf::Color(250, 252, 255));
    target.draw(noEntryBar);
}

void RenderUtils::drawRoadEdge(sf::RenderTarget& target,
                               double x1, double y1, double x2, double y2,
                               const Edge& edge,
                               bool isHighlighted,
                               sf::Color highlightColor,
                               bool hasOil,
                               bool hasSpeedCap) {
    double dx = x2 - x1;
    double dy = y2 - y1;
    double len = std::hypot(dx, dy);
    if (len < 1e-4) return;

    double nx = -dy / len;
    double ny = dx / len;

    // Render paved dead-end service spur (Edge 54: side alley off West Blvd into dead-end bay)
    if (edge.id == 54) {
        float spurHalf = 15.0f;
        sf::VertexArray spur(sf::Quads, 4);
        spur[0].position = sf::Vector2f(static_cast<float>(x1 + nx * spurHalf), static_cast<float>(y1 + ny * spurHalf));
        spur[1].position = sf::Vector2f(static_cast<float>(x2 + nx * spurHalf), static_cast<float>(y2 + ny * spurHalf));
        spur[2].position = sf::Vector2f(static_cast<float>(x2 - nx * spurHalf), static_cast<float>(y2 - ny * spurHalf));
        spur[3].position = sf::Vector2f(static_cast<float>(x1 - nx * spurHalf), static_cast<float>(y1 - ny * spurHalf));
        sf::Color asphalt(55, 62, 74);
        for (int i = 0; i < 4; ++i) spur[i].color = asphalt;
        target.draw(spur);

        // Rounded dead-end turnaround pad
        sf::CircleShape pad(spurHalf);
        pad.setOrigin(spurHalf, spurHalf);
        pad.setPosition(static_cast<float>(x2), static_cast<float>(y2));
        pad.setFillColor(asphalt);
        target.draw(pad);
    }

    // Highlight route ribbon if path is selected (e.g. Dijkstra, A*, BFS, DFS)
    if (isHighlighted) {
        float wHalf = 4.5f;
        sf::VertexArray ribbon(sf::Quads, 4);
        ribbon[0].position = sf::Vector2f(static_cast<float>(x1 + nx * wHalf), static_cast<float>(y1 + ny * wHalf));
        ribbon[1].position = sf::Vector2f(static_cast<float>(x2 + nx * wHalf), static_cast<float>(y2 + ny * wHalf));
        ribbon[2].position = sf::Vector2f(static_cast<float>(x2 - nx * wHalf), static_cast<float>(y2 - ny * wHalf));
        ribbon[3].position = sf::Vector2f(static_cast<float>(x1 - nx * wHalf), static_cast<float>(y1 - ny * wHalf));

        sf::Color glowColor = highlightColor;
        glowColor.a = 210;
        for (int i = 0; i < 4; ++i) ribbon[i].color = glowColor;
        target.draw(ribbon);

        sf::VertexArray core(sf::Lines, 2);
        core[0].position = sf::Vector2f(static_cast<float>(x1), static_cast<float>(y1));
        core[1].position = sf::Vector2f(static_cast<float>(x2), static_cast<float>(y2));
        core[0].color = core[1].color = sf::Color::White;
        target.draw(core);
    }

    // Midpoint dynamic features: Roadblock, Oil spill, Speed restriction
    double midX = (x1 + x2) * 0.5;
    double midY = (y1 + y2) * 0.5;
    double angleDeg = std::atan2(dy, dx) * 180.0 / 3.14159265;

    // Blocked edge: realistic dark cordoned-off asphalt zone with diagonal hazard caution hashes
    if (edge.status == EdgeStatus::Blocked) {
        // Darkened cordoned road asphalt surface
        float wHalf = 8.5f;
        sf::VertexArray cordoned(sf::Quads, 4);
        cordoned[0].position = sf::Vector2f(static_cast<float>(x1 + nx * wHalf), static_cast<float>(y1 + ny * wHalf));
        cordoned[1].position = sf::Vector2f(static_cast<float>(x2 + nx * wHalf), static_cast<float>(y2 + ny * wHalf));
        cordoned[2].position = sf::Vector2f(static_cast<float>(x2 - nx * wHalf), static_cast<float>(y2 - ny * wHalf));
        cordoned[3].position = sf::Vector2f(static_cast<float>(x1 - nx * wHalf), static_cast<float>(y1 - ny * wHalf));
        sf::Color cordColor(24, 28, 38, 205);
        for (int i = 0; i < 4; ++i) cordoned[i].color = cordColor;
        target.draw(cordoned);

        // Angled diagonal hazard caution stripes along the closed segment
        double ux = dx / len;
        double uy = dy / len;
        float stepDist = 14.0f;
        int numHashes = static_cast<int>(len / stepDist);
        for (int h = 1; h < numHashes; ++h) {
            float frac = static_cast<float>(h) * stepDist / static_cast<float>(len);
            float hx = static_cast<float>(x1 + ux * (frac * len));
            float hy = static_cast<float>(y1 + uy * (frac * len));

            sf::RectangleShape hash(sf::Vector2f(4.0f, wHalf * 1.8f));
            hash.setOrigin(2.0f, wHalf * 0.9f);
            hash.setPosition(hx, hy);
            hash.setRotation(static_cast<float>(angleDeg + 45.0));
            hash.setFillColor(sf::Color(215, 35, 45, 95));
            target.draw(hash);
        }
    } else if (hasOil) {
        // Multi-lobed viscous dark puddle with iridescent petrol rainbow sheen
        sf::CircleShape oilBase(12.5f);
        oilBase.setOrigin(12.5f, 12.5f);
        oilBase.setPosition(static_cast<float>(midX), static_cast<float>(midY));
        oilBase.setFillColor(sf::Color(14, 16, 22, 235));
        oilBase.setOutlineColor(sf::Color(170, 75, 215, 210)); // Iridescent violet edge
        oilBase.setOutlineThickness(2.0f);
        target.draw(oilBase);

        // Secondary puddle lobes
        sf::CircleShape lobe1(7.0f);
        lobe1.setOrigin(7.0f, 7.0f);
        lobe1.setPosition(static_cast<float>(midX + 7.0), static_cast<float>(midY - 4.0));
        lobe1.setFillColor(sf::Color(14, 16, 22, 220));
        target.draw(lobe1);

        sf::CircleShape lobe2(6.0f);
        lobe2.setOrigin(6.0f, 6.0f);
        lobe2.setPosition(static_cast<float>(midX - 6.5), static_cast<float>(midY + 5.0));
        lobe2.setFillColor(sf::Color(14, 16, 22, 220));
        target.draw(lobe2);

        // Iridescent rainbow sheen reflection
        sf::CircleShape sheen(5.5f);
        sheen.setOrigin(5.5f, 5.5f);
        sheen.setPosition(static_cast<float>(midX + 1.5), static_cast<float>(midY - 1.5));
        sheen.setFillColor(sf::Color(0, 225, 205, 90)); // Cyan sheen
        sheen.setOutlineColor(sf::Color(255, 215, 40, 110)); // Gold sheen rim
        sheen.setOutlineThickness(1.2f);
        target.draw(sheen);

        sf::CircleShape core(3.2f);
        core.setOrigin(3.2f, 3.2f);
        core.setPosition(static_cast<float>(midX - 1.0), static_cast<float>(midY + 1.0));
        core.setFillColor(sf::Color(8, 10, 14, 255));
        target.draw(core);
    } else if (hasSpeedCap) {
        // High-vis motorsport amber caution shield / diamond
        float r = 11.5f;
        sf::CircleShape shield(r, 4); // 4-sided diamond
        shield.setOrigin(r, r);
        shield.setPosition(static_cast<float>(midX), static_cast<float>(midY));
        shield.setRotation(45.0f);
        shield.setFillColor(sf::Color(255, 195, 25));
        shield.setOutlineColor(sf::Color(20, 24, 30));
        shield.setOutlineThickness(2.0f);
        target.draw(shield);

        sf::CircleShape innerShield(r - 2.5f, 4);
        innerShield.setOrigin(r - 2.5f, r - 2.5f);
        innerShield.setPosition(static_cast<float>(midX), static_cast<float>(midY));
        innerShield.setRotation(45.0f);
        innerShield.setFillColor(sf::Color(255, 215, 55));
        innerShield.setOutlineColor(sf::Color(20, 24, 30));
        innerShield.setOutlineThickness(1.0f);
        target.draw(innerShield);

        sf::Text excl;
        excl.setFont(mainFont_);
        excl.setString("!");
        excl.setCharacterSize(14);
        excl.setFillColor(sf::Color(20, 24, 30));
        excl.setStyle(sf::Text::Bold);
        sf::FloatRect eb = excl.getLocalBounds();
        excl.setOrigin(eb.left + eb.width * 0.5f, eb.top + eb.height * 0.5f);
        excl.setPosition(static_cast<float>(midX), static_cast<float>(midY - 0.5));
        target.draw(excl);
    }
}

void RenderUtils::drawVertexNode(sf::RenderTarget& target,
                                 const Vertex& v,
                                 bool isStart,
                                 bool isFinish,
                                 bool isSelected,
                                 float animTime) {
    // 1. Combined Start / Finish Line Marking (spans road asphalt width across Bottom Boulevard)
    if (v.type == VertexType::Start || v.type == VertexType::Finish || isStart || isFinish) {
        const float cx = static_cast<float>(v.x);
        // The Bottom Boulevard asphalt road spans from y=640.5 to y=696.0 (centerline at y=662.0).
        // Aligning cy=668.5f with totalH=46.0f places the gantry cleanly inside the asphalt road (y=645.5 to y=691.5),
        // leaving a generous 5.0px buffer below the sidewalk curb and 4.5px above the bottom edge,
        // with ZERO sidewalk, curb, or building overlap!
        const float cy = 668.5f;

        const float totalH = 46.0f;       // Spans road asphalt width safely inside curbs (y=645.5 to y=691.5)
        const float sideBarW = 6.0f;      // Left & right solid white vertical bars
        const float gapW = 2.0f;          // Dark asphalt separation gap
        const int rows = 6;
        const int cols = 2;
        const float cellSize = totalH / static_cast<float>(rows); // ~7.67f
        const float checkerW = cellSize * static_cast<float>(cols); // ~15.33f
        const float totalW = sideBarW + gapW + checkerW + gapW + sideBarW; // ~31.33f

        const float leftX = cx - totalW * 0.5f;
        const float topY = cy - totalH * 0.5f;

        // Clean asphalt underlay so the dashed centerline does not bleed through the checkered strip
        sf::RectangleShape underlay(sf::Vector2f(totalW + 2.0f, totalH + 2.0f));
        underlay.setOrigin((totalW + 2.0f) * 0.5f, (totalH + 2.0f) * 0.5f);
        underlay.setPosition(cx, cy);
        underlay.setFillColor(sf::Color(46, 50, 58));
        target.draw(underlay);

        const sf::Color crispWhite(246, 248, 250);
        const sf::Color darkCell(32, 36, 44);

        // Left solid white bar
        sf::RectangleShape leftBar(sf::Vector2f(sideBarW, totalH));
        leftBar.setPosition(leftX, topY);
        leftBar.setFillColor(crispWhite);
        target.draw(leftBar);

        // Right solid white bar
        sf::RectangleShape rightBar(sf::Vector2f(sideBarW, totalH));
        rightBar.setPosition(leftX + totalW - sideBarW, topY);
        rightBar.setFillColor(crispWhite);
        target.draw(rightBar);

        // Center 2x6 alternating checkered strip (matches top-left dark, top-right white parity)
        const float checkerStartX = leftX + sideBarW + gapW;
        for (int r = 0; r < rows; ++r) {
            for (int c = 0; c < cols; ++c) {
                sf::RectangleShape cell(sf::Vector2f(cellSize, cellSize));
                cell.setPosition(checkerStartX + static_cast<float>(c) * cellSize,
                                 topY + static_cast<float>(r) * cellSize);
                bool isWhite = ((r + c) % 2 == 1);
                cell.setFillColor(isWhite ? crispWhite : darkCell);
                target.draw(cell);
            }
        }
        return;
    }

    // 2. Decorated Pit Fuel Station (emerald motorsport emblem + vector fuel pump icon + pill badge)
    if (v.type == VertexType::FuelStation) {
        const float vx = static_cast<float>(v.x);
        const float vy = static_cast<float>(v.y);
        const sf::Color theme = v.active ? sf::Color(0, 235, 135) : sf::Color(120, 130, 145);

        // Outer soft neon emerald glow
        sf::CircleShape glow(21.0f);
        glow.setOrigin(21.0f, 21.0f);
        glow.setPosition(vx, vy);
        sf::Color gCol = theme;
        gCol.a = v.active ? 50 : 25;
        glow.setFillColor(gCol);
        target.draw(glow);

        // 4 diagonal pit-bay corner accent brackets
        for (int i = 0; i < 4; ++i) {
            float deg = 45.0f + static_cast<float>(i) * 90.0f;
            float rad = deg * 3.14159265f / 180.0f;
            sf::RectangleShape br(sf::Vector2f(6.0f, 2.0f));
            br.setOrigin(3.0f, 1.0f);
            br.setPosition(vx + std::cos(rad) * 19.0f, vy + std::sin(rad) * 19.0f);
            br.setRotation(deg + 90.0f);
            sf::Color bCol = theme;
            bCol.a = v.active ? 225 : 130;
            br.setFillColor(bCol);
            target.draw(br);
        }

        // Outer metallic emblem ring
        const float rOuter = 15.5f;
        sf::CircleShape outer(rOuter);
        outer.setOrigin(rOuter, rOuter);
        outer.setPosition(vx, vy);
        outer.setFillColor(v.active ? sf::Color(10, 30, 22, 242) : sf::Color(26, 31, 38, 225));
        outer.setOutlineColor(theme);
        outer.setOutlineThickness(2.6f);
        target.draw(outer);

        // Subtle inner ring accent
        const float rInner = 12.2f;
        sf::CircleShape inner(rInner);
        inner.setOrigin(rInner, rInner);
        inner.setPosition(vx, vy);
        sf::Color inFill = theme;
        inFill.a = v.active ? 30 : 14;
        inner.setFillColor(inFill);
        sf::Color inOut = theme;
        inOut.a = 110;
        inner.setOutlineColor(inOut);
        inner.setOutlineThickness(1.0f);
        target.draw(inner);

        // Vector Fuel Pump icon centered inside emblem
        const sf::Color pumpCol = v.active ? sf::Color(242, 255, 248) : sf::Color(165, 175, 185);
        // Pump cabinet body
        sf::RectangleShape body(sf::Vector2f(9.0f, 12.5f));
        body.setOrigin(4.5f, 6.25f);
        body.setPosition(vx - 1.5f, vy - 0.5f);
        body.setFillColor(pumpCol);
        target.draw(body);

        // Pump base plinth
        sf::RectangleShape plinth(sf::Vector2f(11.5f, 2.2f));
        plinth.setOrigin(5.75f, 1.1f);
        plinth.setPosition(vx - 1.5f, vy + 6.0f);
        plinth.setFillColor(pumpCol);
        target.draw(plinth);

        // Glowing fuel screen window near top of pump
        sf::RectangleShape screen(sf::Vector2f(6.2f, 4.2f));
        screen.setOrigin(3.1f, 2.1f);
        screen.setPosition(vx - 1.5f, vy - 3.6f);
        screen.setFillColor(v.active ? sf::Color(0, 175, 115) : sf::Color(70, 78, 88));
        target.draw(screen);

        // Fuel hose & nozzle on right side of pump
        sf::RectangleShape hoseArm(sf::Vector2f(2.0f, 7.5f));
        hoseArm.setPosition(vx + 4.0f, vy - 3.0f);
        hoseArm.setFillColor(theme);
        target.draw(hoseArm);

        sf::RectangleShape hoseBottom(sf::Vector2f(3.0f, 1.8f));
        hoseBottom.setPosition(vx + 2.5f, vy + 3.0f);
        hoseBottom.setFillColor(theme);
        target.draw(hoseBottom);

        sf::RectangleShape nozzle(sf::Vector2f(3.8f, 2.0f));
        nozzle.setPosition(vx + 3.2f, vy - 4.8f);
        nozzle.setRotation(32.0f);
        nozzle.setFillColor(pumpCol);
        target.draw(nozzle);

        // Illuminated status indicator icon on fuel pump cabinet (no clumsy text block)
        if (v.active) {
            drawVectorIcon(target, "fuel", vx, vy + 18.0f, 9.0f, theme);
        }
        return;
    }

    // 3. Decorated Nitro Booster (High-Tech Octagonal Launch Pad with Dual Plasma Halo & Supersonic Bolt)
    if (v.type == VertexType::NitroPickup) {
        const float vx = static_cast<float>(v.x);
        const float vy = static_cast<float>(v.y);
        const sf::Color cyanGlow(0, 245, 255);
        const sf::Color magentaGlow(225, 45, 240);
        const sf::Color theme = v.active ? magentaGlow : sf::Color(120, 125, 138);

        // 1. Dual-frequency pulsing plasma energy aura
        if (v.active) {
            float pulse = 0.5f + 0.5f * std::sin(animTime * 3.5f);
            float rPulse1 = 20.0f + pulse * 3.5f;
            sf::CircleShape aura1(rPulse1);
            aura1.setOrigin(rPulse1, rPulse1);
            aura1.setPosition(vx, vy);
            aura1.setFillColor(sf::Color(225, 45, 240, static_cast<sf::Uint8>(35 + pulse * 25.0f)));
            target.draw(aura1);

            float rPulse2 = 15.0f + (1.0f - pulse) * 2.5f;
            sf::CircleShape aura2(rPulse2);
            aura2.setOrigin(rPulse2, rPulse2);
            aura2.setPosition(vx, vy);
            aura2.setFillColor(sf::Color(0, 245, 255, static_cast<sf::Uint8>(40 + (1.0f - pulse) * 25.0f)));
            target.draw(aura2);
        }

        // 2. High-Tech Octagonal Titanium Pad Base
        const float octR = 14.5f;
        sf::ConvexShape octPad(8);
        for (int i = 0; i < 8; ++i) {
            float rad = (static_cast<float>(i) * 45.0f + 22.5f) * 3.14159265f / 180.0f;
            octPad.setPoint(i, sf::Vector2f(std::cos(rad) * octR, std::sin(rad) * octR));
        }
        octPad.setPosition(vx, vy);
        octPad.setFillColor(v.active ? sf::Color(18, 12, 28, 250) : sf::Color(24, 28, 36, 235));
        octPad.setOutlineColor(v.active ? cyanGlow : sf::Color(80, 90, 105));
        octPad.setOutlineThickness(v.active ? 2.2f : 1.5f);
        target.draw(octPad);

        // 3. Inner neon chamfer ring
        const float innerR = 10.5f;
        sf::ConvexShape innerPad(8);
        for (int i = 0; i < 8; ++i) {
            float rad = (static_cast<float>(i) * 45.0f + 22.5f) * 3.14159265f / 180.0f;
            innerPad.setPoint(i, sf::Vector2f(std::cos(rad) * innerR, std::sin(rad) * innerR));
        }
        innerPad.setPosition(vx, vy);
        innerPad.setFillColor(v.active ? sf::Color(35, 16, 52, 190) : sf::Color(16, 20, 26, 170));
        innerPad.setOutlineColor(v.active ? sf::Color(225, 45, 240, 180) : sf::Color(65, 75, 90, 120));
        innerPad.setOutlineThickness(1.0f);
        target.draw(innerPad);

        // 4. Four energetic radial ion brackets at 45-degree angles
        for (int i = 0; i < 4; ++i) {
            float deg = 45.0f + static_cast<float>(i) * 90.0f;
            float rad = deg * 3.14159265f / 180.0f;
            sf::RectangleShape bracket(sf::Vector2f(4.5f, 2.0f));
            bracket.setOrigin(2.25f, 1.0f);
            bracket.setPosition(vx + std::cos(rad) * 17.5f, vy + std::sin(rad) * 17.5f);
            bracket.setRotation(deg + 90.0f);
            bracket.setFillColor(v.active ? cyanGlow : sf::Color(90, 100, 115));
            target.draw(bracket);
        }

        // 5. Active orbiting plasma spark motes
        if (v.active) {
            for (int k = 0; k < 3; ++k) {
                float sparkAngle = animTime * 4.2f + static_cast<float>(k) * 2.0944f;
                float sparkDist = 18.0f;
                sf::CircleShape spark(1.8f);
                spark.setOrigin(1.8f, 1.8f);
                spark.setPosition(vx + std::cos(sparkAngle) * sparkDist, vy + std::sin(sparkAngle) * sparkDist);
                spark.setFillColor(k == 0 ? sf::Color(255, 255, 255) : (k == 1 ? cyanGlow : magentaGlow));
                target.draw(spark);
            }
        }

        // 6. Centered Supersonic Vector Lightning Bolt Glyph
        if (v.active) {
            sf::ConvexShape bolt(6);
            bolt.setPoint(0, sf::Vector2f( 1.2f, -7.0f));
            bolt.setPoint(1, sf::Vector2f(-4.5f,  0.5f));
            bolt.setPoint(2, sf::Vector2f(-0.5f,  0.5f));
            bolt.setPoint(3, sf::Vector2f(-1.5f,  7.0f));
            bolt.setPoint(4, sf::Vector2f( 4.2f, -0.5f));
            bolt.setPoint(5, sf::Vector2f( 0.2f, -0.5f));

            // Drop shadow
            bolt.setPosition(vx + 1.0f, vy + 1.0f);
            bolt.setFillColor(sf::Color(0, 0, 0, 180));
            bolt.setOutlineThickness(0.0f);
            target.draw(bolt);

            // Foreground bolt with glowing cyan/white fill
            bolt.setPosition(vx, vy);
            bolt.setFillColor(sf::Color(255, 255, 255));
            bolt.setOutlineColor(cyanGlow);
            bolt.setOutlineThickness(1.2f);
            target.draw(bolt);
        } else {
            // Dormant / Depleted lightning silhouette
            sf::ConvexShape bolt(6);
            bolt.setPoint(0, sf::Vector2f( 1.0f, -6.0f));
            bolt.setPoint(1, sf::Vector2f(-3.5f,  0.5f));
            bolt.setPoint(2, sf::Vector2f(-0.5f,  0.5f));
            bolt.setPoint(3, sf::Vector2f(-1.2f,  6.0f));
            bolt.setPoint(4, sf::Vector2f( 3.5f, -0.5f));
            bolt.setPoint(5, sf::Vector2f( 0.2f, -0.5f));
            bolt.setPosition(vx, vy);
            bolt.setFillColor(sf::Color(90, 95, 108, 160));
            target.draw(bolt);
        }
        return;
    }

    // 4. Dead End
    if (v.type == VertexType::DeadEnd) {
        const float vx = static_cast<float>(v.x);
        const float vy = static_cast<float>(v.y);

        // Turnaround pad
        sf::CircleShape pad(16.5f);
        pad.setOrigin(16.5f, 16.5f);
        pad.setPosition(vx, vy);
        pad.setFillColor(sf::Color(32, 36, 44, 240));
        pad.setOutlineColor(sf::Color(220, 30, 40));
        pad.setOutlineThickness(2.0f);
        target.draw(pad);

        // Octagonal STOP sign
        float r = 11.0f;
        sf::CircleShape oct(r, 8);
        oct.setOrigin(r, r);
        oct.setPosition(vx, vy);
        oct.setFillColor(sf::Color(215, 25, 32));
        oct.setOutlineColor(sf::Color::White);
        oct.setOutlineThickness(1.5f);
        target.draw(oct);

        sf::Text txt;
        txt.setFont(mainFont_);
        txt.setString("STOP");
        txt.setCharacterSize(8);
        txt.setFillColor(sf::Color::White);
        txt.setStyle(sf::Text::Bold);
        sf::FloatRect bounds = txt.getLocalBounds();
        txt.setOrigin(bounds.left + bounds.width * 0.5f, bounds.top + bounds.height * 0.5f);
        txt.setPosition(vx, vy);
        target.draw(txt);
        return;
    }

    // 5. Checkpoint Badge (for mandatory checkpoints 1..10)
    if (v.checkpointOrder > 0) {
        // Outer glow halo
        float rHalo = 18.0f;
        sf::CircleShape halo(rHalo);
        halo.setOrigin(rHalo, rHalo);
        halo.setPosition(static_cast<float>(v.x), static_cast<float>(v.y));
        sf::Color haloColor = isSelected ? sf::Color(0, 255, 200, 70) : sf::Color(0, 180, 255, 55);
        halo.setFillColor(haloColor);
        target.draw(halo);

        // Main badge circle
        float r = 14.0f;
        sf::CircleShape circle(r);
        circle.setOrigin(r, r);
        circle.setPosition(static_cast<float>(v.x), static_cast<float>(v.y));
        circle.setFillColor(sf::Color(12, 18, 32, 240));
        circle.setOutlineColor(isSelected ? sf::Color(0, 255, 200) : sf::Color(0, 185, 255));
        circle.setOutlineThickness(isSelected ? 3.0f : 2.5f);
        target.draw(circle);

        // Checkpoint number text
        sf::Text txt;
        txt.setFont(mainFont_);
        txt.setString(std::to_string(v.checkpointOrder));
        txt.setCharacterSize(13);
        txt.setFillColor(sf::Color(0, 220, 255));
        txt.setStyle(sf::Text::Bold);
        sf::FloatRect bounds = txt.getLocalBounds();
        txt.setOrigin(bounds.left + bounds.width * 0.5f, bounds.top + bounds.height * 0.5f);
        txt.setPosition(static_cast<float>(v.x), static_cast<float>(v.y));
        target.draw(txt);

        // "CP" label above
        sf::Text cpLabel;
        cpLabel.setFont(mainFont_);
        cpLabel.setString("CP");
        cpLabel.setCharacterSize(7);
        cpLabel.setFillColor(sf::Color(160, 220, 255, 220));
        sf::FloatRect clb = cpLabel.getLocalBounds();
        cpLabel.setOrigin(clb.left + clb.width * 0.5f, clb.top + clb.height * 0.5f);
        cpLabel.setPosition(static_cast<float>(v.x), static_cast<float>(v.y - 19.0f));
        target.draw(cpLabel);
        return;
    }

    // Plain waypoint guide dot (smaller, more subtle)
    sf::CircleShape dot(3.5f);
    dot.setOrigin(3.5f, 3.5f);
    dot.setPosition(static_cast<float>(v.x), static_cast<float>(v.y));
    dot.setFillColor(sf::Color(60, 70, 85, 160));
    dot.setOutlineColor(sf::Color(120, 140, 170, 180));
    dot.setOutlineThickness(1.0f);
    target.draw(dot);
}

void RenderUtils::drawDecoratedCheckpoint(sf::RenderTarget& target,
                                          const Vertex& v,
                                          bool isPrimaryNext,
                                          int lastRacerId,
                                          int clearedCount,
                                          int totalRacers,
                                          const std::vector<int>& clearedByIds,
                                          float animTime) {
    auto colorForRacer = [](int racerId) -> sf::Color {
        switch (racerId) {
            case 1:  return sf::Color(255, 75, 75);   // Player (Red)
            case 2:  return sf::Color(65, 170, 255);  // BFS (Blue)
            case 3:  return sf::Color(255, 215, 45);  // A* (Yellow)
            case 4:  return sf::Color(50, 235, 125);  // Refuel DP (Green)
            default: return sf::Color(0, 225, 255);   // Unclaimed (Cyan)
        }
    };

    const float vx = static_cast<float>(v.x);
    const float vy = static_cast<float>(v.y);
    const float pulse = 0.5f + 0.5f * std::sin(animTime * 4.5f);

    // Primary color: most recent car that crossed, or bright cyan if unclaimed
    sf::Color theme = (lastRacerId > 0)
                          ? colorForRacer(lastRacerId)
                          : (isPrimaryNext ? sf::Color(0, 240, 255) : sf::Color(70, 165, 225));

    // Determine flag waving direction (near right window edge, wave to left)
    const bool flipLeft = (vx > 880.0f);
    const float dir = flipLeft ? -1.0f : 1.0f;

    // 1. Ground base pad & soft breathing neon glow
    float rGlow = isPrimaryNext ? (12.0f + 2.5f * pulse) : 9.0f;
    sf::CircleShape groundGlow(rGlow);
    groundGlow.setOrigin(rGlow, rGlow * 0.5f);
    groundGlow.setScale(1.0f, 0.5f);
    groundGlow.setPosition(vx, vy);
    sf::Color glowCol = theme;
    glowCol.a = static_cast<sf::Uint8>(isPrimaryNext ? (60 + 35 * pulse) : 30);
    groundGlow.setFillColor(glowCol);
    target.draw(groundGlow);

    sf::CircleShape baseDisc(4.5f);
    baseDisc.setOrigin(4.5f, 2.25f);
    baseDisc.setScale(1.0f, 0.5f);
    baseDisc.setPosition(vx, vy);
    baseDisc.setFillColor(sf::Color(18, 24, 34, 240));
    baseDisc.setOutlineColor(theme);
    baseDisc.setOutlineThickness(1.2f);
    target.draw(baseDisc);

    // 2. Vertical Flag Pole
    const float poleH = 34.0f;
    const float poleW = 2.4f;
    sf::RectangleShape pole(sf::Vector2f(poleW, poleH));
    pole.setOrigin(poleW * 0.5f, poleH);
    pole.setPosition(vx, vy);
    pole.setFillColor(sf::Color(220, 228, 238));
    target.draw(pole);

    // Top spherical finial (golden cap)
    sf::CircleShape finial(3.0f);
    finial.setOrigin(3.0f, 3.0f);
    finial.setPosition(vx, vy - poleH);
    finial.setFillColor(sf::Color(255, 215, 0));
    finial.setOutlineColor(sf::Color(255, 255, 255, 220));
    finial.setOutlineThickness(0.8f);
    target.draw(finial);

    // 3. Racing Flag Banner (Swallowtail Pennant with Checkered Hoist)
    // Sized sleeker & narrower (flagW = 20.0f) to cleanly fit single lane without road clutter
    const float flagW = 20.0f;
    const float flagH = 16.0f;
    const float topY = vy - poleH + 2.0f;
    const float botY = topY + flagH;
    const float midY = (topY + botY) * 0.5f;

    // Flag vertices
    sf::ConvexShape flag(5);
    const float rootX = vx + dir * (poleW * 0.5f);
    const float tipX = rootX + dir * flagW;
    const float notchX = rootX + dir * (flagW - 4.5f);

    flag.setPoint(0, sf::Vector2f(rootX, topY));
    flag.setPoint(1, sf::Vector2f(tipX, topY));
    flag.setPoint(2, sf::Vector2f(notchX, midY));
    flag.setPoint(3, sf::Vector2f(tipX, botY));
    flag.setPoint(4, sf::Vector2f(rootX, botY));

    flag.setFillColor(sf::Color(12, 17, 26, 245));
    flag.setOutlineColor(theme);
    flag.setOutlineThickness(isPrimaryNext ? 2.5f : 1.8f);
    target.draw(flag);

    // Mini checkered hoist band on pole side (2 cols x 3 rows)
    const float cellW = 2.0f;
    const float cellH = flagH / 3.0f;
    for (int r = 0; r < 3; ++r) {
        for (int c = 0; c < 2; ++c) {
            float cx = flipLeft ? (rootX - (c + 1) * cellW) : (rootX + c * cellW);
            float cy = topY + r * cellH;
            sf::RectangleShape cell(sf::Vector2f(cellW, cellH));
            cell.setPosition(cx, cy);
            bool isWhite = ((r + c) % 2 == 0);
            cell.setFillColor(isWhite ? sf::Color(245, 248, 250) : sf::Color(25, 30, 40));
            target.draw(cell);
        }
    }

    // 4. Bold Checkpoint Number centered on the flag fly
    sf::Text numTxt;
    numTxt.setFont(mainFont_);
    numTxt.setString(std::to_string(v.checkpointOrder));
    numTxt.setCharacterSize(v.checkpointOrder >= 10 ? 9 : 10);
    numTxt.setStyle(sf::Text::Bold);

    sf::FloatRect nb = numTxt.getLocalBounds();
    numTxt.setOrigin(nb.left + nb.width * 0.5f, nb.top + nb.height * 0.5f);

    float numCenterX = flipLeft
        ? (rootX - (2.0f * cellW + (flagW - 4.5f - 2.0f * cellW) * 0.5f))
        : (rootX + (2.0f * cellW + (flagW - 4.5f - 2.0f * cellW) * 0.5f));
    float numCenterY = midY - 0.5f;

    // Drop shadow
    numTxt.setPosition(numCenterX + 1.0f, numCenterY + 1.0f);
    numTxt.setFillColor(sf::Color(0, 0, 0, 220));
    target.draw(numTxt);

    // Foreground text
    numTxt.setPosition(numCenterX, numCenterY);
    numTxt.setFillColor(lastRacerId > 0 ? sf::Color::White : (isPrimaryNext ? sf::Color(255, 245, 140) : sf::Color::White));
    target.draw(numTxt);

    // 5. Top micro-pill ("NEXT" for player's immediate target)
    if (isPrimaryNext) {
        // Sleek downward golden chevron arrow indicating next target
        float bounceY = std::sin(animTime * 6.0f) * 2.0f;
        sf::ConvexShape chevron(3);
        chevron.setPoint(0, sf::Vector2f(vx - 4.5f, vy - poleH - 8.0f + bounceY));
        chevron.setPoint(1, sf::Vector2f(vx + 4.5f, vy - poleH - 8.0f + bounceY));
        chevron.setPoint(2, sf::Vector2f(vx,        vy - poleH - 3.0f + bounceY));
        chevron.setFillColor(sf::Color(255, 220, 40));
        target.draw(chevron);
    }
}

void RenderUtils::drawCar(sf::RenderTarget& target,
                          const Racer& racer,
                          double x1, double y1, double x2, double y2,
                          double progress,
                          int edgeId,
                          const TrackGraph& graph) {
    // 1. Roundabout ring membership and centre come from the circuit data (Edge::roundaboutId).
    double centerX = 0.0;
    double centerY = 0.0;
    const Edge* carEdge = (edgeId >= 0) ? graph.getEdge(edgeId) : nullptr;
    const bool isRoundaboutEdge = carEdge && carEdge->roundaboutId > 0 &&
                                  graph.roundaboutCentre(carEdge->roundaboutId, centerX, centerY);

    double cx = 0.0;
    double cy = 0.0;
    double angle = 0.0;
    double fwdX = 0.0;
    double fwdY = 0.0;

    const double PI = 3.14159265358979323846;

    if (racer.displayInitialized) {
        cx = racer.displayX;
        cy = racer.displayY;
        angle = racer.displayAngle;
        double rad = (angle - 90.0) * PI / 180.0;
        fwdX = std::cos(rad);
        fwdY = std::sin(rad);
    } else if (isRoundaboutEdge) {
        double r1 = std::hypot(x1 - centerX, y1 - centerY);
        double r2 = std::hypot(x2 - centerX, y2 - centerY);
        double radius = (r1 > 1.0 && r2 > 1.0) ? ((1.0 - progress) * r1 + progress * r2) : 36.0;

        double theta1 = std::atan2(y1 - centerY, x1 - centerX);
        double theta2 = std::atan2(y2 - centerY, x2 - centerX);
        double deltaTheta = theta2 - theta1;

        while (deltaTheta > PI) deltaTheta -= 2.0 * PI;
        while (deltaTheta < -PI) deltaTheta += 2.0 * PI;

        double currentTheta = theta1 + progress * deltaTheta;

        // Tangent vector in the direction of motion along circular arc
        double vx = -std::sin(currentTheta) * deltaTheta;
        double vy =  std::cos(currentTheta) * deltaTheta;
        double vLen = std::hypot(vx, vy);

        if (vLen > 1e-4) {
            fwdX = vx / vLen;
            fwdY = vy / vLen;
            angle = std::atan2(vy, vx) * 180.0 / PI + 90.0;
        } else {
            // Static node: default tangent clockwise
            fwdX = -std::sin(currentTheta);
            fwdY =  std::cos(currentTheta);
            angle = std::atan2(fwdY, fwdX) * 180.0 / PI + 90.0;
        }

        // Perpendicular vector for lane separation
        double nx = -fwdY;
        double ny =  fwdX;
        float laneOffset = (racer.id % 2 == 0) ? -4.5f : 4.5f;

        cx = centerX + radius * std::cos(currentTheta) + nx * laneOffset;
        cy = centerY + radius * std::sin(currentTheta) + ny * laneOffset;
    } else {
        double dx = x2 - x1;
        double dy = y2 - y1;
        double len = std::hypot(dx, dy);
        angle = std::atan2(dy, dx) * 180.0 / PI + 90.0;

        double nx = 0.0;
        double ny = 0.0;
        if (len > 1e-4) {
            fwdX = dx / len;
            fwdY = dy / len;
            nx = -dy / len;
            ny =  dx / len;
        }
        float laneOffset = (len > 1e-4) ? ((racer.id % 2 == 0) ? -7.0f : 7.0f) : 0.0f;

        cx = (1.0 - progress) * x1 + progress * x2 + nx * laneOffset;
        cy = (1.0 - progress) * y1 + progress * y2 + ny * laneOffset;
    }

    const sf::Texture* carTex = getTexture(racer.carSprite);
    if (!carTex) carTex = getTexture("car_red");

    if (carTex) {
        float fScale = 0.31f; // Bold, crisp vehicles fitting cleanly inside lanes

        // Shadow
        sf::Sprite shadow(*carTex);
        shadow.setOrigin(carTex->getSize().x * 0.5f, carTex->getSize().y * 0.5f);
        shadow.setPosition(static_cast<float>(cx + 3.0), static_cast<float>(cy + 3.5));
        shadow.setRotation(static_cast<float>(angle));
        shadow.setColor(sf::Color(0, 0, 0, 95));
        shadow.setScale(fScale, fScale);
        target.draw(shadow);

        // Boost flame if nitro active
        if (racer.nitroActive && (fwdX != 0.0 || fwdY != 0.0)) {
            sf::CircleShape flame(8.5f);
            flame.setOrigin(8.5f, 8.5f);
            flame.setPosition(static_cast<float>(cx - fwdX * 28.5), static_cast<float>(cy - fwdY * 28.5));
            flame.setFillColor(sf::Color(255, 140, 0, 220));
            target.draw(flame);

            sf::CircleShape innerFlame(4.4f);
            innerFlame.setOrigin(4.4f, 4.4f);
            innerFlame.setPosition(static_cast<float>(cx - fwdX * 25.0), static_cast<float>(cy - fwdY * 25.0));
            innerFlame.setFillColor(sf::Color(255, 255, 100, 240));
            target.draw(innerFlame);
        }

        // Car body
        sf::Sprite car(*carTex);
        car.setOrigin(carTex->getSize().x * 0.5f, carTex->getSize().y * 0.5f);
        car.setPosition(static_cast<float>(cx), static_cast<float>(cy));
        car.setRotation(static_cast<float>(angle));
        car.setScale(fScale, fScale);
        target.draw(car);

        // 5. Championship Telemetry Broadcast Badge anchored above the car
        std::string algoTag;
        sf::Color tagColor(0, 220, 255);
        sf::Color glowColor(0, 220, 255, 90);

        if (racer.inPitStop) {
            std::stringstream ssPit;
            ssPit << "PIT STOP " << std::fixed << std::setprecision(1) << racer.pitStopDwellTimer << "s";
            algoTag = ssPit.str();
            tagColor = sf::Color(255, 70, 70);
            glowColor = sf::Color(255, 70, 70, 150);
        } else if (racer.isHuman) {
            algoTag = "DIJKSTRA";
            tagColor = sf::Color(255, 215, 0);     // Radiant Championship Gold
            glowColor = sf::Color(255, 215, 0, 110);
        } else if (racer.strategy == RacerStrategy::Opponent1_MainRoute) {
            algoTag = "BFS";
            tagColor = sf::Color(0, 215, 255);     // Electric Cyber Cyan
            glowColor = sf::Color(0, 215, 255, 100);
        } else if (racer.strategy == RacerStrategy::Opponent2_Shortcut) {
            algoTag = "A*";
            tagColor = sf::Color(255, 130, 45);    // High-Octane Tangerine Orange
            glowColor = sf::Color(255, 130, 45, 100);
        } else if (racer.strategy == RacerStrategy::Opponent3_MinDistance) {
            algoTag = "REFUEL DP";
            tagColor = sf::Color(45, 240, 125);    // Acid Emerald Green
            glowColor = sf::Color(45, 240, 125, 100);
        }

        sf::Text tag;
        tag.setFont(mainFont_);
        tag.setString(algoTag);
        tag.setCharacterSize(10);
        tag.setStyle(sf::Text::Bold);
        sf::FloatRect tb = tag.getLocalBounds();

        float pillW = tb.width + 28.0f;
        float pillH = 17.0f;
        float tagY = static_cast<float>(cy - 35.0);

        // A. Downward Anchor Needle pointing from badge center to car roof
        sf::ConvexShape anchorNeedle(3);
        anchorNeedle.setPoint(0, sf::Vector2f(static_cast<float>(cx - 4.0), tagY + pillH * 0.5f));
        anchorNeedle.setPoint(1, sf::Vector2f(static_cast<float>(cx + 4.0), tagY + pillH * 0.5f));
        anchorNeedle.setPoint(2, sf::Vector2f(static_cast<float>(cx), tagY + pillH * 0.5f + 4.5f));
        anchorNeedle.setFillColor(tagColor);

        // B. Ambient Drop Shadow underneath badge and anchor
        sf::ConvexShape shadowBg = createRoundedRect(static_cast<float>(cx - pillW * 0.5f + 1.5f), tagY - pillH * 0.5f + 2.0f, pillW, pillH, pillH * 0.5f);
        shadowBg.setFillColor(sf::Color(0, 0, 0, 160));
        target.draw(shadowBg);
        target.draw(anchorNeedle);

        // C. Sleek Rounded Neon Capsule Frame
        sf::ConvexShape tagBg = createRoundedRect(static_cast<float>(cx - pillW * 0.5f), tagY - pillH * 0.5f, pillW, pillH, pillH * 0.5f);
        tagBg.setFillColor(sf::Color(8, 14, 22, 245));
        tagBg.setOutlineColor(tagColor);
        tagBg.setOutlineThickness(1.4f);
        target.draw(tagBg);

        // D. Top Specular Highlight Line
        sf::RectangleShape topEdge(sf::Vector2f(pillW - 12.0f, 1.0f));
        topEdge.setOrigin((pillW - 12.0f) * 0.5f, 0.5f);
        topEdge.setPosition(static_cast<float>(cx), tagY - pillH * 0.5f + 1.5f);
        topEdge.setFillColor(sf::Color(255, 255, 255, 120));
        target.draw(topEdge);

        // E. Dedicated Vector Icon
        float iconX = static_cast<float>(cx - pillW * 0.5f + 9.5f);
        std::string iType = racer.isHuman ? "star" :
                            (racer.strategy == RacerStrategy::Opponent1_MainRoute ? "branch" :
                            (racer.strategy == RacerStrategy::Opponent2_Shortcut ? "lightning" : "fuel"));
        drawVectorIcon(target, iType, iconX, tagY, 10.0f, tagColor);

        // F. High-Contrast Typography
        tag.setOrigin(tb.left, tb.top + tb.height * 0.5f);
        float textX = iconX + 8.0f;
        tag.setPosition(textX + 1.0f, tagY + 0.6f);
        tag.setFillColor(sf::Color(0, 0, 0, 240));
        target.draw(tag);

        tag.setPosition(textX, tagY - 0.5f);
        tag.setFillColor(sf::Color(250, 252, 255));
        target.draw(tag);
    }
}

void RenderUtils::drawHUD(sf::RenderTarget& target,
                          const Racer* player,
                          double currentTime,
                          int totalLaps,
                          const std::vector<RaceResult>& liveStandings) {
    if (!player) return;

    // Top HUD Bar
    sf::RectangleShape topBar(sf::Vector2f(1280.0f, 60.0f));
    topBar.setFillColor(sf::Color(20, 24, 32, 220));
    target.draw(topBar);

    // Lap Info
    sf::Text lapText;
    lapText.setFont(mainFont_);
    std::string lapStr = "LAP: " + std::to_string(std::min(player->currentLap, totalLaps)) + " / " + std::to_string(totalLaps);
    lapText.setString(lapStr);
    lapText.setCharacterSize(22);
    lapText.setFillColor(sf::Color::White);
    lapText.setStyle(sf::Text::Bold);
    lapText.setPosition(25.0f, 15.0f);
    target.draw(lapText);

    // Checkpoint Info
    sf::Text cpText;
    cpText.setFont(mainFont_);
    int cpNum = std::min(player->nextCheckpointOrder, 10);
    cpText.setString("CHECKPOINT: " + std::to_string(cpNum) + " / 10");
    cpText.setCharacterSize(18);
    cpText.setFillColor(sf::Color(0, 220, 255));
    cpText.setPosition(200.0f, 18.0f);
    target.draw(cpText);

    // Race Time
    sf::Text timeText;
    timeText.setFont(monoFont_);
    std::stringstream tss;
    int mins = static_cast<int>(currentTime) / 60;
    double secs = currentTime - (mins * 60);
    tss << "TIME: " << std::setw(2) << std::setfill('0') << mins << ":"
        << std::fixed << std::setprecision(1) << std::setw(4) << std::setfill('0') << secs;
    timeText.setString(tss.str());
    timeText.setCharacterSize(20);
    timeText.setFillColor(sf::Color(255, 230, 80));
    timeText.setPosition(440.0f, 17.0f);
    target.draw(timeText);

    // Fuel Gauge Bar
    float fuelPct = std::clamp(static_cast<float>(player->fuel / player->maxFuel), 0.0f, 1.0f);
    sf::Text fuelLabel;
    fuelLabel.setFont(mainFont_);
    fuelLabel.setString("FUEL:");
    fuelLabel.setCharacterSize(16);
    fuelLabel.setFillColor(sf::Color::White);
    fuelLabel.setPosition(680.0f, 19.0f);
    target.draw(fuelLabel);

    sf::RectangleShape fuelBg(sf::Vector2f(140.0f, 20.0f));
    fuelBg.setPosition(740.0f, 20.0f);
    fuelBg.setFillColor(sf::Color(40, 45, 55));
    fuelBg.setOutlineColor(sf::Color(100, 110, 130));
    fuelBg.setOutlineThickness(1.5f);
    target.draw(fuelBg);

    sf::RectangleShape fuelFill(sf::Vector2f(140.0f * fuelPct, 20.0f));
    fuelFill.setPosition(740.0f, 20.0f);
    sf::Color fuelColor = (fuelPct > 0.5f) ? sf::Color(50, 210, 80) :
                          (fuelPct > 0.25f) ? sf::Color(240, 180, 40) : sf::Color(240, 50, 50);
    fuelFill.setFillColor(fuelColor);
    target.draw(fuelFill);

    // Nitro indicator
    sf::Text nitroLabel;
    nitroLabel.setFont(mainFont_);
    nitroLabel.setString("NITRO [SPACE]:");
    nitroLabel.setCharacterSize(16);
    nitroLabel.setFillColor(sf::Color::White);
    nitroLabel.setPosition(910.0f, 19.0f);
    target.draw(nitroLabel);

    for (int i = 0; i < player->maxNitro; ++i) {
        sf::RectangleShape nBox(sf::Vector2f(20.0f, 18.0f));
        nBox.setPosition(1050.0f + i * 26.0f, 21.0f);
        if (i < player->nitroCharges) {
            nBox.setFillColor(sf::Color(0, 190, 255));
        } else {
            nBox.setFillColor(sf::Color(40, 45, 55));
        }
        nBox.setOutlineColor(sf::Color(80, 120, 160));
        nBox.setOutlineThickness(1.0f);
        target.draw(nBox);
    }
}

void RenderUtils::drawButton(sf::RenderTarget& target,
                             const sf::FloatRect& bounds,
                             const std::string& label,
                             bool hovered,
                             bool active,
                             sf::Color baseColor) {
    sf::RectangleShape box(sf::Vector2f(bounds.width, bounds.height));
    box.setPosition(bounds.left, bounds.top);

    sf::Color fill = baseColor;
    if (active) {
        fill = sf::Color(0, 150, 220);
    } else if (hovered) {
        fill = sf::Color(std::min(255, baseColor.r + 35),
                         std::min(255, baseColor.g + 35),
                         std::min(255, baseColor.b + 45));
    }
    box.setFillColor(fill);
    box.setOutlineColor(hovered ? sf::Color(0, 220, 255) : sf::Color(100, 115, 140));
    box.setOutlineThickness(hovered ? 2.0f : 1.0f);
    target.draw(box);

    sf::Text txt;
    txt.setFont(mainFont_);
    txt.setString(label);
    txt.setCharacterSize(18);
    txt.setFillColor(sf::Color::White);
    txt.setStyle(sf::Text::Bold);

    sf::FloatRect textBounds = txt.getLocalBounds();
    txt.setOrigin(textBounds.left + textBounds.width * 0.5f,
                  textBounds.top + textBounds.height * 0.5f);
    txt.setPosition(bounds.left + bounds.width * 0.5f,
                     bounds.top + bounds.height * 0.5f);
    target.draw(txt);
}

} // namespace src

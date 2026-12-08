#include "screens/TrackExplorerScreen.hpp"
#include "screens/RenderUtils.hpp"
#include "screens/AudioManager.hpp"
#include <sstream>
#include <iomanip>
#include <iostream>
#include <cmath>
#include <algorithm>

namespace src {

namespace {
    constexpr float kWinW = 1280.0f;
    constexpr float kWinH = 720.0f;
    constexpr float kSidebarW = 400.0f;
    constexpr float kArenaW = kWinW - kSidebarW; // 880.0f
    constexpr float kWorldCenterX = 640.35f;
    constexpr float kWorldCenterY = 380.0f;
    constexpr float kWorldViewH = 656.0f;
    constexpr float kWorldViewW = kWorldViewH * (kArenaW / kWinH);

    // Card 1: Track selector buttons (Y: 50, H: 28) - 3 championship circuits
    const sf::FloatRect kTrackBtns[3] = {
        sf::FloatRect(20.0f,  50.0f, 115.0f, 28.0f),
        sf::FloatRect(142.0f, 50.0f, 115.0f, 28.0f),
        sf::FloatRect(264.0f, 50.0f, 115.0f, 28.0f)
    };

    // Card 2: Algorithm selector buttons (Y: 122, H: 28)
    const sf::FloatRect kAlgoBtns[4] = {
        sf::FloatRect(24.0f,  122.0f, 84.0f, 28.0f),
        sf::FloatRect(114.0f, 122.0f, 84.0f, 28.0f),
        sf::FloatRect(204.0f, 122.0f, 84.0f, 28.0f),
        sf::FloatRect(294.0f, 122.0f, 84.0f, 28.0f)
    };

    // Card 2: Routing preset selector buttons (Y: 176, H: 26)
    const sf::FloatRect kPresetBtns[4] = {
        sf::FloatRect(24.0f,  176.0f, 84.0f, 26.0f),
        sf::FloatRect(114.0f, 176.0f, 84.0f, 26.0f),
        sf::FloatRect(204.0f, 176.0f, 84.0f, 26.0f),
        sf::FloatRect(294.0f, 176.0f, 84.0f, 26.0f)
    };

    // Card 3: Target Checkpoint 1..10 buttons (2 rows of 5)
    sf::FloatRect getCheckpointBtnRect(int cpOrder) {
        int idx = cpOrder - 1;
        int row = idx / 5;
        int col = idx % 5;
        return sf::FloatRect(24.0f + col * 72.0f, 258.0f + row * 36.0f, 64.0f, 28.0f);
    }

    // Footer action buttons (Y: 666, H: 40)
    const sf::FloatRect kMenuBtnRect(14.0f, 666.0f, 96.0f, 40.0f);
    const sf::FloatRect kExploreBtnRect(118.0f, 666.0f, 162.0f, 40.0f);
    const sf::FloatRect kResetBtnRect(288.0f, 666.0f, 98.0f, 40.0f);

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

    bool isOverpassEdgeId(int edgeId) {
        return edgeId == 16 || edgeId == 17 || edgeId == 18 || edgeId == 19 || // West Flyover Deck (horizontal)
               edgeId == 32 || edgeId == 33 ||                                 // Southeast Flyover Deck (vertical)
               edgeId == 50 || edgeId == 51;                                   // North Flyover Deck (horizontal, edges 50 & 51 only; edge 55 is vertical underpass)
    }

    int getRoundaboutGroupId(const TrackGraph& g, int edgeId, double& cx, double& cy) {
        const Edge* e = g.getEdge(edgeId);
        if (!e || e->roundaboutId <= 0) return 0;
        return g.roundaboutCentre(e->roundaboutId, cx, cy) ? e->roundaboutId : 0;
    }
}

TrackExplorerScreen::TrackExplorerScreen() {
    loadCircuit(0);
}

const PresetWeights& TrackExplorerScreen::getActiveWeights() const {
    switch (activePreset_) {
        case RoutingPreset::Speed:   return wSpeed_;
        case RoutingPreset::Economy: return wEconomy_;
        case RoutingPreset::Safety:  return wSafety_;
        default:                     return wBalanced_;
    }
}

int TrackExplorerScreen::findVertexByCheckpoint(int cpOrder) const {
    for (const auto& v : circuit_.graph.getAllVertices()) {
        if (v.checkpointOrder == cpOrder) return v.id;
    }
    return startVertex_;
}

int TrackExplorerScreen::getAlgoColorId() const {
    if (currentMode_ == "DIJKSTRA") return 1; // Red
    if (currentMode_ == "BFS")      return 2; // Blue
    if (currentMode_ == "ASTAR")    return 3; // Yellow/Gold
    return 4;                                 // Green (DFS)
}

sf::Color TrackExplorerScreen::getAlgoColor() const {
    if (currentMode_ == "DIJKSTRA") return sf::Color(255, 85, 85);
    if (currentMode_ == "BFS")      return sf::Color(65, 175, 255);
    if (currentMode_ == "ASTAR")    return sf::Color(255, 215, 50);
    return sf::Color(55, 235, 130);
}

void TrackExplorerScreen::applyInitialTrackEvents() {
    circuit_.graph.resetDynamicState();
    for (const auto& ev : circuit_.scheduledEvents) {
        if (ev.triggerTime <= 0.0 && ev.type == EventType::RoadBlockage && ev.isEdgeTarget) {
            circuit_.graph.setEdgeStatus(ev.targetId, EdgeStatus::Blocked);
        }
    }
}

void TrackExplorerScreen::loadCircuit(int trackIndex) {
    currentTrackIndex_ = trackIndex;
    std::string trackFile = (trackIndex == 0) ? "config/circuits/track1_monza.json" :
                            (trackIndex == 1) ? "config/circuits/track2_canyon.json" :
                                                "config/circuits/track3_city.json";
    std::string eventFile = (trackIndex == 0) ? "config/events/events_track1.json" :
                            (trackIndex == 1) ? "config/events/events_track2.json" :
                                                "config/events/events_track3.json";

    CircuitLoader::loadGameRules("config/game_rules.json", norm_, wBalanced_, wSpeed_, wEconomy_, wSafety_);
    CircuitLoader::loadCircuit(trackFile, eventFile, circuit_);
    applyInitialTrackEvents();

    startVertex_ = 0;
    for (const auto& v : circuit_.graph.getAllVertices()) {
        if (v.type == VertexType::Start) {
            startVertex_ = v.id;
            break;
        }
    }

    targetCheckpointOrder_ = std::max(1, std::min(10, targetCheckpointOrder_));
    targetVertex_ = findVertexByCheckpoint(targetCheckpointOrder_);

    recalculateRoutes();
}

void TrackExplorerScreen::generateProceduralCircuit() {
    currentTrackIndex_ = 3;
    GenerationStats stats;
    static unsigned int genSeed = 101;
    circuit_.graph = BacktrackingGenerator::generateValidTrack(16, genSeed++, &stats);
    circuit_.name = "Procedural Synthesized Track";
    circuit_.description = "Planar graph with Prim MST backbone & pruned backtracking checkpoints";
    circuit_.laps = 3;
    circuit_.scheduledEvents.clear();

    CircuitLoader::loadGameRules("config/game_rules.json", norm_, wBalanced_, wSpeed_, wEconomy_, wSafety_);

    startVertex_ = 0;
    for (const auto& v : circuit_.graph.getAllVertices()) {
        if (v.type == VertexType::Start) {
            startVertex_ = v.id;
            break;
        }
    }

    targetCheckpointOrder_ = std::max(1, std::min(10, targetCheckpointOrder_));
    targetVertex_ = findVertexByCheckpoint(targetCheckpointOrder_);

    recalculateRoutes();
}

void TrackExplorerScreen::recalculateRoutes() {
    targetVertex_ = findVertexByCheckpoint(targetCheckpointOrder_);

    activeRoute_ = PathResult{};
    activeRoute_.found = true;
    activeRoute_.stats.reset();
    activeRoute_.path.push_back(startVertex_);

    const PresetWeights& w = getActiveWeights();
    int curVertex = startVertex_;
    int lastEdgeId = -1;

    // Chain sequential legs: Start (V0) -> CP 1 -> CP 2 -> ... -> targetCheckpointOrder_
    // Enforces the exact same realistic traffic rules (one-way CCW roundabouts + No-U-Turn) as gameplay.
    for (int cp = 1; cp <= targetCheckpointOrder_; ++cp) {
        int cpVertex = findVertexByCheckpoint(cp);
        if (cpVertex == curVertex) continue;

        PathResult leg;
        if (currentMode_ == "BFS") {
            leg = BFS::findMinEdgePath(circuit_.graph, curVertex, cpVertex, lastEdgeId, true);
        } else if (currentMode_ == "ASTAR") {
            leg = AStar::findShortestPath(circuit_.graph, curVertex, cpVertex, activePreset_, w, norm_, lastEdgeId, true);
        } else {
            // DIJKSTRA (and smooth showcase path for DFS mode alongside DFS structural analysis)
            leg = Dijkstra::findShortestPath(circuit_.graph, curVertex, cpVertex, activePreset_, w, norm_, lastEdgeId, true);
        }

        if (!leg.found || leg.path.size() < 2) {
            activeRoute_.found = false;
            break;
        }

        for (size_t i = 1; i < leg.path.size(); ++i) {
            activeRoute_.path.push_back(leg.path[i]);
        }
        for (int eid : leg.edgeIds) {
            activeRoute_.edgeIds.push_back(eid);
        }
        activeRoute_.distance += leg.distance;
        activeRoute_.estimatedTime += leg.estimatedTime;
        activeRoute_.estimatedFuel += leg.estimatedFuel;
        activeRoute_.scalarCost += leg.scalarCost;
        activeRoute_.stats.visitedNodes += leg.stats.visitedNodes;
        activeRoute_.stats.expandedNodes += leg.stats.expandedNodes;
        activeRoute_.stats.relaxedEdges += leg.stats.relaxedEdges;
        activeRoute_.stats.heapOperations += leg.stats.heapOperations;
        activeRoute_.stats.executionTimeUs += leg.stats.executionTimeUs;

        curVertex = cpVertex;
        if (!leg.edgeIds.empty()) {
            lastEdgeId = leg.edgeIds.back();
        }
    }

    dfsResult_ = DFS::analyzeCircuit(circuit_.graph, startVertex_, targetVertex_);

    buildAnimationPolyline();
    resetExploration();
}

void TrackExplorerScreen::buildAnimationPolyline() {
    animSamples_.clear();
    totalAnimDist_ = 0.0;

    if (!activeRoute_.found || activeRoute_.path.size() < 2 ||
        activeRoute_.edgeIds.size() + 1 != activeRoute_.path.size()) {
        return;
    }

    const double PI = 3.14159265358979323846;

    auto evalEdge = [&](int fromId, int toId, int edgeId, double t,
                        double& px, double& py, double& tx, double& ty) -> bool {
        const Vertex* v1 = circuit_.graph.getVertex(fromId);
        const Vertex* v2 = circuit_.graph.getVertex(toId);
        if (!v1 || !v2) return false;
        t = std::max(0.0, std::min(1.0, t));

        double rcx = 0.0, rcy = 0.0;
        if (getRoundaboutGroupId(circuit_.graph, edgeId, rcx, rcy) != 0) {
            double r1 = std::hypot(v1->x - rcx, v1->y - rcy);
            double r2 = std::hypot(v2->x - rcx, v2->y - rcy);
            double radius = (r1 > 1.0 && r2 > 1.0) ? ((1.0 - t) * r1 + t * r2) : 36.0;
            double th1 = std::atan2(v1->y - rcy, v1->x - rcx);
            double th2 = std::atan2(v2->y - rcy, v2->x - rcx);
            double dth = th2 - th1;
            while (dth > PI) dth -= 2.0 * PI;
            while (dth < -PI) dth += 2.0 * PI;
            double th = th1 + t * dth;
            double vx = -std::sin(th) * dth;
            double vy =  std::cos(th) * dth;
            double vLen = std::hypot(vx, vy);
            if (vLen > 1e-6) { tx = vx / vLen; ty = vy / vLen; }
            else { tx = -std::sin(th); ty = std::cos(th); }
            px = rcx + radius * std::cos(th);
            py = rcy + radius * std::sin(th);
            return true;
        }

        double dx = v2->x - v1->x;
        double dy = v2->y - v1->y;
        double len = std::hypot(dx, dy);
        if (len > 1e-6) { tx = dx / len; ty = dy / len; }
        else { tx = 1.0; ty = 0.0; }
        px = (1.0 - t) * v1->x + t * v2->x;
        py = (1.0 - t) * v1->y + t * v2->y;
        return true;
    };

    auto getSegLen = [&](int fromId, int toId, int edgeId) -> double {
        const Vertex* v1 = circuit_.graph.getVertex(fromId);
        const Vertex* v2 = circuit_.graph.getVertex(toId);
        if (!v1 || !v2) return 1.0;
        double rcx = 0.0, rcy = 0.0;
        if (getRoundaboutGroupId(circuit_.graph, edgeId, rcx, rcy) != 0) {
            double r = 0.5 * (std::hypot(v1->x - rcx, v1->y - rcy) + std::hypot(v2->x - rcx, v2->y - rcy));
            double th1 = std::atan2(v1->y - rcy, v1->x - rcx);
            double th2 = std::atan2(v2->y - rcy, v2->x - rcx);
            double dth = th2 - th1;
            while (dth > PI) dth -= 2.0 * PI;
            while (dth < -PI) dth += 2.0 * PI;
            return std::max(1.0, r * std::abs(dth));
        }
        return std::max(1.0, std::hypot(v2->x - v1->x, v2->y - v1->y));
    };

    // Track next expected sequential checkpoint so checkpoints reveal strictly in order 1 -> 2 -> ... -> K
    int nextExpectedCP = 1;
    const size_t numEdges = activeRoute_.edgeIds.size();

    for (size_t i = 0; i < numEdges; ++i) {
        int vA = activeRoute_.path[i];
        int vB = activeRoute_.path[i + 1];
        int eid = activeRoute_.edgeIds[i];
        double segLen = getSegLen(vA, vB, eid);
        bool over = isOverpassEdgeId(eid);

        double dummyX = 0.0, dummyY = 0.0;
        int currRa = getRoundaboutGroupId(circuit_.graph, eid, dummyX, dummyY);

        int prevV = (i > 0) ? activeRoute_.path[i - 1] : -1;
        int prevE = (i > 0) ? activeRoute_.edgeIds[i - 1] : -1;
        int nextV = (i + 2 < activeRoute_.path.size()) ? activeRoute_.path[i + 2] : -1;
        int nextE = (i + 1 < numEdges) ? activeRoute_.edgeIds[i + 1] : -1;

        double prevLen = (prevV >= 0) ? getSegLen(prevV, vA, prevE) : 0.0;
        double nextLen = (nextV >= 0) ? getSegLen(vB, nextV, nextE) : 0.0;
        int prevRa = (prevE >= 0) ? getRoundaboutGroupId(circuit_.graph, prevE, dummyX, dummyY) : 0;
        int nextRa = (nextE >= 0) ? getRoundaboutGroupId(circuit_.graph, nextE, dummyX, dummyY) : 0;

        const Vertex* vertA = circuit_.graph.getVertex(vA);
        const Vertex* vertB = circuit_.graph.getVertex(vB);
        bool isCP_A = (vertA && vertA->checkpointOrder >= 1 && vertA->checkpointOrder <= 10);
        bool isCP_B = (vertB && vertB->checkpointOrder >= 1 && vertB->checkpointOrder <= 10);

        int steps = std::max(6, static_cast<int>(std::ceil(segLen / 3.5)));
        int startStep = (i == 0) ? 0 : 1;

        for (int st = startStep; st <= steps; ++st) {
            double frac = static_cast<double>(st) / static_cast<double>(steps);
            double s = frac * segLen;
            double px = 0.0, py = 0.0, tx = 1.0, ty = 0.0;
            bool usedFillet = false;

            // Entry Bézier corner fillet (disabled at checkpoint vertices so the traced line attaches directly into every checkpoint!)
            if (!isCP_A && prevV >= 0 && !(currRa != 0 && currRa == prevRa)) {
                double rF = std::min({20.0, 0.40 * prevLen, 0.40 * segLen});
                if (rF > 2.0 && s < rF) {
                    double inX, inY, inTx, inTy, outX, outY, outTx, outTy;
                    evalEdge(prevV, vA, prevE, 1.0, inX, inY, inTx, inTy);
                    evalEdge(vA, vB, eid, 0.0, outX, outY, outTx, outTy);
                    double dot = std::max(-1.0, std::min(1.0, inTx * outTx + inTy * outTy));
                    double turn = std::acos(dot) * 180.0 / PI;
                    if (turn > 12.0 && turn < 170.0) {
                        double p0x, p0y, p2x, p2y, dtx, dty;
                        evalEdge(prevV, vA, prevE, 1.0 - rF / prevLen, p0x, p0y, dtx, dty);
                        evalEdge(vA, vB, eid, rF / segLen, p2x, p2y, dtx, dty);
                        double p1x = 0.5 * (inX + outX), p1y = 0.5 * (inY + outY);
                        double u = 0.5 + 0.5 * (s / rF);
                        double omt = 1.0 - u;
                        px = omt * omt * p0x + 2.0 * omt * u * p1x + u * u * p2x;
                        py = omt * omt * p0y + 2.0 * omt * u * p1y + u * u * p2y;
                        double bx = 2.0 * omt * (p1x - p0x) + 2.0 * u * (p2x - p1x);
                        double by = 2.0 * omt * (p1y - p0y) + 2.0 * u * (p2y - p1y);
                        double bLen = std::hypot(bx, by);
                        if (bLen > 1e-6) { tx = bx / bLen; ty = by / bLen; usedFillet = true; }
                    }
                }
            }

            // Exit Bézier corner fillet (disabled at checkpoint vertices so the traced line attaches directly into every checkpoint!)
            if (!usedFillet && !isCP_B && nextV >= 0 && !(currRa != 0 && currRa == nextRa)) {
                double rF = std::min({20.0, 0.40 * segLen, 0.40 * nextLen});
                if (rF > 2.0 && (segLen - s) < rF) {
                    double inX, inY, inTx, inTy, outX, outY, outTx, outTy;
                    evalEdge(vA, vB, eid, 1.0, inX, inY, inTx, inTy);
                    evalEdge(vB, nextV, nextE, 0.0, outX, outY, outTx, outTy);
                    double dot = std::max(-1.0, std::min(1.0, inTx * outTx + inTy * outTy));
                    double turn = std::acos(dot) * 180.0 / PI;
                    if (turn > 12.0 && turn < 170.0) {
                        double p0x, p0y, p2x, p2y, dtx, dty;
                        evalEdge(vA, vB, eid, 1.0 - rF / segLen, p0x, p0y, dtx, dty);
                        evalEdge(vB, nextV, nextE, rF / nextLen, p2x, p2y, dtx, dty);
                        double p1x = 0.5 * (inX + outX), p1y = 0.5 * (inY + outY);
                        double u = 0.5 * (1.0 - (segLen - s) / rF);
                        double omt = 1.0 - u;
                        px = omt * omt * p0x + 2.0 * omt * u * p1x + u * u * p2x;
                        py = omt * omt * p0y + 2.0 * omt * u * p1y + u * u * p2y;
                        double bx = 2.0 * omt * (p1x - p0x) + 2.0 * u * (p2x - p1x);
                        double by = 2.0 * omt * (p1y - p0y) + 2.0 * u * (p2y - p1y);
                        double bLen = std::hypot(bx, by);
                        if (bLen > 1e-6) { tx = bx / bLen; ty = by / bLen; usedFillet = true; }
                    }
                }
            }

            if (!usedFillet) {
                evalEdge(vA, vB, eid, frac, px, py, tx, ty);
            }

            if (!animSamples_.empty()) {
                totalAnimDist_ += std::hypot(px - animSamples_.back().x, py - animSamples_.back().y);
            }

            int cpTrig = 0;
            if (st == steps) {
                const Vertex* vEnd = circuit_.graph.getVertex(vB);
                if (vEnd && vEnd->checkpointOrder == nextExpectedCP && nextExpectedCP <= targetCheckpointOrder_) {
                    cpTrig = nextExpectedCP;
                    nextExpectedCP++;
                }
            }

            AnimSample smp;
            smp.x = px;
            smp.y = py;
            smp.angle = std::atan2(ty, tx) * 180.0 / PI + 90.0;
            smp.cumDist = totalAnimDist_;
            smp.checkpointReached = cpTrig;
            smp.isOverpass = over;
            animSamples_.push_back(smp);
        }
    }
}

void TrackExplorerScreen::startExploration() {
    if (animSamples_.size() < 2) return;
    animState_ = ExploreAnimState::Running;
    animDist_ = 0.0;
    lastVisitedCheckpoint_ = 0;
    // Immediately hide ALL checkpoints; each checkpoint will reveal as the animated path visits it!
    revealedCheckpoints_.fill(false);
}

void TrackExplorerScreen::resetExploration() {
    animState_ = ExploreAnimState::Idle;
    animDist_ = 0.0;
    lastVisitedCheckpoint_ = 0;
    revealedCheckpoints_.fill(false);
}

sf::Vector2f TrackExplorerScreen::screenToMapWorld(sf::Vector2f screenPos) const {
    // Inverse of mapView viewport (X: 400..1280, Y: 0..720) -> world box centered at (640.35, 380.0)
    float u = (screenPos.x - kSidebarW) / kArenaW;
    float v = screenPos.y / kWinH;
    float wx = (kWorldCenterX - kWorldViewW * 0.5f) + u * kWorldViewW;
    float wy = (kWorldCenterY - kWorldViewH * 0.5f) + v * kWorldViewH;
    return sf::Vector2f(wx, wy);
}

void TrackExplorerScreen::handleEvent(const sf::Event& event) {
    if (event.type == sf::Event::MouseMoved) {
        mousePos_ = sf::Vector2i(event.mouseMove.x, event.mouseMove.y);
    } else if (event.type == sf::Event::KeyPressed) {
        if (event.key.code == sf::Keyboard::Escape) {
            nextScreen_ = ScreenType::MainMenu;
        } else if (event.key.code == sf::Keyboard::Space || event.key.code == sf::Keyboard::Enter) {
            if (animState_ == ExploreAnimState::Idle || animState_ == ExploreAnimState::Completed) {
                startExploration();
            } else if (animState_ == ExploreAnimState::Running) {
                animState_ = ExploreAnimState::Paused;
            } else if (animState_ == ExploreAnimState::Paused) {
                animState_ = ExploreAnimState::Running;
            }
        } else if (event.key.code == sf::Keyboard::R) {
            resetExploration();
        } else if (event.key.code == sf::Keyboard::Num1) {
            activePreset_ = RoutingPreset::Balanced; recalculateRoutes();
        } else if (event.key.code == sf::Keyboard::Num2) {
            activePreset_ = RoutingPreset::Speed; recalculateRoutes();
        } else if (event.key.code == sf::Keyboard::Num3) {
            activePreset_ = RoutingPreset::Economy; recalculateRoutes();
        } else if (event.key.code == sf::Keyboard::Num4) {
            activePreset_ = RoutingPreset::Safety; recalculateRoutes();
        }
    } else if (event.type == sf::Event::MouseButtonPressed && event.mouseButton.button == sf::Mouse::Left) {
        sf::Vector2f mPos(static_cast<float>(event.mouseButton.x), static_cast<float>(event.mouseButton.y));

        // 1. Track selector pills (Monza, Canyon, City)
        for (int i = 0; i < 3; ++i) {
            if (kTrackBtns[i].contains(mPos)) {
                AudioManager::instance().playClick();
                loadCircuit(i);
                return;
            }
        }

        // 2. Algorithm selector pills
        const char* modes[4] = {"DIJKSTRA", "ASTAR", "BFS", "DFS"};
        for (int i = 0; i < 4; ++i) {
            if (kAlgoBtns[i].contains(mPos)) {
                AudioManager::instance().playClick();
                currentMode_ = modes[i];
                recalculateRoutes();
                return;
            }
        }

        // 3. Preset selector pills
        const RoutingPreset presets[4] = {
            RoutingPreset::Balanced, RoutingPreset::Speed, RoutingPreset::Economy, RoutingPreset::Safety
        };
        for (int i = 0; i < 4; ++i) {
            if (kPresetBtns[i].contains(mPos)) {
                AudioManager::instance().playClick();
                activePreset_ = presets[i];
                recalculateRoutes();
                return;
            }
        }

        // 4. Sidebar Checkpoint 1..10 selector grid
        for (int cp = 1; cp <= 10; ++cp) {
            if (getCheckpointBtnRect(cp).contains(mPos)) {
                AudioManager::instance().playClick();
                targetCheckpointOrder_ = cp;
                recalculateRoutes();
                return;
            }
        }

        // 5. Footer buttons
        if (kMenuBtnRect.contains(mPos)) {
            AudioManager::instance().playClick();
            nextScreen_ = ScreenType::MainMenu;
            return;
        }
        if (kExploreBtnRect.contains(mPos)) {
            AudioManager::instance().playClick();
            if (animState_ == ExploreAnimState::Idle || animState_ == ExploreAnimState::Completed) {
                startExploration();
            } else if (animState_ == ExploreAnimState::Running) {
                animState_ = ExploreAnimState::Paused;
            } else if (animState_ == ExploreAnimState::Paused) {
                animState_ = ExploreAnimState::Running;
            }
            return;
        }
        if (kResetBtnRect.contains(mPos)) {
            AudioManager::instance().playClick();
            resetExploration();
            return;
        }

        // 6. Direct clicking on any checkpoint badge in the Right Map Arena!
        if (mPos.x > kSidebarW) {
            sf::Vector2f wPos = screenToMapWorld(mPos);
            int bestCP = -1;
            double bestDist = 28.0;
            for (const auto& v : circuit_.graph.getAllVertices()) {
                if (v.checkpointOrder >= 1 && v.checkpointOrder <= 10) {
                    double d = std::hypot(wPos.x - v.x, wPos.y - v.y);
                    if (d < bestDist) {
                        bestDist = d;
                        bestCP = v.checkpointOrder;
                    }
                }
            }
            if (bestCP != -1) {
                AudioManager::instance().playClick();
                targetCheckpointOrder_ = bestCP;
                recalculateRoutes();
                return;
            }
        }
    }
}

void TrackExplorerScreen::update(double dt) {
    double clampedDt = std::min(dt, 0.05);
    animClock_ += clampedDt;

    if (animState_ == ExploreAnimState::Running && !animSamples_.empty()) {
        animDist_ += animSpeed_ * clampedDt;
        if (animDist_ >= totalAnimDist_) {
            animDist_ = totalAnimDist_;
            animState_ = ExploreAnimState::Completed;
        }

        // Reveal each checkpoint the moment the traced ribbon touches its outer rim (15px from center)
        for (const auto& s : animSamples_) {
            if (s.cumDist - 15.0 <= animDist_ + 1e-4) {
                if (s.checkpointReached >= 1 && s.checkpointReached <= targetCheckpointOrder_) {
                    revealedCheckpoints_[s.checkpointReached] = true;
                    lastVisitedCheckpoint_ = std::max(lastVisitedCheckpoint_, s.checkpointReached);
                }
            } else {
                break;
            }
        }

        // Guarantee final target checkpoint is revealed cleanly upon completion
        if (animState_ == ExploreAnimState::Completed) {
            revealedCheckpoints_[targetCheckpointOrder_] = true;
            lastVisitedCheckpoint_ = targetCheckpointOrder_;
        }
    }
}

void TrackExplorerScreen::render(sf::RenderTarget& target) {
    target.clear(sf::Color(14, 20, 30));

    auto& ru = RenderUtils::instance();
    const sf::View defaultView = target.getDefaultView();
    const sf::Color algoCol = getAlgoColor();
    const int algoColorId = getAlgoColorId();

    // 1. Fullscreen clean skyline background
    const sf::Texture* bgTex = ru.getTexture("game_bg");
    if (bgTex) {
        sf::Sprite bgSp(*bgTex);
        bgSp.setPosition(0.0f, 0.0f);
        target.draw(bgSp);
    }

    // Soft atmospheric backdrop on right arena
    sf::RectangleShape arenaBackdrop(sf::Vector2f(kArenaW, kWinH));
    arenaBackdrop.setPosition(kSidebarW, 0.0f);
    arenaBackdrop.setFillColor(sf::Color(10, 16, 26, 60));
    target.draw(arenaBackdrop);

    // Map rectangle framing the racing simulation ground
    const float mapX = 482.0f;
    const float mapY = 12.0f;
    const float mapW = 716.0f;
    const float mapH = 696.0f;
    const float mapRadius = 24.0f;

    // =========================================================================
    // ZONE 1: RIGHT MAP ARENA (X: 400..1280, Y: 0..720) — IDENTICAL TO RACING
    // =========================================================================
    sf::View mapView;
    mapView.setCenter(kWorldCenterX, kWorldCenterY);
    mapView.setSize(kWorldViewW, kWorldViewH);
    mapView.setViewport(sf::FloatRect(kSidebarW / kWinW, 0.0f, kArenaW / kWinW, 1.0f));
    target.setView(mapView);

    // 0. Authentic rounded city map + roundabout islands (with CCW flow chevrons and contained hub typography)
    ru.drawTrackBackground(target);
    ru.drawRoundaboutMarkers(target, static_cast<float>(animClock_));

    // 1. Roads & permanent roadblock barricades (hide dead-end spur Edge 54 except in DFS mode)
    for (const auto& edge : circuit_.graph.getAllEdges()) {
        if (edge.id == 54 && currentMode_ != "DFS") continue;
        const Vertex* v1 = circuit_.graph.getVertex(edge.from);
        const Vertex* v2 = circuit_.graph.getVertex(edge.to);
        if (!v1 || !v2) continue;

        if (!(edge.isShortcut && edge.status == EdgeStatus::Blocked)) {
            ru.drawRoadEdge(target, v1->x, v1->y, v2->x, v2->y, edge, false, sf::Color::Cyan, false, false);
        }
        if (!edge.isShortcut && edge.status == EdgeStatus::Blocked) {
            ru.drawPermanentRoadBlockage(target, v1->x, v1->y, v2->x, v2->y, static_cast<float>(animClock_));
        }
    }

    // Helper to render the wide glowing animated path trail (3 layered passes for seamless curves!)
    auto drawAnimatedPathLayer = [&](bool drawOverpassOnly) {
        if (animState_ == ExploreAnimState::Idle || animSamples_.size() < 2 || animDist_ <= 0.1) return;

        auto drawPass = [&](float halfW, sf::Color col, bool addJointCaps) {
            sf::VertexArray quads(sf::Quads);
            for (size_t i = 0; i + 1 < animSamples_.size(); ++i) {
                const auto& a = animSamples_[i];
                const auto& b = animSamples_[i + 1];
                if (a.cumDist >= animDist_) break;

                bool segOver = a.isOverpass || b.isOverpass;
                if (segOver != drawOverpassOnly) continue;

                double ex = b.x, ey = b.y;
                bool partial = false;
                if (b.cumDist > animDist_) {
                    double span = std::max(1e-6, b.cumDist - a.cumDist);
                    double frac = std::max(0.0, std::min(1.0, (animDist_ - a.cumDist) / span));
                    ex = a.x + (b.x - a.x) * frac;
                    ey = a.y + (b.y - a.y) * frac;
                    partial = true;
                }

                double dx = ex - a.x;
                double dy = ey - a.y;
                double len = std::hypot(dx, dy);
                if (len >= 1e-4) {
                    double nx = -dy / len * halfW;
                    double ny =  dx / len * halfW;
                    quads.append(sf::Vertex(sf::Vector2f(static_cast<float>(a.x + nx), static_cast<float>(a.y + ny)), col));
                    quads.append(sf::Vertex(sf::Vector2f(static_cast<float>(ex  + nx), static_cast<float>(ey  + ny)), col));
                    quads.append(sf::Vertex(sf::Vector2f(static_cast<float>(ex  - nx), static_cast<float>(ey  - ny)), col));
                    quads.append(sf::Vertex(sf::Vector2f(static_cast<float>(a.x - nx), static_cast<float>(a.y - ny)), col));
                }

                if (addJointCaps) {
                    sf::CircleShape cap(halfW);
                    cap.setOrigin(halfW, halfW);
                    cap.setPosition(static_cast<float>(ex), static_cast<float>(ey));
                    cap.setFillColor(col);
                    target.draw(cap);
                }

                if (partial) break;
            }
            if (quads.getVertexCount() > 0) {
                target.draw(quads);
            }
        };

        // Pass 1: Soft neon outer bloom (27px total width)
        sf::Color gCol = algoCol;
        gCol.a = 62;
        drawPass(13.5f, gCol, false);

        // Pass 2: Sleek bold solid route ribbon (15px total width) with seamless curve join caps
        sf::Color rCol = algoCol;
        rCol.a = 238;
        drawPass(7.5f, rCol, true);

        // Pass 3: Crisp luminous white centerline core (4.4px total width) with smooth joins
        drawPass(2.2f, sf::Color(255, 255, 255, 220), true);
    };

    // Compute exact interpolated explorer head position & angle
    double headX = 0.0, headY = 0.0, headAngle = 90.0;
    bool headOverpass = false;
    bool hasHead = (animState_ != ExploreAnimState::Idle && animSamples_.size() >= 2);
    if (hasHead) {
        headX = animSamples_.front().x;
        headY = animSamples_.front().y;
        headAngle = animSamples_.front().angle;
        headOverpass = animSamples_.front().isOverpass;
        for (size_t i = 0; i + 1 < animSamples_.size(); ++i) {
            const auto& a = animSamples_[i];
            const auto& b = animSamples_[i + 1];
            if (animDist_ <= b.cumDist || i + 2 == animSamples_.size()) {
                double span = std::max(1e-6, b.cumDist - a.cumDist);
                double frac = std::max(0.0, std::min(1.0, (animDist_ - a.cumDist) / span));
                headX = a.x + (b.x - a.x) * frac;
                headY = a.y + (b.y - a.y) * frac;
                double dAng = b.angle - a.angle;
                while (dAng > 180.0) dAng -= 360.0;
                while (dAng < -180.0) dAng += 360.0;
                headAngle = a.angle + dAng * frac;
                headOverpass = a.isOverpass || b.isOverpass;
                break;
            }
        }
    }

    auto drawExplorerHead = [&]() {
        if (!hasHead) return;
        std::string spriteName = (currentMode_ == "DIJKSTRA") ? "car_red" :
                                 (currentMode_ == "BFS")      ? "car_blue" :
                                 (currentMode_ == "ASTAR")    ? "car_yellow" : "car_green";
        // Leading glowing pulse aura around the tip of the animated path
        float p = 0.5f + 0.5f * std::sin(static_cast<float>(animClock_) * 6.0f);
        sf::CircleShape aura(18.0f + 4.0f * p);
        aura.setOrigin(18.0f + 4.0f * p, 18.0f + 4.0f * p);
        aura.setPosition(static_cast<float>(headX), static_cast<float>(headY));
        sf::Color aCol = algoCol;
        aCol.a = static_cast<sf::Uint8>(65 + 35 * p);
        aura.setFillColor(aCol);
        target.draw(aura);

        const sf::Texture* carTex = ru.getTexture(spriteName);
        if (carTex) {
            float fScale = 0.29f;
            sf::Sprite shadow(*carTex);
            shadow.setOrigin(carTex->getSize().x * 0.5f, carTex->getSize().y * 0.5f);
            shadow.setPosition(static_cast<float>(headX + 2.8), static_cast<float>(headY + 3.2));
            shadow.setRotation(static_cast<float>(headAngle));
            shadow.setColor(sf::Color(0, 0, 0, 100));
            shadow.setScale(fScale, fScale);
            target.draw(shadow);

            sf::Sprite car(*carTex);
            car.setOrigin(carTex->getSize().x * 0.5f, carTex->getSize().y * 0.5f);
            car.setPosition(static_cast<float>(headX), static_cast<float>(headY));
            car.setRotation(static_cast<float>(headAngle));
            car.setScale(fScale, fScale);
            target.draw(car);
        }
    };

    // 2. Non-checkpoint ground vertices (Start/Finish, Fuel, Nitro, and DFS DeadEnd)
    for (const auto& v : circuit_.graph.getAllVertices()) {
        if (v.type == VertexType::DeadEnd && currentMode_ != "DFS") continue;
        if (v.checkpointOrder >= 1 && v.checkpointOrder <= 10) continue;
        ru.drawVertexNode(target, v, v.type == VertexType::Start, v.type == VertexType::Finish, false, static_cast<float>(animClock_));
    }

    // 3. Ground-level animated path & active explorer car (passes UNDER flyovers & connects INTO checkpoints)
    drawAnimatedPathLayer(false);
    if (hasHead && !headOverpass && animState_ != ExploreAnimState::Completed) {
        drawExplorerHead();
    }

    // 4. Flyover Bridge Decks over underpass segments
    ru.drawFlyoverBridges(target);

    // 5. Elevated overpass animated path (passes OVER flyovers & connects INTO checkpoints)
    drawAnimatedPathLayer(true);

    // 6. Visible Checkpoint Badges drawn ON TOP of both tracing ribbon layers so the wide
    //    traced route cleanly connects into each checkpoint rim and NEVER passes over it!
    for (const auto& v : circuit_.graph.getAllVertices()) {
        if (v.checkpointOrder < 1 || v.checkpointOrder > 10) continue;

        bool visible = false;
        bool isHighlight = false;
        int colorId = 0;
        int clearedCount = 0;
        std::vector<int> pips;

        if (animState_ == ExploreAnimState::Idle) {
            // INITIAL STATE: Display ALL 10 checkpoints; highlight selected target checkpoint
            visible = true;
            isHighlight = (v.checkpointOrder == targetCheckpointOrder_);
            colorId = isHighlight ? algoColorId : 0;
            clearedCount = 0;
        } else if (revealedCheckpoints_[v.checkpointOrder]) {
            // ANIMATION STARTED / COMPLETED: Reveal checkpoints sequentially 1..target as visited
            visible = true;
            isHighlight = (v.checkpointOrder == targetCheckpointOrder_);
            colorId = algoColorId;
            clearedCount = 1;
            pips.push_back(algoColorId);
        }

        if (visible) {
            // Solid opaque backing disc prevents any ribbon glow/core from bleeding through the badge
            float rMask = isHighlight ? 16.0f : 14.5f;
            sf::CircleShape maskDisc(rMask);
            maskDisc.setOrigin(rMask, rMask);
            maskDisc.setPosition(static_cast<float>(v.x), static_cast<float>(v.y));
            maskDisc.setFillColor(sf::Color(11, 17, 28, 255));
            target.draw(maskDisc);

            ru.drawDecoratedCheckpoint(target, v, isHighlight,
                                       colorId,
                                       clearedCount, 1, pips, static_cast<float>(animClock_));
        }
    }

    // 7. Active explorer car on overpass bridges (passes OVER flyovers during animation)
    if (hasHead && headOverpass && animState_ != ExploreAnimState::Completed) {
        drawExplorerHead();
    }

    // =========================================================================
    // ZONE 2: LEFT EXPLORER SIDEBAR (X: 0..400, Y: 0..720) — HIGH-TECH CYBER THEME
    // =========================================================================
    target.setView(defaultView);

    // Mask map corners with seamless background and draw sleek rounded perimeter (Zero extra outer border!)
    RenderUtils::drawRoundedMapBorderAndMask(target, mapX, mapY, mapW, mapH, mapRadius, bgTex, sf::Color(0, 185, 235, 140), 1.8f);

    // Sidebar deep frosted background
    sf::RectangleShape sidebarBg(sf::Vector2f(kSidebarW, kWinH));
    sidebarBg.setPosition(0.0f, 0.0f);
    sidebarBg.setFillColor(sf::Color(12, 17, 26, 245));
    target.draw(sidebarBg);

    // Double cyber divider
    sf::RectangleShape divBase(sf::Vector2f(2.0f, kWinH));
    divBase.setPosition(kSidebarW - 2.0f, 0.0f);
    divBase.setFillColor(sf::Color(22, 34, 52));
    target.draw(divBase);

    sf::RectangleShape divNeon(sf::Vector2f(1.5f, kWinH));
    divNeon.setPosition(kSidebarW - 0.5f, 0.0f);
    divNeon.setFillColor(sf::Color(0, 205, 250, 190));
    target.draw(divNeon);

    auto drawCardBg = [&](float x, float y, float w, float h, sf::Color outline = sf::Color(0, 160, 215, 175)) {
        sf::ConvexShape shadow = createRoundedRect(x + 2.0f, y + 3.0f, w, h, 6.0f);
        shadow.setFillColor(sf::Color(0, 0, 0, 140));
        target.draw(shadow);

        sf::ConvexShape card = createRoundedRect(x, y, w, h, 6.0f);
        card.setFillColor(sf::Color(16, 25, 38, 240));
        card.setOutlineColor(outline);
        card.setOutlineThickness(1.5f);
        target.draw(card);

        // Top highlight lip
        sf::RectangleShape lip(sf::Vector2f(w - 12.0f, 1.2f));
        lip.setPosition(x + 6.0f, y + 1.2f);
        lip.setFillColor(sf::Color(255, 255, 255, 60));
        target.draw(lip);
    };

    sf::Vector2f mPos(static_cast<float>(mousePos_.x), static_cast<float>(mousePos_.y));

    // --- CARD 1: TRACK EXPLORER HEADER & CIRCUIT SELECTOR (Y: 12..90) ---
    drawCardBg(14.0f, 12.0f, 372.0f, 78.0f, sf::Color(0, 185, 235, 190));

    sf::Text headerTxt;
    headerTxt.setFont(ru.getMainFont());
    std::string cName = circuit_.name;
    if (cName.size() > 24) cName = cName.substr(0, 23) + ".";
    headerTxt.setString(cName);
    headerTxt.setCharacterSize(14);
    headerTxt.setFillColor(sf::Color(0, 220, 255));
    headerTxt.setStyle(sf::Text::Bold);
    headerTxt.setPosition(24.0f, 19.0f);
    target.draw(headerTxt);

    // Status Indicator with vector icon (no clumsy bracket block)
    {
        std::string badgeText = "READY";
        std::string badgeIcon = "antenna";
        sf::Color stCol = sf::Color(135, 195, 235);
        if (animState_ == ExploreAnimState::Running) {
            badgeText = "EXPLORING";
            badgeIcon = "play";
            stCol = sf::Color(60, 235, 125);
        } else if (animState_ == ExploreAnimState::Paused) {
            badgeText = "PAUSED";
            badgeIcon = "pause";
            stCol = sf::Color(255, 175, 45);
        } else if (animState_ == ExploreAnimState::Completed) {
            badgeText = "ARRIVED";
            badgeIcon = "flag";
            stCol = sf::Color(255, 220, 55);
        }

        RenderUtils::drawVectorIcon(target, badgeIcon, 305.0f, 23.0f, 11.0f, stCol);

        sf::Text stBadge;
        stBadge.setFont(ru.getMainFont());
        stBadge.setCharacterSize(10);
        stBadge.setStyle(sf::Text::Bold);
        stBadge.setString(badgeText);
        stBadge.setFillColor(stCol);
        stBadge.setPosition(314.0f, 18.0f);
        target.draw(stBadge);
    }

    const char* trackLabels[3] = {"1: MONZA", "2: CANYON", "3: CITY"};
    for (int i = 0; i < 3; ++i) {
        bool active = (currentTrackIndex_ == i);
        bool hovered = kTrackBtns[i].contains(mPos);
        sf::Color topCol = active ? sf::Color(240, 145, 20) : sf::Color(28, 40, 58);
        sf::Color botCol = active ? sf::Color(175, 90, 10)  : sf::Color(16, 24, 38);
        sf::Color bdrCol = active ? sf::Color(255, 205, 60) : sf::Color(55, 80, 112);
        sf::Color txtCol = active ? sf::Color::White        : sf::Color(190, 215, 240);
        drawCyberButton(target, kTrackBtns[i], trackLabels[i], hovered, active,
                        topCol, botCol, bdrCol, txtCol, ru.getMainFont(), 12, 4.0f, "flag");
    }

    // --- CARD 2: ALGORITHM & COST PRESET (Y: 98..214) ---
    drawCardBg(14.0f, 98.0f, 372.0f, 116.0f);

    sf::Text algTitle;
    algTitle.setFont(ru.getMainFont());
    algTitle.setString("PATHFINDING ALGORITHM");
    algTitle.setCharacterSize(11);
    algTitle.setFillColor(sf::Color(0, 210, 255));
    algTitle.setStyle(sf::Text::Bold);
    algTitle.setPosition(24.0f, 105.0f);
    target.draw(algTitle);

    const char* algoLabels[4] = {"DIJKSTRA", "A*", "BFS", "DFS"};
    const char* algoKeys[4]   = {"DIJKSTRA", "ASTAR", "BFS", "DFS"};
    const char* algoIcons[4]  = {"star", "lightning", "branch", "tree"};
    for (int i = 0; i < 4; ++i) {
        bool active = (currentMode_ == algoKeys[i]);
        bool hovered = kAlgoBtns[i].contains(mPos);
        sf::Color topCol, botCol, bdrCol;
        if (active) {
            if (i == 0) { // Dijkstra
                topCol = sf::Color(215, 45, 45);  botCol = sf::Color(140, 20, 20);  bdrCol = sf::Color(255, 90, 90);
            } else if (i == 1) { // A*
                topCol = sf::Color(235, 155, 20); botCol = sf::Color(160, 95, 10);  bdrCol = sf::Color(255, 215, 60);
            } else if (i == 2) { // BFS
                topCol = sf::Color(24, 130, 225); botCol = sf::Color(12, 75, 145);  bdrCol = sf::Color(65, 185, 255);
            } else { // DFS
                topCol = sf::Color(28, 145, 80);  botCol = sf::Color(15, 85, 45);   bdrCol = sf::Color(60, 235, 125);
            }
        } else {
            topCol = sf::Color(24, 34, 50); botCol = sf::Color(14, 20, 32); bdrCol = sf::Color(50, 70, 98);
        }
        sf::Color txtCol = active ? sf::Color::White : sf::Color(175, 195, 220);
        drawCyberButton(target, kAlgoBtns[i], algoLabels[i], hovered, active,
                        topCol, botCol, bdrCol, txtCol, ru.getMainFont(), 11, 4.0f, algoIcons[i]);
    }

    sf::Text prTitle;
    prTitle.setFont(ru.getMainFont());
    prTitle.setString("MULTI-CRITERIA COST PRESET (KEYS 1-4)");
    prTitle.setCharacterSize(10);
    prTitle.setFillColor(sf::Color(145, 165, 190));
    prTitle.setPosition(24.0f, 159.0f);
    target.draw(prTitle);

    const char* prLabels[4] = {"1:BAL", "2:SPD", "3:ECO", "4:SAF"};
    const char* prIcons[4]  = {"scale", "speed", "leaf", "shield"};
    const RoutingPreset prVals[4] = {
        RoutingPreset::Balanced, RoutingPreset::Speed, RoutingPreset::Economy, RoutingPreset::Safety
    };
    for (int i = 0; i < 4; ++i) {
        bool active = (activePreset_ == prVals[i]);
        bool hovered = kPresetBtns[i].contains(mPos);
        sf::Color topCol = active ? sf::Color(0, 160, 225) : sf::Color(22, 32, 46);
        sf::Color botCol = active ? sf::Color(0, 95, 150)  : sf::Color(13, 19, 30);
        sf::Color bdrCol = active ? sf::Color(0, 225, 255) : sf::Color(45, 65, 90);
        sf::Color txtCol = active ? sf::Color::White       : sf::Color(160, 185, 210);
        drawCyberButton(target, kPresetBtns[i], prLabels[i], hovered, active,
                        topCol, botCol, bdrCol, txtCol, ru.getMainFont(), 10, 4.0f, prIcons[i]);
    }

    // --- CARD 3: TARGET CHECKPOINT SELECTOR (Y: 222..332) ---
    drawCardBg(14.0f, 222.0f, 372.0f, 110.0f);

    sf::Text cpTitle;
    cpTitle.setFont(ru.getMainFont());
    cpTitle.setString("EXPLORE: START -> CHECKPOINT " + std::to_string(targetCheckpointOrder_));
    cpTitle.setCharacterSize(11);
    cpTitle.setFillColor(sf::Color(0, 210, 255));
    cpTitle.setStyle(sf::Text::Bold);
    cpTitle.setPosition(24.0f, 229.0f);
    target.draw(cpTitle);

    sf::Text cpHint;
    cpHint.setFont(ru.getMainFont());
    cpHint.setString("Pick CP below or click directly on map");
    cpHint.setCharacterSize(10);
    cpHint.setFillColor(sf::Color(145, 165, 190));
    cpHint.setPosition(24.0f, 243.0f);
    target.draw(cpHint);

    for (int cp = 1; cp <= 10; ++cp) {
        sf::FloatRect r = getCheckpointBtnRect(cp);
        bool selected = (cp == targetCheckpointOrder_);
        bool hovered = r.contains(mPos);
        sf::Color topCol, botCol, bdrCol;
        if (selected) {
            topCol = sf::Color(std::min(255, algoCol.r + 35), std::min(255, algoCol.g + 35), std::min(255, algoCol.b + 35));
            botCol = sf::Color(algoCol.r * 2 / 3, algoCol.g * 2 / 3, algoCol.b * 2 / 3);
            bdrCol = sf::Color::White;
        } else {
            topCol = sf::Color(24, 34, 50);
            botCol = sf::Color(14, 20, 32);
            bdrCol = sf::Color(50, 70, 98);
        }
        sf::Color txtCol = selected ? sf::Color::White : sf::Color(180, 200, 225);
        drawCyberButton(target, r, "CP " + std::to_string(cp), hovered, selected,
                        topCol, botCol, bdrCol, txtCol, ru.getMainFont(), 10, 4.0f, "flag");
    }

    // --- CARD 4: EXPLORATION TELEMETRY & ALGORITHM METRICS (Y: 340..654) ---
    drawCardBg(14.0f, 340.0f, 372.0f, 314.0f);

    sf::Text metTitle;
    metTitle.setFont(ru.getMainFont());
    metTitle.setString(currentMode_ + " EXPLORATION TELEMETRY");
    metTitle.setCharacterSize(12);
    metTitle.setFillColor(algoCol);
    metTitle.setStyle(sf::Text::Bold);
    metTitle.setPosition(24.0f, 348.0f);
    target.draw(metTitle);

    if (currentMode_ != "DFS") {
        // 2x2 Summary Stat Tiles
        auto drawTile = [&](float x, float y, const std::string& lbl, const std::string& val, sf::Color vc) {
            sf::ConvexShape box = createRoundedRect(x, y, 171.0f, 46.0f, 4.0f);
            box.setFillColor(sf::Color(14, 20, 30));
            box.setOutlineColor(sf::Color(42, 60, 86));
            box.setOutlineThickness(1.0f);
            target.draw(box);

            // Subtle top highlight lip
            sf::RectangleShape lip(sf::Vector2f(163.0f, 1.0f));
            lip.setPosition(x + 4.0f, y + 1.0f);
            lip.setFillColor(sf::Color(255, 255, 255, 40));
            target.draw(lip);

            sf::Text l;
            l.setFont(ru.getMainFont());
            l.setString(lbl);
            l.setCharacterSize(9);
            l.setFillColor(sf::Color(145, 165, 190));
            l.setPosition(x + 8.0f, y + 5.0f);
            target.draw(l);

            sf::Text v;
            v.setFont(ru.getMonoFont());
            v.setString(val);
            v.setCharacterSize(15);
            v.setFillColor(vc);
            v.setStyle(sf::Text::Bold);
            v.setPosition(x + 8.0f, y + 21.0f);
            target.draw(v);
        };

        std::stringstream ssDist, ssTime, ssFuel, ssHops;
        ssDist << std::fixed << std::setprecision(0) << activeRoute_.distance << " m";
        ssTime << std::fixed << std::setprecision(1) << activeRoute_.estimatedTime << " s";
        ssFuel << std::fixed << std::setprecision(1) << activeRoute_.estimatedFuel << " units";
        ssHops << activeRoute_.edgeIds.size() << " edges";

        drawTile(24.0f,  372.0f, "TOTAL DISTANCE",   activeRoute_.found ? ssDist.str() : "N/A", sf::Color::White);
        drawTile(205.0f, 372.0f, "EST. TRAVEL TIME", activeRoute_.found ? ssTime.str() : "N/A", sf::Color(255, 220, 80));
        drawTile(24.0f,  424.0f, "EST. FUEL USE",    activeRoute_.found ? ssFuel.str() : "N/A", sf::Color(60, 235, 130));
        drawTile(205.0f, 424.0f, "PATH HOPS",        activeRoute_.found ? ssHops.str() : "N/A", algoCol);

        // Live Animation Progress Bar
        float progPct = (totalAnimDist_ > 1e-4) ? static_cast<float>(animDist_ / totalAnimDist_) : 0.0f;
        sf::Text pLbl;
        pLbl.setFont(ru.getMainFont());
        std::stringstream ssProg;
        ssProg << "EXPLORATION PROGRESS: " << static_cast<int>(progPct * 100.0f) << "%  (VISITED CP "
               << lastVisitedCheckpoint_ << " / " << targetCheckpointOrder_ << ")";
        pLbl.setString(activeRoute_.found ? ssProg.str()
                                          : std::string("DESTINATION UNREACHABLE: no open legal route from the start"));
        pLbl.setCharacterSize(10);
        pLbl.setFillColor(activeRoute_.found ? sf::Color(185, 205, 225) : sf::Color(255, 90, 90));
        pLbl.setStyle(sf::Text::Bold);
        pLbl.setPosition(24.0f, 480.0f);
        target.draw(pLbl);

        sf::ConvexShape pBg = createRoundedRect(24.0f, 498.0f, 352.0f, 12.0f, 3.0f);
        pBg.setFillColor(sf::Color(14, 19, 29));
        pBg.setOutlineColor(sf::Color(55, 75, 100));
        pBg.setOutlineThickness(1.0f);
        target.draw(pBg);

        float fillW = 352.0f * std::max(0.0f, std::min(1.0f, progPct));
        if (fillW > 6.0f) {
            sf::ConvexShape pFill = createRoundedRect(24.0f, 498.0f, fillW, 12.0f, 3.0f);
            pFill.setFillColor(algoCol);
            target.draw(pFill);
        }

        // Algorithm Counters Sub-Card
        sf::ConvexShape cntBox = createRoundedRect(24.0f, 520.0f, 352.0f, 92.0f, 4.0f);
        cntBox.setFillColor(sf::Color(14, 19, 29));
        cntBox.setOutlineColor(sf::Color(42, 60, 86));
        cntBox.setOutlineThickness(1.0f);
        target.draw(cntBox);

        // Highlight line
        sf::RectangleShape cntLip(sf::Vector2f(344.0f, 1.0f));
        cntLip.setPosition(28.0f, 521.0f);
        cntLip.setFillColor(sf::Color(255, 255, 255, 30));
        target.draw(cntLip);

        std::stringstream ssCnt;
        ssCnt << "ALGORITHM PERFORMANCE COUNTERS\n"
              << "  Expanded Nodes:   " << activeRoute_.stats.expandedNodes << "\n"
              << "  Relaxed Edges:    " << activeRoute_.stats.relaxedEdges << "\n"
              << "  Heap Operations:  " << activeRoute_.stats.heapOperations << "\n"
              << "  Compute Time:     " << std::fixed << std::setprecision(1) << activeRoute_.stats.executionTimeUs << " us";
        sf::Text cntTxt;
        cntTxt.setFont(ru.getMonoFont());
        cntTxt.setString(ssCnt.str());
        cntTxt.setCharacterSize(11);
        cntTxt.setFillColor(sf::Color(200, 215, 232));
        cntTxt.setPosition(34.0f, 526.0f);
        target.draw(cntTxt);

        // Concise Algorithm Insight Banner
        sf::ConvexShape insPill = createRoundedRect(20.0f, 618.0f, 360.0f, 26.0f, 4.0f);
        insPill.setFillColor(sf::Color(12, 22, 34));
        insPill.setOutlineColor(sf::Color(0, 180, 230, 140));
        insPill.setOutlineThickness(1.0f);
        target.draw(insPill);

        std::string insight = (currentMode_ == "BFS")
            ? "BFS minimizes edge hops -> prefers wide outer boulevards."
            : (currentMode_ == "ASTAR")
            ? "A* uses Euclidean heuristic -> optimal route, fewer nodes."
            : "Dijkstra optimizes multi-criteria cost via min-heap.";
        sf::Text insTxt;
        insTxt.setFont(ru.getMainFont());
        insTxt.setString(insight);
        insTxt.setCharacterSize(11);
        insTxt.setFillColor(sf::Color(150, 210, 240));
        insTxt.setPosition(28.0f, 624.0f);
        target.draw(insTxt);
    } else {
        // DFS Structural Circuit Analysis View
        sf::ConvexShape dfsBox = createRoundedRect(24.0f, 374.0f, 352.0f, 266.0f, 5.0f);
        dfsBox.setFillColor(sf::Color(14, 19, 29));
        dfsBox.setOutlineColor(sf::Color(42, 60, 86));
        dfsBox.setOutlineThickness(1.0f);
        target.draw(dfsBox);

        // Highlight line
        sf::RectangleShape dfsLip(sf::Vector2f(344.0f, 1.0f));
        dfsLip.setPosition(28.0f, 375.0f);
        dfsLip.setFillColor(sf::Color(255, 255, 255, 30));
        target.draw(dfsLip);

        std::stringstream ssDfs;
        ssDfs << "DFS GRAPH STRUCTURAL AUDIT\n\n";
        ssDfs << "Cycles Detected:      " << (dfsResult_.hasCycle ? "YES (Circuit Valid)" : "NO") << "\n";
        ssDfs << "Connected Components: " << dfsResult_.componentCount << "\n";
        ssDfs << "Dead Ends Found:      " << dfsResult_.deadEndVertices.size();
        if (!dfsResult_.deadEndVertices.empty()) {
            ssDfs << " (V" << dfsResult_.deadEndVertices.front() << ")";
        }
        ssDfs << "\n\n";
        ssDfs << "BOUNDED ALTERNATIVE ROUTES\n";
        ssDfs << "(Start -> CP " << targetCheckpointOrder_ << "): "
              << dfsResult_.alternativePaths.size() << " simple paths\n\n";
        size_t maxShow = std::min<size_t>(dfsResult_.alternativePaths.size(), 5);
        for (size_t i = 0; i < maxShow; ++i) {
            const auto& ap = dfsResult_.alternativePaths[i];
            ssDfs << " #" << (i + 1) << " (" << (ap.size() > 0 ? ap.size() - 1 : 0) << " hops): ";
            size_t lim = std::min<size_t>(ap.size(), 7);
            for (size_t k = 0; k < lim; ++k) {
                ssDfs << ap[k] << (k + 1 < lim ? ">" : "");
            }
            if (ap.size() > lim) ssDfs << ">..";
            ssDfs << "\n";
        }
        ssDfs << "\nPress EXPLORE to animate Start -> CP " << targetCheckpointOrder_ << "!";

        sf::Text dfsTxt;
        dfsTxt.setFont(ru.getMonoFont());
        dfsTxt.setString(ssDfs.str());
        dfsTxt.setCharacterSize(11);
        dfsTxt.setFillColor(sf::Color(200, 220, 235));
        dfsTxt.setPosition(34.0f, 384.0f);
        target.draw(dfsTxt);
    }

    // --- FOOTER CONTROLS (Y: 666..706) ---
    // Menu Button (Left Arrow)
    drawCyberButton(target, kMenuBtnRect, "MENU", kMenuBtnRect.contains(mPos), false,
                    sf::Color(28, 75, 130), sf::Color(14, 45, 82), sf::Color(0, 180, 240),
                    sf::Color::White, ru.getMainFont(), 13, 5.0f, "arrow_left");

    // Explore Button (Play / Pause / Replay)
    std::string exploreLabel = (animState_ == ExploreAnimState::Running) ? "PAUSE" :
                               (animState_ == ExploreAnimState::Paused)  ? "RESUME" :
                               (animState_ == ExploreAnimState::Completed) ? "REPLAY" : "RUN PATH";
    std::string expIcon = (animState_ == ExploreAnimState::Running) ? "pause" :
                          (animState_ == ExploreAnimState::Completed) ? "restart" : "play";
    bool isRunning = (animState_ == ExploreAnimState::Running);
    sf::Color expTop = isRunning ? sf::Color(235, 140, 20) : sf::Color(26, 145, 78);
    sf::Color expBot = isRunning ? sf::Color(155, 85, 10)  : sf::Color(14, 85, 45);
    sf::Color expBdr = isRunning ? sf::Color(255, 205, 60) : sf::Color(60, 235, 130);
    drawCyberButton(target, kExploreBtnRect, exploreLabel, kExploreBtnRect.contains(mPos), false,
                    expTop, expBot, expBdr, sf::Color::White, ru.getMainFont(), 13, 5.0f, expIcon);

    // Reset Button (Refresh Arrow)
    drawCyberButton(target, kResetBtnRect, "RESET", kResetBtnRect.contains(mPos), false,
                    sf::Color(180, 40, 36), sf::Color(110, 22, 20), sf::Color(240, 70, 65),
                    sf::Color::White, ru.getMainFont(), 13, 5.0f, "restart");
}

} // namespace src

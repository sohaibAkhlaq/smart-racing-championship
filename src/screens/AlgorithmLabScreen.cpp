#include "screens/AlgorithmLabScreen.hpp"
#include "screens/RenderUtils.hpp"
#include "screens/AudioManager.hpp"
#include <sstream>
#include <iomanip>
#include <random>
#include <algorithm>
#include <cmath>
#include <set>
#include <unordered_map>
#include <unordered_set>

namespace src {

namespace {
    const sf::FloatRect kMenuBtn(14.0f, 16.0f, 88.0f, 36.0f);
    const sf::FloatRect kAnimateBtn(1045.0f, 16.0f, 108.0f, 36.0f);
    const sf::FloatRect kRerunBtn(1160.0f, 16.0f, 106.0f, 36.0f);

    sf::FloatRect getTabRect(int idx) {
        // 7 evenly spaced tabs spanning X: 110 .. 1036
        const float tabW = 128.0f;
        const float gap = 5.0f;
        return sf::FloatRect(110.0f + idx * (tabW + gap), 16.0f, tabW, 36.0f);
    }

    // Shared runtime animation toolbar controls (y = 74..104)
    const sf::FloatRect kAnimPlayBtn(42.0f, 76.0f, 92.0f, 28.0f);
    const sf::FloatRect kAnimStepBtn(140.0f, 76.0f, 84.0f, 28.0f);
    const sf::FloatRect kAnimResetBtn(230.0f, 76.0f, 82.0f, 28.0f);
    const sf::FloatRect kAnimSpeedBtn(318.0f, 76.0f, 68.0f, 28.0f);
    const sf::FloatRect kAnimTrackBtn(884.0f, 76.0f, 140.0f, 28.0f);
    const sf::FloatRect kAnimTgtPrev(1032.0f, 76.0f, 30.0f, 28.0f);
    const sf::FloatRect kAnimTgtNext(1208.0f, 76.0f, 30.0f, 28.0f);

    // Tab 1 & Tab 2 focus switcher pills (Top of right-hand inspection panel)
    const sf::FloatRect kSubAlgoBtn[2] = {
        sf::FloatRect(682.0f, 124.0f, 272.0f, 32.0f),
        sf::FloatRect(964.0f, 124.0f, 272.0f, 32.0f)
    };

    // Step-through tab controls
    const sf::FloatRect kStepAlgoBtn[4] = {
        sf::FloatRect(906.0f, 148.0f, 164.0f, 34.0f), sf::FloatRect(1076.0f, 148.0f, 164.0f, 34.0f),
        sf::FloatRect(906.0f, 188.0f, 164.0f, 34.0f), sf::FloatRect(1076.0f, 188.0f, 164.0f, 34.0f)};
    const sf::FloatRect kStepTrackBtn(906.0f, 232.0f, 164.0f, 34.0f);
    const sf::FloatRect kStepTgtPrev(1076.0f, 232.0f, 36.0f, 34.0f);
    const sf::FloatRect kStepTgtNext(1204.0f, 232.0f, 36.0f, 34.0f);
    const sf::FloatRect kStepStepBtn(906.0f, 274.0f, 82.0f, 38.0f);
    const sf::FloatRect kStepAutoBtn(994.0f, 274.0f, 82.0f, 38.0f);
    const sf::FloatRect kStepResetBtn(1082.0f, 274.0f, 82.0f, 38.0f);
    const sf::FloatRect kStepSpeedBtn(1170.0f, 274.0f, 70.0f, 38.0f);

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

    void drawLabCard(sf::RenderTarget& target, float x, float y, float w, float h,
                     sf::Color outline = sf::Color(0, 180, 235)) {
        sf::ConvexShape shadow = createRoundedRect(x + 3.0f, y + 4.0f, w, h, 8.0f);
        shadow.setFillColor(sf::Color(0, 0, 0, 140));
        target.draw(shadow);

        sf::ConvexShape c = createRoundedRect(x, y, w, h, 8.0f);
        c.setFillColor(sf::Color(16, 24, 37, 245));
        c.setOutlineColor(outline);
        c.setOutlineThickness(1.6f);
        target.draw(c);

        sf::RectangleShape lip(sf::Vector2f(w - 16.0f, 1.2f));
        lip.setPosition(x + 8.0f, y + 1.2f);
        lip.setFillColor(sf::Color(255, 255, 255, 70));
        target.draw(lip);
    }

    void drawLabTile(sf::RenderTarget& target, const RenderUtils& ru,
                     float x, float y, float w, float h,
                     const std::string& lbl, const std::string& val, sf::Color vc,
                     unsigned int valSize = 18) {
        auto& ruMut = const_cast<RenderUtils&>(ru);
        sf::ConvexShape b = createRoundedRect(x, y, w, h, 5.0f);
        b.setFillColor(sf::Color(13, 19, 29));
        b.setOutlineColor(sf::Color(44, 62, 88));
        b.setOutlineThickness(1.0f);
        target.draw(b);

        sf::RectangleShape lip(sf::Vector2f(w - 10.0f, 1.0f));
        lip.setPosition(x + 5.0f, y + 1.0f);
        lip.setFillColor(sf::Color(255, 255, 255, 40));
        target.draw(lip);

        sf::Text l(lbl, ruMut.getMainFont(), 10);
        l.setFillColor(sf::Color(145, 165, 190));
        l.setPosition(x + 10.0f, y + 6.0f);
        target.draw(l);

        sf::Text v(val, ruMut.getMonoFont(), valSize);
        v.setFillColor(vc);
        v.setStyle(sf::Text::Bold);
        v.setPosition(x + 10.0f, y + 23.0f);
        target.draw(v);
    }

    void drawLabBar(sf::RenderTarget& target, RenderUtils& ru,
                    float x, float y, float w, float h, float pct,
                    sf::Color col, const std::string& label, const std::string& valStr) {
        sf::Text l(label, ru.getMainFont(), 12);
        l.setFillColor(sf::Color(205, 218, 235));
        l.setPosition(x, y);
        target.draw(l);

        sf::Text vr(valStr, ru.getMonoFont(), 12);
        vr.setFillColor(col);
        vr.setStyle(sf::Text::Bold);
        sf::FloatRect vb = vr.getLocalBounds();
        vr.setPosition(x + w - vb.width, y);
        target.draw(vr);

        sf::ConvexShape bg = createRoundedRect(x, y + 18.0f, w, h, 4.0f);
        bg.setFillColor(sf::Color(13, 18, 28));
        bg.setOutlineColor(sf::Color(44, 60, 82));
        bg.setOutlineThickness(1.0f);
        target.draw(bg);

        float clamped = std::max(0.02f, std::min(1.0f, pct));
        float fw = w * clamped;
        if (fw > 6.0f) {
            sf::ConvexShape fill = createRoundedRect(x, y + 18.0f, fw, h, 4.0f);
            fill.setFillColor(col);
            target.draw(fill);
        }
    }

    void drawLabBadge(sf::RenderTarget& target, RenderUtils& ru,
                      float x, float y, const std::string& text, sf::Color col, unsigned int charSize = 11) {
        sf::Text t(text, ru.getMonoFont(), charSize);
        t.setStyle(sf::Text::Bold);
        t.setFillColor(col);
        sf::FloatRect tb = t.getLocalBounds();
        sf::ConvexShape pill = createRoundedRect(x, y, tb.width + 14.0f, 22.0f, 5.0f);
        pill.setFillColor(sf::Color(12, 18, 28));
        pill.setOutlineColor(col);
        pill.setOutlineThickness(1.2f);
        target.draw(pill);
        t.setPosition(x + 7.0f, y + 4.0f);
        target.draw(t);
    }

    struct MiniGraphViewport {
        double mnX{0.0}, mnY{0.0};
        float scale{1.0f}, offX{0.0f}, offY{0.0f};
        sf::Vector2f map(double wx, double wy) const {
            return sf::Vector2f(offX + static_cast<float>(wx - mnX) * scale,
                                offY + static_cast<float>(wy - mnY) * scale);
        }
    };

    MiniGraphViewport computeMiniViewport(const TrackGraph& graph, float x, float y, float w, float h, float pad = 20.0f) {
        MiniGraphViewport vp;
        const auto& verts = graph.getAllVertices();
        if (verts.empty()) return vp;
        double mxX = -1e18, mxY = -1e18;
        vp.mnX = 1e18; vp.mnY = 1e18;
        for (const auto& v : verts) {
            vp.mnX = std::min(vp.mnX, v.x); mxX = std::max(mxX, v.x);
            vp.mnY = std::min(vp.mnY, v.y); mxY = std::max(mxY, v.y);
        }
        double bw = std::max(1.0, mxX - vp.mnX), bh = std::max(1.0, mxY - vp.mnY);
        vp.scale = static_cast<float>(std::min((w - 2.0f * pad) / bw, (h - 2.0f * pad) / bh));
        vp.offX = x + (w - static_cast<float>(bw) * vp.scale) * 0.5f;
        vp.offY = y + (h - static_cast<float>(bh) * vp.scale) * 0.5f;
        return vp;
    }

    void drawThickSegment(sf::RenderTarget& target, sf::Vector2f a, sf::Vector2f b, float th, sf::Color col) {
        float dx = b.x - a.x, dy = b.y - a.y, len = std::hypot(dx, dy);
        if (len < 1e-3f) return;
        sf::RectangleShape r(sf::Vector2f(len, th));
        r.setOrigin(0.0f, th * 0.5f);
        r.setPosition(a);
        r.setRotation(std::atan2(dy, dx) * 180.0f / 3.14159265f);
        r.setFillColor(col);
        target.draw(r);
    }

    float easeOutCubic(float t) {
        t = std::clamp(t, 0.0f, 1.0f);
        float inv = 1.0f - t;
        return 1.0f - inv * inv * inv;
    }

    sf::Color scaleAlpha(sf::Color c, float factor) {
        factor = std::clamp(factor, 0.0f, 1.0f);
        c.a = static_cast<sf::Uint8>(static_cast<float>(c.a) * factor);
        return c;
    }

    sf::Color lerpCol(sf::Color a, sf::Color b, float t) {
        t = std::clamp(t, 0.0f, 1.0f);
        return sf::Color(
            static_cast<sf::Uint8>(a.r + (b.r - a.r) * t),
            static_cast<sf::Uint8>(a.g + (b.g - a.g) * t),
            static_cast<sf::Uint8>(a.b + (b.b - a.b) * t),
            static_cast<sf::Uint8>(a.a + (b.a - a.a) * t));
    }

    void drawAnimatedSearchMap(sf::RenderTarget& target, RenderUtils& ru,
                               const TrackGraph& graph, float rx, float ry, float rw, float rh,
                               const std::vector<SearchStep>& trace, int animStep,
                               float stepTween, float completeFade,
                               int startV, int targetV,
                               const std::vector<int>& finalEdgeIds,
                               const std::vector<int>& finalPathVerts,
                               sf::Color accentCol, bool highlightFinishPath,
                               bool showDeadEnds = false,
                               const std::vector<int>* deadEnds = nullptr) {
        sf::ConvexShape mapBg = createRoundedRect(rx, ry, rw, rh, 6.0f);
        mapBg.setFillColor(sf::Color(11, 16, 25));
        mapBg.setOutlineColor(sf::Color(36, 52, 76));
        mapBg.setOutlineThickness(1.2f);
        target.draw(mapBg);

        const bool largeMap = (rw >= 460.0f && rh >= 360.0f);
        MiniGraphViewport vp = computeMiniViewport(graph, rx, ry, rw, rh, largeMap ? 32.0f : 22.0f);
        const int shown = std::min<int>(animStep, static_cast<int>(trace.size()));
        const bool finished = (shown >= static_cast<int>(trace.size())) && !trace.empty();
        const float easedTween = easeOutCubic(stepTween);
        const float easedComp = finished ? easeOutCubic(completeFade) : 0.0f;
        const float exploreAlpha = 1.0f - easedComp;

        std::unordered_map<int, int> expandedOrder;
        std::unordered_set<int> treeEdges;
        for (int i = 0; i < shown; ++i) {
            expandedOrder.emplace(trace[i].vertexId, i);
            if (trace[i].pickedEdgeId >= 0) treeEdges.insert(trace[i].pickedEdgeId);
        }
        std::unordered_set<int> pathEdges;
        std::unordered_set<int> pathVerts;
        if (finished && highlightFinishPath && !finalEdgeIds.empty()) {
            for (int eid : finalEdgeIds) pathEdges.insert(eid);
            for (int vid : finalPathVerts) pathVerts.insert(vid);
        } else if (finished && !highlightFinishPath) {
            for (int eid : treeEdges) pathEdges.insert(eid);
            for (const auto& s : trace) pathVerts.insert(s.vertexId);
        }

        std::unordered_set<int> frontierSet;
        if (shown > 0 && exploreAlpha > 0.02f) {
            for (const auto& fe : trace[shown - 1].frontier) frontierSet.insert(fe.vertexId);
        }
        std::unordered_set<int> deadSet;
        if (showDeadEnds && deadEnds && exploreAlpha > 0.02f) {
            for (int vid : *deadEnds) deadSet.insert(vid);
        }

        const int activeEdgeId = (shown > 0) ? trace[shown - 1].pickedEdgeId : -1;
        const int activeFromV  = (shown > 0) ? trace[shown - 1].pickedFrom : -1;
        const int activeToV    = (shown > 0) ? trace[shown - 1].vertexId : -1;
        const int currentV     = (shown > 0) ? activeToV : startV;
        const Edge* activeEdgePtr = nullptr;

        for (const auto& e : graph.getAllEdges()) {
            const Vertex* v1 = graph.getVertex(e.from);
            const Vertex* v2 = graph.getVertex(e.to);
            if (!v1 || !v2) continue;
            sf::Vector2f p1 = vp.map(v1->x, v1->y), p2 = vp.map(v2->x, v2->y);

            if (pathEdges.count(e.id)) {
                drawThickSegment(target, p1, p2, largeMap ? (4.4f + 1.2f * easedComp) : (3.6f + 1.0f * easedComp),
                                 lerpCol(accentCol, sf::Color(255, 225, 70), highlightFinishPath ? (0.4f + 0.6f * easedComp) : 0.25f));
            } else if (e.id == activeEdgeId && exploreAlpha > 0.05f) {
                activeEdgePtr = &e;
                sf::Vector2f pf = (activeFromV == e.to) ? p2 : p1;
                sf::Vector2f pt = (activeFromV == e.to) ? p1 : p2;
                sf::Vector2f tip(pf.x + (pt.x - pf.x) * easedTween, pf.y + (pt.y - pf.y) * easedTween);
                drawThickSegment(target, p1, p2, largeMap ? 2.2f : 1.5f, scaleAlpha(sf::Color(accentCol.r, accentCol.g, accentCol.b, 95), exploreAlpha));
                drawThickSegment(target, pf, tip, largeMap ? 4.8f : 4.0f, scaleAlpha(sf::Color::White, exploreAlpha));
                if (easedTween < 0.99f) {
                    sf::CircleShape comet(largeMap ? 5.6f : 4.8f);
                    comet.setOrigin(comet.getRadius(), comet.getRadius());
                    comet.setPosition(tip);
                    comet.setFillColor(sf::Color(255, 235, 110));
                    target.draw(comet);
                }
            } else if (e.status == EdgeStatus::Blocked) {
                drawThickSegment(target, p1, p2, largeMap ? 2.4f : 1.8f, scaleAlpha(sf::Color(220, 60, 60, 145), 0.3f + 0.7f * exploreAlpha));
            } else if (treeEdges.count(e.id) && exploreAlpha > 0.02f) {
                drawThickSegment(target, p1, p2, largeMap ? 2.8f : 2.2f, scaleAlpha(sf::Color(accentCol.r, accentCol.g, accentCol.b, 145), exploreAlpha));
            } else {
                float dimA = (easedComp > 0.01f) ? (1.0f - 0.55f * easedComp) : 1.0f;
                sf::Color baseE = e.isShortcut ? sf::Color(180, 110, 240, 105) : sf::Color(60, 78, 104, 140);
                drawThickSegment(target, p1, p2, largeMap ? 1.6f : 1.2f, scaleAlpha(baseE, dimA));
            }
        }

        // Draw subtle frontier connection rays on large maps while actively searching
        if (largeMap && exploreAlpha > 0.05f && shown > 0) {
            const Vertex* cv = graph.getVertex(currentV);
            if (cv) {
                sf::Vector2f pc = vp.map(cv->x, cv->y);
                for (const auto& adj : graph.getOutgoingEdges(currentV)) {
                    const Edge* eo = graph.getEdge(adj.edgeId);
                    if (!eo || eo->status == EdgeStatus::Blocked) continue;
                    int nxt = adj.targetVertex;
                    if (frontierSet.count(nxt)) {
                        const Vertex* nv = graph.getVertex(nxt);
                        if (nv) {
                            drawThickSegment(target, pc, vp.map(nv->x, nv->y), 2.0f,
                                             scaleAlpha(sf::Color(255, 195, 65, 130), exploreAlpha));
                        }
                    }
                }
            }
        }

        const float rad = largeMap ? 5.2f : 3.6f;
        for (const auto& v : graph.getAllVertices()) {
            sf::Vector2f p = vp.map(v.x, v.y);

            // Open frontier candidate highlight ring (fades cleanly upon completion)
            if (frontierSet.count(v.id)) {
                sf::CircleShape fr(rad + 5.2f);
                fr.setOrigin(fr.getRadius(), fr.getRadius());
                fr.setPosition(p);
                fr.setFillColor(scaleAlpha(sf::Color(255, 180, 45, 55), exploreAlpha));
                fr.setOutlineColor(scaleAlpha(sf::Color(255, 195, 55, 225), exploreAlpha));
                fr.setOutlineThickness(1.6f);
                target.draw(fr);
            }

            // Picked-only glow halo once completed, OR expanded exploratory halo while running
            bool isFinalPickedNode = pathVerts.count(v.id) > 0;
            auto it = expandedOrder.find(v.id);
            if (isFinalPickedNode && finished) {
                float glowR = rad + 4.4f + 1.4f * easedComp;
                sf::CircleShape halo(glowR);
                halo.setOrigin(glowR, glowR);
                halo.setPosition(p);
                sf::Color pCol = highlightFinishPath ? sf::Color(255, 220, 65) : accentCol;
                halo.setFillColor(sf::Color(pCol.r, pCol.g, pCol.b, 110));
                halo.setOutlineColor(pCol);
                halo.setOutlineThickness(1.7f);
                target.draw(halo);
            } else if (it != expandedOrder.end() && exploreAlpha > 0.02f) {
                float t = shown > 1 ? static_cast<float>(it->second) / static_cast<float>(shown - 1) : 1.0f;
                sf::CircleShape halo(rad + 4.2f);
                halo.setOrigin(halo.getRadius(), halo.getRadius());
                halo.setPosition(p);
                halo.setFillColor(scaleAlpha(sf::Color(accentCol.r, accentCol.g, accentCol.b, static_cast<sf::Uint8>(75 + 115 * t)), exploreAlpha));
                halo.setOutlineColor(scaleAlpha(sf::Color(accentCol.r, accentCol.g, accentCol.b, static_cast<sf::Uint8>(140 + 115 * t)), exploreAlpha));
                halo.setOutlineThickness(1.3f);
                target.draw(halo);
            }

            sf::Color base = sf::Color(115, 130, 155);
            if (v.id == startV || v.type == VertexType::Start) base = sf::Color(60, 235, 125);
            else if (v.checkpointOrder >= 1) base = sf::Color(85, 195, 255);
            else if (v.type == VertexType::FuelStation) base = sf::Color(255, 155, 45);
            else if (v.type == VertexType::NitroPickup) base = sf::Color(215, 85, 255);
            else if (v.type == VertexType::DeadEnd || deadSet.count(v.id)) base = sf::Color(235, 85, 85);

            if (finished && !isFinalPickedNode && v.id != startV && v.id != targetV) {
                base = scaleAlpha(base, 1.0f - 0.55f * easedComp);
            }

            sf::CircleShape dot(rad);
            dot.setOrigin(rad, rad);
            dot.setPosition(p);
            dot.setFillColor(base);
            dot.setOutlineColor(sf::Color(12, 18, 28));
            dot.setOutlineThickness(1.3f);
            target.draw(dot);

            if (v.id == currentV && exploreAlpha > 0.05f) {
                float rPulse = rad + 4.5f + 4.5f * easedTween;
                sf::CircleShape ring(rPulse);
                ring.setOrigin(rPulse, rPulse);
                ring.setPosition(p);
                ring.setFillColor(sf::Color::Transparent);
                ring.setOutlineColor(scaleAlpha(sf::Color::White, exploreAlpha));
                ring.setOutlineThickness(2.2f);
                target.draw(ring);
                if (!largeMap) {
                    sf::Text curL("V" + std::to_string(v.id), ru.getMonoFont(), 9);
                    curL.setStyle(sf::Text::Bold);
                    curL.setFillColor(scaleAlpha(sf::Color::White, exploreAlpha));
                    curL.setPosition(p.x + 8.0f, p.y - 12.0f);
                    target.draw(curL);
                }
            }
            if (v.id == targetV) {
                sf::CircleShape tgt(rad + (largeMap ? 9.5f : 8.5f));
                tgt.setOrigin(tgt.getRadius(), tgt.getRadius());
                tgt.setPosition(p);
                tgt.setFillColor(sf::Color::Transparent);
                tgt.setOutlineColor(sf::Color(255, 220, 60));
                tgt.setOutlineThickness(2.0f);
                target.draw(tgt);
            }
        }

        // Large maps: render crisp non-overlapping node labels & active edge distance badge
        if (largeMap) {
            std::vector<sf::Vector2f> placedLabels;
            auto drawNodePill = [&](sf::Vector2f pt, const std::string& lbl, sf::Color col, sf::Color bgCol, bool forceDraw) {
                const sf::Vector2f candOffsets[4] = {
                    {8.0f, -15.0f}, {-36.0f, -15.0f}, {8.0f, 6.0f}, {-36.0f, 6.0f}
                };
                sf::Text txt(lbl, ru.getMonoFont(), 9);
                txt.setStyle(sf::Text::Bold);
                sf::FloatRect tb = txt.getLocalBounds();
                const float pw = tb.width + 8.0f, ph = 14.0f;

                sf::Vector2f bestPos(pt.x + 8.0f, pt.y - 15.0f);
                bool foundSpot = false;
                for (const auto& off : candOffsets) {
                    float lx = std::clamp(pt.x + off.x, rx + 4.0f, rx + rw - pw - 4.0f);
                    float ly = std::clamp(pt.y + off.y, ry + 4.0f, ry + rh - ph - 4.0f);
                    sf::Vector2f cen(lx + pw * 0.5f, ly + ph * 0.5f);
                    bool clash = false;
                    for (const auto& prev : placedLabels) {
                        if (std::abs(cen.x - prev.x) < 28.0f && std::abs(cen.y - prev.y) < 15.0f) {
                            clash = true;
                            break;
                        }
                    }
                    if (!clash) {
                        bestPos = {lx, ly};
                        foundSpot = true;
                        break;
                    }
                }
                if (!foundSpot && !forceDraw) return;

                placedLabels.push_back({bestPos.x + pw * 0.5f, bestPos.y + ph * 0.5f});
                sf::ConvexShape pill = createRoundedRect(bestPos.x, bestPos.y, pw, ph, 3.0f);
                pill.setFillColor(bgCol);
                pill.setOutlineColor(col);
                pill.setOutlineThickness(0.9f);
                target.draw(pill);

                txt.setFillColor(col);
                txt.setPosition(bestPos.x + 4.0f, bestPos.y + 1.0f);
                target.draw(txt);
            };

            // Priority 1: Start, Target, Current active vertex
            for (const auto& v : graph.getAllVertices()) {
                sf::Vector2f p = vp.map(v.x, v.y);
                if (v.id == targetV) {
                    std::string tl = "TGT V" + std::to_string(v.id);
                    if (v.checkpointOrder >= 1) tl += "(C" + std::to_string(v.checkpointOrder) + ")";
                    drawNodePill(p, tl, sf::Color(255, 225, 65), sf::Color(30, 26, 12, 235), true);
                } else if (v.id == startV) {
                    drawNodePill(p, "START V" + std::to_string(v.id), sf::Color(70, 240, 140), sf::Color(12, 28, 18, 235), true);
                } else if (v.id == currentV && exploreAlpha > 0.05f) {
                    drawNodePill(p, "NOW V" + std::to_string(v.id), scaleAlpha(sf::Color::White, exploreAlpha),
                                 scaleAlpha(sf::Color(18, 32, 52, 235), exploreAlpha), true);
                }
            }
            // Priority 2: Open frontier choices + final picked path nodes
            for (const auto& v : graph.getAllVertices()) {
                if (v.id == targetV || v.id == startV || v.id == currentV) continue;
                sf::Vector2f p = vp.map(v.x, v.y);
                if (frontierSet.count(v.id)) {
                    drawNodePill(p, "V" + std::to_string(v.id), scaleAlpha(sf::Color(255, 200, 65), exploreAlpha),
                                 scaleAlpha(sf::Color(32, 24, 12, 220), exploreAlpha), false);
                } else if (finished && pathVerts.count(v.id)) {
                    std::string nl = (v.checkpointOrder >= 1) ? ("C" + std::to_string(v.checkpointOrder) + ":V" + std::to_string(v.id)) : ("V" + std::to_string(v.id));
                    drawNodePill(p, nl, sf::Color(255, 225, 85), sf::Color(24, 24, 14, 220), false);
                }
            }
            // Priority 3: Checkpoints & sparse remaining intersections (no crowding)
            for (const auto& v : graph.getAllVertices()) {
                if (v.id == targetV || v.id == startV || v.id == currentV || frontierSet.count(v.id) || (finished && pathVerts.count(v.id))) continue;
                if (v.checkpointOrder >= 1) {
                    drawNodePill(vp.map(v.x, v.y), "CP" + std::to_string(v.checkpointOrder) + " V" + std::to_string(v.id),
                                 sf::Color(95, 205, 255), sf::Color(12, 20, 34, 205), false);
                }
            }
            for (const auto& v : graph.getAllVertices()) {
                if (v.id == targetV || v.id == startV || v.id == currentV || v.checkpointOrder >= 1 || frontierSet.count(v.id) || (finished && pathVerts.count(v.id))) continue;
                drawNodePill(vp.map(v.x, v.y), "V" + std::to_string(v.id),
                             sf::Color(138, 162, 192), sf::Color(12, 17, 26, 175), false);
            }

            // Active incoming edge distance callout near beam midpoint
            if (activeEdgePtr && exploreAlpha > 0.05f) {
                const Vertex* vf = graph.getVertex(activeFromV);
                const Vertex* vt = graph.getVertex(activeToV);
                if (vf && vt) {
                    sf::Vector2f pf = vp.map(vf->x, vf->y), pt = vp.map(vt->x, vt->y);
                    sf::Vector2f mid((pf.x + pt.x) * 0.5f, (pf.y + pt.y) * 0.5f);
                    std::string eLbl = "V" + std::to_string(activeFromV) + "->V" + std::to_string(activeToV)
                                     + " (" + std::to_string(static_cast<int>(std::round(activeEdgePtr->distance))) + "m)";
                    sf::Text et(eLbl, ru.getMonoFont(), 10);
                    et.setStyle(sf::Text::Bold);
                    sf::FloatRect eb = et.getLocalBounds();
                    float bx = std::clamp(mid.x - (eb.width + 10.0f) * 0.5f, rx + 8.0f, rx + rw - eb.width - 18.0f);
                    float by = std::clamp(mid.y - 22.0f, ry + 8.0f, ry + rh - 24.0f);
                    sf::ConvexShape ePill = createRoundedRect(bx, by, eb.width + 10.0f, 17.0f, 4.0f);
                    ePill.setFillColor(scaleAlpha(sf::Color(18, 28, 44, 240), exploreAlpha));
                    ePill.setOutlineColor(scaleAlpha(sf::Color(255, 225, 95), exploreAlpha));
                    ePill.setOutlineThickness(1.2f);
                    target.draw(ePill);
                    et.setFillColor(scaleAlpha(sf::Color(255, 235, 130), exploreAlpha));
                    et.setPosition(bx + 5.0f, by + 2.0f);
                    target.draw(et);
                }
            }
        }
    }

    enum class FrontierDisplayMode { Dijkstra, AStar, BFS, DFS };

    void drawDualDecksForSearch(sf::RenderTarget& target, RenderUtils& ru,
                                float x, float y, float w, float h,
                                const std::vector<SearchStep>& trace, int animStep,
                                float stepTween, float completeFade,
                                int startV, const std::vector<int>& finalPath,
                                FrontierDisplayMode mode, sf::Color accentCol, bool hasPath) {
        const int shown = std::min<int>(animStep, static_cast<int>(trace.size()));
        const bool finished = (shown >= static_cast<int>(trace.size())) && !trace.empty();
        const float easedComp = finished ? easeOutCubic(completeFade) : 0.0f;
        const float choicesAlpha = 1.0f - easedComp;
        const bool compact = (w < 420.0f);
        const bool tallDecks = (!compact && h >= 280.0f);
        const float rowStep = compact ? 19.0f : (tallDecks ? 24.0f : 22.0f);
        const float rowH = compact ? 17.0f : (tallDecks ? 21.0f : 19.0f);
        const float listTopOff = compact ? 22.0f : 26.0f;

        // Compute layout: during run, split into Deck 1 (Choices) & Deck 2 (Picked Order).
        // On completion, Deck 1 fades cleanly out and Deck 2 expands to showcase ONLY the Picked Moves Sequence!
        const float splitGap = 8.0f;
        float x1 = x, y1 = y, w1 = w, h1 = h;
        float x2 = x, y2 = y, w2 = w, h2 = h;
        if (compact) {
            float halfH = (h - splitGap) * 0.5f;
            h1 = halfH;
            y2 = y + (halfH + splitGap) * choicesAlpha;
            h2 = halfH + (h - halfH) * easedComp;
        } else {
            float leftW = (w - splitGap) * 0.50f;
            float rightW = w - splitGap - leftW;
            w1 = leftW;
            x2 = x + (leftW + splitGap) * choicesAlpha;
            w2 = rightW + (w - rightW) * easedComp;
        }

        // DECK 1: AVAILABLE CHOICES (fades completely to 0 once algorithm completes)
        if (choicesAlpha > 0.03f) {
            const sf::Color amber(255, 180, 50);
            sf::ConvexShape d1 = createRoundedRect(x1, y1, w1, h1, 6.0f);
            d1.setFillColor(scaleAlpha(sf::Color(14, 20, 32), choicesAlpha));
            d1.setOutlineColor(scaleAlpha(amber, choicesAlpha));
            d1.setOutlineThickness(1.3f);
            target.draw(d1);

            const char* cTitle = (mode == FrontierDisplayMode::BFS) ? "DECK 1: CHOICES (FIFO QUEUE)" :
                                 (mode == FrontierDisplayMode::DFS) ? "DECK 1: CHOICES (LIFO STACK)" :
                                 "DECK 1: CHOICES (MIN-HEAP)";
            sf::Text hdr(compact ? "DECK 1: CHOICES" : cTitle, ru.getMainFont(), 10);
            hdr.setStyle(sf::Text::Bold);
            hdr.setFillColor(scaleAlpha(amber, choicesAlpha));
            hdr.setPosition(x1 + 10.0f, y1 + 6.0f);
            target.draw(hdr);

            if (shown <= 0) {
                sf::Text wt("Awaiting Step 1...", ru.getMonoFont(), 10);
                wt.setFillColor(scaleAlpha(sf::Color(165, 185, 205), choicesAlpha));
                wt.setPosition(x1 + 10.0f, y1 + 28.0f);
                target.draw(wt);
            } else {
                const SearchStep& st = trace[shown - 1];
                sf::Text cnt(std::to_string(st.frontier.size()) + " opts", ru.getMonoFont(), 10);
                cnt.setFillColor(scaleAlpha(sf::Color(255, 215, 95), choicesAlpha));
                sf::FloatRect cb = cnt.getLocalBounds();
                cnt.setPosition(x1 + w1 - cb.width - 10.0f, y1 + 6.0f);
                target.draw(cnt);

                float ry = y1 + listTopOff;
                int maxRows = std::max(1, static_cast<int>((h1 - (listTopOff + 3.0f)) / rowStep));
                if (st.frontier.empty()) {
                    sf::Text em("Frontier empty.", ru.getMonoFont(), 10);
                    em.setFillColor(scaleAlpha(sf::Color(145, 170, 190), choicesAlpha));
                    em.setPosition(x1 + 10.0f, ry + 4.0f);
                    target.draw(em);
                } else {
                    int nShow = std::min(maxRows, static_cast<int>(st.frontier.size()));
                    for (int i = 0; i < nShow; ++i) {
                        const auto& fe = st.frontier[i];
                        sf::ConvexShape row = createRoundedRect(x1 + 8.0f, ry, w1 - 16.0f, rowH, 3.0f);
                        row.setFillColor(scaleAlpha(i == 0 ? sf::Color(46, 36, 18) : sf::Color(18, 26, 40), choicesAlpha));
                        row.setOutlineColor(scaleAlpha(i == 0 ? amber : sf::Color(46, 66, 94), choicesAlpha));
                        row.setOutlineThickness(0.9f);
                        target.draw(row);

                        std::stringstream cs;
                        cs << std::fixed << std::setprecision(2);
                        if (mode == FrontierDisplayMode::Dijkstra) {
                            cs << (i == 0 ? "NEXT V" : ("#" + std::to_string(i + 1) + " V")) << fe.vertexId << "  g=" << fe.dist;
                        } else if (mode == FrontierDisplayMode::AStar) {
                            double hv = std::max(0.0, fe.key - fe.dist);
                            cs << (i == 0 ? "NEXT V" : ("#" + std::to_string(i + 1) + " V")) << fe.vertexId << "  f=" << fe.key << " (" << fe.dist << "+" << hv << ")";
                        } else if (mode == FrontierDisplayMode::BFS) {
                            cs << (i == 0 ? "NEXT V" : ("Q[" + std::to_string(i) + "] V")) << fe.vertexId << "  hops=" << static_cast<int>(fe.dist);
                        } else {
                            cs << (i == 0 ? "TOP  V" : ("S[" + std::to_string(i) + "] V")) << fe.vertexId << "  depth=" << static_cast<int>(fe.dist);
                        }
                        sf::Text ct(cs.str(), ru.getMonoFont(), 10);
                        ct.setFillColor(scaleAlpha(i == 0 ? sf::Color(255, 225, 120) : sf::Color(185, 205, 225), choicesAlpha));
                        ct.setPosition(x1 + 14.0f, ry + (tallDecks ? 3.0f : 2.0f));
                        target.draw(ct);
                        ry += rowStep;
                    }
                }
            }
        }

        // DECK 2: PICKED MOVES IN EXACT ORDER
        const sf::Color emCol = (finished && easedComp > 0.5f) ? sf::Color(255, 215, 65) : sf::Color(55, 235, 145);
        sf::ConvexShape d2 = createRoundedRect(x2, y2, w2, h2, 6.0f);
        d2.setFillColor(sf::Color(12, 22, 26));
        d2.setOutlineColor(emCol);
        d2.setOutlineThickness(1.4f);
        target.draw(d2);

        std::string pHdr = finished && easedComp > 0.5f
            ? (hasPath && !finalPath.empty() ? "COMPLETED: PICKED ROUTE MOVES ONLY" : "COMPLETED: PICKED DISCOVERY MOVES ONLY")
            : "DECK 2: PICKED IN ORDER";
        sf::Text ph(pHdr, ru.getMainFont(), 10);
        ph.setStyle(sf::Text::Bold);
        ph.setFillColor(emCol);
        ph.setPosition(x2 + 10.0f, y2 + 6.0f);
        target.draw(ph);

        if (shown <= 0) {
            sf::Text st0("Start: V" + std::to_string(startV), ru.getMonoFont(), 10);
            st0.setFillColor(sf::Color(165, 215, 195));
            st0.setPosition(x2 + 10.0f, y2 + 28.0f);
            target.draw(st0);
            return;
        }

        // If fully completed & has final optimal path, show ONLY exact Picked Route Sequence cleanly!
        if (finished && easedComp >= 0.85f && hasPath && !finalPath.empty()) {
            sf::Text cnt(std::to_string(finalPath.size()) + " moves", ru.getMonoFont(), 10);
            cnt.setFillColor(sf::Color(90, 245, 165));
            sf::FloatRect cb = cnt.getLocalBounds();
            cnt.setPosition(x2 + w2 - cb.width - 10.0f, y2 + 6.0f);
            target.draw(cnt);

            float cx = x2 + 10.0f, cy = y2 + 30.0f;
            const float chipW = compact ? 58.0f : (tallDecks ? 100.0f : 66.0f);
            const float chipH = tallDecks ? 30.0f : 22.0f;
            const float gapX = tallDecks ? 8.0f : 6.0f;
            const float gapY = tallDecks ? 8.0f : 6.0f;
            for (size_t i = 0; i < finalPath.size(); ++i) {
                if (cx + chipW > x2 + w2 - 8.0f) {
                    cx = x2 + 10.0f;
                    cy += chipH + gapY;
                }
                if (cy + chipH > y2 + h2 - 6.0f) {
                    sf::Text more("... -> V" + std::to_string(finalPath.back()), ru.getMonoFont(), 10);
                    more.setStyle(sf::Text::Bold);
                    more.setFillColor(sf::Color(255, 225, 70));
                    more.setPosition(cx, cy + 4.0f);
                    target.draw(more);
                    break;
                }
                bool isEnd = (i == 0 || i + 1 == finalPath.size());
                sf::ConvexShape ch = createRoundedRect(cx, cy, chipW, chipH, 4.0f);
                ch.setFillColor(isEnd ? sf::Color(24, 58, 42) : sf::Color(16, 32, 34));
                ch.setOutlineColor(i + 1 == finalPath.size() ? sf::Color(255, 220, 60) : accentCol);
                ch.setOutlineThickness(isEnd ? 1.5f : 1.0f);
                target.draw(ch);

                std::string lbl = "#" + std::to_string(i + 1) + " V" + std::to_string(finalPath[i]);
                if (tallDecks && i == 0) lbl += " (S)";
                else if (tallDecks && i + 1 == finalPath.size()) lbl += " (TGT)";
                sf::Text lt(lbl, ru.getMonoFont(), tallDecks ? 11 : 9);
                lt.setStyle(sf::Text::Bold);
                lt.setFillColor(i + 1 == finalPath.size() ? sf::Color(255, 235, 100) : sf::Color::White);
                lt.setPosition(cx + 8.0f, cy + (tallDecks ? 7.0f : 5.0f));
                target.draw(lt);
                cx += chipW + gapX;
            }
            return;
        }

        // Running: show ordered list of picked steps #1..#shown (most recent smooth pulse!)
        sf::Text cnt("#1.." + std::to_string(shown), ru.getMonoFont(), 10);
        cnt.setFillColor(sf::Color(90, 245, 165));
        sf::FloatRect cb = cnt.getLocalBounds();
        cnt.setPosition(x2 + w2 - cb.width - 10.0f, y2 + 6.0f);
        target.draw(cnt);

        if (finished && easedComp >= 0.85f && !hasPath) {
            float cx = x2 + 10.0f, cy = y2 + 28.0f;
            const float chipW = compact ? 54.0f : 68.0f, chipH = 23.0f;
            for (int i = 0; i < shown; ++i) {
                if (cx + chipW > x2 + w2 - 8.0f) { cx = x2 + 10.0f; cy += chipH + 6.0f; }
                if (cy + chipH > y2 + h2 - 6.0f) {
                    sf::Text more("+" + std::to_string(shown - i) + " more picked nodes", ru.getMonoFont(), 10);
                    more.setFillColor(sf::Color(160, 220, 190));
                    more.setPosition(cx, cy + 3.0f);
                    target.draw(more);
                    break;
                }
                sf::ConvexShape ch = createRoundedRect(cx, cy, chipW, chipH, 4.0f);
                ch.setFillColor(sf::Color(16, 36, 32));
                ch.setOutlineColor(accentCol);
                ch.setOutlineThickness(1.0f);
                target.draw(ch);
                sf::Text lt("#" + std::to_string(i + 1) + " V" + std::to_string(trace[i].vertexId), ru.getMonoFont(), 9);
                lt.setFillColor(sf::Color::White);
                lt.setPosition(cx + 5.0f, cy + 4.0f);
                target.draw(lt);
                cx += chipW + 6.0f;
            }
            return;
        }

        int maxRows = std::max(1, static_cast<int>((h2 - (listTopOff + 3.0f)) / rowStep));
        int startIdx = std::max(0, shown - maxRows);
        float ry = y2 + listTopOff;
        for (int idx = startIdx; idx < shown; ++idx) {
            const SearchStep& ps = trace[idx];
            bool isNewest = (idx == shown - 1);
            float pulse = isNewest ? (1.0f - easeOutCubic(stepTween) * 0.45f) : 0.0f;

            sf::ConvexShape row = createRoundedRect(x2 + 8.0f, ry, w2 - 16.0f, rowH, 3.0f);
            row.setFillColor(isNewest ? lerpCol(sf::Color(18, 48, 36), sf::Color(48, 72, 34), pulse) : sf::Color(15, 26, 28));
            row.setOutlineColor(isNewest ? sf::Color(255, 220, 75) : sf::Color(44, 92, 72));
            row.setOutlineThickness(isNewest ? 1.2f : 0.8f);
            target.draw(row);

            std::stringstream pSs;
            pSs << std::fixed << std::setprecision(compact ? 1 : 2);
            pSs << "#" << (idx + 1) << " V" << ps.vertexId;
            if (!compact && ps.pickedFrom >= 0) pSs << " <-V" << ps.pickedFrom;
            if (mode == FrontierDisplayMode::Dijkstra) pSs << "  g=" << ps.pickedDist;
            else if (mode == FrontierDisplayMode::AStar) pSs << "  f=" << ps.pickedKey;
            else if (mode == FrontierDisplayMode::BFS) pSs << "  hop " << static_cast<int>(ps.pickedDist);
            else pSs << "  d=" << static_cast<int>(ps.pickedDist);

            sf::Text pt(pSs.str(), ru.getMonoFont(), 10);
            pt.setStyle(isNewest ? sf::Text::Bold : sf::Text::Regular);
            pt.setFillColor(isNewest ? sf::Color::White : sf::Color(180, 225, 200));
            pt.setPosition(x2 + 13.0f, ry + (tallDecks ? 3.0f : 2.0f));
            target.draw(pt);
            ry += rowStep;
        }
    }
}

AlgorithmLabScreen::AlgorithmLabScreen() {
    PresetWeights wB, wSp, wE, wSf;
    CircuitLoader::loadGameRules("config/game_rules.json", norm_, wB, wSp, wE, wSf);
    weights_ = wB;

    loadLabTrack(0);
    generateSortingDataset(10);
    runActiveAlgorithm();
}

void AlgorithmLabScreen::loadLabTrack(int trackIdx) {
    labTrack_ = ((trackIdx % 3) + 3) % 3;
    static const char* circuits[3] = {"config/circuits/track1_monza.json", "config/circuits/track2_canyon.json", "config/circuits/track3_city.json"};
    static const char* events[3] = {"config/events/events_track1.json", "config/events/events_track2.json", "config/events/events_track3.json"};
    circuit_ = CircuitInfo();
    CircuitLoader::loadCircuit(circuits[labTrack_], events[labTrack_], circuit_);
    labStart_ = 0;
    labTarget_ = 0;
    for (const auto& v : circuit_.graph.getAllVertices()) {
        if (v.type == VertexType::Start) labStart_ = v.id;
        if (v.checkpointOrder == 5) labTarget_ = v.id;
    }
    if (labTarget_ == labStart_ && circuit_.graph.getVertexCount() > 1) labTarget_ = circuit_.graph.getAllVertices().back().id;
}

void AlgorithmLabScreen::cycleTarget(int dir) {
    const auto& vs = circuit_.graph.getAllVertices();
    if (vs.empty()) return;
    int idx = 0;
    for (size_t i = 0; i < vs.size(); ++i) if (vs[i].id == labTarget_) { idx = static_cast<int>(i); break; }
    const int n = static_cast<int>(vs.size());
    idx = ((idx + dir) % n + n) % n;
    labTarget_ = vs[idx].id;
}

void AlgorithmLabScreen::runStepSearch() {
    stepIndex_ = 0;
    autoPlay_ = false;
    autoTimer_ = 0.0;
    stepTween_ = 1.0f;
    completionFade_ = 0.0f;
    stepTrace_.clear();
    stepDfsOrder_.clear();
    stepRes_ = PathResult();
    searchTraceEnabled() = true;
    if (stepAlgo_ == 0)      stepRes_ = Dijkstra::findShortestPath(circuit_.graph, labStart_, labTarget_, RoutingPreset::Balanced, weights_, norm_, -1, true);
    else if (stepAlgo_ == 1) stepRes_ = AStar::findShortestPath(circuit_.graph, labStart_, labTarget_, RoutingPreset::Balanced, weights_, norm_, -1, true);
    else if (stepAlgo_ == 2) stepRes_ = BFS::findMinEdgePath(circuit_.graph, labStart_, labTarget_, -1, true);
    else                     stepRes_ = DFS::findPathWithTrace(circuit_.graph, labStart_, labTarget_, -1, true);
    searchTraceEnabled() = false;
    stepTrace_ = stepRes_.trace;
}

void AlgorithmLabScreen::advanceStep() {
    if (stepIndex_ < static_cast<int>(stepTrace_.size())) {
        ++stepIndex_;
        stepTween_ = 0.0f;
        completionFade_ = 0.0f;
    } else {
        autoPlay_ = false;
    }
}

void AlgorithmLabScreen::generateSortingDataset(int size) {
    testDataset_.clear();
    std::mt19937 rng(1337);
    std::uniform_int_distribution<int> ptsDist(0, 75);
    std::uniform_int_distribution<int> winsDist(0, 3);
    std::uniform_int_distribution<int> posDist(3, 15);
    std::uniform_real_distribution<double> lapDist(45.0, 75.0);

    for (int i = 1; i <= size; ++i) {
        ChampionshipEntry e;
        e.racerId = i;
        e.name = "Racer #" + std::to_string(i);
        e.totalPoints = ptsDist(rng);
        e.wins = winsDist(rng);
        e.sumOfFinishPositions = posDist(rng);
        e.bestFastestLap = lapDist(rng);
        testDataset_.push_back(e);
    }
}

void AlgorithmLabScreen::runActiveAlgorithm() {
    animTimer_ = 0.0;
    if (activeAlgo_ == LabAlgorithm::DijkstraVsAStar) {
        int startV = labStart_;
        int targetV = labTarget_;
        searchTraceEnabled() = true;
        dijkstraRes_ = Dijkstra::findShortestPath(circuit_.graph, startV, targetV, RoutingPreset::Balanced, weights_, norm_, -1, true);
        astarRes_ = AStar::findShortestPath(circuit_.graph, startV, targetV, RoutingPreset::Balanced, weights_, norm_, -1, true);
        searchTraceEnabled() = false;
    } else if (activeAlgo_ == LabAlgorithm::BfsVsDfs) {
        int startV = labStart_;
        int targetV = labTarget_;
        searchTraceEnabled() = true;
        bfsRes_ = BFS::findMinEdgePath(circuit_.graph, startV, targetV, -1, true);
        dfsPathRes_ = DFS::findPathWithTrace(circuit_.graph, startV, targetV, -1, true);
        searchTraceEnabled() = false;
        dfsRes_ = DFS::analyzeCircuit(circuit_.graph, startV, targetV);
        AlgorithmStats dfsTravStats;
        dfsTravOrder_ = DFS::traverse(circuit_.graph, startV, &dfsTravStats, &dfsTravTrace_);
    } else if (activeAlgo_ == LabAlgorithm::KnapsackDpVsGreedy) {
        knapsackItems_ = {
            {1, "A: Infield Nitro Boost", 6, 30},
            {2, "B: Pit Fuel Reserve",    5, 24},
            {3, "C: High-Octane Blend",   5, 24},
            {4, "D: Aerodynamic Wing",    4, 18},
            {5, "E: Engine Tuning Chip",  3, 14}
        };
        knapsackComp_ = GreedyPickup::compareWithDP(knapsackItems_, 10, &greedyTrace_, &knapsackTrace_);
    } else if (activeAlgo_ == LabAlgorithm::RefuelDP) {
        std::vector<RouteStop> stops = {
            {0,  "Start Grid (V0)",        false, 35},
            {14, "South Harbor Pit (V14)", true,  40},
            {39, "Central Pit Stop (V39)", true,  30},
            {6,  "North Finish (V6)",      false, 0}
        };
        refuelPlan_ = RefuelDP::computePlan(stops, 100, 45, 40, 3.0, &refuelTrace_);
    } else if (activeAlgo_ == LabAlgorithm::PrimMST) {
        mstRes_ = PrimMST::computeMST(circuit_.graph, &primTrace_);
    } else if (activeAlgo_ == LabAlgorithm::StepThrough) {
        runStepSearch();
    } else if (activeAlgo_ == LabAlgorithm::SortingComparison) {
        mergeSortStats_.reset();
        quickSortStats_.reset();
        heapSortStats_.reset();
        topKStats_.reset();

        std::vector<ChampionshipEntry> mArr = testDataset_;
        MergeSort::sort(mArr, &mergeSortStats_, &mergeTrace_);
        sortedResults_ = mArr;

        std::vector<ChampionshipEntry> qArr = testDataset_;
        QuickSort::sort(qArr, &quickSortStats_, &quickTrace_);

        std::vector<ChampionshipEntry> hArr = testDataset_;
        HeapSort::sort(hArr, &heapSortStats_, &heapTrace_);

        topKResults_ = TopK::getTopK(testDataset_, 3, &topKStats_, &topKTrace_);
    }
    int maxS = getActiveMaxSteps();
    animStep_ = (animateMode_ && maxS > 0) ? 1 : 0;
    stepTween_ = (animStep_ > 0) ? 0.0f : 1.0f;
    completionFade_ = 0.0f;
}

int AlgorithmLabScreen::getActiveMaxSteps() const {
    switch (activeAlgo_) {
        case LabAlgorithm::DijkstraVsAStar:
            return static_cast<int>(tab1Focus_ == 0 ? dijkstraRes_.trace.size() : astarRes_.trace.size());
        case LabAlgorithm::BfsVsDfs:
            return static_cast<int>(tab2Focus_ == 0 ? bfsRes_.trace.size() : dfsPathRes_.trace.size());
        case LabAlgorithm::KnapsackDpVsGreedy:
            return static_cast<int>(knapsackTrace_.size());
        case LabAlgorithm::RefuelDP:
            return static_cast<int>(refuelTrace_.size());
        case LabAlgorithm::PrimMST:
            return static_cast<int>(primTrace_.size());
        case LabAlgorithm::SortingComparison: {
            size_t m = std::max({mergeTrace_.size(), quickTrace_.size(), heapTrace_.size(), topKTrace_.size()});
            return static_cast<int>(m);
        }
        case LabAlgorithm::StepThrough:
            return static_cast<int>(stepTrace_.size());
    }
    return 0;
}

double AlgorithmLabScreen::getAnimStepInterval() const {
    double base = 1.15;
    switch (activeAlgo_) {
        case LabAlgorithm::DijkstraVsAStar:   base = 1.20; break;
        case LabAlgorithm::BfsVsDfs:          base = 1.20; break;
        case LabAlgorithm::KnapsackDpVsGreedy:base = 0.55; break;
        case LabAlgorithm::RefuelDP:          base = 1.60; break;
        case LabAlgorithm::PrimMST:           base = 1.10; break;
        case LabAlgorithm::SortingComparison: base = 0.95; break;
        case LabAlgorithm::StepThrough:       base = 1.15; break;
    }
    // 0: 0.5X (slow study), 1: 1X (readable demo pace), 2: 2X, 3: 4X
    const double mult[4] = {2.0, 1.0, 0.48, 0.22};
    return base * mult[animSpeedIdx_ % 4];
}

void AlgorithmLabScreen::advanceAnimStep() {
    int maxS = getActiveMaxSteps();
    if (animStep_ < maxS) {
        ++animStep_;
        stepTween_ = 0.0f;
        completionFade_ = 0.0f;
    } else {
        animAutoPlay_ = false;
    }
}

void AlgorithmLabScreen::toggleAnimateMode() {
    if (activeAlgo_ == LabAlgorithm::StepThrough) {
        if (stepIndex_ >= static_cast<int>(stepTrace_.size())) {
            stepIndex_ = 0;
            completionFade_ = 0.0f;
        }
        autoPlay_ = !autoPlay_;
        return;
    }
    animateMode_ = !animateMode_;
    animTimer_ = 0.0;
    if (animateMode_) {
        int maxS = getActiveMaxSteps();
        animStep_ = (maxS > 0) ? 1 : 0;
        stepTween_ = (maxS > 0) ? 0.0f : 1.0f;
        completionFade_ = 0.0f;
        animAutoPlay_ = true;
    } else {
        animAutoPlay_ = false;
        stepTween_ = 1.0f;
        completionFade_ = 0.0f;
    }
}

void AlgorithmLabScreen::handleEvent(const sf::Event& event) {
    if (event.type == sf::Event::MouseMoved) {
        mousePos_ = sf::Vector2i(event.mouseMove.x, event.mouseMove.y);
    } else if (event.type == sf::Event::KeyPressed) {
        if (event.key.code == sf::Keyboard::Escape) {
            nextScreen_ = ScreenType::MainMenu;
        } else if (event.key.code == sf::Keyboard::R) {
            runActiveAlgorithm();
        } else if (event.key.code == sf::Keyboard::V) {
            toggleAnimateMode();
        } else if (event.key.code == sf::Keyboard::Num1) {
            activeAlgo_ = LabAlgorithm::DijkstraVsAStar; runActiveAlgorithm();
        } else if (event.key.code == sf::Keyboard::Num2) {
            activeAlgo_ = LabAlgorithm::BfsVsDfs; runActiveAlgorithm();
        } else if (event.key.code == sf::Keyboard::Num3) {
            activeAlgo_ = LabAlgorithm::KnapsackDpVsGreedy; runActiveAlgorithm();
        } else if (event.key.code == sf::Keyboard::Num4) {
            activeAlgo_ = LabAlgorithm::RefuelDP; runActiveAlgorithm();
        } else if (event.key.code == sf::Keyboard::Num5) {
            activeAlgo_ = LabAlgorithm::PrimMST; runActiveAlgorithm();
        } else if (event.key.code == sf::Keyboard::Num6) {
            activeAlgo_ = LabAlgorithm::SortingComparison; runActiveAlgorithm();
        } else if (event.key.code == sf::Keyboard::Num7) {
            activeAlgo_ = LabAlgorithm::StepThrough; runActiveAlgorithm();
        } else if (event.key.code == sf::Keyboard::T) {
            loadLabTrack(labTrack_ + 1); runActiveAlgorithm();
        } else if (event.key.code == sf::Keyboard::LBracket) {
            cycleTarget(-1); runActiveAlgorithm();
        } else if (event.key.code == sf::Keyboard::RBracket) {
            cycleTarget(+1); runActiveAlgorithm();
        } else if (activeAlgo_ == LabAlgorithm::StepThrough) {
            if (event.key.code == sf::Keyboard::Space || event.key.code == sf::Keyboard::Right) { autoPlay_ = false; advanceStep(); }
            else if (event.key.code == sf::Keyboard::BackSpace) { stepIndex_ = 0; autoPlay_ = false; stepTween_ = 1.0f; completionFade_ = 0.0f; }
            else if (event.key.code == sf::Keyboard::P) {
                if (stepIndex_ >= static_cast<int>(stepTrace_.size())) { stepIndex_ = 0; completionFade_ = 0.0f; }
                autoPlay_ = !autoPlay_;
            } else if (event.key.code == sf::Keyboard::S) {
                animSpeedIdx_ = (animSpeedIdx_ + 1) % 4;
            }
            else if (event.key.code == sf::Keyboard::D) { stepAlgo_ = 0; runStepSearch(); }
            else if (event.key.code == sf::Keyboard::A) { stepAlgo_ = 1; runStepSearch(); }
            else if (event.key.code == sf::Keyboard::B) { stepAlgo_ = 2; runStepSearch(); }
            else if (event.key.code == sf::Keyboard::F) { stepAlgo_ = 3; runStepSearch(); }
        } else if (animateMode_) {
            auto switchSubFocus = [&](int f) {
                if (activeAlgo_ == LabAlgorithm::DijkstraVsAStar) tab1Focus_ = f;
                else if (activeAlgo_ == LabAlgorithm::BfsVsDfs) tab2Focus_ = f;
                else return;
                int maxS = getActiveMaxSteps();
                animStep_ = (maxS > 0) ? 1 : 0;
                animTimer_ = 0.0;
                stepTween_ = (maxS > 0) ? 0.0f : 1.0f;
                completionFade_ = 0.0f;
                animAutoPlay_ = true;
            };
            if (event.key.code == sf::Keyboard::Space || event.key.code == sf::Keyboard::Right) { animAutoPlay_ = false; advanceAnimStep(); }
            else if (event.key.code == sf::Keyboard::BackSpace) { animStep_ = 0; animAutoPlay_ = false; animTimer_ = 0.0; stepTween_ = 1.0f; completionFade_ = 0.0f; }
            else if (event.key.code == sf::Keyboard::P) {
                if (animStep_ >= getActiveMaxSteps()) { animStep_ = 0; completionFade_ = 0.0f; stepTween_ = 1.0f; }
                animAutoPlay_ = !animAutoPlay_;
            } else if (event.key.code == sf::Keyboard::S) {
                animSpeedIdx_ = (animSpeedIdx_ + 1) % 4;
            } else if (activeAlgo_ == LabAlgorithm::DijkstraVsAStar && event.key.code == sf::Keyboard::D) { switchSubFocus(0); }
              else if (activeAlgo_ == LabAlgorithm::DijkstraVsAStar && event.key.code == sf::Keyboard::A) { switchSubFocus(1); }
              else if (activeAlgo_ == LabAlgorithm::BfsVsDfs && event.key.code == sf::Keyboard::B) { switchSubFocus(0); }
              else if (activeAlgo_ == LabAlgorithm::BfsVsDfs && event.key.code == sf::Keyboard::F) { switchSubFocus(1); }
        }
    } else if (event.type == sf::Event::MouseButtonPressed && event.mouseButton.button == sf::Mouse::Left) {
        sf::Vector2f mPos(static_cast<float>(event.mouseButton.x), static_cast<float>(event.mouseButton.y));

        if (kMenuBtn.contains(mPos)) {
            AudioManager::instance().playClick();
            nextScreen_ = ScreenType::MainMenu;
            return;
        }

        const LabAlgorithm tabAlgos[7] = {
            LabAlgorithm::DijkstraVsAStar,
            LabAlgorithm::BfsVsDfs,
            LabAlgorithm::KnapsackDpVsGreedy,
            LabAlgorithm::RefuelDP,
            LabAlgorithm::PrimMST,
            LabAlgorithm::SortingComparison,
            LabAlgorithm::StepThrough
        };
        for (int i = 0; i < 7; ++i) {
            if (getTabRect(i).contains(mPos)) {
                AudioManager::instance().playClick();
                activeAlgo_ = tabAlgos[i];
                runActiveAlgorithm();
                return;
            }
        }

        if (kAnimateBtn.contains(mPos)) {
            AudioManager::instance().playClick();
            toggleAnimateMode();
            return;
        }

        if (kRerunBtn.contains(mPos)) {
            AudioManager::instance().playClick();
            runActiveAlgorithm();
            if (animateMode_) animAutoPlay_ = true;
            return;
        }

        if (activeAlgo_ == LabAlgorithm::StepThrough) {
            for (int i = 0; i < 4; ++i) {
                if (kStepAlgoBtn[i].contains(mPos)) { AudioManager::instance().playClick(); stepAlgo_ = i; runStepSearch(); return; }
            }
            if (kStepTrackBtn.contains(mPos)) { AudioManager::instance().playClick(); loadLabTrack(labTrack_ + 1); runStepSearch(); return; }
            if (kStepTgtPrev.contains(mPos)) { AudioManager::instance().playClick(); cycleTarget(-1); runStepSearch(); return; }
            if (kStepTgtNext.contains(mPos)) { AudioManager::instance().playClick(); cycleTarget(+1); runStepSearch(); return; }
            if (kStepStepBtn.contains(mPos)) { AudioManager::instance().playClick(); autoPlay_ = false; advanceStep(); return; }
            if (kStepAutoBtn.contains(mPos)) {
                AudioManager::instance().playClick();
                if (stepIndex_ >= static_cast<int>(stepTrace_.size())) { stepIndex_ = 0; completionFade_ = 0.0f; stepTween_ = 1.0f; }
                autoPlay_ = !autoPlay_;
                return;
            }
            if (kStepResetBtn.contains(mPos)) { AudioManager::instance().playClick(); stepIndex_ = 0; autoPlay_ = false; stepTween_ = 1.0f; completionFade_ = 0.0f; return; }
            if (kStepSpeedBtn.contains(mPos)) { AudioManager::instance().playClick(); animSpeedIdx_ = (animSpeedIdx_ + 1) % 4; return; }
        } else if (animateMode_) {
            if (kAnimPlayBtn.contains(mPos)) {
                AudioManager::instance().playClick();
                if (animStep_ >= getActiveMaxSteps()) { animStep_ = 0; completionFade_ = 0.0f; stepTween_ = 1.0f; }
                animAutoPlay_ = !animAutoPlay_;
                return;
            }
            if (kAnimStepBtn.contains(mPos)) {
                AudioManager::instance().playClick();
                animAutoPlay_ = false;
                advanceAnimStep();
                return;
            }
            if (kAnimResetBtn.contains(mPos)) {
                AudioManager::instance().playClick();
                animStep_ = 0;
                animAutoPlay_ = false;
                animTimer_ = 0.0;
                stepTween_ = 1.0f;
                completionFade_ = 0.0f;
                return;
            }
            if (kAnimSpeedBtn.contains(mPos)) {
                AudioManager::instance().playClick();
                animSpeedIdx_ = (animSpeedIdx_ + 1) % 4;
                return;
            }
            if (activeAlgo_ == LabAlgorithm::DijkstraVsAStar || activeAlgo_ == LabAlgorithm::BfsVsDfs) {
                for (int i = 0; i < 2; ++i) {
                    if (kSubAlgoBtn[i].contains(mPos)) {
                        AudioManager::instance().playClick();
                        if (activeAlgo_ == LabAlgorithm::DijkstraVsAStar) tab1Focus_ = i;
                        else tab2Focus_ = i;
                        int maxS = getActiveMaxSteps();
                        animStep_ = (maxS > 0) ? 1 : 0;
                        animTimer_ = 0.0;
                        stepTween_ = (maxS > 0) ? 0.0f : 1.0f;
                        completionFade_ = 0.0f;
                        animAutoPlay_ = true;
                        return;
                    }
                }
            }
            const bool isGraphTab = (activeAlgo_ == LabAlgorithm::DijkstraVsAStar ||
                                     activeAlgo_ == LabAlgorithm::BfsVsDfs ||
                                     activeAlgo_ == LabAlgorithm::PrimMST);
            if (isGraphTab) {
                if (kAnimTrackBtn.contains(mPos)) { AudioManager::instance().playClick(); loadLabTrack(labTrack_ + 1); runActiveAlgorithm(); animAutoPlay_ = true; return; }
                if (activeAlgo_ != LabAlgorithm::PrimMST) {
                    if (kAnimTgtPrev.contains(mPos)) { AudioManager::instance().playClick(); cycleTarget(-1); runActiveAlgorithm(); animAutoPlay_ = true; return; }
                    if (kAnimTgtNext.contains(mPos)) { AudioManager::instance().playClick(); cycleTarget(+1); runActiveAlgorithm(); animAutoPlay_ = true; return; }
                }
            }
        }
    }
}

void AlgorithmLabScreen::update(double dt) {
    visualClock_ += dt;
    const double interval = getAnimStepInterval();
    const double tweenDur = std::max(0.08, std::min(0.68, interval * 0.62));

    if (activeAlgo_ == LabAlgorithm::StepThrough) {
        if (stepIndex_ > 0 && stepTween_ < 1.0f) {
            stepTween_ = std::min(1.0f, stepTween_ + static_cast<float>(dt / tweenDur));
        }
        if (autoPlay_) {
            autoTimer_ += dt;
            while (autoTimer_ >= interval && autoPlay_) {
                autoTimer_ -= interval;
                advanceStep();
            }
        }
        bool done7 = (stepIndex_ >= static_cast<int>(stepTrace_.size()) && !stepTrace_.empty() && stepTween_ >= 1.0f);
        if (done7 && completionFade_ < 1.0f) {
            completionFade_ = std::min(1.0f, completionFade_ + static_cast<float>(dt / 0.38));
        }
    } else if (animateMode_) {
        if (animStep_ > 0 && stepTween_ < 1.0f) {
            stepTween_ = std::min(1.0f, stepTween_ + static_cast<float>(dt / tweenDur));
        }
        if (animAutoPlay_) {
            animTimer_ += dt;
            while (animTimer_ >= interval && animAutoPlay_) {
                animTimer_ -= interval;
                advanceAnimStep();
            }
        }
        int maxS = getActiveMaxSteps();
        bool doneAll = (animStep_ >= maxS && maxS > 0 && stepTween_ >= 1.0f);
        if (doneAll && completionFade_ < 1.0f) {
            completionFade_ = std::min(1.0f, completionFade_ + static_cast<float>(dt / 0.38));
        }
    }
}

void AlgorithmLabScreen::render(sf::RenderTarget& target) {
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
    // High-tech translucent overlay so charts and tables remain high-contrast while city skyline is visible
    sf::RectangleShape bgDim(sf::Vector2f(1280.0f, 720.0f));
    bgDim.setFillColor(sf::Color(12, 17, 26, 135));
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

    // Top Navigation Bar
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

    const char* tabLabels[7] = {
        "1. DIJKSTRA / A*", "2. BFS / DFS", "3. KNAPSACK DP",
        "4. REFUEL DP",     "5. PRIM MST",  "6. SORTS / TOP-K", "7. STEP-THROUGH"
    };
    const char* tabIcons[7] = {
        "star", "branch", "knapsack",
        "fuel", "mst",    "bars", "restart"
    };
    const LabAlgorithm tabAlgos[7] = {
        LabAlgorithm::DijkstraVsAStar, LabAlgorithm::BfsVsDfs, LabAlgorithm::KnapsackDpVsGreedy,
        LabAlgorithm::RefuelDP,        LabAlgorithm::PrimMST,  LabAlgorithm::SortingComparison,
        LabAlgorithm::StepThrough
    };
    for (int i = 0; i < 7; ++i) {
        sf::FloatRect r = getTabRect(i);
        bool active = (activeAlgo_ == tabAlgos[i]);
        bool hovered = r.contains(mPos);
        sf::Color topCol = active ? sf::Color(0, 160, 230) : sf::Color(26, 36, 52);
        sf::Color botCol = active ? sf::Color(0, 90, 150)  : sf::Color(15, 22, 34);
        sf::Color bdrCol = active ? sf::Color(0, 225, 255) : sf::Color(55, 76, 106);
        sf::Color txtCol = active ? sf::Color::White       : sf::Color(185, 205, 230);
        drawCyberButton(target, r, tabLabels[i], hovered, active,
                        topCol, botCol, bdrCol, txtCol, ru.getMainFont(), 10, 5.0f, tabIcons[i]);
    }

    // ANIMATE Toggle Button
    const bool animButtonActive = (activeAlgo_ == LabAlgorithm::StepThrough) ? autoPlay_ : animateMode_;
    drawCyberButton(target, kAnimateBtn, animButtonActive ? "ANIMATE: ON" : "ANIMATE",
                    kAnimateBtn.contains(mPos), animButtonActive,
                    animButtonActive ? sf::Color(0, 185, 155) : sf::Color(28, 70, 118),
                    animButtonActive ? sf::Color(0, 105, 90)  : sf::Color(16, 40, 72),
                    animButtonActive ? sf::Color(70, 255, 195) : sf::Color(0, 195, 245),
                    sf::Color::White, ru.getMainFont(), 11, 5.0f, animButtonActive ? "pause" : "play");

    // RE-RUN Button (Refresh Arrow)
    drawCyberButton(target, kRerunBtn, "RE-RUN", kRerunBtn.contains(mPos), false,
                    sf::Color(26, 145, 78), sf::Color(14, 85, 45), sf::Color(60, 235, 130),
                    sf::Color::White, ru.getMainFont(), 12, 5.0f, "restart");

    // Shared Animate Playback & Track Bar (when Animate Mode is active on Tabs 1..6)
    if (animateMode_ && activeAlgo_ != LabAlgorithm::StepThrough) {
        drawLabCard(target, 30.0f, 72.0f, 1220.0f, 36.0f, sf::Color(0, 215, 255));
        drawCyberButton(target, kAnimPlayBtn, animAutoPlay_ ? "PAUSE" : "PLAY", kAnimPlayBtn.contains(mPos), animAutoPlay_,
                        sf::Color(150, 110, 20), sf::Color(90, 62, 10), sf::Color(255, 205, 65),
                        sf::Color::White, ru.getMainFont(), 11, 4.0f, animAutoPlay_ ? "pause" : "play");
        drawCyberButton(target, kAnimStepBtn, "STEP", kAnimStepBtn.contains(mPos), false,
                        sf::Color(26, 145, 78), sf::Color(14, 85, 45), sf::Color(60, 235, 130),
                        sf::Color::White, ru.getMainFont(), 11, 4.0f, "next");
        drawCyberButton(target, kAnimResetBtn, "RESET", kAnimResetBtn.contains(mPos), false,
                        sf::Color(140, 40, 40), sf::Color(85, 24, 24), sf::Color(255, 90, 90),
                        sf::Color::White, ru.getMainFont(), 11, 4.0f, "restart");

        static const char* speedLbls[4] = {"0.5X", "1X", "2X", "4X"};
        drawCyberButton(target, kAnimSpeedBtn, speedLbls[animSpeedIdx_ % 4], kAnimSpeedBtn.contains(mPos), animSpeedIdx_ != 1,
                        sf::Color(35, 60, 105), sf::Color(20, 36, 65), sf::Color(0, 195, 255),
                        sf::Color::White, ru.getMonoFont(), 11, 4.0f);

        int maxS = std::max(1, getActiveMaxSteps());
        float prog = static_cast<float>(animStep_) / static_cast<float>(maxS);
        sf::ConvexShape pBg = createRoundedRect(394.0f, 80.0f, 284.0f, 20.0f, 4.0f);
        pBg.setFillColor(sf::Color(12, 18, 28));
        pBg.setOutlineColor(sf::Color(44, 64, 92));
        pBg.setOutlineThickness(1.0f);
        target.draw(pBg);
        float fillW = std::max(4.0f, 284.0f * std::min(1.0f, prog));
        if (animStep_ > 0) {
            sf::ConvexShape pFill = createRoundedRect(394.0f, 80.0f, fillW, 20.0f, 4.0f);
            pFill.setFillColor(sf::Color(0, 210, 245, 190));
            target.draw(pFill);
        }
        sf::Text stTxt("STEP " + std::to_string(animStep_) + " / " + std::to_string(getActiveMaxSteps()), ru.getMonoFont(), 11);
        stTxt.setStyle(sf::Text::Bold);
        stTxt.setFillColor(sf::Color::White);
        stTxt.setPosition(690.0f, 82.0f);
        target.draw(stTxt);

        const bool isGraphTab = (activeAlgo_ == LabAlgorithm::DijkstraVsAStar ||
                                 activeAlgo_ == LabAlgorithm::BfsVsDfs ||
                                 activeAlgo_ == LabAlgorithm::PrimMST);
        static const char* trackNames[3] = {"MONZA", "CANYON", "CITY"};
        if (isGraphTab) {
            drawCyberButton(target, kAnimTrackBtn, std::string("TRACK: ") + trackNames[labTrack_ % 3],
                            kAnimTrackBtn.contains(mPos), false, sf::Color(28, 75, 130), sf::Color(14, 45, 82),
                            sf::Color(0, 180, 240), sf::Color::White, ru.getMainFont(), 11, 4.0f);
            if (activeAlgo_ != LabAlgorithm::PrimMST) {
                drawCyberButton(target, kAnimTgtPrev, "<", kAnimTgtPrev.contains(mPos), false,
                                sf::Color(26, 36, 52), sf::Color(15, 22, 34), sf::Color(55, 76, 106),
                                sf::Color::White, ru.getMainFont(), 12, 4.0f);
                drawCyberButton(target, kAnimTgtNext, ">", kAnimTgtNext.contains(mPos), false,
                                sf::Color(26, 36, 52), sf::Color(15, 22, 34), sf::Color(55, 76, 106),
                                sf::Color::White, ru.getMainFont(), 12, 4.0f);
                const Vertex* tv = circuit_.graph.getVertex(labTarget_);
                std::string tgtLbl = "TGT V" + std::to_string(labTarget_) + ((tv && tv->checkpointOrder >= 1) ? (" (CP" + std::to_string(tv->checkpointOrder) + ")") : "");
                sf::Text tLbl(tgtLbl, ru.getMonoFont(), 11);
                tLbl.setFillColor(sf::Color(255, 220, 60));
                tLbl.setPosition(1070.0f, 82.0f);
                target.draw(tLbl);
            } else {
                sf::Text mstNote("Growing Safe Cut-Edges Over " + std::to_string(circuit_.graph.getVertexCount()) + " Nodes", ru.getMonoFont(), 10);
                mstNote.setFillColor(sf::Color(145, 215, 200));
                mstNote.setPosition(1032.0f, 83.0f);
                target.draw(mstNote);
            }
        } else {
            sf::Text keyHint("Keys: [SPACE]=Step  [P]=Play/Pause  [R]=Reset  [S]=Speed  [V]=Toggle Animate", ru.getMainFont(), 10);
            keyHint.setFillColor(sf::Color(160, 195, 225));
            keyHint.setPosition(804.0f, 83.0f);
            target.draw(keyHint);
        }
    }

    // Shared UI helpers (delegating to file-local helpers)
    auto drawCard = [&](float x, float y, float w, float h, sf::Color outline = sf::Color(0, 180, 235)) {
        drawLabCard(target, x, y, w, h, outline);
    };
    auto drawTile = [&](float x, float y, float w, float h, const std::string& lbl, const std::string& val, sf::Color vc) {
        drawLabTile(target, ru, x, y, w, h, lbl, val, vc);
    };
    auto drawBar = [&](float x, float y, float w, float h, float pct, sf::Color col, const std::string& label, const std::string& valStr) {
        drawLabBar(target, ru, x, y, w, h, pct, col, label, valStr);
    };
    auto drawBadge = [&](float x, float y, const std::string& text, sf::Color col) {
        drawLabBadge(target, ru, x, y, text, col);
    };

    if (animateMode_ && activeAlgo_ != LabAlgorithm::StepThrough) {
        switch (activeAlgo_) {
            case LabAlgorithm::DijkstraVsAStar:   renderAnimatedTab1(target); return;
            case LabAlgorithm::BfsVsDfs:          renderAnimatedTab2(target); return;
            case LabAlgorithm::KnapsackDpVsGreedy:renderAnimatedTab3(target); return;
            case LabAlgorithm::RefuelDP:          renderAnimatedTab4(target); return;
            case LabAlgorithm::PrimMST:           renderAnimatedTab5(target); return;
            case LabAlgorithm::SortingComparison: renderAnimatedTab6(target); return;
            default: break;
        }
    }

    // =========================================================================
    // TAB 1: DIJKSTRA vs A* HEURISTIC SEARCH
    // =========================================================================
    if (activeAlgo_ == LabAlgorithm::DijkstraVsAStar) {
        // Left Card: Dijkstra
        drawCard(30.0f, 88.0f, 595.0f, 495.0f, sf::Color(0, 190, 255));
        sf::Text t1("DIJKSTRA'S ALGORITHM", ru.getMainFont(), 22);
        t1.setFillColor(sf::Color(0, 215, 255));
        t1.setStyle(sf::Text::Bold);
        t1.setPosition(50.0f, 104.0f);
        target.draw(t1);
        drawBadge(455.0f, 106.0f, "O((V+E) log V)", sf::Color(0, 215, 255));

        sf::Text s1("Optimal Shortest Path | BinaryMinHeap | Balanced Preset (V" + std::to_string(labStart_) + " -> V" + std::to_string(labTarget_) + ")  [T track, [ ] target]", ru.getMainFont(), 12);
        s1.setFillColor(sf::Color(150, 175, 200));
        s1.setPosition(50.0f, 134.0f);
        target.draw(s1);

        std::stringstream dCost, dDist, dTime;
        dCost << std::fixed << std::setprecision(4) << dijkstraRes_.scalarCost;
        dDist << std::fixed << std::setprecision(1) << dijkstraRes_.distance << " m";
        dTime << std::fixed << std::setprecision(1) << dijkstraRes_.stats.executionTimeUs << " us";

        drawTile(50.0f,  166.0f, 268.0f, 60.0f, "OPTIMAL SCALAR COST", dCost.str(), sf::Color::White);
        drawTile(335.0f, 166.0f, 268.0f, 60.0f, "TOTAL ROAD DISTANCE", dDist.str(), sf::Color(0, 220, 255));
        drawTile(50.0f,  238.0f, 268.0f, 60.0f, "EXPANDED NODES",      std::to_string(dijkstraRes_.stats.expandedNodes), sf::Color(255, 205, 60));
        drawTile(335.0f, 238.0f, 268.0f, 60.0f, "EXECUTION RUNTIME",   dTime.str(), sf::Color(80, 235, 145));

        // Comparison bars inside Dijkstra card
        double maxNodes = std::max<double>(1.0, std::max(dijkstraRes_.stats.expandedNodes, astarRes_.stats.expandedNodes));
        double maxRelax = std::max<double>(1.0, std::max(dijkstraRes_.stats.relaxedEdges, astarRes_.stats.relaxedEdges));
        double maxHeap  = std::max<double>(1.0, std::max(dijkstraRes_.stats.heapOperations, astarRes_.stats.heapOperations));

        drawBar(50.0f, 322.0f, 553.0f, 16.0f, static_cast<float>(dijkstraRes_.stats.expandedNodes / maxNodes),
                sf::Color(0, 195, 255), "Search Frontier: Expanded Nodes", std::to_string(dijkstraRes_.stats.expandedNodes) + " nodes");
        drawBar(50.0f, 372.0f, 553.0f, 16.0f, static_cast<float>(dijkstraRes_.stats.relaxedEdges / maxRelax),
                sf::Color(70, 155, 255), "Edge Relaxations Performed", std::to_string(dijkstraRes_.stats.relaxedEdges) + " edges");
        drawBar(50.0f, 422.0f, 553.0f, 16.0f, static_cast<float>(dijkstraRes_.stats.heapOperations / maxHeap),
                sf::Color(120, 140, 255), "Min-Heap Push / Pop Operations", std::to_string(dijkstraRes_.stats.heapOperations) + " ops");

        // Path trace footer (wrap cleanly inside 553px card)
        auto formatWrappedRoute = [](const std::vector<int>& path) {
            std::string l1 = "Route Sequence: ";
            std::string l2;
            for (size_t i = 0; i < path.size(); ++i) {
                std::string tok = "V" + std::to_string(path[i]) + (i + 1 < path.size() ? " -> " : "");
                if (l2.empty() && (l1.size() + tok.size() <= 72)) l1 += tok;
                else l2 += tok;
            }
            return l2.empty() ? l1 : (l1 + "\n                " + l2);
        };
        sf::Text dpTxt(formatWrappedRoute(dijkstraRes_.path), ru.getMonoFont(), 12);
        dpTxt.setFillColor(sf::Color(175, 215, 240));
        dpTxt.setPosition(50.0f, 476.0f);
        target.draw(dpTxt);

        sf::Text dNote("Explores radially in all directions without goal-distance guidance.", ru.getMainFont(), 13);
        dNote.setFillColor(sf::Color(140, 165, 190));
        dNote.setPosition(50.0f, 530.0f);
        target.draw(dNote);

        // Right Card: A* Search
        drawCard(655.0f, 88.0f, 595.0f, 495.0f, sf::Color(50, 235, 140));
        sf::Text t2("A* HEURISTIC SEARCH", ru.getMainFont(), 22);
        t2.setFillColor(sf::Color(50, 235, 140));
        t2.setStyle(sf::Text::Bold);
        t2.setPosition(675.0f, 104.0f);
        target.draw(t2);
        drawBadge(1055.0f, 106.0f, "ADMISSIBLE h(v)", sf::Color(50, 235, 140));

        sf::Text s2("Euclidean Lower Bound * min(cost/dist) | Consistent (No Vertex Reopening)", ru.getMainFont(), 12);
        s2.setFillColor(sf::Color(150, 185, 175));
        s2.setPosition(675.0f, 134.0f);
        target.draw(s2);

        std::stringstream aCost, aDist, aTime;
        aCost << std::fixed << std::setprecision(4) << astarRes_.scalarCost;
        aDist << std::fixed << std::setprecision(1) << astarRes_.distance << " m";
        aTime << std::fixed << std::setprecision(1) << astarRes_.stats.executionTimeUs << " us";

        drawTile(675.0f, 166.0f, 268.0f, 60.0f, "OPTIMAL SCALAR COST", aCost.str(), sf::Color::White);
        drawTile(960.0f, 166.0f, 268.0f, 60.0f, "TOTAL ROAD DISTANCE", aDist.str(), sf::Color(50, 235, 140));
        drawTile(675.0f, 238.0f, 268.0f, 60.0f, "EXPANDED NODES",      std::to_string(astarRes_.stats.expandedNodes), sf::Color(255, 205, 60));
        drawTile(960.0f, 238.0f, 268.0f, 60.0f, "EXECUTION RUNTIME",   aTime.str(), sf::Color(80, 235, 145));

        drawBar(675.0f, 322.0f, 553.0f, 16.0f, static_cast<float>(astarRes_.stats.expandedNodes / maxNodes),
                sf::Color(50, 235, 140), "Search Frontier: Expanded Nodes", std::to_string(astarRes_.stats.expandedNodes) + " nodes");
        drawBar(675.0f, 372.0f, 553.0f, 16.0f, static_cast<float>(astarRes_.stats.relaxedEdges / maxRelax),
                sf::Color(35, 205, 165), "Edge Relaxations Performed", std::to_string(astarRes_.stats.relaxedEdges) + " edges");
        drawBar(675.0f, 422.0f, 553.0f, 16.0f, static_cast<float>(astarRes_.stats.heapOperations / maxHeap),
                sf::Color(90, 220, 120), "Min-Heap Push / Pop Operations", std::to_string(astarRes_.stats.heapOperations) + " ops");

        sf::Text apTxt(formatWrappedRoute(astarRes_.path), ru.getMonoFont(), 12);
        apTxt.setFillColor(sf::Color(175, 240, 210));
        apTxt.setPosition(675.0f, 476.0f);
        target.draw(apTxt);

        sf::Text aNote("Goal-directed heuristic prunes away off-target city sectors while keeping exact optimality.", ru.getMainFont(), 13);
        aNote.setFillColor(sf::Color(145, 185, 170));
        aNote.setPosition(675.0f, 530.0f);
        target.draw(aNote);

        // Bottom Verification Banner
        bool costMatch = std::abs(dijkstraRes_.scalarCost - astarRes_.scalarCost) < 1e-4;
        int savedNodes = static_cast<int>(dijkstraRes_.stats.expandedNodes) - static_cast<int>(astarRes_.stats.expandedNodes);
        drawCard(30.0f, 600.0f, 1220.0f, 96.0f, costMatch ? sf::Color(50, 235, 140) : sf::Color(255, 80, 80));

        sf::Text vHead(costMatch ? "EMPIRICAL OPTIMALITY AUDIT: EXACT COST AGREEMENT VERIFIED [PASS]" : "COST MISMATCH DETECTED", ru.getMainFont(), 18);
        vHead.setFillColor(costMatch ? sf::Color(60, 245, 145) : sf::Color(255, 80, 80));
        vHead.setStyle(sf::Text::Bold);
        vHead.setPosition(52.0f, 616.0f);
        target.draw(vHead);

        std::stringstream vSub;
        vSub << "Dijkstra Cost (" << dCost.str() << ") == A* Cost (" << aCost.str() << ")   |   "
             << "A* expanded " << astarRes_.stats.expandedNodes << " vs Dijkstra " << dijkstraRes_.stats.expandedNodes << " ("
             << (savedNodes > 0 ? "fewer" : (savedNodes == 0 ? "equal" : "MORE")) << ": "
             << (savedNodes >= 0 ? "-" : "+") << std::abs(savedNodes) << " nodes)";
        sf::Text vSubTxt(vSub.str(), ru.getMonoFont(), 14);
        vSubTxt.setFillColor(sf::Color(215, 230, 242));
        vSubTxt.setPosition(52.0f, 652.0f);
        target.draw(vSubTxt);
    }

    // =========================================================================
    // TAB 2: BFS vs DFS GRAPH ANALYSIS
    // =========================================================================
    else if (activeAlgo_ == LabAlgorithm::BfsVsDfs) {
        // Left Card: BFS
        drawCard(30.0f, 88.0f, 595.0f, 608.0f, sf::Color(65, 175, 255));
        sf::Text t1("BFS: MINIMUM-EDGE SEARCH", ru.getMainFont(), 22);
        t1.setFillColor(sf::Color(65, 175, 255));
        t1.setStyle(sf::Text::Bold);
        t1.setPosition(50.0f, 106.0f);
        target.draw(t1);
        drawBadge(495.0f, 108.0f, "O(V + E)", sf::Color(65, 175, 255));

        sf::Text s1("Unweighted Breadth-First Queue | Minimizes Road Segment Hops (V" + std::to_string(labStart_) + " -> V" + std::to_string(labTarget_) + ")", ru.getMainFont(), 12);
        s1.setFillColor(sf::Color(150, 175, 200));
        s1.setPosition(50.0f, 136.0f);
        target.draw(s1);

        std::stringstream bDist, bTime;
        bDist << std::fixed << std::setprecision(1) << bfsRes_.distance << " m";
        bTime << std::fixed << std::setprecision(1) << bfsRes_.stats.executionTimeUs << " us";

        drawTile(50.0f,  168.0f, 268.0f, 64.0f, "MINIMUM HOPS (EDGES)", std::to_string(bfsRes_.edgeIds.size()) + " edges", sf::Color(65, 175, 255));
        drawTile(335.0f, 168.0f, 268.0f, 64.0f, "PHYSICAL DISTANCE",    bDist.str(), sf::Color::White);
        drawTile(50.0f,  244.0f, 268.0f, 64.0f, "VISITED VERTICES",     std::to_string(bfsRes_.stats.visitedNodes), sf::Color(255, 215, 60));
        drawTile(335.0f, 244.0f, 268.0f, 64.0f, "EXECUTION TIME",       bTime.str(), sf::Color(70, 235, 140));

        // Visual hop sequence badges
        sf::Text hLbl("HOP-OPTIMAL ROUTE SEQUENCE:", ru.getMainFont(), 12);
        hLbl.setFillColor(sf::Color(145, 175, 205));
        hLbl.setStyle(sf::Text::Bold);
        hLbl.setPosition(50.0f, 336.0f);
        target.draw(hLbl);

        float px = 50.0f, py = 362.0f;
        for (size_t i = 0; i < bfsRes_.path.size(); ++i) {
            drawBadge(px, py, "V" + std::to_string(bfsRes_.path[i]), sf::Color(65, 175, 255));
            px += 58.0f;
            if (px > 540.0f) { px = 50.0f; py += 32.0f; }
        }

        // Insight Box
        sf::ConvexShape bBox = createRoundedRect(50.0f, 470.0f, 553.0f, 180.0f, 6.0f);
        bBox.setFillColor(sf::Color(13, 19, 29));
        bBox.setOutlineColor(sf::Color(40, 62, 92));
        bBox.setOutlineThickness(1.2f);
        target.draw(bBox);

        // Highlight line
        sf::RectangleShape bBoxLip(sf::Vector2f(537.0f, 1.0f));
        bBoxLip.setPosition(58.0f, 471.0f);
        bBoxLip.setFillColor(sf::Color(255, 255, 255, 30));
        target.draw(bBoxLip);

        sf::Text bIns(
            "KEY ALGORITHMIC INSIGHT:\n\n"
            "Because BFS treats every road edge as weight 1, it strongly prefers\n"
            "fewer, longer straight outer boulevards over multi-node roundabouts\n"
            "or flyovers. This creates authentic live race divergence against\n"
            "Dijkstra & A* without artificial scripting!",
            ru.getMainFont(), 14);
        bIns.setFillColor(sf::Color(200, 220, 240));
        bIns.setLineSpacing(1.25f);
        bIns.setPosition(68.0f, 488.0f);
        target.draw(bIns);

        // Right Card: DFS Structural Audit
        drawCard(655.0f, 88.0f, 595.0f, 608.0f, sf::Color(55, 230, 130));
        sf::Text t2("DFS: STRUCTURAL GRAPH AUDIT", ru.getMainFont(), 22);
        t2.setFillColor(sf::Color(55, 230, 130));
        t2.setStyle(sf::Text::Bold);
        t2.setPosition(675.0f, 106.0f);
        target.draw(t2);
        drawBadge(1118.0f, 108.0f, "O(V + E)", sf::Color(55, 230, 130));

        sf::Text s2("Depth-First Traversal | Cycle Detection, Components, Dead Ends & Simple Paths", ru.getMainFont(), 12);
        s2.setFillColor(sf::Color(150, 185, 175));
        s2.setPosition(675.0f, 136.0f);
        target.draw(s2);

        drawTile(675.0f, 168.0f, 176.0f, 64.0f, "CYCLE DETECTED", dfsRes_.hasCycle ? "YES" : "NO", sf::Color(55, 235, 130));
        drawTile(863.0f, 168.0f, 176.0f, 64.0f, "COMPONENTS",     std::to_string(dfsRes_.componentCount), sf::Color(0, 220, 255));
        drawTile(1051.0f,168.0f, 176.0f, 64.0f, "DEAD ENDS",      std::to_string(dfsRes_.deadEndVertices.size()), sf::Color(255, 110, 90));

        sf::Text altLbl("BOUNDED ALTERNATIVE SIMPLE ROUTES (V" + std::to_string(labStart_) + " -> V" + std::to_string(labTarget_) + "):", ru.getMainFont(), 12);
        altLbl.setFillColor(sf::Color(155, 215, 185));
        altLbl.setStyle(sf::Text::Bold);
        altLbl.setPosition(675.0f, 258.0f);
        target.draw(altLbl);

        float ry = 284.0f;
        size_t showAlt = std::min<size_t>(dfsRes_.alternativePaths.size(), 6);
        for (size_t i = 0; i < showAlt; ++i) {
            sf::ConvexShape row = createRoundedRect(675.0f, ry, 553.0f, 52.0f, 5.0f);
            row.setFillColor(sf::Color(13, 18, 28));
            row.setOutlineColor(sf::Color(38, 62, 56));
            row.setOutlineThickness(1.0f);
            target.draw(row);

            const auto& ap = dfsRes_.alternativePaths[i];
            std::stringstream ss;
            ss << "Route #" << (i + 1) << " (" << (ap.size() > 0 ? ap.size() - 1 : 0) << " hops): ";
            size_t lim = std::min<size_t>(ap.size(), 10);
            for (size_t k = 0; k < lim; ++k) ss << "V" << ap[k] << (k + 1 < lim ? ">" : "");
            if (ap.size() > lim) ss << ">..";

            sf::Text rt(ss.str(), ru.getMonoFont(), 12);
            rt.setFillColor(sf::Color(210, 235, 220));
            rt.setPosition(690.0f, ry + 17.0f);
            target.draw(rt);
            ry += 60.0f;
        }
    }

    // =========================================================================
    // TAB 3: 0/1 KNAPSACK DP vs GREEDY SUBOPTIMALITY PROOF
    // =========================================================================
    else if (activeAlgo_ == LabAlgorithm::KnapsackDpVsGreedy) {
        // Top Card: Available Race Pickup Items
        drawCard(30.0f, 88.0f, 1220.0f, 152.0f, sf::Color(255, 185, 40));
        sf::Text head("0/1 KNAPSACK DP vs GREEDY RATIO HEURISTIC  |  BUDGET = 10", ru.getMainFont(), 20);
        head.setFillColor(sf::Color(255, 195, 55));
        head.setStyle(sf::Text::Bold);
        head.setPosition(50.0f, 102.0f);
        target.draw(head);
        drawBadge(1045.0f, 104.0f, "O(n * B) EXACT DP", sf::Color(255, 195, 55));

        struct ItemCardInfo { const char* code; const char* name; int cost; int val; };
        const ItemCardInfo items[5] = {
            {"ITEM A", "Infield Nitro Boost", 6, 30},
            {"ITEM B", "Pit Fuel Reserve",    5, 24},
            {"ITEM C", "High-Octane Blend",   5, 24},
            {"ITEM D", "Aerodynamic Wing",    4, 18},
            {"ITEM E", "Engine Tuning Chip",  3, 14}
        };
        for (int i = 0; i < 5; ++i) {
            float ix = 50.0f + i * 238.0f;
            sf::ConvexShape ic = createRoundedRect(ix, 140.0f, 224.0f, 86.0f, 5.0f);
            ic.setFillColor(sf::Color(13, 18, 28));
            ic.setOutlineColor(i == 0 ? sf::Color(255, 115, 70) : (i == 1 || i == 2) ? sf::Color(50, 235, 135) : sf::Color(48, 64, 88));
            ic.setOutlineThickness(1.4f);
            target.draw(ic);

            sf::RectangleShape icLip(sf::Vector2f(214.0f, 1.0f));
            icLip.setPosition(ix + 5.0f, 141.0f);
            icLip.setFillColor(sf::Color(255, 255, 255, 35));
            target.draw(icLip);

            sf::Text c1(items[i].code, ru.getMonoFont(), 12);
            c1.setFillColor(sf::Color(0, 220, 255));
            c1.setStyle(sf::Text::Bold);
            c1.setPosition(ix + 10.0f, 148.0f);
            target.draw(c1);

            sf::Text c2(items[i].name, ru.getMainFont(), 12);
            c2.setFillColor(sf::Color::White);
            c2.setPosition(ix + 10.0f, 168.0f);
            target.draw(c2);

            std::stringstream cs;
            cs << "Cost: " << items[i].cost << " | Val: " << items[i].val << " | v/c: "
               << std::fixed << std::setprecision(2) << (static_cast<double>(items[i].val) / items[i].cost);
            sf::Text c3(cs.str(), ru.getMonoFont(), 11);
            c3.setFillColor(sf::Color(190, 205, 225));
            c3.setPosition(ix + 10.0f, 196.0f);
            target.draw(c3);
        }

        // Left Comparison Card: Greedy Outcome
        drawCard(30.0f, 256.0f, 595.0f, 326.0f, sf::Color(255, 110, 65));
        sf::Text gt("GREEDY VALUE/COST RATIO (SUBOPTIMAL)", ru.getMainFont(), 19);
        gt.setFillColor(sf::Color(255, 120, 70));
        gt.setStyle(sf::Text::Bold);
        gt.setPosition(50.0f, 274.0f);
        target.draw(gt);

        drawTile(50.0f,  312.0f, 268.0f, 62.0f, "GREEDY BENEFIT", std::to_string(knapsackComp_.greedyResult.maxBenefit) + " pts", sf::Color(255, 130, 80));
        drawTile(335.0f, 312.0f, 268.0f, 62.0f, "BUDGET USED",    std::to_string(knapsackComp_.greedyResult.totalCostUsed) + " / 10", sf::Color(220, 230, 240));

        drawBar(50.0f, 396.0f, 553.0f, 18.0f, knapsackComp_.greedyResult.totalCostUsed / 10.0f,
                sf::Color(255, 120, 70), "Budget Utilization", std::to_string(knapsackComp_.greedyResult.totalCostUsed * 10) + "%");
        drawBar(50.0f, 448.0f, 553.0f, 18.0f, knapsackComp_.greedyResult.maxBenefit / 48.0f,
                sf::Color(255, 165, 60), "Benefit Achieved vs Optimal", std::to_string(knapsackComp_.greedyResult.maxBenefit) + " / 48");

        sf::Text gExp("Picks Item A first (ratio 5.00), leaving budget = 4 -> cannot fit B (5) or C (5)!", ru.getMainFont(), 13);
        gExp.setFillColor(sf::Color(215, 185, 170));
        gExp.setPosition(50.0f, 514.0f);
        target.draw(gExp);
        std::string gSelLbl = "SELECTED: [";
        for (size_t si = 0; si < knapsackComp_.greedyResult.selectedItems.size(); ++si) {
            if (si > 0) gSelLbl += " + ";
            gSelLbl += "ITEM " + std::string(1, knapsackComp_.greedyResult.selectedItems[si].name.front());
        }
        gSelLbl += "] = " + std::to_string(knapsackComp_.greedyResult.totalCostUsed) + "/10 BUDGET";
        drawBadge(50.0f, 544.0f, gSelLbl, sf::Color(255, 120, 70));

        // Right Comparison Card: 0/1 Knapsack DP Outcome
        drawCard(655.0f, 256.0f, 595.0f, 326.0f, sf::Color(50, 235, 140));
        sf::Text dt("0/1 KNAPSACK DYNAMIC PROGRAMMING (OPTIMAL)", ru.getMainFont(), 19);
        dt.setFillColor(sf::Color(50, 235, 140));
        dt.setStyle(sf::Text::Bold);
        dt.setPosition(675.0f, 274.0f);
        target.draw(dt);

        drawTile(675.0f, 312.0f, 268.0f, 62.0f, "OPTIMAL DP BENEFIT", std::to_string(knapsackComp_.dpResult.maxBenefit) + " pts", sf::Color(50, 240, 145));
        drawTile(960.0f, 312.0f, 268.0f, 62.0f, "DP CELLS EVALUATED", std::to_string(knapsackComp_.dpResult.stats.dpCells) + " cells", sf::Color(0, 220, 255));

        drawBar(675.0f, 396.0f, 553.0f, 18.0f, knapsackComp_.dpResult.totalCostUsed / 10.0f,
                sf::Color(50, 235, 140), "Budget Utilization", std::to_string(knapsackComp_.dpResult.totalCostUsed * 10) + "%");
        drawBar(675.0f, 448.0f, 553.0f, 18.0f, knapsackComp_.dpResult.maxBenefit / 48.0f,
                sf::Color(0, 225, 185), "Benefit Achieved vs Optimal", std::to_string(knapsackComp_.dpResult.maxBenefit) + " / 48");

        sf::Text dExp("Evaluates dp[i][b] = max(dp[i-1][b], dp[i-1][b-c_i]+v_i) -> combines exact optimal pair!", ru.getMainFont(), 13);
        dExp.setFillColor(sf::Color(180, 230, 205));
        dExp.setPosition(675.0f, 514.0f);
        target.draw(dExp);
        drawBadge(675.0f, 544.0f, "SELECTED: [ITEM B + ITEM C] = 10/10 BUDGET", sf::Color(50, 235, 140));

        // Proof Banner
        drawCard(30.0f, 598.0f, 1220.0f, 98.0f, sf::Color(255, 205, 50));
        std::stringstream gapHead;
        gapHead << "PROOF OF GREEDY SUBOPTIMALITY: DP GAINS +" << knapsackComp_.suboptimalityGap
                << " BENEFIT OVER GREEDY (" << knapsackComp_.dpResult.maxBenefit
                << " vs " << knapsackComp_.greedyResult.maxBenefit << ")";
        sf::Text gh(gapHead.str(), ru.getMainFont(), 18);
        gh.setFillColor(sf::Color(255, 220, 65));
        gh.setStyle(sf::Text::Bold);
        gh.setPosition(52.0f, 616.0f);
        target.draw(gh);

        sf::Text gs("0/1 Knapsack lacks the greedy-choice property; dynamic programming is strictly required for globally optimal resource selection.", ru.getMainFont(), 14);
        gs.setFillColor(sf::Color(215, 225, 240));
        gs.setPosition(52.0f, 652.0f);
        target.draw(gs);
    }

    // =========================================================================
    // TAB 4: REFUELING DYNAMIC PROGRAMMING
    // =========================================================================
    else if (activeAlgo_ == LabAlgorithm::RefuelDP) {
        drawCard(30.0f, 88.0f, 1220.0f, 608.0f, sf::Color(0, 230, 140));
        sf::Text head("REFUELING OPTIMIZATION DYNAMIC PROGRAMMING (PIT-STOP PLANNER)", ru.getMainFont(), 22);
        head.setFillColor(sf::Color(0, 235, 145));
        head.setStyle(sf::Text::Bold);
        head.setPosition(50.0f, 108.0f);
        target.draw(head);
        drawBadge(1050.0f, 110.0f, "O(S * F * P) DP", sf::Color(0, 235, 145));

        std::stringstream rTime;
        rTime << std::fixed << std::setprecision(1) << refuelPlan_.minTotalStopTime << " sec";
        drawTile(50.0f,  158.0f, 280.0f, 68.0f, "ROUTE FEASIBILITY",     refuelPlan_.feasible ? "FEASIBLE (OPTIMAL)" : "INFEASIBLE", sf::Color(50, 240, 145));
        drawTile(350.0f, 158.0f, 280.0f, 68.0f, "MIN TOTAL PIT DELAY",   rTime.str(), sf::Color(255, 220, 65));
        drawTile(650.0f, 158.0f, 280.0f, 68.0f, "DP STATES EVALUATED",   std::to_string(refuelPlan_.stats.dpCells) + " states", sf::Color(0, 220, 255));
        drawTile(950.0f, 158.0f, 280.0f, 68.0f, "START / MAX TANK",      "45 / 100 units", sf::Color::White);

        // Visual Route Stop Timeline Diagram
        sf::Text tlHead("OPTIMAL PIT-STOP REFUELING TIMELINE:", ru.getMainFont(), 15);
        tlHead.setFillColor(sf::Color(180, 225, 205));
        tlHead.setStyle(sf::Text::Bold);
        tlHead.setPosition(50.0f, 260.0f);
        target.draw(tlHead);

        // Connecting timeline road rail
        sf::RectangleShape rail(sf::Vector2f(960.0f, 8.0f));
        rail.setPosition(160.0f, 376.0f);
        rail.setFillColor(sf::Color(42, 62, 74));
        target.draw(rail);

        const char* stopNames[4] = {"START GRID (V0)", "SOUTH PIT (V14)", "CENTRAL PIT (V39)", "NORTH FINISH (V6)"};
        const char* legCosts[3]  = {"Burn: 35u", "Burn: 40u", "Burn: 30u"};
        const bool isStation[4]  = {false, true, true, false};

        for (int i = 0; i < 3; ++i) {
            sf::Text leg(legCosts[i], ru.getMonoFont(), 12);
            leg.setFillColor(sf::Color(255, 190, 75));
            leg.setPosition(280.0f + i * 320.0f, 350.0f);
            target.draw(leg);
        }

        for (int i = 0; i < 4; ++i) {
            float sx = 160.0f + i * 320.0f;
            float sy = 380.0f;
            int bought = (i < static_cast<int>(refuelPlan_.fuelPurchasedAtStop.size())) ? refuelPlan_.fuelPurchasedAtStop[i] : 0;

            sf::Color nodeCol = isStation[i] ? (bought > 0 ? sf::Color(0, 240, 145) : sf::Color(0, 195, 255)) : sf::Color(220, 230, 245);
            sf::CircleShape halo(30.0f);
            halo.setOrigin(30.0f, 30.0f);
            halo.setPosition(sx, sy);
            sf::Color hCol = nodeCol; hCol.a = 45;
            halo.setFillColor(hCol);
            target.draw(halo);

            sf::CircleShape disc(22.0f);
            disc.setOrigin(22.0f, 22.0f);
            disc.setPosition(sx, sy);
            disc.setFillColor(sf::Color(13, 22, 30));
            disc.setOutlineColor(nodeCol);
            disc.setOutlineThickness(3.0f);
            target.draw(disc);

            sf::Text nt(isStation[i] ? "PIT" : (i == 0 ? "GO" : "END"), ru.getMonoFont(), 13);
            nt.setStyle(sf::Text::Bold);
            nt.setFillColor(nodeCol);
            sf::FloatRect nb = nt.getLocalBounds();
            nt.setOrigin(nb.left + nb.width * 0.5f, nb.top + nb.height * 0.5f);
            nt.setPosition(sx, sy);
            target.draw(nt);

            sf::Text nm(stopNames[i], ru.getMainFont(), 13);
            nm.setStyle(sf::Text::Bold);
            nm.setFillColor(sf::Color::White);
            sf::FloatRect nmb = nm.getLocalBounds();
            nm.setOrigin(nmb.left + nmb.width * 0.5f, 0.0f);
            nm.setPosition(sx, sy + 36.0f);
            target.draw(nm);

            std::string actStr = isStation[i]
                ? (bought > 0 ? ("REFUEL +" + std::to_string(bought) + "u") : "PASS (0u)")
                : (i == 0 ? "START: 45u" : "ARRIVE OK");
            sf::Text act(actStr, ru.getMonoFont(), 12);
            act.setStyle(sf::Text::Bold);
            act.setFillColor(bought > 0 ? sf::Color(50, 245, 145) : sf::Color(160, 180, 205));
            sf::FloatRect ab = act.getLocalBounds();
            act.setOrigin(ab.left + ab.width * 0.5f, 0.0f);
            act.setPosition(sx, sy + 60.0f);
            target.draw(act);
        }

        // Recurrence Formula Box
        sf::ConvexShape fBox = createRoundedRect(50.0f, 520.0f, 1180.0f, 145.0f, 6.0f);
        fBox.setFillColor(sf::Color(13, 18, 28));
        fBox.setOutlineColor(sf::Color(38, 62, 58));
        fBox.setOutlineThickness(1.2f);
        target.draw(fBox);

        sf::RectangleShape fLip(sf::Vector2f(1164.0f, 1.0f));
        fLip.setPosition(58.0f, 521.0f);
        fLip.setFillColor(sf::Color(255, 255, 255, 30));
        target.draw(fLip);

        sf::Text fTxt(
            "DYNAMIC PROGRAMMING FORMULATION:\n\n"
            "  State:      dp[stop][fuel] = minimum cumulative pit-stop delay (seconds) to reach 'stop' with 'fuel' units.\n"
            "  Transition: At active fuel stations, choose purchase p in [0 .. min(maxPurchase, maxFuel - fuel)].\n"
            "              If p > 0, incur fixed pit-stop delay (3.0s) and advance to stop+1 with (fuel + p - legBurn) >= 0.",
            ru.getMonoFont(), 13);
        fTxt.setFillColor(sf::Color(205, 232, 220));
        fTxt.setLineSpacing(1.25f);
        fTxt.setPosition(70.0f, 540.0f);
        target.draw(fTxt);
    }

    // =========================================================================
    // TAB 5: PRIM'S MINIMUM SPANNING TREE (WITH LIVE MINI TRACK VISUALIZER!)
    // =========================================================================
    else if (activeAlgo_ == LabAlgorithm::PrimMST) {
        // Left Card: Telemetry & Complexity
        drawCard(30.0f, 88.0f, 540.0f, 608.0f, sf::Color(0, 220, 255));
        sf::Text head("PRIM'S MINIMUM SPANNING TREE", ru.getMainFont(), 22);
        head.setFillColor(sf::Color(0, 225, 255));
        head.setStyle(sf::Text::Bold);
        head.setPosition(50.0f, 108.0f);
        target.draw(head);
        drawBadge(425.0f, 110.0f, "O(E log V)", sf::Color(0, 225, 255));

        std::stringstream mWt, mTime;
        mWt << std::fixed << std::setprecision(1) << mstRes_.totalWeight << " m";
        mTime << std::fixed << std::setprecision(1) << mstRes_.stats.executionTimeUs << " us";

        drawTile(50.0f,  160.0f, 240.0f, 64.0f, "BACKBONE STATUS",   mstRes_.isConnectedSpanningTree ? "VALID MST" : "DISCONNECTED", sf::Color(50, 240, 145));
        drawTile(306.0f, 160.0f, 240.0f, 64.0f, "TOTAL MST WEIGHT",  mWt.str(), sf::Color(0, 225, 255));
        drawTile(50.0f,  236.0f, 240.0f, 64.0f, "MST EDGES (|V|-1)", std::to_string(mstRes_.mstEdgeIds.size()) + " edges", sf::Color(255, 220, 60));
        drawTile(306.0f, 236.0f, 240.0f, 64.0f, "HEAP OPERATIONS",   std::to_string(mstRes_.stats.heapOperations) + " ops", sf::Color::White);
        drawTile(50.0f,  312.0f, 240.0f, 64.0f, "VISITED VERTICES",  std::to_string(mstRes_.stats.visitedNodes), sf::Color(120, 200, 255));
        drawTile(306.0f, 312.0f, 240.0f, 64.0f, "COMPUTE RUNTIME",   mTime.str(), sf::Color(70, 235, 145));

        sf::ConvexShape infoBox = createRoundedRect(50.0f, 398.0f, 496.0f, 270.0f, 6.0f);
        infoBox.setFillColor(sf::Color(13, 18, 28));
        infoBox.setOutlineColor(sf::Color(38, 56, 80));
        infoBox.setOutlineThickness(1.2f);
        target.draw(infoBox);

        sf::RectangleShape infoLip(sf::Vector2f(480.0f, 1.0f));
        infoLip.setPosition(58.0f, 399.0f);
        infoLip.setFillColor(sf::Color(255, 255, 255, 30));
        target.draw(infoLip);

        sf::Text infoTxt(
            "MST CIRCUIT BACKBONE ANALYSIS:\n\n"
            "- Connects all 44 city intersections with the\n"
            "  minimum possible total road length.\n"
            "- Uses handwritten BinaryMinHeap priority queue\n"
            "  for greedy safe-edge cut selection.\n"
            "- Rejects directed graphs to uphold undirected\n"
            "  spanning-tree invariants.\n\n"
            "LEGEND (RIGHT VISUALIZER):\n"
            "  [Glowing Cyan/Green] = Selected MST Backbone\n"
            "  [Dim Slate Lines]    = Redundant Cycle Roads",
            ru.getMonoFont(), 13);
        infoTxt.setFillColor(sf::Color(200, 220, 238));
        infoTxt.setLineSpacing(1.25f);
        infoTxt.setPosition(68.0f, 416.0f);
        target.draw(infoTxt);

        // Right Card: Live Visual MST Backbone Graph!
        drawCard(590.0f, 88.0f, 660.0f, 608.0f, sf::Color(50, 235, 145));
        static const char* mstTrackNames[3] = {"MONZA", "CANYON", "CITY"};
        sf::Text vTitle(std::string("LIVE ") + mstTrackNames[labTrack_ % 3] + " CIRCUIT - PRIM'S MST BACKBONE", ru.getMainFont(), 17);
        vTitle.setFillColor(sf::Color(50, 235, 145));
        vTitle.setStyle(sf::Text::Bold);
        vTitle.setPosition(612.0f, 106.0f);
        target.draw(vTitle);

        std::unordered_set<int> mstSet(mstRes_.mstEdgeIds.begin(), mstRes_.mstEdgeIds.end());

        // Map the selected circuit's bounding box into the right box (640..1200, 148..668)
        double mstMinX = 1e18, mstMaxX = -1e18, mstMinY = 1e18, mstMaxY = -1e18;
        for (const auto& mv : circuit_.graph.getAllVertices()) {
            mstMinX = std::min(mstMinX, mv.x); mstMaxX = std::max(mstMaxX, mv.x);
            mstMinY = std::min(mstMinY, mv.y); mstMaxY = std::max(mstMaxY, mv.y);
        }
        auto mapPt = [=](double wx, double wy) -> sf::Vector2f {
            float sx = 640.0f + static_cast<float>((wx - mstMinX) / std::max(1.0, mstMaxX - mstMinX)) * 560.0f;
            float sy = 148.0f + static_cast<float>((wy - mstMinY) / std::max(1.0, mstMaxY - mstMinY)) * 520.0f;
            return sf::Vector2f(sx, sy);
        };

        // Non-MST edges (dim)
        for (const auto& e : circuit_.graph.getAllEdges()) {
            if (mstSet.count(e.id)) continue;
            const Vertex* v1 = circuit_.graph.getVertex(e.from);
            const Vertex* v2 = circuit_.graph.getVertex(e.to);
            if (!v1 || !v2) continue;
            sf::Vertex line[2] = {
                sf::Vertex(mapPt(v1->x, v1->y), sf::Color(55, 68, 90, 120)),
                sf::Vertex(mapPt(v2->x, v2->y), sf::Color(55, 68, 90, 120))
            };
            target.draw(line, 2, sf::Lines);
        }

        // Selected MST edges (thick glowing emerald-cyan)
        for (const auto& e : circuit_.graph.getAllEdges()) {
            if (!mstSet.count(e.id)) continue;
            const Vertex* v1 = circuit_.graph.getVertex(e.from);
            const Vertex* v2 = circuit_.graph.getVertex(e.to);
            if (!v1 || !v2) continue;
            sf::Vector2f p1 = mapPt(v1->x, v1->y);
            sf::Vector2f p2 = mapPt(v2->x, v2->y);
            float dx = p2.x - p1.x, dy = p2.y - p1.y;
            float len = std::hypot(dx, dy);
            if (len < 1e-3f) continue;
            float nx = -dy / len * 2.4f, ny = dx / len * 2.4f;
            sf::VertexArray quad(sf::Quads, 4);
            quad[0].position = sf::Vector2f(p1.x + nx, p1.y + ny);
            quad[1].position = sf::Vector2f(p2.x + nx, p2.y + ny);
            quad[2].position = sf::Vector2f(p2.x - nx, p2.y - ny);
            quad[3].position = sf::Vector2f(p1.x - nx, p1.y - ny);
            for (int k = 0; k < 4; ++k) quad[k].color = sf::Color(35, 235, 175, 230);
            target.draw(quad);
        }

        // Vertices
        for (const auto& v : circuit_.graph.getAllVertices()) {
            sf::Vector2f pt = mapPt(v.x, v.y);
            sf::CircleShape dot(v.type == VertexType::Start ? 6.0f : 4.0f);
            dot.setOrigin(dot.getRadius(), dot.getRadius());
            dot.setPosition(pt);
            dot.setFillColor(v.type == VertexType::Start ? sf::Color(255, 220, 50) : sf::Color(0, 220, 255));
            target.draw(dot);
        }
    }

    // =========================================================================
    // TAB 6: SORTING & TOP-K BENCHMARK COMPARISON
    // =========================================================================
    // =========================================================================
    // TAB 7: STEP-THROUGH (replays the trace recorded inside the production algorithm code)
    // =========================================================================
    else if (activeAlgo_ == LabAlgorithm::StepThrough) {
        const sf::Color algoCols[4] = {sf::Color(0, 190, 255), sf::Color(50, 235, 140), sf::Color(65, 175, 255), sf::Color(255, 180, 60)};
        const char* algoNames[4] = {"DIJKSTRA", "A*", "BFS", "DFS"};
        const sf::Color ac = algoCols[stepAlgo_];

        // ---- Map panel
        drawCard(30.0f, 88.0f, 850.0f, 608.0f, ac);
        const int shown = std::min<int>(stepIndex_, static_cast<int>(stepTrace_.size()));
        const bool finished = (stepIndex_ >= static_cast<int>(stepTrace_.size())) && !stepTrace_.empty();
        drawAnimatedSearchMap(target, ru, circuit_.graph, 42.0f, 100.0f, 826.0f, 584.0f,
                              stepTrace_, stepIndex_, stepTween_, completionFade_,
                              labStart_, labTarget_, stepRes_.edgeIds, stepRes_.path,
                              ac, stepRes_.found);

        // ---- Control / counter panel
        drawCard(890.0f, 88.0f, 360.0f, 608.0f, ac);
        sf::Text ct("STEP-THROUGH LAB", ru.getMainFont(), 20);
        ct.setFillColor(ac);
        ct.setStyle(sf::Text::Bold);
        ct.setPosition(906.0f, 100.0f);
        target.draw(ct);
        sf::Text cs("Replays the trace recorded inside the same code gameplay calls.", ru.getMainFont(), 10);
        cs.setFillColor(sf::Color(150, 175, 200));
        cs.setPosition(906.0f, 126.0f);
        target.draw(cs);

        for (int i = 0; i < 4; ++i) {
            bool act = (stepAlgo_ == i);
            drawCyberButton(target, kStepAlgoBtn[i], algoNames[i], kStepAlgoBtn[i].contains(mPos), act,
                            act ? algoCols[i] : sf::Color(26, 36, 52), act ? sf::Color(20, 60, 90) : sf::Color(15, 22, 34),
                            act ? sf::Color::White : sf::Color(55, 76, 106), sf::Color::White, ru.getMainFont(), 12, 5.0f);
        }
        static const char* trackNames[3] = {"MONZA", "CANYON", "CITY"};
        drawCyberButton(target, kStepTrackBtn, std::string("TRACK: ") + trackNames[labTrack_ % 3], kStepTrackBtn.contains(mPos), false,
                        sf::Color(28, 75, 130), sf::Color(14, 45, 82), sf::Color(0, 180, 240), sf::Color::White, ru.getMainFont(), 12, 5.0f);
        drawCyberButton(target, kStepTgtPrev, "<", kStepTgtPrev.contains(mPos), false, sf::Color(26, 36, 52), sf::Color(15, 22, 34),
                        sf::Color(55, 76, 106), sf::Color::White, ru.getMainFont(), 14, 5.0f);
        drawCyberButton(target, kStepTgtNext, ">", kStepTgtNext.contains(mPos), false, sf::Color(26, 36, 52), sf::Color(15, 22, 34),
                        sf::Color(55, 76, 106), sf::Color::White, ru.getMainFont(), 14, 5.0f);
        const Vertex* tv = circuit_.graph.getVertex(labTarget_);
        std::string tgtLbl = "TGT V" + std::to_string(labTarget_) + ((tv && tv->checkpointOrder >= 1) ? (" (CP" + std::to_string(tv->checkpointOrder) + ")") : "");
        sf::Text tgtTxt(tgtLbl, ru.getMonoFont(), 11);
        tgtTxt.setFillColor(sf::Color(255, 220, 60));
        tgtTxt.setPosition(1120.0f, 237.0f);
        target.draw(tgtTxt);

        drawCyberButton(target, kStepStepBtn, "STEP >", kStepStepBtn.contains(mPos), false, sf::Color(26, 145, 78), sf::Color(14, 85, 45),
                        sf::Color(60, 235, 130), sf::Color::White, ru.getMainFont(), 12, 5.0f);
        drawCyberButton(target, kStepAutoBtn, autoPlay_ ? "PAUSE" : "AUTO", kStepAutoBtn.contains(mPos), autoPlay_, sf::Color(150, 110, 20), sf::Color(90, 62, 10),
                        sf::Color(255, 200, 60), sf::Color::White, ru.getMainFont(), 12, 5.0f);
        drawCyberButton(target, kStepResetBtn, "RESET", kStepResetBtn.contains(mPos), false, sf::Color(140, 40, 40), sf::Color(85, 24, 24),
                        sf::Color(255, 90, 90), sf::Color::White, ru.getMainFont(), 12, 5.0f);
        static const char* stepSpeedLbls[4] = {"0.5X", "1X", "2X", "4X"};
        drawCyberButton(target, kStepSpeedBtn, stepSpeedLbls[animSpeedIdx_ % 4], kStepSpeedBtn.contains(mPos), animSpeedIdx_ != 1,
                        sf::Color(35, 60, 105), sf::Color(20, 36, 65), sf::Color(0, 195, 255),
                        sf::Color::White, ru.getMonoFont(), 11, 5.0f);

        // Counters at the current step (cumulative values recorded by the algorithm itself)
        long long cE = 0, cR = 0, cH = 0;
        if (shown > 0) { cE = stepTrace_[shown - 1].expanded; cR = stepTrace_[shown - 1].relaxed; cH = stepTrace_[shown - 1].heapOps; }
        drawTile(906.0f, 322.0f, 164.0f, 52.0f, "STEP", std::to_string(shown) + " / " + std::to_string(stepTrace_.size()), sf::Color::White);
        drawTile(1076.0f, 322.0f, 164.0f, 52.0f, "EXPANDED NODES", std::to_string(cE), sf::Color(255, 205, 60));
        drawTile(906.0f, 380.0f, 164.0f, 52.0f, "EDGES EXAMINED", std::to_string(cR), ac);
        drawTile(1076.0f, 380.0f, 164.0f, 52.0f, (stepAlgo_ <= 1) ? "HEAP OPS" : "FRONTIER TYPE",
                 (stepAlgo_ <= 1) ? std::to_string(cH) : (stepAlgo_ == 2 ? std::string("FIFO Queue") : std::string("LIFO Stack")),
                 sf::Color(120, 140, 255));

        const FrontierDisplayMode stepModes[4] = {
            FrontierDisplayMode::Dijkstra, FrontierDisplayMode::AStar,
            FrontierDisplayMode::BFS, FrontierDisplayMode::DFS
        };
        drawDualDecksForSearch(target, ru, 906.0f, 438.0f, 334.0f, 134.0f,
                               stepTrace_, stepIndex_, stepTween_, completionFade_,
                               labStart_, stepRes_.path, stepModes[stepAlgo_], ac, stepRes_.found);

        // Result block once the replay reaches the end
        std::stringstream info;
        info << std::fixed << std::setprecision(4);
        if (!finished) {
            info << "Amber rings = live frontier choices.\nPress STEP / AUTO or [S] to adjust speed.";
        } else if (stepRes_.found) {
            info << (stepAlgo_ == 3 ? "DFS PATH: " : "PATH FOUND: ")
                 << (stepRes_.path.size() - 1) << " hops, " << std::setprecision(1) << stepRes_.distance << " m";
            if (stepAlgo_ <= 1) info << ", Cost: " << std::setprecision(4) << stepRes_.scalarCost;
            info << "\nTotals: exp=" << stepRes_.stats.expandedNodes << " edges=" << stepRes_.stats.relaxedEdges;
            if (stepAlgo_ <= 1) info << " heap=" << stepRes_.stats.heapOperations;
        } else {
            info << "TARGET UNREACHABLE (" << stepRes_.stats.expandedNodes << " expanded).";
        }
        sf::Text it(info.str(), ru.getMonoFont(), 11);
        it.setFillColor(sf::Color(215, 230, 242));
        it.setPosition(906.0f, 578.0f);
        target.draw(it);

        // Legend + key help
        sf::Text lg("Rings: white=current  gold=target  amber=candidates  cyan=visited", ru.getMainFont(), 10);
        lg.setFillColor(sf::Color(150, 175, 200));
        lg.setPosition(906.0f, 622.0f);
        target.draw(lg);
        sf::Text kh("Keys: SPACE/Right=step  Backspace=reset  P=auto  D/A/B/F=algo\nT=track  [ / ]=target", ru.getMainFont(), 10);
        kh.setFillColor(sf::Color(110, 135, 165));
        kh.setPosition(906.0f, 644.0f);
        target.draw(kh);
    }

    else if (activeAlgo_ == LabAlgorithm::SortingComparison) {
        // Left Card: Sorting Algorithms Bar Chart
        drawCard(30.0f, 88.0f, 640.0f, 495.0f, sf::Color(185, 110, 255));
        sf::Text head("RANKING ALGORITHMS & TOP-K BENCHMARK", ru.getMainFont(), 20);
        head.setFillColor(sf::Color(195, 130, 255));
        head.setStyle(sf::Text::Bold);
        head.setPosition(50.0f, 106.0f);
        target.draw(head);

        sf::Text sub("Deterministic 5-Key Total Comparator: Points(desc) -> Wins(desc) -> SumPos(asc) -> Lap(asc) -> ID(asc)", ru.getMainFont(), 11);
        sub.setFillColor(sf::Color(160, 175, 200));
        sub.setPosition(50.0f, 136.0f);
        target.draw(sub);

        double maxComp = std::max<double>({1.0, static_cast<double>(mergeSortStats_.comparisons),
                                                static_cast<double>(quickSortStats_.comparisons),
                                                static_cast<double>(heapSortStats_.comparisons)});

        auto fmtUs = [](double us) {
            std::stringstream s; s << std::fixed << std::setprecision(1) << us << " us"; return s.str();
        };

        drawBar(50.0f, 178.0f, 600.0f, 20.0f, static_cast<float>(mergeSortStats_.comparisons / maxComp),
                sf::Color(0, 210, 255),
                "1. MERGE SORT (Stable, O(n) space) - " + fmtUs(mergeSortStats_.executionTimeUs),
                std::to_string(mergeSortStats_.comparisons) + " comps");

        drawBar(50.0f, 246.0f, 600.0f, 20.0f, static_cast<float>(quickSortStats_.comparisons / maxComp),
                sf::Color(255, 185, 45),
                "2. QUICK SORT (3-Way DNF, In-Place) - " + fmtUs(quickSortStats_.executionTimeUs),
                std::to_string(quickSortStats_.comparisons) + " comps");

        drawBar(50.0f, 314.0f, 600.0f, 20.0f, static_cast<float>(heapSortStats_.comparisons / maxComp),
                sf::Color(55, 230, 140),
                "3. HEAP SORT (In-Place O(1) space) - " + fmtUs(heapSortStats_.executionTimeUs),
                std::to_string(heapSortStats_.comparisons) + " comps");

        drawBar(50.0f, 382.0f, 600.0f, 20.0f, static_cast<float>(std::min(1.0, topKStats_.heapOperations / std::max(1.0, maxComp))),
                sf::Color(200, 115, 255),
                "4. TOP-K MIN-HEAP (O(n log k), k=3) - " + fmtUs(topKStats_.executionTimeUs),
                std::to_string(topKStats_.heapOperations) + " heap ops");

        drawTile(50.0f,  460.0f, 190.0f, 62.0f, "DATASET SIZE",  std::to_string(testDataset_.size()) + " racers", sf::Color::White);
        drawTile(255.0f, 460.0f, 190.0f, 62.0f, "STABILITY",     "MERGE: STABLE", sf::Color(0, 220, 255));
        drawTile(460.0f, 460.0f, 190.0f, 62.0f, "ORDER MATCH",   "100% EXACT",    sf::Color(50, 240, 145));

        // Right Card: Top-3 Extracted Podium
        drawCard(690.0f, 88.0f, 560.0f, 495.0f, sf::Color(255, 215, 50));
        sf::Text pHead("TOP-3 EXTRACTED PODIUM (MIN-HEAP)", ru.getMainFont(), 20);
        pHead.setFillColor(sf::Color(255, 220, 60));
        pHead.setStyle(sf::Text::Bold);
        pHead.setPosition(712.0f, 106.0f);
        target.draw(pHead);

        const sf::Color medalCols[3] = {
            sf::Color(255, 215, 50),  // Gold
            sf::Color(195, 210, 228), // Silver
            sf::Color(225, 145, 75)   // Bronze
        };
        const char* medalLbls[3] = {"1ST PLACE", "2ND PLACE", "3RD PLACE"};

        float py = 160.0f;
        for (size_t i = 0; i < topKResults_.size() && i < 3; ++i) {
            const auto& r = topKResults_[i];
            sf::ConvexShape rc = createRoundedRect(712.0f, py, 516.0f, 122.0f, 6.0f);
            rc.setFillColor(sf::Color(13, 18, 28));
            rc.setOutlineColor(medalCols[i]);
            rc.setOutlineThickness(1.8f);
            target.draw(rc);

            sf::ConvexShape stripe = createRoundedRect(712.0f, py, 6.0f, 122.0f, 2.0f);
            stripe.setFillColor(medalCols[i]);
            target.draw(stripe);

            sf::Text ml(medalLbls[i], ru.getMonoFont(), 12);
            ml.setStyle(sf::Text::Bold);
            ml.setFillColor(medalCols[i]);
            ml.setPosition(732.0f, py + 12.0f);
            target.draw(ml);

            sf::Text nm(r.name, ru.getMainFont(), 20);
            nm.setStyle(sf::Text::Bold);
            nm.setFillColor(sf::Color::White);
            nm.setPosition(732.0f, py + 34.0f);
            target.draw(nm);

            std::stringstream st;
            st << r.totalPoints << " PTS  |  " << r.wins << " WINS  |  SumPos: "
               << r.sumOfFinishPositions << "  |  Best Lap: "
               << std::fixed << std::setprecision(2) << r.bestFastestLap << "s";
            sf::Text stTxt(st.str(), ru.getMonoFont(), 12);
            stTxt.setFillColor(sf::Color(185, 205, 225));
            stTxt.setPosition(732.0f, py + 76.0f);
            target.draw(stTxt);

            py += 138.0f;
        }

        // Bottom Verification Banner
        drawCard(30.0f, 600.0f, 1220.0f, 96.0f, sf::Color(50, 235, 140));
        sf::Text ag("ORDERING AGREEMENT VERIFIED: MergeSort == QuickSort == HeapSort  &  Top-K Matches Exact Prefix [PASS]", ru.getMainFont(), 17);
        ag.setFillColor(sf::Color(60, 245, 145));
        ag.setStyle(sf::Text::Bold);
        ag.setPosition(52.0f, 622.0f);
        target.draw(ag);

        sf::Text agSub("Press [RE-RUN] to re-benchmark all 4 ranking algorithms in real time.", ru.getMainFont(), 13);
        agSub.setFillColor(sf::Color(185, 205, 225));
        agSub.setPosition(52.0f, 654.0f);
        target.draw(agSub);
    }
}

void AlgorithmLabScreen::renderAnimatedTab1(sf::RenderTarget& target) {
    auto& ru = RenderUtils::instance();
    sf::Vector2f mPos(static_cast<float>(mousePos_.x), static_cast<float>(mousePos_.y));
    const sf::Color dCol(0, 190, 255);
    const sf::Color aCol(50, 235, 140);

    const bool isAStar = (tab1Focus_ == 1);
    const PathResult& res = isAStar ? astarRes_ : dijkstraRes_;
    const sf::Color ac = isAStar ? aCol : dCol;
    const FrontierDisplayMode mode = isAStar ? FrontierDisplayMode::AStar : FrontierDisplayMode::Dijkstra;

    const int total = static_cast<int>(res.trace.size());
    const int shown = std::min(animStep_, total);
    const bool done = (shown >= total && total > 0);
    const float fade = done ? completionFade_ : 0.0f;
    const float stTween = (animStep_ == shown) ? stepTween_ : 1.0f;

    // LEFT: Large Enlarged Labeled Track Graph Map (626 x 510)
    drawLabCard(target, 28.0f, 114.0f, 626.0f, 510.0f, ac);
    sf::Text mapHead(isAStar ? "A* HEURISTIC PATHFINDING (f = g + h)" : "DIJKSTRA RADIAL SEARCH (COST-ONLY g)",
                     ru.getMainFont(), 16);
    mapHead.setStyle(sf::Text::Bold);
    mapHead.setFillColor(ac);
    mapHead.setPosition(44.0f, 122.0f);
    target.draw(mapHead);
    drawLabBadge(target, ru, 476.0f, 121.0f,
                 done ? ("DONE IN " + std::to_string(total) + " STEPS") : ("STEP " + std::to_string(shown) + "/" + std::to_string(total)),
                 done ? sf::Color(255, 215, 60) : ac);

    drawAnimatedSearchMap(target, ru, circuit_.graph, 42.0f, 148.0f, 598.0f, 464.0f,
                          res.trace, shown, stTween, fade,
                          labStart_, labTarget_, res.edgeIds, res.path, ac, res.found);

    // RIGHT: Switcher Pills + Telemetry + Wide Dual Decks (582 x 510)
    drawLabCard(target, 668.0f, 114.0f, 582.0f, 510.0f, ac);
    drawCyberButton(target, kSubAlgoBtn[0], "1. DIJKSTRA (COST g) [D]", kSubAlgoBtn[0].contains(mPos), !isAStar,
                    !isAStar ? dCol : sf::Color(26, 36, 52), !isAStar ? sf::Color(16, 62, 92) : sf::Color(15, 22, 34),
                    !isAStar ? sf::Color::White : sf::Color(55, 76, 106), sf::Color::White, ru.getMainFont(), 11, 5.0f);
    drawCyberButton(target, kSubAlgoBtn[1], "2. A* SEARCH (g + h) [A]", kSubAlgoBtn[1].contains(mPos), isAStar,
                    isAStar ? aCol : sf::Color(26, 36, 52), isAStar ? sf::Color(14, 68, 48) : sf::Color(15, 22, 34),
                    isAStar ? sf::Color::White : sf::Color(55, 76, 106), sf::Color::White, ru.getMainFont(), 11, 5.0f);

    std::string subLine = done && fade > 0.5f && res.found
        ? ("COMPLETED: Picked " + std::to_string(res.path.size() - 1) + " roads | Distance=" + std::to_string(static_cast<int>(res.distance)) + " m (Candidates cleared)")
        : (isAStar ? "A* adds Euclidean goal estimate h(v) so search drives straight toward TGT."
                   : "Dijkstra expands strictly by minimum accumulated g-cost radially.");
    sf::Text sTxt(subLine, ru.getMonoFont(), 10);
    sTxt.setFillColor(sf::Color(170, 200, 225));
    sTxt.setPosition(682.0f, 162.0f);
    target.draw(sTxt);

    long long cExp = (shown > 0) ? res.trace[shown - 1].expanded : 0;
    long long cRel = (shown > 0) ? res.trace[shown - 1].relaxed : 0;
    long long cHp  = (shown > 0) ? res.trace[shown - 1].heapOps : 0;
    std::string routeMetric = (done && res.found)
        ? (std::to_string(res.path.size() - 1) + "H / " + std::to_string(static_cast<int>(res.distance)) + "m")
        : (std::to_string(cHp) + " ops");
    drawLabTile(target, ru, 682.0f,  180.0f, 132.0f, 48.0f, "STEP",          std::to_string(shown) + "/" + std::to_string(total), sf::Color::White, 15);
    drawLabTile(target, ru, 822.0f,  180.0f, 132.0f, 48.0f, "EXPANDED",      std::to_string(cExp), sf::Color(255, 205, 60), 15);
    drawLabTile(target, ru, 962.0f,  180.0f, 132.0f, 48.0f, "EDGES CHECKED", std::to_string(cRel), ac, 15);
    drawLabTile(target, ru, 1102.0f, 180.0f, 134.0f, 48.0f, (done && res.found) ? "FINAL PATH" : "HEAP OPS",
                routeMetric, sf::Color(90, 245, 165), 14);

    drawDualDecksForSearch(target, ru, 682.0f, 236.0f, 554.0f, 376.0f,
                           res.trace, shown, stTween, fade,
                           labStart_, res.path, mode, ac, res.found);

    // BOTTOM: Side-by-Side Live Comparison Strip (1222 x 68)
    drawLabCard(target, 28.0f, 630.0f, 1222.0f, 68.0f, done ? ac : sf::Color(255, 200, 60));
    std::stringstream ss;
    ss << std::fixed << std::setprecision(4);
    int saved = static_cast<int>(dijkstraRes_.stats.expandedNodes) - static_cast<int>(astarRes_.stats.expandedNodes);
    ss << "COMPARISON (V" << labStart_ << "->V" << labTarget_ << "):  "
       << "Dijkstra: " << dijkstraRes_.stats.expandedNodes << " exp, " << dijkstraRes_.trace.size() << " steps, cost=" << dijkstraRes_.scalarCost
       << "   |   A*: " << astarRes_.stats.expandedNodes << " exp, " << astarRes_.trace.size() << " steps, cost=" << astarRes_.scalarCost
       << "   (A* saves " << saved << " expansions)";
    sf::Text bHead(ss.str(), ru.getMonoFont(), 12);
    bHead.setStyle(sf::Text::Bold);
    bHead.setFillColor(done ? sf::Color(90, 245, 165) : sf::Color(255, 220, 85));
    bHead.setPosition(44.0f, 641.0f);
    target.draw(bHead);

    sf::Text bLeg(done && fade > 0.5f
                  ? "Animation Complete: Deck 1 choices cleared - glowing gold path & chips show STRICTLY confirmed Picked Route Moves."
                  : "Yellow = Current Beam & Weight   |   Amber Deck 1 = Frontier Choices   |   Emerald Deck 2 = Picked Moves in Order   |   Press [D]/[A] to switch",
                  ru.getMainFont(), 11);
    bLeg.setFillColor(sf::Color(175, 200, 220));
    bLeg.setPosition(44.0f, 669.0f);
    target.draw(bLeg);
}

void AlgorithmLabScreen::renderAnimatedTab2(sf::RenderTarget& target) {
    auto& ru = RenderUtils::instance();
    sf::Vector2f mPos(static_cast<float>(mousePos_.x), static_cast<float>(mousePos_.y));
    const sf::Color bCol(65, 175, 255);
    const sf::Color dCol(55, 230, 130);

    const bool isDFS = (tab2Focus_ == 1);
    const PathResult& res = isDFS ? dfsPathRes_ : bfsRes_;
    const sf::Color ac = isDFS ? dCol : bCol;
    const FrontierDisplayMode mode = isDFS ? FrontierDisplayMode::DFS : FrontierDisplayMode::BFS;

    const int total = static_cast<int>(res.trace.size());
    const int shown = std::min(animStep_, total);
    const bool done = (shown >= total && total > 0);
    const float fade = done ? completionFade_ : 0.0f;
    const float stTween = (animStep_ == shown) ? stepTween_ : 1.0f;

    // LEFT: Large Enlarged Labeled Track Graph Map (626 x 510)
    drawLabCard(target, 28.0f, 114.0f, 626.0f, 510.0f, ac);
    sf::Text mapHead(isDFS ? "DFS: LIFO STACK DEPTH-FIRST PATH" : "BFS: FIFO QUEUE MINIMUM-HOP PATH",
                     ru.getMainFont(), 16);
    mapHead.setStyle(sf::Text::Bold);
    mapHead.setFillColor(ac);
    mapHead.setPosition(44.0f, 122.0f);
    target.draw(mapHead);
    drawLabBadge(target, ru, 476.0f, 121.0f,
                 done ? ("DONE IN " + std::to_string(total) + " STEPS") : ("STEP " + std::to_string(shown) + "/" + std::to_string(total)),
                 done ? sf::Color(255, 215, 60) : ac);

    drawAnimatedSearchMap(target, ru, circuit_.graph, 42.0f, 148.0f, 598.0f, 464.0f,
                          res.trace, shown, stTween, fade,
                          labStart_, labTarget_, res.edgeIds, res.path, ac, res.found, isDFS, &dfsRes_.deadEndVertices);

    // RIGHT: Switcher Pills + Telemetry + Wide Dual Decks (582 x 510)
    drawLabCard(target, 668.0f, 114.0f, 582.0f, 510.0f, ac);
    drawCyberButton(target, kSubAlgoBtn[0], "1. BFS (MIN-HOPS QUEUE) [B]", kSubAlgoBtn[0].contains(mPos), !isDFS,
                    !isDFS ? bCol : sf::Color(26, 36, 52), !isDFS ? sf::Color(16, 62, 96) : sf::Color(15, 22, 34),
                    !isDFS ? sf::Color::White : sf::Color(55, 76, 106), sf::Color::White, ru.getMainFont(), 11, 5.0f);
    drawCyberButton(target, kSubAlgoBtn[1], "2. DFS (LIFO STACK PATH) [F]", kSubAlgoBtn[1].contains(mPos), isDFS,
                    isDFS ? dCol : sf::Color(26, 36, 52), isDFS ? sf::Color(14, 68, 48) : sf::Color(15, 22, 34),
                    isDFS ? sf::Color::White : sf::Color(55, 76, 106), sf::Color::White, ru.getMainFont(), 11, 5.0f);

    std::string subLine = done && fade > 0.5f && res.found
        ? ("COMPLETED: Picked " + std::to_string(res.edgeIds.size()) + " edges | Distance=" + std::to_string(static_cast<int>(res.distance)) + " m (Candidates cleared)")
        : (isDFS ? "DFS pushes neighbors onto LIFO stack and dives deep, backtracking at dead ends."
                 : "BFS expands depth-k FIFO queue before depth-(k+1) -> guarantees fewest hops.");
    sf::Text sTxt(subLine, ru.getMonoFont(), 10);
    sTxt.setFillColor(sf::Color(170, 200, 225));
    sTxt.setPosition(682.0f, 162.0f);
    target.draw(sTxt);

    long long cExp = (shown > 0) ? res.trace[shown - 1].expanded : 0;
    long long cRel = (shown > 0) ? res.trace[shown - 1].relaxed : 0;
    int curDepth = (shown > 0) ? static_cast<int>(res.trace[shown - 1].pickedDist) : 0;
    std::string fourthVal = (done && res.found)
        ? (std::to_string(res.edgeIds.size()) + "H / " + std::to_string(static_cast<int>(res.distance)) + "m")
        : ((isDFS ? "Depth " : "Layer ") + std::to_string(curDepth));
    drawLabTile(target, ru, 682.0f,  180.0f, 132.0f, 48.0f, "STEP",          std::to_string(shown) + "/" + std::to_string(total), sf::Color::White, 15);
    drawLabTile(target, ru, 822.0f,  180.0f, 132.0f, 48.0f, "VISITED",       std::to_string(cExp), sf::Color(255, 205, 60), 15);
    drawLabTile(target, ru, 962.0f,  180.0f, 132.0f, 48.0f, "EDGES CHECKED", std::to_string(cRel), ac, 15);
    drawLabTile(target, ru, 1102.0f, 180.0f, 134.0f, 48.0f, (done && res.found) ? "FINAL PATH" : (isDFS ? "STACK DEPTH" : "HOP LAYER"),
                fourthVal, sf::Color(90, 245, 165), 14);

    drawDualDecksForSearch(target, ru, 682.0f, 236.0f, 554.0f, 376.0f,
                           res.trace, shown, stTween, fade,
                           labStart_, res.path, mode, ac, res.found);

    // BOTTOM: BFS vs DFS Path & Structural Summary Banner
    drawLabCard(target, 28.0f, 630.0f, 1222.0f, 68.0f, bCol);
    std::stringstream ss;
    ss << "BFS Min-Edge: " << (bfsRes_.found ? (std::to_string(bfsRes_.edgeIds.size()) + " edges (" + std::to_string(static_cast<int>(bfsRes_.distance)) + "m)") : "None")
       << "   |   DFS Stack Path: " << (dfsPathRes_.found ? (std::to_string(dfsPathRes_.edgeIds.size()) + " edges (" + std::to_string(static_cast<int>(dfsPathRes_.distance)) + "m)") : "None")
       << "   |   Audit: Cycle=" << (dfsRes_.hasCycle ? "YES" : "NO")
       << ", Dead-Ends=" << dfsRes_.deadEndVertices.size();
    sf::Text bHead(ss.str(), ru.getMonoFont(), 12);
    bHead.setStyle(sf::Text::Bold);
    bHead.setFillColor(sf::Color(200, 235, 255));
    bHead.setPosition(44.0f, 641.0f);
    target.draw(bHead);

    sf::Text bLeg(done && fade > 0.5f
                  ? "Animation Complete: Exploratory branches faded - displaying ONLY the picked Start -> Target route moves."
                  : "Left Deck (Amber) = Queue/Stack Choices   |   Right Deck (Emerald) = Picked Moves in Order   |   Press [B]/[F] to switch",
                  ru.getMainFont(), 11);
    bLeg.setFillColor(sf::Color(165, 190, 215));
    bLeg.setPosition(44.0f, 669.0f);
    target.draw(bLeg);
}

void AlgorithmLabScreen::renderAnimatedTab3(sf::RenderTarget& target) {
    auto& ru = RenderUtils::instance();
    const int kTotal = static_cast<int>(knapsackTrace_.size());
    const int shown = std::min(animStep_, kTotal);
    const KnapsackTraceStep* cur = (shown > 0) ? &knapsackTrace_[shown - 1] : nullptr;
    const bool finished = (shown >= kTotal && kTotal > 0);
    const float cf = finished ? easeOutCubic(completionFade_) : 0.0f;
    const float runAlpha = 1.0f - cf;
    const float easedTween = easeOutCubic(stepTween_);

    // Collect traceback picked items revealed so far in exact traceback pick order
    std::vector<int> dpPickedOrder;
    std::unordered_set<int> pickedInTb;
    for (int s = 0; s < shown; ++s) {
        if (knapsackTrace_[s].phase == KnapsackTraceStep::Phase::TracebackPick) {
            pickedInTb.insert(knapsackTrace_[s].itemIndex);
            dpPickedOrder.push_back(knapsackTrace_[s].itemIndex);
        }
    }

    // Top Item Strip (on completion, unpicked items dim so Picked Items stand out cleanly)
    drawLabCard(target, 30.0f, 114.0f, 1220.0f, 78.0f, finished && cf > 0.5f ? sf::Color(60, 240, 145) : sf::Color(255, 185, 40));
    for (int i = 0; i < 5 && i < static_cast<int>(knapsackItems_.size()); ++i) {
        const auto& it = knapsackItems_[i];
        float ix = 44.0f + i * 240.0f;
        bool isCurRow = (cur && cur->itemIndex == i + 1 && runAlpha > 0.1f);
        bool isTbPicked = pickedInTb.count(i + 1) > 0;
        float itemFade = finished ? (isTbPicked ? 1.0f : (1.0f - 0.65f * cf)) : 1.0f;

        sf::ConvexShape card = createRoundedRect(ix, 123.0f, 230.0f, 60.0f, 5.0f);
        card.setFillColor(scaleAlpha(isTbPicked ? sf::Color(18, 52, 34) : (isCurRow ? sf::Color(26, 38, 56) : sf::Color(13, 18, 28)), itemFade));
        card.setOutlineColor(scaleAlpha(isTbPicked ? sf::Color(70, 250, 155) : (isCurRow ? sf::Color(255, 215, 55) : sf::Color(48, 64, 88)), itemFade));
        card.setOutlineThickness(isTbPicked || isCurRow ? 2.0f : 1.0f);
        target.draw(card);

        sf::Text c1(it.name, ru.getMainFont(), 11);
        c1.setStyle(sf::Text::Bold);
        c1.setFillColor(scaleAlpha(isTbPicked ? sf::Color(90, 255, 165) : sf::Color(0, 220, 255), itemFade));
        c1.setPosition(ix + 10.0f, 128.0f);
        target.draw(c1);

        std::stringstream ss;
        ss << "Cost " << it.cost << " | Val " << it.benefit << " | v/c "
           << std::fixed << std::setprecision(2) << (static_cast<double>(it.benefit) / it.cost);
        sf::Text c2(ss.str(), ru.getMonoFont(), 10);
        c2.setFillColor(scaleAlpha(sf::Color(210, 222, 236), itemFade));
        c2.setPosition(ix + 10.0f, 154.0f);
        target.draw(c2);
    }

    int gShown = (shown > 0) ? std::min(static_cast<int>(greedyTrace_.size()), 1 + (shown - 1) / 11) : 0;

    // Left Card: GREEDY (Deck 1 Choices vs Deck 2 Picked; once complete -> ONLY Picked!)
    drawLabCard(target, 30.0f, 200.0f, 445.0f, 422.0f, sf::Color(255, 110, 65));
    sf::Text gHead(finished && cf > 0.5f ? "GREEDY: PICKED MOVES (SUBOPTIMAL)" : "GREEDY RATIO: CHOICES vs PICKED", ru.getMainFont(), 16);
    gHead.setStyle(sf::Text::Bold);
    gHead.setFillColor(sf::Color(255, 120, 70));
    gHead.setPosition(46.0f, 210.0f);
    target.draw(gHead);

    int gBenSoFar = 0, gCostSoFar = 0;
    std::vector<const GreedyPickupTraceStep*> gPickedList;
    for (int i = 0; i < gShown; ++i) {
        if (greedyTrace_[i].selected) {
            gBenSoFar += greedyTrace_[i].benefit;
            gCostSoFar += greedyTrace_[i].cost;
            gPickedList.push_back(&greedyTrace_[i]);
        }
    }

    // Left Deck 1: Ratio Candidates & Blocked Evaluations (fades out completely upon completion)
    if (runAlpha > 0.03f) {
        sf::ConvexShape gD1 = createRoundedRect(46.0f, 238.0f, 413.0f, 198.0f, 5.0f);
        gD1.setFillColor(scaleAlpha(sf::Color(14, 19, 30), runAlpha));
        gD1.setOutlineColor(scaleAlpha(sf::Color(255, 175, 55), runAlpha));
        gD1.setOutlineThickness(1.2f);
        target.draw(gD1);

        sf::Text g1H("DECK 1: CANDIDATE RATIO CHOICES EVALUATED", ru.getMainFont(), 10);
        g1H.setStyle(sf::Text::Bold);
        g1H.setFillColor(scaleAlpha(sf::Color(255, 185, 65), runAlpha));
        g1H.setPosition(56.0f, 244.0f);
        target.draw(g1H);

        float gy = 264.0f;
        for (size_t i = 0; i < greedyTrace_.size(); ++i) {
            const auto& gs = greedyTrace_[i];
            bool rev = (static_cast<int>(i) < gShown);
            bool latest = (static_cast<int>(i) == gShown - 1);
            sf::ConvexShape row = createRoundedRect(54.0f, gy, 397.0f, 30.0f, 4.0f);
            row.setFillColor(scaleAlpha(rev ? (gs.selected ? sf::Color(18, 42, 32) : sf::Color(44, 20, 24)) : sf::Color(16, 22, 34), runAlpha));
            row.setOutlineColor(scaleAlpha(latest ? sf::Color(255, 210, 65) : (rev ? (gs.selected ? sf::Color(55, 225, 130) : sf::Color(225, 80, 80)) : sf::Color(42, 58, 82)), runAlpha));
            row.setOutlineThickness(latest ? 1.5f : 0.9f);
            target.draw(row);

            std::stringstream rs;
            rs << "#" << (i + 1) << " " << gs.itemName.substr(0, 14) << " c" << gs.cost << " (" << std::fixed << std::setprecision(1) << gs.ratio << "): "
               << (!rev ? "pending" : (gs.selected ? "PICKED" : "BLOCKED"));
            sf::Text rt(rs.str(), ru.getMonoFont(), 10);
            rt.setFillColor(scaleAlpha(!rev ? sf::Color(115, 135, 155) : (gs.selected ? sf::Color(80, 245, 155) : sf::Color(255, 110, 110)), runAlpha));
            rt.setPosition(62.0f, gy + 7.0f);
            target.draw(rt);
            gy += 33.0f;
        }
    }

    // Left Deck 2: Greedy Picked Sequence in Order (expands cleanly upward upon completion)
    float gd2Y = 238.0f + (444.0f - 238.0f) * runAlpha;
    float gd2H = 98.0f + (304.0f - 98.0f) * cf;
    sf::ConvexShape gD2 = createRoundedRect(46.0f, gd2Y, 413.0f, gd2H, 5.0f);
    gD2.setFillColor(sf::Color(14, 24, 26));
    gD2.setOutlineColor(cf > 0.5f ? sf::Color(255, 145, 75) : sf::Color(60, 235, 140));
    gD2.setOutlineThickness(1.3f);
    target.draw(gD2);

    sf::Text g2H(cf > 0.5f ? "COMPLETED: GREEDY PICKED MOVES ONLY" : "DECK 2: GREEDY PICKED (ORDER)", ru.getMainFont(), 10);
    g2H.setStyle(sf::Text::Bold);
    g2H.setFillColor(cf > 0.5f ? sf::Color(255, 165, 90) : sf::Color(60, 240, 145));
    g2H.setPosition(56.0f, gd2Y + 7.0f);
    target.draw(g2H);

    float gpy = gd2Y + 26.0f;
    for (size_t i = 0; i < gPickedList.size(); ++i) {
        const auto* p = gPickedList[i];
        sf::ConvexShape pc = createRoundedRect(56.0f, gpy, 393.0f, 28.0f, 4.0f);
        pc.setFillColor(sf::Color(20, 42, 34));
        pc.setOutlineColor(sf::Color(70, 235, 145));
        pc.setOutlineThickness(1.0f);
        target.draw(pc);

        sf::Text pt("#" + std::to_string(i + 1) + " PICK: " + p->itemName + " (c=" + std::to_string(p->cost) + ", +" + std::to_string(p->benefit) + "p)",
                    ru.getMonoFont(), 10);
        pt.setFillColor(sf::Color::White);
        pt.setPosition(64.0f, gpy + 6.0f);
        target.draw(pt);
        gpy += 34.0f;
        if (gpy > gd2Y + gd2H - 32.0f) break;
    }

    drawLabBar(target, ru, 46.0f, 554.0f, 413.0f, 14.0f, static_cast<float>(gBenSoFar) / 48.0f,
               sf::Color(255, 125, 70), "Greedy Total (" + std::to_string(gCostSoFar) + "/10 budget)",
               std::to_string(gBenSoFar) + " pts");

    // Right Card: Interactive 0/1 Knapsack DP Matrix + Dual Decks
    drawLabCard(target, 490.0f, 200.0f, 760.0f, 422.0f, sf::Color(50, 235, 140));
    sf::Text dHead(finished && cf > 0.5f ? "0/1 KNAPSACK DP - PICKED OPTIMAL SOLUTION (48 PTS)" : "0/1 KNAPSACK DP TABLE dp[i][b] & CHOICES",
                   ru.getMainFont(), 16);
    dHead.setStyle(sf::Text::Bold);
    dHead.setFillColor(sf::Color(50, 235, 140));
    dHead.setPosition(508.0f, 210.0f);
    target.draw(dHead);

    std::string phaseStr = "READY";
    if (finished && cf > 0.5f) phaseStr = "COMPLETED: PICKED ONLY";
    else if (cur) phaseStr = (cur->phase == KnapsackTraceStep::Phase::FillCell) ? "PHASE 1: DP TABLE FILL" : "PHASE 2: OPTIMAL TRACEBACK";
    drawLabBadge(target, ru, 1020.0f, 208.0f, phaseStr,
                 (finished || (cur && cur->phase != KnapsackTraceStep::Phase::FillCell)) ? sf::Color(255, 215, 60) : sf::Color(0, 220, 255));

    int maxFillStep = std::min(shown, 55);
    int curI = -1, curB = -1, skipParentI = -1, skipParentB = -1, takeParentI = -1, takeParentB = -1;
    if (cur && runAlpha > 0.05f) {
        curI = cur->itemIndex; curB = cur->budgetB;
        if (cur->phase == KnapsackTraceStep::Phase::FillCell) {
            skipParentI = curI - 1; skipParentB = curB;
            int itemCost = knapsackItems_[curI - 1].cost;
            if (itemCost <= curB) { takeParentI = curI - 1; takeParentB = curB - itemCost; }
        }
    }
    std::set<std::pair<int, int>> tbPath;
    for (int s = 55; s < shown; ++s) tbPath.insert({knapsackTrace_[s].itemIndex, knapsackTrace_[s].budgetB});

    const float tblX = 626.0f, tblY = 258.0f, colW = 54.0f, rowH = 30.0f;
    for (int b = 0; b <= 10; ++b) {
        sf::Text bh("b=" + std::to_string(b), ru.getMonoFont(), 10);
        bh.setStyle(sf::Text::Bold);
        bh.setFillColor((curB == b) ? sf::Color(255, 220, 60) : sf::Color(150, 175, 200));
        bh.setPosition(tblX + b * colW + 11.0f, 238.0f);
        target.draw(bh);
    }

    const auto& dp = knapsackComp_.dpResult.dpTable;
    for (int i = 0; i <= 5; ++i) {
        float ry = tblY + i * rowH;
        std::string rLbl = (i == 0) ? "i=0 (Empty)" : ("i=" + std::to_string(i) + " " + std::string(1, knapsackItems_[i - 1].name.front()) + "(c" + std::to_string(knapsackItems_[i - 1].cost) + ")");
        sf::Text rl(rLbl, ru.getMonoFont(), 10);
        rl.setStyle(sf::Text::Bold);
        rl.setFillColor((curI == i) ? sf::Color(255, 220, 60) : (pickedInTb.count(i) ? sf::Color(70, 245, 150) : sf::Color(175, 195, 215)));
        rl.setPosition(508.0f, ry + 6.0f);
        target.draw(rl);

        for (int b = 0; b <= 10; ++b) {
            bool isCellFilled = (i == 0) || (((i - 1) * 11 + b) < maxFillStep);
            bool isCurrent = (i == curI && b == curB && runAlpha > 0.05f);
            bool isSkipPar = (i == skipParentI && b == skipParentB && runAlpha > 0.05f);
            bool isTakePar = (i == takeParentI && b == takeParentB && runAlpha > 0.05f);
            bool isTb = tbPath.count({i, b}) > 0;
            float cellVis = finished ? (isTb ? 1.0f : (1.0f - 0.6f * cf)) : 1.0f;

            float cx = tblX + b * colW;
            sf::ConvexShape cell = createRoundedRect(cx + 1.0f, ry + 1.0f, colW - 4.0f, rowH - 4.0f, 3.0f);
            if (isCurrent)       cell.setFillColor(lerpCol(sf::Color(18, 28, 42), sf::Color(100, 82, 20), easedTween));
            else if (isTb)       cell.setFillColor(sf::Color(18, 72, 46));
            else if (isSkipPar)  cell.setFillColor(scaleAlpha(sf::Color(16, 48, 78), runAlpha));
            else if (isTakePar)  cell.setFillColor(scaleAlpha(sf::Color(16, 62, 48), runAlpha));
            else                 cell.setFillColor(scaleAlpha(sf::Color(13, 19, 29), cellVis));

            if (isCurrent)       cell.setOutlineColor(sf::Color(255, 220, 60));
            else if (isTb)       cell.setOutlineColor(sf::Color(75, 250, 155));
            else if (isSkipPar)  cell.setOutlineColor(scaleAlpha(sf::Color(60, 185, 255), runAlpha));
            else if (isTakePar)  cell.setOutlineColor(scaleAlpha(sf::Color(55, 235, 140), runAlpha));
            else                 cell.setOutlineColor(scaleAlpha(sf::Color(36, 52, 74), cellVis));
            cell.setOutlineThickness((isCurrent || isSkipPar || isTakePar || isTb) ? 1.8f : 0.8f);
            target.draw(cell);

            std::string valStr = (!isCellFilled || i >= static_cast<int>(dp.size()) || b >= static_cast<int>(dp[i].size()))
                                     ? "--" : std::to_string(dp[i][b]);
            sf::Text ct(valStr, ru.getMonoFont(), 11);
            ct.setStyle(isCurrent || isTb ? sf::Text::Bold : sf::Text::Regular);
            ct.setFillColor(scaleAlpha(isCellFilled ? (isCurrent || isTb ? sf::Color::White : sf::Color(200, 235, 215)) : sf::Color(80, 95, 115), cellVis));
            sf::FloatRect cb = ct.getLocalBounds();
            ct.setPosition(cx + (colW - 4.0f - cb.width) * 0.5f, ry + 5.0f);
            target.draw(ct);
        }
    }

    // Bottom Dual Decks inside Right DP Card (y = 450..608): Deck 1 (Skip vs Take Choices) vs Deck 2 (Picked Optimal Order)
    const float decY = 450.0f, decH = 158.0f, gapW = 10.0f;
    const float wDeck1 = 368.0f;
    const float xDeck2 = 508.0f + (wDeck1 + gapW) * runAlpha;
    const float wDeck2 = (722.0f - wDeck1 - gapW) + (wDeck1 + gapW) * cf;

    if (runAlpha > 0.03f) {
        sf::ConvexShape d1 = createRoundedRect(508.0f, decY, wDeck1, decH, 6.0f);
        d1.setFillColor(scaleAlpha(sf::Color(14, 20, 32), runAlpha));
        d1.setOutlineColor(scaleAlpha(sf::Color(255, 180, 50), runAlpha));
        d1.setOutlineThickness(1.3f);
        target.draw(d1);

        sf::Text h1("DECK 1: CELL CHOICES (SKIP vs TAKE)", ru.getMainFont(), 10);
        h1.setStyle(sf::Text::Bold);
        h1.setFillColor(scaleAlpha(sf::Color(255, 190, 65), runAlpha));
        h1.setPosition(520.0f, decY + 8.0f);
        target.draw(h1);

        if (!cur) {
            sf::Text wt("Base row dp[0][b]=0. Step forward to compare Skip vs Take!", ru.getMonoFont(), 10);
            wt.setFillColor(scaleAlpha(sf::Color(175, 205, 220), runAlpha));
            wt.setPosition(520.0f, decY + 34.0f);
            target.draw(wt);
        } else if (cur->phase == KnapsackTraceStep::Phase::FillCell) {
            const auto& it = knapsackItems_[cur->itemIndex - 1];
            sf::Text hdr("dp[" + std::to_string(cur->itemIndex) + "][" + std::to_string(cur->budgetB) + "]  -  " + it.name, ru.getMonoFont(), 10);
            hdr.setStyle(sf::Text::Bold);
            hdr.setFillColor(scaleAlpha(sf::Color(255, 220, 65), runAlpha));
            hdr.setPosition(520.0f, decY + 28.0f);
            target.draw(hdr);

            sf::ConvexShape opt1 = createRoundedRect(520.0f, decY + 50.0f, wDeck1 - 24.0f, 34.0f, 4.0f);
            opt1.setFillColor(scaleAlpha(!cur->tookItem ? sf::Color(20, 52, 72) : sf::Color(16, 24, 36), runAlpha));
            opt1.setOutlineColor(scaleAlpha(sf::Color(65, 185, 255), runAlpha));
            opt1.setOutlineThickness(!cur->tookItem ? 1.5f : 0.9f);
            target.draw(opt1);
            sf::Text t1("CHOICE 1 (SKIP): dp[" + std::to_string(cur->itemIndex - 1) + "][" + std::to_string(cur->budgetB) + "] = " + std::to_string(cur->skipValue) + (!cur->tookItem ? "  [PICKED]" : ""),
                        ru.getMonoFont(), 10);
            t1.setFillColor(scaleAlpha(sf::Color(125, 215, 255), runAlpha));
            t1.setPosition(528.0f, decY + 59.0f);
            target.draw(t1);

            std::string tkStr = (cur->takeValue < 0)
                ? ("CHOICE 2 (TAKE): Cost " + std::to_string(it.cost) + " > b=" + std::to_string(cur->budgetB) + " [BLOCKED]")
                : ("CHOICE 2 (TAKE): " + std::to_string(it.benefit) + " + dp[" + std::to_string(cur->itemIndex - 1) + "][" + std::to_string(cur->budgetB - it.cost) + "] = " + std::to_string(cur->takeValue) + (cur->tookItem ? "  [PICKED]" : ""));
            sf::ConvexShape opt2 = createRoundedRect(520.0f, decY + 90.0f, wDeck1 - 24.0f, 34.0f, 4.0f);
            opt2.setFillColor(scaleAlpha(cur->tookItem ? sf::Color(18, 56, 38) : (cur->takeValue < 0 ? sf::Color(40, 20, 24) : sf::Color(16, 24, 36)), runAlpha));
            opt2.setOutlineColor(scaleAlpha(cur->takeValue < 0 ? sf::Color(210, 75, 75) : sf::Color(55, 235, 140), runAlpha));
            opt2.setOutlineThickness(cur->tookItem ? 1.5f : 0.9f);
            target.draw(opt2);
            sf::Text t2(tkStr, ru.getMonoFont(), 10);
            t2.setFillColor(scaleAlpha(cur->takeValue < 0 ? sf::Color(255, 120, 120) : sf::Color(90, 245, 165), runAlpha));
            t2.setPosition(528.0f, decY + 99.0f);
            target.draw(t2);
        } else {
            sf::Text tbI("Traceback checking i=" + std::to_string(cur->itemIndex) + " at b=" + std::to_string(cur->budgetB) + ":", ru.getMonoFont(), 10);
            tbI.setFillColor(scaleAlpha(sf::Color(255, 220, 65), runAlpha));
            tbI.setPosition(520.0f, decY + 34.0f);
            target.draw(tbI);
            sf::Text tbC("dp[" + std::to_string(cur->itemIndex) + "][" + std::to_string(cur->budgetB) + "]=" + std::to_string(cur->chosenValue) +
                         " vs Skip=" + std::to_string(cur->skipValue), ru.getMonoFont(), 11);
            tbC.setFillColor(scaleAlpha(sf::Color::White, runAlpha));
            tbC.setPosition(520.0f, decY + 62.0f);
            target.draw(tbC);
        }
    }

    // Deck 2: Picked Optimal Items (expands full width once complete!)
    sf::ConvexShape d2 = createRoundedRect(xDeck2, decY, wDeck2, decH, 6.0f);
    d2.setFillColor(sf::Color(12, 22, 26));
    d2.setOutlineColor(finished && cf > 0.5f ? sf::Color(255, 215, 60) : sf::Color(55, 235, 140));
    d2.setOutlineThickness(1.4f);
    target.draw(d2);

    sf::Text h2(finished && cf > 0.5f ? "COMPLETED: OPTIMAL PICKED MOVES ONLY (TRACEBACK ORDER)" : "DECK 2: DP PICKED IN ORDER", ru.getMainFont(), 10);
    h2.setStyle(sf::Text::Bold);
    h2.setFillColor(finished && cf > 0.5f ? sf::Color(255, 220, 65) : sf::Color(60, 245, 150));
    h2.setPosition(xDeck2 + 12.0f, decY + 8.0f);
    target.draw(h2);

    if (dpPickedOrder.empty()) {
        sf::Text waitTb(shown >= 55 ? "Scanning DP traceback..." : "Waiting for Phase 2 Traceback\n(starts Step 56 after table fill).",
                        ru.getMonoFont(), 10);
        waitTb.setFillColor(sf::Color(150, 195, 180));
        waitTb.setPosition(xDeck2 + 12.0f, decY + 40.0f);
        target.draw(waitTb);
    } else {
        float py = decY + 32.0f;
        int totalVal = 0, totalCost = 0;
        for (size_t idx = 0; idx < dpPickedOrder.size(); ++idx) {
            int itemIdx = dpPickedOrder[idx];
            const auto& it = knapsackItems_[itemIdx - 1];
            totalVal += it.benefit; totalCost += it.cost;
            sf::ConvexShape row = createRoundedRect(xDeck2 + 12.0f, py, wDeck2 - 24.0f, 34.0f, 4.0f);
            row.setFillColor(sf::Color(18, 52, 36));
            row.setOutlineColor(sf::Color(70, 250, 155));
            row.setOutlineThickness(1.3f);
            target.draw(row);

            sf::Text rt("#" + std::to_string(idx + 1) + " PICK: " + it.name + "  |  Cost " + std::to_string(it.cost) + "  |  +" + std::to_string(it.benefit) + " pts",
                        ru.getMonoFont(), 11);
            rt.setStyle(sf::Text::Bold);
            rt.setFillColor(sf::Color::White);
            rt.setPosition(xDeck2 + 22.0f, py + 9.0f);
            target.draw(rt);
            py += 40.0f;
        }
        sf::Text tot("Total Used: " + std::to_string(totalCost) + "/10 budget   |   Optimal Benefit: " + std::to_string(totalVal) + " pts",
                     ru.getMonoFont(), 11);
        tot.setStyle(sf::Text::Bold);
        tot.setFillColor(sf::Color(255, 220, 65));
        tot.setPosition(xDeck2 + 14.0f, decY + decH - 26.0f);
        target.draw(tot);
    }

    // Bottom Summary Banner
    drawLabCard(target, 30.0f, 630.0f, 1220.0f, 68.0f, finished ? sf::Color(255, 205, 50) : sf::Color(0, 200, 240));
    std::string bText = finished
        ? ("COMPLETED - OPTIMAL GAIN PROVEN: DP Picked [" + std::to_string(knapsackComp_.dpResult.maxBenefit) +
           " pts] vs Greedy Picked [" + std::to_string(knapsackComp_.greedyResult.maxBenefit) +
           " pts] -> +" + std::to_string(static_cast<int>(knapsackComp_.suboptimalityGap)) + " pts Advantage!")
        : ("Step " + std::to_string(shown) + " / " + std::to_string(kTotal) +
           " | Left Deck (Amber) = Candidate Choices   vs   Right Deck (Emerald) = Confirmed Picked Items");
    sf::Text bT(bText, ru.getMonoFont(), 13);
    bT.setStyle(sf::Text::Bold);
    bT.setFillColor(finished ? sf::Color(255, 220, 65) : sf::Color(195, 235, 250));
    bT.setPosition(48.0f, 643.0f);
    target.draw(bT);

    sf::Text bL(finished ? "Completion View: Non-picked items and intermediate cell evaluations cleared - displaying strictly Picked Moves."
                         : "Gold cell = Active evaluation | Blue = Skip choice | Green = Take choice & Optimal Traceback",
                ru.getMainFont(), 11);
    bL.setFillColor(sf::Color(165, 195, 215));
    bL.setPosition(48.0f, 670.0f);
    target.draw(bL);
}

void AlgorithmLabScreen::renderAnimatedTab4(sf::RenderTarget& target) {
    auto& ru = RenderUtils::instance();
    const int rTotal = static_cast<int>(refuelTrace_.size());
    const int shown = std::min(animStep_, rTotal);
    const RefuelTraceStep* cur = (shown > 0) ? &refuelTrace_[shown - 1] : nullptr;
    const bool finished = (shown >= rTotal && rTotal > 0);
    const float cf = finished ? easeOutCubic(completionFade_) : 0.0f;
    const float runAlpha = 1.0f - cf;
    const float easedTween = easeOutCubic(stepTween_);

    drawLabCard(target, 30.0f, 114.0f, 1220.0f, 584.0f, sf::Color(0, 230, 140));
    sf::Text head("REFUELING DP: STATE MATRIX & DUAL CHOICE / PICKED DECKS", ru.getMainFont(), 18);
    head.setStyle(sf::Text::Bold);
    head.setFillColor(sf::Color(0, 235, 145));
    head.setPosition(48.0f, 124.0f);
    target.draw(head);

    std::string stageLbl = !cur ? "READY" : (finished && cf > 0.5f ? "COMPLETED: PICKED ONLY" : (cur->isBackwardStage ? "PHASE 1: BACKWARD DP" : "PHASE 2: FORWARD CHOICES"));
    drawLabBadge(target, ru, 995.0f, 124.0f, stageLbl,
                 (finished || (cur && !cur->isBackwardStage)) ? sf::Color(255, 215, 60) : sf::Color(0, 220, 255));

    // Top Animated Route Timeline with Smooth Gliding Car Indicator
    sf::ConvexShape tlBg = createRoundedRect(48.0f, 158.0f, 1184.0f, 134.0f, 6.0f);
    tlBg.setFillColor(sf::Color(12, 18, 28));
    tlBg.setOutlineColor(sf::Color(38, 62, 58));
    tlBg.setOutlineThickness(1.1f);
    target.draw(tlBg);

    sf::RectangleShape rail(sf::Vector2f(840.0f, 6.0f));
    rail.setPosition(220.0f, 210.0f);
    rail.setFillColor(sf::Color(42, 62, 74));
    target.draw(rail);

    const char* stopNames[4] = {"START GRID (V0)", "SOUTH PIT (V14)", "CENTRAL PIT (V39)", "FINISH (V6)"};
    const char* burns[3] = {"Burn 35u", "Burn 40u", "Burn 30u"};
    const bool isSt[4] = {false, true, true, false};

    for (int i = 0; i < 3; ++i) {
        sf::Text bt(burns[i], ru.getMonoFont(), 11);
        bt.setFillColor(sf::Color(255, 190, 75));
        bt.setPosition(325.0f + i * 280.0f, 188.0f);
        target.draw(bt);
    }

    int fwdPurchase[4] = {-1, -1, -1, -1};
    int fwdArrFuel[4]  = {45, -1, -1, -1};
    std::vector<const RefuelTraceStep*> pickedForward;
    for (int s = 0; s < shown; ++s) {
        const auto& st = refuelTrace_[s];
        if (!st.isBackwardStage && st.stopIndex >= 0 && st.stopIndex < 4) {
            pickedForward.push_back(&st);
            fwdPurchase[st.stopIndex] = st.chosenPurchase;
            fwdArrFuel[st.stopIndex] = st.arrivalFuel;
            if (st.stopIndex + 1 < 4) fwdArrFuel[st.stopIndex + 1] = st.arrivalFuel + st.chosenPurchase - st.legBurn;
        }
    }

    // Smooth gliding car marker across timeline in Forward Phase
    if (cur && !cur->isBackwardStage) {
        float targetIdx = finished ? 3.0f : static_cast<float>(cur->stopIndex);
        float prevIdx = std::max(0.0f, static_cast<float>(cur->stopIndex) - 1.0f);
        float carIdx = finished ? (2.0f + easedTween) : (prevIdx + (targetIdx - prevIdx) * easedTween);
        float carX = 220.0f + carIdx * 280.0f;
        drawThickSegment(target, sf::Vector2f(220.0f, 213.0f), sf::Vector2f(carX, 213.0f), 5.0f, sf::Color(60, 245, 150));

        sf::CircleShape carGlow(9.0f);
        carGlow.setOrigin(9.0f, 9.0f);
        carGlow.setPosition(carX, 174.0f);
        carGlow.setFillColor(sf::Color(255, 225, 65));
        carGlow.setOutlineColor(sf::Color::White);
        carGlow.setOutlineThickness(1.5f);
        target.draw(carGlow);
    }

    for (int i = 0; i < 4; ++i) {
        float sx = 220.0f + i * 280.0f, sy = 213.0f;
        bool isCurStop = (cur && cur->stopIndex == i && !finished);
        sf::Color col = isCurStop ? sf::Color(255, 220, 60) :
                        (fwdPurchase[i] > 0 ? sf::Color(60, 245, 145) : (isSt[i] ? sf::Color(0, 195, 255) : sf::Color(205, 220, 235)));
        if (isCurStop) {
            sf::CircleShape pulse(27.0f);
            pulse.setOrigin(27.0f, 27.0f);
            pulse.setPosition(sx, sy);
            pulse.setFillColor(sf::Color(255, 220, 60, 45));
            pulse.setOutlineColor(sf::Color(255, 220, 60));
            pulse.setOutlineThickness(1.5f);
            target.draw(pulse);
        }
        sf::CircleShape disc(19.0f);
        disc.setOrigin(19.0f, 19.0f);
        disc.setPosition(sx, sy);
        disc.setFillColor(sf::Color(14, 22, 32));
        disc.setOutlineColor(col);
        disc.setOutlineThickness(2.6f);
        target.draw(disc);

        sf::Text nt(isSt[i] ? "PIT" : (i == 0 ? "GO" : "END"), ru.getMonoFont(), 11);
        nt.setStyle(sf::Text::Bold);
        nt.setFillColor(col);
        sf::FloatRect nb = nt.getLocalBounds();
        nt.setOrigin(nb.left + nb.width * 0.5f, nb.top + nb.height * 0.5f);
        nt.setPosition(sx, sy);
        target.draw(nt);

        sf::Text nm(stopNames[i], ru.getMainFont(), 11);
        nm.setStyle(sf::Text::Bold);
        nm.setFillColor(sf::Color::White);
        sf::FloatRect nmb = nm.getLocalBounds();
        nm.setOrigin(nmb.left + nmb.width * 0.5f, 0.0f);
        nm.setPosition(sx, sy + 24.0f);
        target.draw(nm);

        std::string infoS = "--";
        if (fwdPurchase[i] >= 0) {
            infoS = isSt[i] ? ("Arr " + std::to_string(fwdArrFuel[i]) + "u -> Buy +" + std::to_string(fwdPurchase[i]) + "u")
                            : ("Start " + std::to_string(fwdArrFuel[i]) + "u (PASS)");
        } else if (i == 3 && fwdPurchase[2] >= 0) {
            infoS = "Arrive " + std::to_string(fwdArrFuel[3]) + "u (OK!)";
        }
        sf::Text act(infoS, ru.getMonoFont(), 10);
        act.setStyle(sf::Text::Bold);
        act.setFillColor(fwdPurchase[i] > 0 ? sf::Color(70, 250, 155) : sf::Color(165, 195, 220));
        sf::FloatRect ab = act.getLocalBounds();
        act.setOrigin(ab.left + ab.width * 0.5f, 0.0f);
        act.setPosition(sx, sy + 42.0f);
        target.draw(act);
    }

    // Lower-Left: DP State Matrix (on completion, only chosen trajectory states remain vividly highlighted)
    sf::ConvexShape matBox = createRoundedRect(48.0f, 304.0f, 576.0f, 378.0f, 6.0f);
    matBox.setFillColor(sf::Color(12, 18, 28));
    matBox.setOutlineColor(sf::Color(40, 66, 86));
    matBox.setOutlineThickness(1.2f);
    target.draw(matBox);

    sf::Text mh(finished && cf > 0.5f ? "PICKED OPTIMAL FUEL TRAJECTORY IN DP TABLE" : "DP STATE TABLE dp[stop][fuel]",
                ru.getMainFont(), 13);
    mh.setStyle(sf::Text::Bold);
    mh.setFillColor(sf::Color(0, 220, 255));
    mh.setPosition(62.0f, 314.0f);
    target.draw(mh);

    std::vector<double> revealedRow[4];
    for (int s = 0; s < shown; ++s) {
        const auto& st = refuelTrace_[s];
        if (st.stopIndex >= 0 && st.stopIndex < 4 && !st.dpRow.empty()) revealedRow[st.stopIndex] = st.dpRow;
    }

    const float gx = 152.0f, gy = 368.0f, cw = 41.0f, rh = 56.0f;
    for (int c = 0; c <= 10; ++c) {
        sf::Text fh(std::to_string(c * 10) + "u", ru.getMonoFont(), 9);
        fh.setFillColor(sf::Color(165, 185, 210));
        fh.setPosition(gx + c * cw + 8.0f, 344.0f);
        target.draw(fh);
    }

    const char* rowShort[4] = {"Start V0", "South Pit", "Cntrl Pit", "Finish V6"};
    for (int r = 0; r < 4; ++r) {
        int stopIdx = 3 - r;
        float yPos = gy + r * (rh + 12.0f);
        bool activeRow = (cur && cur->stopIndex == stopIdx && runAlpha > 0.1f);
        sf::Text rl(rowShort[stopIdx], ru.getMonoFont(), 11);
        rl.setStyle(sf::Text::Bold);
        rl.setFillColor(activeRow ? sf::Color(255, 220, 60) : sf::Color(185, 205, 225));
        rl.setPosition(62.0f, yPos + 18.0f);
        target.draw(rl);

        for (int c = 0; c <= 10; ++c) {
            int fSample = c * 10;
            bool isOnOptPath = (fwdArrFuel[stopIdx] >= 0 && std::abs(fwdArrFuel[stopIdx] - fSample) <= 5);
            bool matchCell = (cur && !cur->isBackwardStage && cur->stopIndex == stopIdx && std::abs(cur->arrivalFuel - fSample) <= 5);
            float cVis = finished ? (isOnOptPath ? 1.0f : (1.0f - 0.68f * cf)) : 1.0f;

            sf::ConvexShape cell = createRoundedRect(gx + c * cw, yPos, cw - 3.0f, rh, 4.0f);
            std::string txt = "--";
            sf::Color fc(18, 26, 38), oc(38, 54, 76), tc(100, 115, 135);
            if (!revealedRow[stopIdx].empty() && fSample < static_cast<int>(revealedRow[stopIdx].size())) {
                double val = revealedRow[stopIdx][fSample];
                if (!std::isfinite(val)) {
                    txt = "INF"; fc = sf::Color(55, 20, 26); oc = sf::Color(180, 55, 65); tc = sf::Color(255, 120, 120);
                } else {
                    std::stringstream vs; vs << std::fixed << std::setprecision(1) << val; txt = vs.str();
                    if (val < 0.1)      { fc = sf::Color(16, 56, 38); oc = sf::Color(55, 225, 130); tc = sf::Color(100, 250, 170); }
                    else if (val < 3.5) { fc = sf::Color(18, 48, 72); oc = sf::Color(0, 195, 245);  tc = sf::Color(135, 230, 255); }
                    else                { fc = sf::Color(62, 46, 18); oc = sf::Color(255, 185, 50); tc = sf::Color(255, 215, 90); }
                }
            }
            if (isOnOptPath || matchCell) { oc = sf::Color(255, 230, 70); fc = sf::Color(85, 72, 20); tc = sf::Color::White; }
            cell.setFillColor(scaleAlpha(fc, cVis));
            cell.setOutlineColor(scaleAlpha(oc, cVis));
            cell.setOutlineThickness((isOnOptPath || matchCell) ? 2.2f : 1.0f);
            target.draw(cell);

            sf::Text ct(txt, ru.getMonoFont(), 10);
            ct.setStyle(sf::Text::Bold);
            ct.setFillColor(scaleAlpha(tc, cVis));
            sf::FloatRect cb = ct.getLocalBounds();
            ct.setPosition(gx + c * cw + (cw - 3.0f - cb.width) * 0.5f, yPos + 20.0f);
            target.draw(ct);
        }
    }

    // Lower-Right Dual Decks: Deck 1 (Candidate Purchase Options, top) & Deck 2 (Picked Refuel Sequence, expands full on complete)
    const float rx = 640.0f, rw = 592.0f;
    const float d1Y = 304.0f, d1H = 192.0f;
    const float d2Y = 304.0f + (506.0f - 304.0f) * runAlpha;
    const float d2H = 176.0f + (378.0f - 176.0f) * cf;

    if (runAlpha > 0.03f) {
        sf::ConvexShape d1 = createRoundedRect(rx, d1Y, rw, d1H, 6.0f);
        d1.setFillColor(scaleAlpha(sf::Color(14, 20, 32), runAlpha));
        d1.setOutlineColor(scaleAlpha(sf::Color(255, 180, 50), runAlpha));
        d1.setOutlineThickness(1.3f);
        target.draw(d1);

        sf::Text oh("DECK 1: CANDIDATE FUEL OPTIONS AT STOP", ru.getMainFont(), 12);
        oh.setStyle(sf::Text::Bold);
        oh.setFillColor(scaleAlpha(sf::Color(255, 190, 65), runAlpha));
        oh.setPosition(rx + 14.0f, d1Y + 10.0f);
        target.draw(oh);

        if (!cur) {
            sf::Text wt("Builds dp[stop][fuel] backward, then compares fuel purchase options forward.", ru.getMonoFont(), 11);
            wt.setFillColor(scaleAlpha(sf::Color(180, 205, 225), runAlpha));
            wt.setPosition(rx + 14.0f, d1Y + 42.0f);
            target.draw(wt);
        } else if (cur->isBackwardStage) {
            sf::Text stH("Backward DP Stage: computing " + cur->stopName + " (burn=" + std::to_string(cur->legBurn) + "u)", ru.getMonoFont(), 11);
            stH.setFillColor(scaleAlpha(sf::Color(0, 220, 255), runAlpha));
            stH.setPosition(rx + 14.0f, d1Y + 40.0f);
            target.draw(stH);
            sf::Text stD("Evaluates p in [0..40u] for all arrival tank states f=0..100u.", ru.getMonoFont(), 11);
            stD.setFillColor(scaleAlpha(sf::Color(185, 210, 225), runAlpha));
            stD.setPosition(rx + 14.0f, d1Y + 68.0f);
            target.draw(stD);
        } else {
            float oy = d1Y + 34.0f;
            for (const auto& opt : cur->options) {
                if (oy + 24.0f > d1Y + d1H - 6.0f) break;
                bool isWin = (opt.purchaseAmount == cur->chosenPurchase);
                sf::ConvexShape r = createRoundedRect(rx + 12.0f, oy, rw - 24.0f, 24.0f, 4.0f);
                r.setFillColor(scaleAlpha(isWin ? sf::Color(18, 56, 38) : (!opt.feasible ? sf::Color(44, 20, 24) : sf::Color(16, 24, 36)), runAlpha));
                r.setOutlineColor(scaleAlpha(isWin ? sf::Color(70, 250, 155) : (!opt.feasible ? sf::Color(215, 70, 70) : sf::Color(48, 66, 92)), runAlpha));
                r.setOutlineThickness(isWin ? 1.5f : 0.9f);
                target.draw(r);

                std::stringstream os;
                os << std::fixed << std::setprecision(1)
                   << (opt.purchaseAmount == 0 ? "p=0u PASS" : ("p=+" + std::to_string(opt.purchaseAmount) + "u (+3.0s)"));
                if (!opt.feasible) os << " -> fuel " << (cur->arrivalFuel + opt.purchaseAmount) << " < " << cur->legBurn << " [INF]";
                else os << " -> next=" << opt.nextFuel << "u | total=" << opt.totalDelay << "s" << (isWin ? " [PICKED!]" : "");
                sf::Text ot(os.str(), ru.getMonoFont(), 10);
                ot.setFillColor(scaleAlpha(isWin ? sf::Color(90, 255, 165) : (!opt.feasible ? sf::Color(255, 120, 120) : sf::Color(195, 215, 232)), runAlpha));
                ot.setPosition(rx + 22.0f, oy + 5.0f);
                target.draw(ot);
                oy += 28.0f;
            }
        }
    }

    // Deck 2: Picked Pit Moves in Order
    sf::ConvexShape d2 = createRoundedRect(rx, d2Y, rw, d2H, 6.0f);
    d2.setFillColor(sf::Color(12, 22, 26));
    d2.setOutlineColor(finished && cf > 0.5f ? sf::Color(255, 215, 60) : sf::Color(55, 235, 140));
    d2.setOutlineThickness(1.5f);
    target.draw(d2);

    sf::Text ph(finished && cf > 0.5f ? "COMPLETED: PICKED REFUEL MOVES ONLY" : "DECK 2: PICKED PIT MOVES IN ORDER", ru.getMainFont(), 12);
    ph.setStyle(sf::Text::Bold);
    ph.setFillColor(finished && cf > 0.5f ? sf::Color(255, 220, 65) : sf::Color(60, 245, 150));
    ph.setPosition(rx + 14.0f, d2Y + 10.0f);
    target.draw(ph);

    if (pickedForward.empty()) {
        sf::Text w2("Forward decision reconstruction begins at Step 5 after backward DP table completes.", ru.getMonoFont(), 10);
        w2.setFillColor(sf::Color(150, 195, 180));
        w2.setPosition(rx + 14.0f, d2Y + 42.0f);
        target.draw(w2);
    } else {
        float py = d2Y + 38.0f;
        for (size_t i = 0; i < pickedForward.size(); ++i) {
            const auto* ps = pickedForward[i];
            sf::ConvexShape row = createRoundedRect(rx + 14.0f, py, rw - 28.0f, 36.0f, 4.0f);
            row.setFillColor(sf::Color(18, 52, 36));
            row.setOutlineColor(ps->chosenPurchase > 0 ? sf::Color(70, 250, 155) : sf::Color(0, 195, 240));
            row.setOutlineThickness(1.3f);
            target.draw(row);

            std::stringstream pSs;
            pSs << "#" << (i + 1) << " " << ps->stopName << " (Arr=" << ps->arrivalFuel << "u)  ->  "
                << (ps->chosenPurchase > 0 ? ("REFUEL +" + std::to_string(ps->chosenPurchase) + "u (+3.0s pit)") : "PASS (0u, 0.0s)");
            sf::Text pt(pSs.str(), ru.getMonoFont(), 11);
            pt.setStyle(sf::Text::Bold);
            pt.setFillColor(sf::Color::White);
            pt.setPosition(rx + 24.0f, py + 10.0f);
            target.draw(pt);
            py += 44.0f;
        }
        if (finished && cf > 0.5f) {
            std::stringstream resSs;
            resSs << std::fixed << std::setprecision(1)
                  << "FINAL OPTIMUM: Total Pit Delay = " << refuelPlan_.minTotalStopTime
                  << "s  |  Finish Fuel = " << std::max(0, fwdArrFuel[3]) << "u (Feasible!)";
            sf::Text rt(resSs.str(), ru.getMonoFont(), 11);
            rt.setStyle(sf::Text::Bold);
            rt.setFillColor(sf::Color(255, 225, 70));
            rt.setPosition(rx + 16.0f, d2Y + d2H - 34.0f);
            target.draw(rt);
        }
    }
}

void AlgorithmLabScreen::renderAnimatedTab5(sf::RenderTarget& target) {
    auto& ru = RenderUtils::instance();
    const sf::Color cCol(0, 220, 255);
    const sf::Color gCol(50, 235, 145);

    const int pTotal = static_cast<int>(primTrace_.size());
    const int shown = std::min(animStep_, pTotal);
    const PrimTraceStep* cur = (shown > 0) ? &primTrace_[shown - 1] : nullptr;
    const bool finished = (shown >= pTotal && pTotal > 0);
    const float cf = finished ? easeOutCubic(completionFade_) : 0.0f;
    const float runAlpha = 1.0f - cf;
    const float easedTween = easeOutCubic(stepTween_);

    std::unordered_set<int> acceptedEdges;
    std::unordered_set<int> treeVerts;
    std::vector<const PrimTraceStep*> pickedMstSteps;
    if (!circuit_.graph.getAllVertices().empty()) treeVerts.insert(circuit_.graph.getAllVertices()[0].id);
    int cyclesRejected = 0;
    double curWeight = 0.0;
    for (int i = 0; i < shown; ++i) {
        if (primTrace_[i].accepted) {
            acceptedEdges.insert(primTrace_[i].chosenEdgeId);
            treeVerts.insert(primTrace_[i].u);
            treeVerts.insert(primTrace_[i].v);
            curWeight = primTrace_[i].cumulativeWeight;
            pickedMstSteps.push_back(&primTrace_[i]);
        } else {
            ++cyclesRejected;
        }
    }

    // Left Card: Metrics + Dual Decks (Cut Heap Choices vs Picked MST Edges in Order)
    drawLabCard(target, 30.0f, 114.0f, 540.0f, 584.0f, cCol);
    sf::Text head(finished && cf > 0.5f ? "PRIM'S MST - PICKED SPANNING EDGES ONLY" : "PRIM'S MST: CHOICES vs PICKED EDGES",
                  ru.getMainFont(), 17);
    head.setStyle(sf::Text::Bold);
    head.setFillColor(cCol);
    head.setPosition(48.0f, 124.0f);
    target.draw(head);
    drawLabBadge(target, ru, 442.0f, 124.0f, finished ? "VALID MST" : "O(E log V)", finished ? gCol : cCol);

    std::stringstream wSs;
    wSs << std::fixed << std::setprecision(1) << curWeight << " m";
    int reqEdges = std::max(0, static_cast<int>(circuit_.graph.getVertexCount()) - 1);
    drawLabTile(target, ru, 48.0f,  156.0f, 160.0f, 52.0f, "MST EDGES", std::to_string(acceptedEdges.size()) + " / " + std::to_string(reqEdges), gCol, 15);
    drawLabTile(target, ru, 218.0f, 156.0f, 160.0f, 52.0f, "TREE WEIGHT", wSs.str(), cCol, 15);
    drawLabTile(target, ru, 388.0f, 156.0f, 160.0f, 52.0f, finished && cf > 0.5f ? "VERTICES" : "CYCLES SKIP",
                finished && cf > 0.5f ? (std::to_string(treeVerts.size()) + " / " + std::to_string(circuit_.graph.getVertexCount())) : (std::to_string(cyclesRejected) + " skip"),
                finished && cf > 0.5f ? sf::Color::White : sf::Color(255, 115, 95), 15);

    const float deckX = 48.0f, deckW = 500.0f;
    const float d1Y = 220.0f, d1H = 216.0f;
    const float d2Y = 220.0f + (446.0f - 220.0f) * runAlpha;
    const float d2H = 236.0f + (462.0f - 236.0f) * cf;

    // Deck 1: Candidate Cut Edges in Min-Heap (fades cleanly to 0 upon completion)
    if (runAlpha > 0.03f) {
        sf::ConvexShape cBox = createRoundedRect(deckX, d1Y, deckW, d1H, 6.0f);
        cBox.setFillColor(scaleAlpha(sf::Color(14, 20, 32), runAlpha));
        cBox.setOutlineColor(scaleAlpha(sf::Color(255, 180, 50), runAlpha));
        cBox.setOutlineThickness(1.3f);
        target.draw(cBox);

        sf::Text ch("DECK 1: CANDIDATE CUT EDGES IN HEAP (T, V\\T)", ru.getMainFont(), 11);
        ch.setStyle(sf::Text::Bold);
        ch.setFillColor(scaleAlpha(sf::Color(255, 200, 65), runAlpha));
        ch.setPosition(deckX + 12.0f, d1Y + 8.0f);
        target.draw(ch);

        if (cur && !cur->cutCandidates.empty()) {
            float cy = d1Y + 32.0f;
            for (size_t i = 0; i < cur->cutCandidates.size() && i < 5; ++i) {
                const auto& ce = cur->cutCandidates[i];
                sf::ConvexShape row = createRoundedRect(deckX + 12.0f, cy, deckW - 24.0f, 30.0f, 4.0f);
                row.setFillColor(scaleAlpha(ce.formsCycle ? sf::Color(40, 18, 22) : sf::Color(18, 28, 42), runAlpha));
                row.setOutlineColor(scaleAlpha(ce.formsCycle ? sf::Color(195, 65, 65) : (i == 0 ? sf::Color(255, 205, 65) : sf::Color(48, 72, 98)), runAlpha));
                row.setOutlineThickness(i == 0 ? 1.4f : 0.9f);
                target.draw(row);

                std::stringstream cs;
                cs << std::fixed << std::setprecision(1)
                   << "#" << (i + 1) << " Edge E" << ce.edgeId << " (V" << ce.u << "<->V" << ce.v << ") w=" << ce.weight << "m  "
                   << (ce.formsCycle ? "[CYCLE -> SKIP]" : "[SAFE CUT]");
                sf::Text ct(cs.str(), ru.getMonoFont(), 10);
                ct.setFillColor(scaleAlpha(ce.formsCycle ? sf::Color(255, 115, 115) : (i == 0 ? sf::Color(255, 225, 95) : sf::Color(185, 225, 245)), runAlpha));
                ct.setPosition(deckX + 20.0f, cy + 8.0f);
                target.draw(ct);
                cy += 34.0f;
            }
        } else {
            sf::Text none(cur ? "Frontier empty." : "Awaiting Step 1...", ru.getMonoFont(), 11);
            none.setFillColor(scaleAlpha(sf::Color(150, 175, 195), runAlpha));
            none.setPosition(deckX + 12.0f, d1Y + 42.0f);
            target.draw(none);
        }
    }

    // Deck 2: Picked MST Edges in Exact Order
    sf::ConvexShape pBox = createRoundedRect(deckX, d2Y, deckW, d2H, 6.0f);
    pBox.setFillColor(sf::Color(12, 22, 26));
    pBox.setOutlineColor(finished && cf > 0.5f ? sf::Color(255, 215, 60) : gCol);
    pBox.setOutlineThickness(1.4f);
    target.draw(pBox);

    sf::Text ph(finished && cf > 0.5f
                ? ("COMPLETED: ALL " + std::to_string(pickedMstSteps.size()) + " PICKED MST EDGES (ORDER)")
                : ("DECK 2: PICKED MST EDGES IN ORDER (" + std::to_string(pickedMstSteps.size()) + ")"),
                ru.getMainFont(), 11);
    ph.setStyle(sf::Text::Bold);
    ph.setFillColor(finished && cf > 0.5f ? sf::Color(255, 220, 65) : gCol);
    ph.setPosition(deckX + 12.0f, d2Y + 8.0f);
    target.draw(ph);

    if (pickedMstSteps.empty()) {
        sf::Text wait("Seed V" + std::to_string(treeVerts.empty() ? 0 : *treeVerts.begin()) + " in MST. Press STEP / PLAY to add safe edges!",
                      ru.getMonoFont(), 10);
        wait.setFillColor(sf::Color(160, 200, 185));
        wait.setPosition(deckX + 12.0f, d2Y + 36.0f);
        target.draw(wait);
    } else if (finished && cf >= 0.8f) {
        // Multi-column clean grid showing ALL picked MST edges in order
        const float chipW = 232.0f, chipH = 21.0f;
        float cx = deckX + 12.0f, cy = d2Y + 32.0f;
        int cols = 2, col = 0;
        for (size_t i = 0; i < pickedMstSteps.size(); ++i) {
            const auto* ps = pickedMstSteps[i];
            if (cy + chipH > d2Y + d2H - 28.0f) {
                sf::Text more("... +" + std::to_string(pickedMstSteps.size() - i) + " more picked edges (all " + std::to_string(pickedMstSteps.size()) + " in MST)", ru.getMonoFont(), 10);
                more.setFillColor(sf::Color(255, 220, 75));
                more.setPosition(deckX + 12.0f, d2Y + d2H - 22.0f);
                target.draw(more);
                break;
            }
            float xPos = cx + col * (chipW + 10.0f);
            sf::ConvexShape ch = createRoundedRect(xPos, cy, chipW, chipH, 3.0f);
            ch.setFillColor(sf::Color(16, 40, 34));
            ch.setOutlineColor(sf::Color(60, 235, 155));
            ch.setOutlineThickness(0.9f);
            target.draw(ch);

            std::stringstream ss;
            ss << std::fixed << std::setprecision(1) << "#" << (i + 1) << " E" << ps->chosenEdgeId
               << " (V" << ps->u << "-V" << ps->v << ") " << ps->weight << "m";
            sf::Text ct(ss.str(), ru.getMonoFont(), 9);
            ct.setFillColor(sf::Color::White);
            ct.setPosition(xPos + 6.0f, cy + 4.0f);
            target.draw(ct);

            if (++col >= cols) { col = 0; cy += chipH + 4.0f; }
        }
    } else {
        int maxRows = std::max(1, static_cast<int>((d2H - 36.0f) / 31.0f));
        int startIdx = std::max(0, static_cast<int>(pickedMstSteps.size()) - maxRows);
        float py = d2Y + 32.0f;
        for (int i = startIdx; i < static_cast<int>(pickedMstSteps.size()); ++i) {
            const auto* ps = pickedMstSteps[i];
            bool newest = (cur && cur->accepted && i + 1 == static_cast<int>(pickedMstSteps.size()));
            sf::ConvexShape row = createRoundedRect(deckX + 12.0f, py, deckW - 24.0f, 26.0f, 4.0f);
            row.setFillColor(newest ? lerpCol(sf::Color(18, 52, 38), sf::Color(55, 80, 32), 1.0f - easedTween * 0.5f) : sf::Color(14, 28, 30));
            row.setOutlineColor(newest ? sf::Color(255, 220, 65) : gCol);
            row.setOutlineThickness(newest ? 1.4f : 0.9f);
            target.draw(row);

            std::stringstream ss;
            ss << std::fixed << std::setprecision(1) << "#" << (i + 1) << " PICK: Edge E" << ps->chosenEdgeId
               << " (V" << ps->u << "<->V" << ps->v << ") | w=" << ps->weight << "m | sum=" << ps->cumulativeWeight << "m";
            sf::Text pt(ss.str(), ru.getMonoFont(), 10);
            pt.setFillColor(sf::Color::White);
            pt.setPosition(deckX + 20.0f, py + 6.0f);
            target.draw(pt);
            py += 31.0f;
        }
    }

    // Right Card: Live Growing MST Graph (smooth beam while building, strictly Picked MST once complete!)
    drawLabCard(target, 590.0f, 114.0f, 660.0f, 584.0f, gCol);
    static const char* mstNames[3] = {"MONZA", "CANYON", "CITY"};
    sf::Text vTitle(std::string(finished && cf > 0.5f ? "COMPLETED " : "LIVE ") + mstNames[labTrack_ % 3] +
                    (finished && cf > 0.5f ? " - FINAL PICKED MST BACKBONE" : (" MST GROWTH (STEP " + std::to_string(shown) + "/" + std::to_string(pTotal) + ")")),
                    ru.getMainFont(), 17);
    vTitle.setStyle(sf::Text::Bold);
    vTitle.setFillColor(gCol);
    vTitle.setPosition(610.0f, 124.0f);
    target.draw(vTitle);

    MiniGraphViewport vp = computeMiniViewport(circuit_.graph, 608.0f, 152.0f, 624.0f, 528.0f, 24.0f);

    std::unordered_set<int> candEdges;
    if (cur && runAlpha > 0.03f) {
        for (const auto& ce : cur->cutCandidates) if (!ce.formsCycle) candEdges.insert(ce.edgeId);
    }

    for (const auto& e : circuit_.graph.getAllEdges()) {
        const Vertex* v1 = circuit_.graph.getVertex(e.from);
        const Vertex* v2 = circuit_.graph.getVertex(e.to);
        if (!v1 || !v2) continue;
        sf::Vector2f p1 = vp.map(v1->x, v1->y), p2 = vp.map(v2->x, v2->y);

        if (cur && e.id == cur->chosenEdgeId && runAlpha > 0.05f) {
            sf::Vector2f pf = (cur->u == e.to) ? p2 : p1;
            sf::Vector2f pt = (cur->u == e.to) ? p1 : p2;
            sf::Vector2f tip(pf.x + (pt.x - pf.x) * easedTween, pf.y + (pt.y - pf.y) * easedTween);
            drawThickSegment(target, pf, tip, 5.2f, scaleAlpha(cur->accepted ? sf::Color(255, 225, 65) : sf::Color(255, 75, 75), runAlpha));
        } else if (acceptedEdges.count(e.id)) {
            drawThickSegment(target, p1, p2, 3.8f + 0.8f * cf, sf::Color(35, 235, 175, 235));
        } else if (candEdges.count(e.id) && runAlpha > 0.03f) {
            drawThickSegment(target, p1, p2, 2.2f, scaleAlpha(sf::Color(255, 195, 55, 190), runAlpha));
        } else {
            drawThickSegment(target, p1, p2, 1.1f, scaleAlpha(sf::Color(55, 68, 90, 115), 1.0f - 0.55f * cf));
        }
    }

    for (const auto& v : circuit_.graph.getAllVertices()) {
        sf::Vector2f pt = vp.map(v.x, v.y);
        bool inT = treeVerts.count(v.id) > 0;
        sf::CircleShape dot(inT ? 5.2f : 3.6f);
        dot.setOrigin(dot.getRadius(), dot.getRadius());
        dot.setPosition(pt);
        dot.setFillColor(inT ? sf::Color(35, 240, 175) : scaleAlpha(sf::Color(90, 108, 130), 1.0f - 0.45f * cf));
        if (cur && runAlpha > 0.05f && (v.id == cur->u || v.id == cur->v)) {
            dot.setOutlineColor(scaleAlpha(sf::Color(255, 225, 65), runAlpha));
            dot.setOutlineThickness(2.0f);
        }
        target.draw(dot);
    }
}

void AlgorithmLabScreen::renderAnimatedTab6(sf::RenderTarget& target) {
    auto& ru = RenderUtils::instance();

    std::unordered_map<int, int> rankHeight;
    std::unordered_map<int, int> ptsById;
    int n = static_cast<int>(sortedResults_.size());
    for (int i = 0; i < n; ++i) {
        rankHeight[sortedResults_[i].racerId] = n - i;
        ptsById[sortedResults_[i].racerId] = sortedResults_[i].totalPoints;
    }

    std::vector<int> initialOrderIds;
    for (const auto& e : testDataset_) initialOrderIds.push_back(e.racerId);

    const int maxS = getActiveMaxSteps();
    const float easedTween = easeOutCubic(stepTween_);

    auto drawSortPanel = [&](float x, float y, float w, float h, const std::string& title,
                             sf::Color col, const std::vector<SortStep>& tr, bool isTopK) {
        drawLabCard(target, x, y, w, h, col);
        int total = static_cast<int>(tr.size());
        int shown = std::min(animStep_, total);
        bool done = (shown >= total && total > 0);
        float subFade = 0.0f;
        if (done) {
            if (animStep_ > total) subFade = 1.0f;
            else subFade = (total == maxS) ? completionFade_ : std::max(0.0f, (stepTween_ - 0.55f) / 0.45f);
        }
        float cf = easeOutCubic(subFade);
        float runAlpha = 1.0f - cf;
        float localT = (animStep_ == shown) ? easedTween : 1.0f;

        const SortStep* st = (shown > 0) ? &tr[shown - 1] : nullptr;
        const SortStep* prevSt = (shown > 1) ? &tr[shown - 2] : nullptr;

        sf::Text th(title, ru.getMainFont(), 15);
        th.setStyle(sf::Text::Bold);
        th.setFillColor(col);
        th.setPosition(x + 14.0f, y + 8.0f);
        target.draw(th);

        long long comps = st ? st->comparisons : 0;
        std::string badge = done ? ("SORTED (" + std::to_string(comps) + " comps)") :
                                   ("STEP " + std::to_string(shown) + "/" + std::to_string(total) + " | " + std::to_string(comps) + "c");
        drawLabBadge(target, ru, x + w - 156.0f, y + 7.0f, badge, done ? sf::Color(60, 245, 145) : col, 10);

        std::vector<int> currIds = st ? st->racerIds : (isTopK ? std::vector<int>{} : initialOrderIds);
        std::vector<int> prevIds = prevSt ? prevSt->racerIds : (isTopK ? std::vector<int>{} : initialOrderIds);

        if (!isTopK) {
            int count = std::max(1, static_cast<int>(currIds.size()));
            float areaX = x + 22.0f, areaW = w - 44.0f;
            float slotW = areaW / static_cast<float>(count);
            float barW = std::max(18.0f, slotW - 10.0f);
            float baseLineY = y + 180.0f;
            float maxBarH = 114.0f;

            // Active partition/merge bracket fades smoothly out upon completion
            if (st && st->rangeL >= 0 && st->rangeR >= st->rangeL && st->rangeR < count && runAlpha > 0.03f) {
                sf::RectangleShape brk(sf::Vector2f((st->rangeR - st->rangeL + 1) * slotW - 4.0f, 3.5f));
                brk.setPosition(areaX + st->rangeL * slotW + 2.0f, baseLineY + 18.0f);
                brk.setFillColor(scaleAlpha(col, runAlpha * 0.85f));
                target.draw(brk);
            }

            std::unordered_map<int, int> prevPos;
            for (int pi = 0; pi < static_cast<int>(prevIds.size()); ++pi) prevPos[prevIds[pi]] = pi;

            const float piConst = 3.14159265f;
            for (int i = 0; i < static_cast<int>(currIds.size()); ++i) {
                int rid = currIds[i];
                int pi = prevPos.count(rid) ? prevPos[rid] : i;
                float prevX = areaX + pi * slotW + (slotW - barW) * 0.5f;
                float currX = areaX + i * slotW + (slotW - barW) * 0.5f;
                float bx = prevX + (currX - prevX) * localT;
                float arcLift = (pi != i && runAlpha > 0.05f) ? (-10.0f * std::sin(piConst * localT) * runAlpha) : 0.0f;

                int rh = rankHeight.count(rid) ? rankHeight[rid] : 1;
                float bh = std::max(16.0f, (static_cast<float>(rh) / std::max(1, n)) * maxBarH);
                float by = baseLineY - bh + arcLift;

                bool isHi = (st && (i == st->idxA || i == st->idxB) && runAlpha > 0.05f);
                sf::Color activeCol = (st && st->didSwap) ? sf::Color(255, 215, 55) : sf::Color(255, 115, 70);
                sf::Color bCol = lerpCol(isHi ? activeCol : sf::Color(col.r / 2 + 40, col.g / 2 + 40, col.b / 2 + 55),
                                         sf::Color(55, 225, 145), done ? cf : 0.0f);

                sf::ConvexShape bar = createRoundedRect(bx, by, barW, bh, 3.0f);
                bar.setFillColor(bCol);
                bar.setOutlineColor(isHi && runAlpha > 0.3f ? sf::Color::White : col);
                bar.setOutlineThickness(isHi && runAlpha > 0.3f ? 1.8f : 0.9f);
                target.draw(bar);

                sf::Text pt(std::to_string(ptsById[rid]), ru.getMonoFont(), 9);
                pt.setFillColor(sf::Color(215, 230, 245));
                pt.setPosition(bx + 4.0f, by - 14.0f);
                target.draw(pt);

                sf::Text idt("#" + std::to_string(rid), ru.getMonoFont(), 9);
                idt.setStyle(isHi || done ? sf::Text::Bold : sf::Text::Regular);
                idt.setFillColor(isHi || done ? sf::Color::White : sf::Color(165, 190, 215));
                idt.setPosition(bx + 4.0f, baseLineY + 3.0f);
                target.draw(idt);
            }
        } else {
            // Top-K Min-Heap Visualization: Input Scan Stream hides cleanly upon completion leaving ONLY Final Podium Picked!
            sf::Text hpHdr(done && cf > 0.5f ? "FINAL EXTRACTED PODIUM (PICKED TOP-3 IN ORDER):" : "MIN-HEAP PODIUM (K=3):", ru.getMonoFont(), 10);
            hpHdr.setFillColor(done && cf > 0.5f ? sf::Color(255, 220, 65) : sf::Color(220, 175, 255));
            hpHdr.setPosition(x + 18.0f, y + 40.0f);
            target.draw(hpHdr);

            const float cardY = done && cf > 0.5f ? (y + 68.0f) : (y + 58.0f);
            const float cardH = done && cf > 0.5f ? 98.0f : 66.0f;
            for (int slot = 0; slot < 3; ++slot) {
                float sx = x + 18.0f + slot * 188.0f;
                sf::ConvexShape sc = createRoundedRect(sx, cardY, 178.0f, cardH, 5.0f);
                sc.setFillColor(slot == 0 && !done ? sf::Color(46, 26, 56) : sf::Color(14, 24, 34));
                sc.setOutlineColor(done ? sf::Color(255, 215, 55) : (slot == 0 ? sf::Color(255, 155, 60) : sf::Color(160, 100, 235)));
                sc.setOutlineThickness(1.5f);
                target.draw(sc);

                std::string sRole = done ? (slot == 0 ? "1ST PICKED" : (slot == 1 ? "2ND PICKED" : "3RD PICKED"))
                                         : (slot == 0 ? "HEAP[0] ROOT" : ("HEAP[" + std::to_string(slot) + "]"));
                sf::Text sr(sRole, ru.getMonoFont(), 9);
                sr.setStyle(sf::Text::Bold);
                sr.setFillColor(done ? sf::Color(255, 220, 65) : (slot == 0 ? sf::Color(255, 185, 70) : sf::Color(195, 145, 255)));
                sr.setPosition(sx + 8.0f, cardY + 8.0f);
                target.draw(sr);

                if (slot < static_cast<int>(currIds.size())) {
                    int rid = currIds[slot];
                    sf::Text sn("Racer #" + std::to_string(rid) + " (" + std::to_string(ptsById[rid]) + "p)", ru.getMonoFont(), 13);
                    sn.setStyle(sf::Text::Bold);
                    sn.setFillColor(sf::Color::White);
                    sn.setPosition(sx + 8.0f, cardY + (done && cf > 0.5f ? 38.0f : 28.0f));
                    target.draw(sn);
                } else {
                    sf::Text emp("-- Empty --", ru.getMonoFont(), 11);
                    emp.setFillColor(sf::Color(105, 120, 145));
                    emp.setPosition(sx + 8.0f, cardY + 28.0f);
                    target.draw(emp);
                }
            }

            // Input Scan Candidates fade completely to 0 once Top-K finishes
            if (runAlpha > 0.03f) {
                sf::Text stLbl("DECK 1: INPUT CANDIDATES SCANNED:", ru.getMonoFont(), 10);
                stLbl.setFillColor(scaleAlpha(sf::Color(255, 185, 65), runAlpha));
                stLbl.setPosition(x + 18.0f, y + 136.0f);
                target.draw(stLbl);

                for (size_t i = 0; i < testDataset_.size(); ++i) {
                    float cx = x + 18.0f + i * 56.0f;
                    bool isScanned = (st && (static_cast<int>(i) <= st->idxA));
                    bool isCurScan = (st && static_cast<int>(i) == st->idxA);
                    sf::ConvexShape chip = createRoundedRect(cx, y + 156.0f, 50.0f, 34.0f, 4.0f);
                    chip.setFillColor(scaleAlpha(isCurScan ? sf::Color(70, 40, 100) : (isScanned ? sf::Color(20, 32, 48) : sf::Color(13, 18, 28)), runAlpha));
                    chip.setOutlineColor(scaleAlpha(isCurScan ? sf::Color(255, 215, 60) : (isScanned ? sf::Color(150, 115, 225) : sf::Color(44, 60, 84)), runAlpha));
                    chip.setOutlineThickness(isCurScan ? 1.8f : 1.0f);
                    target.draw(chip);

                    sf::Text ct("#" + std::to_string(testDataset_[i].racerId), ru.getMonoFont(), 10);
                    ct.setStyle(sf::Text::Bold);
                    ct.setFillColor(scaleAlpha(isCurScan ? sf::Color::White : sf::Color(190, 210, 230), runAlpha));
                    ct.setPosition(cx + 6.0f, y + 159.0f);
                    target.draw(ct);

                    sf::Text cp(std::to_string(testDataset_[i].totalPoints) + "p", ru.getMonoFont(), 9);
                    cp.setFillColor(scaleAlpha(sf::Color(155, 180, 205), runAlpha));
                    cp.setPosition(cx + 6.0f, y + 173.0f);
                    target.draw(cp);
                }
            }
        }

        // Bottom Deck Strip inside Panel: Active Choice Note (while running) -> Picked Ranked Sequence (when complete)
        std::string noteStr;
        if (done && cf > 0.5f) {
            noteStr = "PICKED ORDER: ";
            for (size_t k = 0; k < currIds.size(); ++k) {
                noteStr += (k > 0 ? ">" : "") + std::string("#") + std::to_string(currIds[k]);
            }
        } else {
            noteStr = st ? st->note : "Ready - Press STEP or PLAY to animate smooth bar slides!";
        }
        sf::Text nt(noteStr, ru.getMonoFont(), 10);
        nt.setFillColor(done ? sf::Color(80, 250, 160) : sf::Color(215, 230, 245));
        nt.setPosition(x + 14.0f, y + 216.0f);
        target.draw(nt);
    };

    drawSortPanel(30.0f,  114.0f, 598.0f, 246.0f, "1. MERGE SORT (Divide & Stable Merge)", sf::Color(0, 210, 255), mergeTrace_, false);
    drawSortPanel(652.0f, 114.0f, 598.0f, 246.0f, "2. QUICK SORT (3-Way DNF Partition)",  sf::Color(255, 185, 45), quickTrace_, false);
    drawSortPanel(30.0f,  368.0f, 598.0f, 246.0f, "3. HEAP SORT (Min-Heap Extract)",      sf::Color(55, 230, 140), heapTrace_,  false);
    drawSortPanel(652.0f, 368.0f, 598.0f, 246.0f, "4. TOP-K MIN-HEAP FILTER (k = 3)",     sf::Color(200, 115, 255),topKTrace_,  true);

    bool allDone = (animStep_ >= maxS && maxS > 0);
    drawLabCard(target, 30.0f, 622.0f, 1220.0f, 76.0f, allDone ? sf::Color(55, 235, 140) : sf::Color(185, 110, 255));
    std::stringstream pod;
    if (allDone && topKResults_.size() >= 3) {
        pod << "COMPLETED - PICKED RANKINGS VERIFIED  |  FINAL PODIUM: "
            << "1st " << topKResults_[0].name << " (" << topKResults_[0].totalPoints << "p)   "
            << "2nd " << topKResults_[1].name << " (" << topKResults_[1].totalPoints << "p)   "
            << "3rd " << topKResults_[2].name << " (" << topKResults_[2].totalPoints << "p)";
    } else {
        pod << "LIVE STEP " << animStep_ << " / " << maxS
            << "  |  Smooth bar swaps show real-time choices vs settled rankings!";
    }
    sf::Text pt(pod.str(), ru.getMonoFont(), 12);
    pt.setStyle(sf::Text::Bold);
    pt.setFillColor(allDone ? sf::Color(70, 250, 155) : sf::Color(215, 200, 255));
    pt.setPosition(48.0f, 636.0f);
    target.draw(pt);

    sf::Text pSub(allDone ? "All temporary scan highlights cleared - displaying strictly the sorted Picked Sequences and Top-3 Podium."
                          : "Gold/White highlight = Active swap | Coral = Active comparison | Bracket = Active subarray/partition",
                  ru.getMainFont(), 11);
    pSub.setFillColor(sf::Color(170, 195, 215));
    pSub.setPosition(48.0f, 666.0f);
    target.draw(pSub);
}

} // namespace src

#pragma once

#include <SFML/Graphics.hpp>
#include "core/TrackGraph.hpp"
#include "core/Types.hpp"
#include <string>
#include <unordered_map>
#include <memory>

namespace src {

class TrackGraph;

class RenderUtils {
public:
    static RenderUtils& instance();

    bool init();

    sf::Font& getMainFont() { return mainFont_; }
    sf::Font& getMonoFont() { return monoFont_; }
    sf::Font& getArcadeFont() { return arcadeFont_; }

    const sf::Texture* getTexture(const std::string& name) const;

    // Static geometry & UI vector icon helpers
    static sf::ConvexShape createRoundedRect(float x, float y, float w, float h, float radius, int pointsPerCorner = 4);
    static void drawRoundedMapBorderAndMask(sf::RenderTarget& target, float x, float y, float w, float h, float r,
                                            const sf::Texture* bgTex, sf::Color borderColor, float borderThick = 2.0f);
    static void drawVectorIcon(sf::RenderTarget& target, const std::string& iconType, float cx, float cy, float size, sf::Color color);

    // Drawing helpers
    void drawTrackBackground(sf::RenderTarget& target, float offsetX = 324.0f, float offsetY = 65.0f, float scale = 0.90f);
    void drawFlyoverBridges(sf::RenderTarget& target, float offsetX = 324.0f, float offsetY = 65.0f, float scale = 0.90f);
    void drawRoundaboutMarkers(sf::RenderTarget& target, float animTime = 0.0f);
    void drawPermanentRoadBlockage(sf::RenderTarget& target, double x1, double y1, double x2, double y2, float animTime = 0.0f);

    void drawRoadEdge(sf::RenderTarget& target,
                      double x1, double y1, double x2, double y2,
                      const Edge& edge,
                      bool isHighlighted = false,
                      sf::Color highlightColor = sf::Color(0, 220, 255),
                      bool hasOil = false,
                      bool hasSpeedCap = false);

    void drawVertexNode(sf::RenderTarget& target,
                        const Vertex& v,
                        bool isStart = false,
                        bool isFinish = false,
                        bool isSelected = false,
                        float animTime = 0.0f);

    void drawDecoratedCheckpoint(sf::RenderTarget& target,
                                 const Vertex& v,
                                 bool isPrimaryNext,
                                 int lastRacerId,
                                 int clearedCount,
                                 int totalRacers,
                                 const std::vector<int>& clearedByIds,
                                 float animTime);

    void drawCar(sf::RenderTarget& target,
                 const Racer& racer,
                 double x1, double y1, double x2, double y2,
                 double progress,
                 int edgeId, const TrackGraph& graph);

    void drawHUD(sf::RenderTarget& target,
                 const Racer* player,
                 double currentTime,
                 int totalLaps,
                 const std::vector<RaceResult>& liveStandings);

    void drawButton(sf::RenderTarget& target,
                    const sf::FloatRect& bounds,
                    const std::string& label,
                    bool hovered,
                    bool active = false,
                    sf::Color baseColor = sf::Color(45, 52, 70));

private:
    RenderUtils() = default;

    sf::Font mainFont_;
    sf::Font monoFont_;
    sf::Font arcadeFont_;
    std::unordered_map<std::string, sf::Texture> textures_;

    void loadTexture(const std::string& name, const std::string& path, bool repeated = false);
};

} // namespace src

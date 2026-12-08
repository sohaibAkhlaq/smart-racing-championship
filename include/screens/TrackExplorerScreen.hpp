#pragma once

#include "screens/Screen.hpp"
#include "core/TrackGraph.hpp"
#include "core/CircuitLoader.hpp"
#include "algorithms/graph/BFS.hpp"
#include "algorithms/graph/DFS.hpp"
#include "algorithms/graph/Dijkstra.hpp"
#include "algorithms/graph/AStar.hpp"
#include "algorithms/graph/BacktrackingGenerator.hpp"
#include <array>
#include <vector>
#include <string>

namespace src {

class TrackExplorerScreen : public Screen {
public:
    TrackExplorerScreen();

    void loadCircuit(int trackIndex);
    void generateProceduralCircuit();

    void handleEvent(const sf::Event& event) override;
    void update(double dt) override;
    void render(sf::RenderTarget& target) override;

    ScreenType getNextScreen() const override { return nextScreen_; }
    void clearNextScreen() override { nextScreen_ = ScreenType::None; }

private:
    enum class ExploreAnimState {
        Idle,       // Initial view: all 10 checkpoints shown, ready to explore
        Running,    // Animating smoothly from Start -> Target CP; checkpoints reveal on visit
        Paused,     // Animation paused mid-path
        Completed   // Reached Target CP; path & visited checkpoints 1..Target stay illuminated
    };

    struct AnimSample {
        double x{0.0};
        double y{0.0};
        double angle{0.0};
        double cumDist{0.0};
        int checkpointReached{0}; // 1..10 when crossing a checkpoint, 0 otherwise
        bool isOverpass{false};
    };

    ScreenType nextScreen_{ScreenType::None};
    int currentTrackIndex_{0};
    CircuitInfo circuit_;
    CostNormalization norm_;
    PresetWeights wBalanced_{0.25, 0.35, 0.20, 0.10, 0.10};
    PresetWeights wSpeed_{0.10, 0.70, 0.05, 0.10, 0.05};
    PresetWeights wEconomy_{0.15, 0.15, 0.55, 0.10, 0.05};
    PresetWeights wSafety_{0.10, 0.15, 0.10, 0.35, 0.30};

    int startVertex_{0};
    int targetCheckpointOrder_{5}; // 1..10
    int targetVertex_{0};
    RoutingPreset activePreset_{RoutingPreset::Balanced};
    std::string currentMode_{"DIJKSTRA"}; // "DIJKSTRA", "ASTAR", "BFS", "DFS"

    // Aggregated sequential route from Start (V0) -> CP 1 -> ... -> targetCheckpointOrder_
    PathResult activeRoute_;
    DFSAnalysisResult dfsResult_;

    // Smooth exploration animation state
    ExploreAnimState animState_{ExploreAnimState::Idle};
    std::vector<AnimSample> animSamples_;
    double animDist_{0.0};
    double totalAnimDist_{0.0};
    double animSpeed_{125.0}; // Smooth deliberate tracing speed (world px / sec)
    double animClock_{0.0};
    std::array<bool, 11> revealedCheckpoints_{};
    int lastVisitedCheckpoint_{0};

    sf::Vector2i mousePos_;

    const PresetWeights& getActiveWeights() const;
    int findVertexByCheckpoint(int cpOrder) const;
    void applyInitialTrackEvents();
    void recalculateRoutes();
    void buildAnimationPolyline();
    void startExploration();
    void resetExploration();
    sf::Vector2f screenToMapWorld(sf::Vector2f screenPos) const;
    int getAlgoColorId() const;
    sf::Color getAlgoColor() const;
};

} // namespace src

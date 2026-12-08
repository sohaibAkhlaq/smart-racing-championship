#pragma once

#include "screens/Screen.hpp"
#include "core/TrackGraph.hpp"
#include "core/CircuitLoader.hpp"
#include "algorithms/graph/BFS.hpp"
#include "algorithms/graph/DFS.hpp"
#include "algorithms/graph/Dijkstra.hpp"
#include "algorithms/graph/AStar.hpp"
#include "algorithms/graph/PrimMST.hpp"
#include "algorithms/resources/KnapsackDP.hpp"
#include "algorithms/resources/GreedyPickup.hpp"
#include "algorithms/resources/RefuelDP.hpp"
#include "algorithms/ordering/MergeSort.hpp"
#include "algorithms/ordering/QuickSort.hpp"
#include "algorithms/ordering/HeapSort.hpp"
#include "algorithms/ordering/TopK.hpp"

namespace src {

enum class LabAlgorithm {
    DijkstraVsAStar,
    BfsVsDfs,
    KnapsackDpVsGreedy,
    RefuelDP,
    PrimMST,
    SortingComparison,
    StepThrough
};

class AlgorithmLabScreen : public Screen {
public:
    AlgorithmLabScreen();

    void handleEvent(const sf::Event& event) override;
    void update(double dt) override;
    void render(sf::RenderTarget& target) override;

    ScreenType getNextScreen() const override { return nextScreen_; }
    void clearNextScreen() override { nextScreen_ = ScreenType::None; }

private:
    ScreenType nextScreen_{ScreenType::None};
    LabAlgorithm activeAlgo_{LabAlgorithm::DijkstraVsAStar};

    CircuitInfo circuit_;
    PresetWeights weights_;
    CostNormalization norm_;

    // Execution results & stats
    PathResult dijkstraRes_;
    PathResult astarRes_;
    PathResult bfsRes_;
    DFSAnalysisResult dfsRes_;
    MSTResult mstRes_;
    GreedyComparisonResult knapsackComp_;
    RefuelPlan refuelPlan_;

    // Sorting comparison stats
    std::vector<ChampionshipEntry> testDataset_;
    AlgorithmStats mergeSortStats_;
    AlgorithmStats quickSortStats_;
    AlgorithmStats heapSortStats_;
    AlgorithmStats topKStats_;
    std::vector<ChampionshipEntry> sortedResults_;
    std::vector<ChampionshipEntry> topKResults_;

    sf::Vector2i mousePos_;

    void runActiveAlgorithm();

    // Lab-wide selection: the circuit and start/target used by the graph tabs and the step-through view.
    int labTrack_{0};
    int labStart_{0};
    int labTarget_{0};
    void loadLabTrack(int trackIdx);
    void cycleTarget(int dir);

    // Step-through state: the trace is recorded inside the production Dijkstra/A*/BFS/DFS code.
    int stepAlgo_{0}; // 0 Dijkstra, 1 A*, 2 BFS, 3 DFS
    PathResult stepRes_;
    std::vector<SearchStep> stepTrace_;
    std::vector<int> stepDfsOrder_;
    int stepIndex_{0};
    bool autoPlay_{false};
    double autoTimer_{0.0};
    void runStepSearch();
    void advanceStep();
    void generateSortingDataset(int size = 10);

    // Unified runtime animation state across Tabs 1..7
    bool animateMode_{false};
    bool animAutoPlay_{false};
    double animTimer_{0.0};
    int animSpeedIdx_{1}; // 0: 0.5x, 1: 1x (readable demo pace), 2: 2x, 3: 4x
    int animStep_{0};
    int tab1Focus_{0};    // 0: Dijkstra, 1: A*
    int tab2Focus_{0};    // 0: BFS, 1: DFS
    float stepTween_{1.0f};      // 0.0 -> 1.0 smooth ease across the active step
    float completionFade_{0.0f}; // 0.0 -> 1.0 clean completion fade hiding non-picked choices
    double visualClock_{0.0};    // continuous clock for soft neon pulse

    PathResult dfsPathRes_;
    std::vector<SearchStep> dfsTravTrace_;
    std::vector<int> dfsTravOrder_;
    std::vector<PickupItem> knapsackItems_;
    std::vector<KnapsackTraceStep> knapsackTrace_;
    std::vector<GreedyPickupTraceStep> greedyTrace_;
    std::vector<RefuelTraceStep> refuelTrace_;
    std::vector<PrimTraceStep> primTrace_;
    std::vector<SortStep> mergeTrace_;
    std::vector<SortStep> quickTrace_;
    std::vector<SortStep> heapTrace_;
    std::vector<SortStep> topKTrace_;

    int getActiveMaxSteps() const;
    double getAnimStepInterval() const;
    void advanceAnimStep();
    void toggleAnimateMode();

    void renderAnimatedTab1(sf::RenderTarget& target);
    void renderAnimatedTab2(sf::RenderTarget& target);
    void renderAnimatedTab3(sf::RenderTarget& target);
    void renderAnimatedTab4(sf::RenderTarget& target);
    void renderAnimatedTab5(sf::RenderTarget& target);
    void renderAnimatedTab6(sf::RenderTarget& target);
};

} // namespace src

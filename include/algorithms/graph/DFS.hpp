#pragma once

#include "core/TrackGraph.hpp"
#include "core/Types.hpp"
#include <vector>

namespace src {

struct DFSAnalysisResult {
    bool hasCycle{false};
    std::vector<int> cycleVertices;
    int componentCount{0};
    std::vector<int> deadEndVertices;
    std::vector<std::vector<int>> alternativePaths; // Bounded paths
    AlgorithmStats stats;
};

class DFS {
public:
    static DFSAnalysisResult analyzeCircuit(const TrackGraph& graph, int startVertex, int finishVertex, int maxAlternativePaths = 5, int maxDepth = 25);
    // Iterative DFS traversal (pre-order) from startVertex over open, legal directed edges.
    // Returns the visit order; optionally records per-step counters for the Algorithm Lab.
    static std::vector<int> traverse(const TrackGraph& graph, int startVertex,
                                     AlgorithmStats* stats = nullptr,
                                     std::vector<SearchStep>* trace = nullptr);
    // Target-seeking iterative DFS over directed road states (respects no-reversal and traffic rules).
    // Stops as soon as targetVertex is reached, returning a valid Start->Target path and trace.
    static PathResult findPathWithTrace(const TrackGraph& graph,
                                        int startVertex,
                                        int targetVertex,
                                        int forbiddenFirstEdgeId = -1,
                                        bool enforceTrafficRules = true);
    static bool detectCycle(const TrackGraph& graph, std::vector<int>& outCycle, AlgorithmStats* stats = nullptr);
    static int countConnectedComponents(const TrackGraph& graph, AlgorithmStats* stats = nullptr);
    static std::vector<int> findDeadEnds(const TrackGraph& graph, int finishVertex);
    static std::vector<std::vector<int>> findBoundedAlternativePaths(const TrackGraph& graph, int startVertex, int targetVertex, int maxPaths = 5, int maxDepth = 25);
};

} // namespace src

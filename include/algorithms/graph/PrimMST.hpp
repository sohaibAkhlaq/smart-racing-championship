#pragma once

#include "core/TrackGraph.hpp"
#include "core/Types.hpp"
#include <vector>

namespace src {

struct PrimCandidateEdge {
    int edgeId{-1};
    int u{-1};
    int v{-1};
    double weight{0.0};
    bool formsCycle{false};
};

struct PrimTraceStep {
    int chosenEdgeId{-1};
    int u{-1};
    int v{-1};
    double weight{0.0};
    double cumulativeWeight{0.0};
    int mstEdgesSoFar{0};
    bool accepted{true}; // false when both endpoints are already in tree (cycle)
    std::vector<PrimCandidateEdge> cutCandidates;
};

struct MSTResult {
    bool isConnectedSpanningTree{false};
    double totalWeight{0.0};
    std::vector<int> mstEdgeIds;
    AlgorithmStats stats;
};

class PrimMST {
public:
    static MSTResult computeMST(const TrackGraph& graph,
                                std::vector<PrimTraceStep>* trace = nullptr);
};

} // namespace src

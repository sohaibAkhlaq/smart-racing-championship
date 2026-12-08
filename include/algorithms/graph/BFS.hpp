#pragma once

#include "core/TrackGraph.hpp"
#include "core/Types.hpp"

namespace src {

class BFS {
public:
    static PathResult findMinEdgePath(const TrackGraph& graph, int startVertex, int targetVertex, int forbiddenFirstEdgeId = -1, bool enforceTrafficRules = false);
    static std::vector<int> getReachableVertices(const TrackGraph& graph, int startVertex, AlgorithmStats* outStats = nullptr);
};

} // namespace src

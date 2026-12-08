#pragma once

#include "core/TrackGraph.hpp"
#include "core/Types.hpp"

namespace src {

class Dijkstra {
public:
    static PathResult findShortestPath(const TrackGraph& graph,
                                       int startVertex,
                                       int targetVertex,
                                       RoutingPreset preset = RoutingPreset::Balanced,
                                       const PresetWeights& weights = PresetWeights(),
                                       const CostNormalization& norm = CostNormalization(),
                                       int forbiddenFirstEdgeId = -1,
                                       bool enforceTrafficRules = false);

    static PathResult planCheckpointRoute(const TrackGraph& graph,
                                          int currentVertex,
                                          const std::vector<int>& orderedCheckpoints,
                                          int finishVertex,
                                          RoutingPreset preset = RoutingPreset::Balanced,
                                          const PresetWeights& weights = PresetWeights(),
                                          const CostNormalization& norm = CostNormalization());
};

} // namespace src

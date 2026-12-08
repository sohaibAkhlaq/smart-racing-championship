#pragma once

#include "core/TrackGraph.hpp"
#include "core/Types.hpp"
#include <string>
#include <vector>

namespace src {

struct CircuitInfo {
    std::string name;
    std::string description;
    int laps{3};
    TrackGraph graph;
    std::vector<RaceEventRecord> scheduledEvents;
    std::vector<int> fixedMainRoute;
    std::vector<int> fixedDetourRoute;
    std::vector<std::vector<int>> fixedLegRoutes;
};

class CircuitLoader {
public:
    static bool loadCircuit(const std::string& circuitJsonPath,
                            const std::string& eventsJsonPath,
                            CircuitInfo& outCircuit);

    static bool loadGameRules(const std::string& rulesJsonPath,
                              CostNormalization& outNorm,
                              PresetWeights& outBalanced,
                              PresetWeights& outSpeed,
                              PresetWeights& outEconomy,
                              PresetWeights& outSafety);
};

} // namespace src

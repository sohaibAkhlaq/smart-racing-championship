#pragma once

#include "core/TrackGraph.hpp"
#include "core/Types.hpp"
#include <vector>
#include <random>

namespace src {

struct GenerationStats {
    long long statesExplored{0};
    long long statesPruned{0};
    int candidatesTested{0};
    int rejectedInvalidCandidates{0};
    double generationTimeMs{0.0};
};

class BacktrackingGenerator {
public:
    static TrackGraph generateValidTrack(int vertexCount = 16,
                                         unsigned int seed = 42,
                                         GenerationStats* outStats = nullptr);

    static bool validateCircuit(const TrackGraph& graph, std::string* outFailureReason = nullptr);
};

} // namespace src

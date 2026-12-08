#pragma once

#include "algorithms/resources/KnapsackDP.hpp"
#include <vector>

namespace src {

struct GreedyComparisonResult {
    KnapsackResult greedyResult;
    KnapsackResult dpResult;
    bool isGreedySuboptimal{false};
    double suboptimalityGap{0.0}; // dpBenefit - greedyBenefit
};

class GreedyPickup {
public:
    static KnapsackResult solve(const std::vector<PickupItem>& items,
                                int budget,
                                std::vector<GreedyPickupTraceStep>* trace = nullptr);
    static GreedyComparisonResult compareWithDP(const std::vector<PickupItem>& items,
                                                int budget,
                                                std::vector<GreedyPickupTraceStep>* greedyTrace = nullptr,
                                                std::vector<KnapsackTraceStep>* dpTrace = nullptr);
};

} // namespace src

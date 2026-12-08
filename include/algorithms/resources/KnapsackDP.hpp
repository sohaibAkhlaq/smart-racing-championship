#pragma once

#include "core/Types.hpp"
#include <vector>
#include <string>

namespace src {

struct PickupItem {
    int id{0};
    std::string name;
    int cost{0};    // Integer detour cost / budget consumed
    int benefit{0}; // Score / nitro benefit
};

struct KnapsackTraceStep {
    enum class Phase { FillCell, TracebackPick, TracebackSkip };
    Phase phase{Phase::FillCell};
    int itemIndex{0};   // 1..n (items[itemIndex - 1])
    int budgetB{0};     // current budget column
    int skipValue{0};   // dp[i-1][b]
    int takeValue{-1};  // dp[i-1][b-cost] + benefit, or -1 if infeasible
    int chosenValue{0}; // dp[i][b]
    bool tookItem{false};
};

struct GreedyPickupTraceStep {
    int itemId{0};
    std::string itemName;
    int cost{0};
    int benefit{0};
    double ratio{0.0};
    int remainingBudgetBefore{0};
    int remainingBudgetAfter{0};
    bool selected{false};
};

struct KnapsackResult {
    int maxBenefit{0};
    int totalCostUsed{0};
    std::vector<PickupItem> selectedItems;
    std::vector<std::vector<int>> dpTable; // For Algorithm Lab visualization
    AlgorithmStats stats;
};

class KnapsackDP {
public:
    static KnapsackResult solve(const std::vector<PickupItem>& items,
                                int budget,
                                std::vector<KnapsackTraceStep>* trace = nullptr);
    static KnapsackResult solveExhaustive(const std::vector<PickupItem>& items, int budget);
};

} // namespace src

#include "algorithms/resources/KnapsackDP.hpp"
#include <algorithm>
#include <chrono>
#include <limits>

namespace src {

static bool positiveBenefitSumFitsInt(const std::vector<PickupItem>& items) {
    long long sum = 0;
    for (const auto& item : items) {
        if (item.benefit > 0) {
            sum += item.benefit;
            if (sum > std::numeric_limits<int>::max()) return false;
        }
    }
    return true;
}

KnapsackResult KnapsackDP::solve(const std::vector<PickupItem>& items,
                                   int budget,
                                   std::vector<KnapsackTraceStep>* trace) {
    auto startTime = std::chrono::high_resolution_clock::now();
    KnapsackResult res;
    res.stats.reset();
    if (trace) trace->clear();

    // Reject negative budget
    if (budget < 0) {
        auto endTime = std::chrono::high_resolution_clock::now();
        res.stats.executionTimeUs = std::chrono::duration<double, std::micro>(endTime - startTime).count();
        return res;
    }

    // Reject negative cost items (unsafe input)
    for (const auto& item : items) {
        if (item.cost < 0) {
            auto endTime = std::chrono::high_resolution_clock::now();
            res.stats.executionTimeUs = std::chrono::duration<double, std::micro>(endTime - startTime).count();
            return res;
        }
    }
    if (!positiveBenefitSumFitsInt(items)) {
        auto endTime = std::chrono::high_resolution_clock::now();
        res.stats.executionTimeUs = std::chrono::duration<double, std::micro>(endTime - startTime).count();
        return res;
    }

    if (items.size() >= static_cast<size_t>(std::numeric_limits<int>::max()) || budget == std::numeric_limits<int>::max()) {
        auto endTime = std::chrono::high_resolution_clock::now();
        res.stats.executionTimeUs = std::chrono::duration<double, std::micro>(endTime - startTime).count();
        return res;
    }
    int n = static_cast<int>(items.size());
    if (n == 0) {
        auto endTime = std::chrono::high_resolution_clock::now();
        res.stats.executionTimeUs = std::chrono::duration<double, std::micro>(endTime - startTime).count();
        return res;
    }

    // dp[i][b] = max benefit using subset of first i items with budget at most b
    res.dpTable.assign(n + 1, std::vector<int>(budget + 1, 0));

    for (int i = 1; i <= n; ++i) {
        int cost = items[i - 1].cost;
        int benefit = items[i - 1].benefit;

        for (int b = 0; b <= budget; ++b) {
            res.stats.dpCells++;
            int skipVal = res.dpTable[i - 1][b];
            int takeVal = (cost <= b) ? (res.dpTable[i - 1][b - cost] + benefit) : -1;
            if (cost > b) {
                res.dpTable[i][b] = skipVal;
            } else {
                res.dpTable[i][b] = std::max(skipVal, takeVal);
            }
            if (trace) {
                KnapsackTraceStep st;
                st.phase = KnapsackTraceStep::Phase::FillCell;
                st.itemIndex = i;
                st.budgetB = b;
                st.skipValue = skipVal;
                st.takeValue = takeVal;
                st.chosenValue = res.dpTable[i][b];
                st.tookItem = (takeVal > skipVal);
                trace->push_back(st);
            }
        }
    }

    res.maxBenefit = res.dpTable[n][budget];

    // Reconstruct selected items by backtracking table
    int currB = budget;
    for (int i = n; i >= 1; --i) {
        if (res.dpTable[i][currB] != res.dpTable[i - 1][currB]) {
            if (trace) {
                KnapsackTraceStep st;
                st.phase = KnapsackTraceStep::Phase::TracebackPick;
                st.itemIndex = i;
                st.budgetB = currB;
                st.skipValue = res.dpTable[i - 1][currB];
                st.takeValue = res.dpTable[i][currB];
                st.chosenValue = res.dpTable[i][currB];
                st.tookItem = true;
                trace->push_back(st);
            }
            res.selectedItems.push_back(items[i - 1]);
            res.totalCostUsed += items[i - 1].cost;
            currB -= items[i - 1].cost;
        } else if (trace) {
            KnapsackTraceStep st;
            st.phase = KnapsackTraceStep::Phase::TracebackSkip;
            st.itemIndex = i;
            st.budgetB = currB;
            st.skipValue = res.dpTable[i - 1][currB];
            st.takeValue = (items[i - 1].cost <= currB) ? (res.dpTable[i - 1][currB - items[i - 1].cost] + items[i - 1].benefit) : -1;
            st.chosenValue = res.dpTable[i][currB];
            st.tookItem = false;
            trace->push_back(st);
        }
    }
    std::reverse(res.selectedItems.begin(), res.selectedItems.end());

    auto endTime = std::chrono::high_resolution_clock::now();
    res.stats.executionTimeUs = std::chrono::duration<double, std::micro>(endTime - startTime).count();
    return res;
}

KnapsackResult KnapsackDP::solveExhaustive(const std::vector<PickupItem>& items, int budget) {
    auto startTime = std::chrono::high_resolution_clock::now();
    KnapsackResult res;
    res.stats.reset();

    if (budget < 0) {
        auto endTime = std::chrono::high_resolution_clock::now();
        res.stats.executionTimeUs = std::chrono::duration<double, std::micro>(endTime - startTime).count();
        return res;
    }

    for (const auto& item : items) {
        if (item.cost < 0) {
            auto endTime = std::chrono::high_resolution_clock::now();
            res.stats.executionTimeUs = std::chrono::duration<double, std::micro>(endTime - startTime).count();
            return res;
        }
    }
    if (!positiveBenefitSumFitsInt(items)) {
        auto endTime = std::chrono::high_resolution_clock::now();
        res.stats.executionTimeUs = std::chrono::duration<double, std::micro>(endTime - startTime).count();
        return res;
    }

    // Exhaustive verification is deliberately bounded to 20 items (2^20 subsets).
    // Never silently ignore higher-index items when a caller exceeds that bound.
    if (items.size() > 20) {
        auto endTime = std::chrono::high_resolution_clock::now();
        res.stats.executionTimeUs = std::chrono::duration<double, std::micro>(endTime - startTime).count();
        return res;
    }

    int n = static_cast<int>(items.size());
    if (n == 0) {
        auto endTime = std::chrono::high_resolution_clock::now();
        res.stats.executionTimeUs = std::chrono::duration<double, std::micro>(endTime - startTime).count();
        return res;
    }

    long long bestBenefit = 0;
    long long bestCost = 0;
    std::vector<PickupItem> bestItems;

    size_t totalSubsets = 1ULL << n;
    for (size_t mask = 0; mask < totalSubsets; ++mask) {
        res.stats.comparisons++;
        long long currCost = 0;
        long long currBenefit = 0;
        std::vector<PickupItem> currentSubset;

        for (int i = 0; i < n; ++i) {
            if (mask & (1ULL << i)) {
                currCost += items[i].cost;
                currBenefit += items[i].benefit;
                currentSubset.push_back(items[i]);
            }
        }

        if (currCost <= budget) {
            if (currBenefit > bestBenefit || (currBenefit == bestBenefit && currCost < bestCost)) {
                bestBenefit = currBenefit;
                bestCost = currCost;
                bestItems = currentSubset;
            }
        }
    }

    res.maxBenefit = static_cast<int>(bestBenefit);
    res.totalCostUsed = static_cast<int>(bestCost);
    res.selectedItems = bestItems;

    auto endTime = std::chrono::high_resolution_clock::now();
    res.stats.executionTimeUs = std::chrono::duration<double, std::micro>(endTime - startTime).count();
    return res;
}

} // namespace src

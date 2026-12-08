#include "algorithms/resources/GreedyPickup.hpp"
#include <algorithm>
#include <chrono>
#include <limits>

namespace src {

KnapsackResult GreedyPickup::solve(const std::vector<PickupItem>& items,
                                     int budget,
                                     std::vector<GreedyPickupTraceStep>* trace) {
    auto startTime = std::chrono::high_resolution_clock::now();
    KnapsackResult res;
    res.stats.reset();
    if (trace) trace->clear();

    if (items.empty() || budget < 0) {
        auto endTime = std::chrono::high_resolution_clock::now();
        res.stats.executionTimeUs = std::chrono::duration<double, std::micro>(endTime - startTime).count();
        return res;
    }

    std::vector<PickupItem> zeroCostItems;
    std::vector<PickupItem> positiveCostItems;
    long long possibleBenefit = 0;

    for (const auto& item : items) {
        if (item.cost < 0) {
            auto endTime = std::chrono::high_resolution_clock::now();
            res.stats.executionTimeUs = std::chrono::duration<double, std::micro>(endTime - startTime).count();
            return res;
        }
        if (item.benefit > 0) {
            possibleBenefit += item.benefit;
            if (possibleBenefit > std::numeric_limits<int>::max()) {
                auto endTime = std::chrono::high_resolution_clock::now();
                res.stats.executionTimeUs = std::chrono::duration<double, std::micro>(endTime - startTime).count();
                return res;
            }
        }
        if (item.cost == 0) {
            if (item.benefit > 0) {
                zeroCostItems.push_back(item);
            }
        } else if (item.cost > 0 && item.benefit > 0) {
            positiveCostItems.push_back(item);
        }
    }

    // Process zero-cost positive-benefit items first
    int remainingBudget = budget;
    for (const auto& item : zeroCostItems) {
        if (trace) {
            trace->push_back({item.id, item.name, 0, item.benefit, std::numeric_limits<double>::infinity(),
                              remainingBudget, remainingBudget, true});
        }
        res.selectedItems.push_back(item);
        res.maxBenefit += item.benefit;
    }

    // Sort positive-cost items by benefit-to-cost ratio descending
    // Tie-break deterministically by lower item ID
    // Explicit merge sort: the comparison count is then identical on every compiler and standard library
    // (std::stable_sort makes an implementation-defined number of comparisons).
    auto better = [&res](const PickupItem& a, const PickupItem& b) {
        res.stats.comparisons++;
        // Integer cross-products are exact; ties are broken deterministically by lower item ID.
        const long long lhs = static_cast<long long>(a.benefit) * b.cost;
        const long long rhs = static_cast<long long>(b.benefit) * a.cost;
        if (lhs != rhs) return lhs > rhs;
        return a.id < b.id;
    };
    {
        std::vector<PickupItem> buf(positiveCostItems.size());
        for (size_t width = 1; width < positiveCostItems.size(); width *= 2) {
            for (size_t lo = 0; lo < positiveCostItems.size(); lo += 2 * width) {
                const size_t mid = std::min(lo + width, positiveCostItems.size());
                const size_t hi = std::min(lo + 2 * width, positiveCostItems.size());
                size_t i = lo, j = mid, k = lo;
                while (i < mid && j < hi) buf[k++] = better(positiveCostItems[j], positiveCostItems[i]) ? positiveCostItems[j++] : positiveCostItems[i++];
                while (i < mid) buf[k++] = positiveCostItems[i++];
                while (j < hi) buf[k++] = positiveCostItems[j++];
            }
            positiveCostItems.swap(buf);
        }
    }

    // Greedily take items that fit
    for (const auto& item : positiveCostItems) {
        int before = remainingBudget;
        bool fits = (item.cost <= remainingBudget);
        if (fits) {
            res.selectedItems.push_back(item);
            res.maxBenefit += item.benefit;
            res.totalCostUsed += item.cost;
            remainingBudget -= item.cost;
        }
        if (trace) {
            double ratio = (item.cost > 0) ? (static_cast<double>(item.benefit) / item.cost) : 0.0;
            trace->push_back({item.id, item.name, item.cost, item.benefit, ratio, before, remainingBudget, fits});
        }
    }

    auto endTime = std::chrono::high_resolution_clock::now();
    res.stats.executionTimeUs = std::chrono::duration<double, std::micro>(endTime - startTime).count();
    return res;
}

GreedyComparisonResult GreedyPickup::compareWithDP(const std::vector<PickupItem>& items,
                                                   int budget,
                                                   std::vector<GreedyPickupTraceStep>* greedyTrace,
                                                   std::vector<KnapsackTraceStep>* dpTrace) {
    GreedyComparisonResult comp;
    comp.greedyResult = solve(items, budget, greedyTrace);
    comp.dpResult = KnapsackDP::solve(items, budget, dpTrace);

    if (comp.dpResult.maxBenefit > comp.greedyResult.maxBenefit) {
        comp.isGreedySuboptimal = true;
        comp.suboptimalityGap = comp.dpResult.maxBenefit - comp.greedyResult.maxBenefit;
    } else {
        comp.isGreedySuboptimal = false;
        comp.suboptimalityGap = 0.0;
    }

    return comp;
}

} // namespace src

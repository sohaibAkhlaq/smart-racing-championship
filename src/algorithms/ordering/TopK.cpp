#include "algorithms/ordering/TopK.hpp"
#include "core/BinaryMinHeap.hpp"
#include <chrono>
#include <algorithm>

namespace src {

// Comparator where "less" means WORSE racer, so worst racer is at min-heap root
struct WorstFirstComparator {
    bool operator()(const ChampionshipEntry& a, const ChampionshipEntry& b) const {
        return ChampionshipEntry::compare(b, a); // true if b is better than a, meaning a is worse
    }
};

std::vector<ChampionshipEntry> TopK::getTopK(const std::vector<ChampionshipEntry>& entries,
                                             int k,
                                             AlgorithmStats* stats,
                                             std::vector<SortStep>* trace) {
    auto startTime = std::chrono::high_resolution_clock::now();
    std::vector<ChampionshipEntry> result;
    if (trace) trace->clear();

    if (entries.empty() || k <= 0) {
        return result;
    }

    int effectiveK = std::min(k, static_cast<int>(entries.size()));
    BinaryMinHeap<ChampionshipEntry, WorstFirstComparator> heap;

    for (size_t idx = 0; idx < entries.size(); ++idx) {
        const auto& entry = entries[idx];
        if (stats) stats->comparisons++;
        bool changed = false;
        std::string note;
        if (heap.size() < static_cast<size_t>(effectiveK)) {
            heap.push(entry);
            changed = true;
            note = "Seed MinHeap(k=" + std::to_string(effectiveK) + "): push #" + std::to_string(entry.racerId) +
                   " (" + std::to_string(entry.totalPoints) + " pts)";
        } else {
            const ChampionshipEntry& worstInTopK = heap.top();
            int rootId = worstInTopK.racerId;
            if (stats) stats->comparisons++;
            if (ChampionshipEntry::compare(entry, worstInTopK)) {
                heap.pop();
                heap.push(entry);
                changed = true;
                note = "#" + std::to_string(entry.racerId) + " (" + std::to_string(entry.totalPoints) +
                       "p) beats root #" + std::to_string(rootId) + " -> REPLACE";
            } else {
                note = "#" + std::to_string(entry.racerId) + " (" + std::to_string(entry.totalPoints) +
                       "p) <= root #" + std::to_string(rootId) + " -> SKIP (pruned)";
            }
        }
        if (trace) {
            SortStep st;
            for (const auto& he : heap.data()) st.racerIds.push_back(he.racerId);
            st.idxA = static_cast<int>(idx);
            st.idxB = 0; // root index inside min-heap
            st.rangeL = 0;
            st.rangeR = effectiveK - 1;
            st.didSwap = changed;
            st.comparisons = stats ? stats->comparisons : static_cast<long long>(idx + 1);
            st.ops = heap.getOperations();
            st.note = note;
            trace->push_back(std::move(st));
        }
    }

    // Extract all k items (they come out worst to best)
    while (!heap.empty()) {
        result.push_back(heap.pop());
    }

    // Reverse to have best first
    std::reverse(result.begin(), result.end());
    if (trace) {
        SortStep st;
        for (const auto& he : result) st.racerIds.push_back(he.racerId);
        st.idxA = -1; st.idxB = -1; st.rangeL = 0; st.rangeR = effectiveK - 1;
        st.didSwap = true;
        st.comparisons = stats ? stats->comparisons : 0;
        st.ops = heap.getOperations();
        st.note = "Extracted & reversed exact Top-" + std::to_string(effectiveK) + " Podium!";
        trace->push_back(std::move(st));
    }

    if (stats) {
        stats->heapOperations = heap.getOperations();
        auto endTime = std::chrono::high_resolution_clock::now();
        stats->executionTimeUs = std::chrono::duration<double, std::micro>(endTime - startTime).count();
    }

    return result;
}

} // namespace src

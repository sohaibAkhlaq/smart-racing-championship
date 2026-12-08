#include "algorithms/ordering/QuickSort.hpp"
#include <chrono>
#include <algorithm>

namespace src {

namespace {
SortStep makeQuickStep(const std::vector<ChampionshipEntry>& arr, int a, int b, int l, int r,
                       bool didSwap, long long comps, long long swaps, const std::string& note) {
    SortStep st;
    st.racerIds.reserve(arr.size());
    for (const auto& e : arr) st.racerIds.push_back(e.racerId);
    st.idxA = a; st.idxB = b; st.rangeL = l; st.rangeR = r;
    st.didSwap = didSwap; st.comparisons = comps; st.ops = swaps;
    st.note = note;
    return st;
}
}

static void quickSort3Way(std::vector<ChampionshipEntry>& arr, int low, int high, AlgorithmStats* stats,
                          std::vector<SortStep>* trace, long long& swaps) {
    if (low >= high) return;

    // Median-of-three or middle pivot to avoid worst case on sorted data
    int mid = low + (high - low) / 2;
    std::swap(arr[low], arr[mid]);
    if (low != mid) ++swaps;
    ChampionshipEntry pivot = arr[low];

    int lt = low;      // arr[low..lt-1] are better than pivot
    int i = low + 1;   // arr[lt..i-1] are equal to pivot
    int gt = high;     // arr[gt+1..high] are worse than pivot

    if (trace) {
        trace->push_back(makeQuickStep(
            arr, low, gt, low, high, false, stats ? stats->comparisons : 0, swaps,
            "Pivot #" + std::to_string(pivot.racerId) + " partitions [" + std::to_string(low) + ".." + std::to_string(high) + "]"));
    }

    while (i <= gt) {
        if (stats) stats->comparisons++;
        if (ChampionshipEntry::compare(arr[i], pivot)) {
            int swapL = lt, swapI = i;
            // arr[i] is better than pivot, belongs in left partition
            std::swap(arr[lt++], arr[i++]);
            if (swapL != swapI) ++swaps;
            if (trace) {
                trace->push_back(makeQuickStep(
                    arr, swapL, swapI, low, high, true, stats ? stats->comparisons : 0, swaps,
                    "#" + std::to_string(arr[swapL].racerId) + " < pivot #" + std::to_string(pivot.racerId) + " -> move LEFT"));
            }
        } else {
            if (stats) stats->comparisons++;
            if (ChampionshipEntry::compare(pivot, arr[i])) {
                int swapI = i, swapG = gt;
                // arr[i] is worse than pivot, belongs in right partition
                std::swap(arr[i], arr[gt--]);
                if (swapI != swapG) ++swaps;
                if (trace) {
                    trace->push_back(makeQuickStep(
                        arr, swapI, swapG, low, high, true, stats ? stats->comparisons : 0, swaps,
                        "#" + std::to_string(arr[swapG].racerId) + " > pivot #" + std::to_string(pivot.racerId) + " -> move RIGHT"));
                }
            } else {
                // Equal to pivot
                if (trace) {
                    trace->push_back(makeQuickStep(
                        arr, lt, i, low, high, false, stats ? stats->comparisons : 0, swaps,
                        "#" + std::to_string(arr[i].racerId) + " == pivot (keep middle)"));
                }
                i++;
            }
        }
    }

    quickSort3Way(arr, low, lt - 1, stats, trace, swaps);
    quickSort3Way(arr, gt + 1, high, stats, trace, swaps);
}

void QuickSort::sort(std::vector<ChampionshipEntry>& entries, AlgorithmStats* stats, std::vector<SortStep>* trace) {
    if (trace) trace->clear();
    if (entries.size() <= 1) return;
    auto startTime = std::chrono::high_resolution_clock::now();

    long long swaps = 0;
    if (trace) {
        trace->push_back(makeQuickStep(entries, -1, -1, 0, static_cast<int>(entries.size()) - 1,
                                       false, 0, 0, "Initial unsorted array (3-way DNF pivot)"));
    }
    quickSort3Way(entries, 0, static_cast<int>(entries.size()) - 1, stats, trace, swaps);

    if (stats) {
        auto endTime = std::chrono::high_resolution_clock::now();
        stats->executionTimeUs = std::chrono::duration<double, std::micro>(endTime - startTime).count();
    }
}

} // namespace src

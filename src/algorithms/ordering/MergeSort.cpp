#include "algorithms/ordering/MergeSort.hpp"
#include <chrono>

namespace src {

namespace {
SortStep makeSortStep(const std::vector<ChampionshipEntry>& arr, int a, int b, int l, int r,
                      bool didSwap, long long comps, long long ops, const std::string& note) {
    SortStep st;
    st.racerIds.reserve(arr.size());
    for (const auto& e : arr) st.racerIds.push_back(e.racerId);
    st.idxA = a; st.idxB = b; st.rangeL = l; st.rangeR = r;
    st.didSwap = didSwap; st.comparisons = comps; st.ops = ops;
    st.note = note;
    return st;
}
}

static void merge(std::vector<ChampionshipEntry>& arr, int left, int mid, int right,
                  std::vector<ChampionshipEntry>& temp, AlgorithmStats* stats,
                  std::vector<SortStep>* trace, long long& ops) {
    int i = left;
    int j = mid + 1;
    int k = left;

    while (i <= mid && j <= right) {
        if (stats) stats->comparisons++;
        bool takeRight = ChampionshipEntry::compare(arr[j], arr[i]);
        if (trace) {
            trace->push_back(makeSortStep(
                arr, i, j, left, right, false,
                stats ? stats->comparisons : 0, ops,
                "Compare #" + std::to_string(arr[i].racerId) + " vs #" + std::to_string(arr[j].racerId) +
                " -> pick #" + std::to_string(takeRight ? arr[j].racerId : arr[i].racerId)));
        }
        // Stable merge: take left element if right is not strictly better
        if (takeRight) {
            temp[k++] = arr[j++];
        } else {
            temp[k++] = arr[i++];
        }
    }

    while (i <= mid) {
        temp[k++] = arr[i++];
    }
    while (j <= right) {
        temp[k++] = arr[j++];
    }

    for (int p = left; p <= right; ++p) {
        arr[p] = temp[p];
        ++ops;
    }
    if (trace) {
        trace->push_back(makeSortStep(
            arr, left, right, left, right, true,
            stats ? stats->comparisons : 0, ops,
            "Merged sorted run [" + std::to_string(left) + ".." + std::to_string(right) + "]"));
    }
}

static void mergeSortHelper(std::vector<ChampionshipEntry>& arr, int left, int right,
                            std::vector<ChampionshipEntry>& temp, AlgorithmStats* stats,
                            std::vector<SortStep>* trace, long long& ops) {
    if (left >= right) return;
    int mid = left + (right - left) / 2;
    mergeSortHelper(arr, left, mid, temp, stats, trace, ops);
    mergeSortHelper(arr, mid + 1, right, temp, stats, trace, ops);
    merge(arr, left, mid, right, temp, stats, trace, ops);
}

void MergeSort::sort(std::vector<ChampionshipEntry>& entries, AlgorithmStats* stats, std::vector<SortStep>* trace) {
    if (trace) trace->clear();
    if (entries.size() <= 1) return;
    auto startTime = std::chrono::high_resolution_clock::now();

    std::vector<ChampionshipEntry> temp(entries.size());
    long long ops = 0;
    if (trace) {
        trace->push_back(makeSortStep(entries, -1, -1, 0, static_cast<int>(entries.size()) - 1,
                                      false, 0, 0, "Initial unsorted array (split recursively)"));
    }
    mergeSortHelper(entries, 0, static_cast<int>(entries.size()) - 1, temp, stats, trace, ops);

    if (stats) {
        auto endTime = std::chrono::high_resolution_clock::now();
        stats->executionTimeUs = std::chrono::duration<double, std::micro>(endTime - startTime).count();
    }
}

} // namespace src

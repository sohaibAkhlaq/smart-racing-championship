#include "algorithms/ordering/HeapSort.hpp"
#include <chrono>
#include <algorithm>

namespace src {

namespace {
SortStep makeHeapStep(const std::vector<ChampionshipEntry>& arr, int a, int b, int l, int r,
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

// Min-heap sift down (worst element at root)
static void siftDownMin(std::vector<ChampionshipEntry>& arr, int n, int i, AlgorithmStats* stats,
                        std::vector<SortStep>* trace, long long& swaps) {
    while (true) {
        int left = 2 * i + 1;
        int right = 2 * i + 2;
        int worst = i;

        if (left < n) {
            if (stats) stats->comparisons++;
            // If arr[worst] is BETTER than arr[left], arr[left] is worse!
            if (ChampionshipEntry::compare(arr[worst], arr[left])) {
                worst = left;
            }
        }

        if (right < n) {
            if (stats) stats->comparisons++;
            if (ChampionshipEntry::compare(arr[worst], arr[right])) {
                worst = right;
            }
        }

        if (worst != i) {
            std::swap(arr[i], arr[worst]);
            ++swaps;
            if (trace) {
                trace->push_back(makeHeapStep(
                    arr, i, worst, 0, n - 1, true, stats ? stats->comparisons : 0, swaps,
                    "SiftDown swap idx " + std::to_string(i) + " <-> " + std::to_string(worst)));
            }
            i = worst;
        } else {
            if (trace && left < n) {
                trace->push_back(makeHeapStep(
                    arr, i, left, 0, n - 1, false, stats ? stats->comparisons : 0, swaps,
                    "Heap property holds at node " + std::to_string(i)));
            }
            break;
        }
    }
}

void HeapSort::sort(std::vector<ChampionshipEntry>& entries, AlgorithmStats* stats, std::vector<SortStep>* trace) {
    if (trace) trace->clear();
    int n = static_cast<int>(entries.size());
    if (n <= 1) return;
    auto startTime = std::chrono::high_resolution_clock::now();

    long long swaps = 0;
    if (trace) {
        trace->push_back(makeHeapStep(entries, -1, -1, 0, n - 1, false, 0, 0, "Phase 1: Build min-heap bottom-up O(n)"));
    }

    // 1. Build min-heap (bottom-up heapify in O(n))
    for (int i = n / 2 - 1; i >= 0; --i) {
        siftDownMin(entries, n, i, stats, trace, swaps);
    }

    // 2. Extract elements one by one from end to start
    for (int i = n - 1; i > 0; --i) {
        std::swap(entries[0], entries[i]); // Move worst remaining to position i
        ++swaps;
        if (trace) {
            trace->push_back(makeHeapStep(
                entries, 0, i, 0, i - 1, true, stats ? stats->comparisons : 0, swaps,
                "Extract root (#" + std::to_string(entries[i].racerId) + ") -> lock slot " + std::to_string(i)));
        }
        siftDownMin(entries, i, 0, stats, trace, swaps);
    }

    if (stats) {
        auto endTime = std::chrono::high_resolution_clock::now();
        stats->executionTimeUs = std::chrono::duration<double, std::micro>(endTime - startTime).count();
    }
}

} // namespace src

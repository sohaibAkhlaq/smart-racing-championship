#pragma once

#include "core/Types.hpp"
#include <vector>

namespace src {

class QuickSort {
public:
    static void sort(std::vector<ChampionshipEntry>& entries,
                     AlgorithmStats* stats = nullptr,
                     std::vector<SortStep>* trace = nullptr);
};

} // namespace src

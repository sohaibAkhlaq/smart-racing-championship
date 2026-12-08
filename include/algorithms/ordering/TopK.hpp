#pragma once

#include "core/Types.hpp"
#include <vector>

namespace src {

class TopK {
public:
    static std::vector<ChampionshipEntry> getTopK(const std::vector<ChampionshipEntry>& entries,
                                                  int k,
                                                  AlgorithmStats* stats = nullptr,
                                                  std::vector<SortStep>* trace = nullptr);
};

} // namespace src

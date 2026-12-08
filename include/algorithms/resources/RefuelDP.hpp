#pragma once

#include "core/Types.hpp"
#include <vector>
#include <string>

namespace src {

struct RouteStop {
    int stationId{-1};
    std::string name;
    bool isStation{true};
    int fuelNeededToNext{0}; // Discrete fuel units needed to reach stop j+1
};

struct RefuelChoiceOption {
    int purchaseAmount{0};
    int nextFuel{0};
    bool feasible{false};
    double futureDelay{0.0};
    double totalDelay{0.0};
};

struct RefuelTraceStep {
    bool isBackwardStage{false};
    int stopIndex{0};
    std::string stopName;
    bool isStation{false};
    int arrivalFuel{0};
    int legBurn{0};
    int chosenPurchase{0};
    double bestTotalDelay{0.0};
    std::vector<RefuelChoiceOption> options;
    std::vector<double> dpRow; // dp[stopIndex][0..tankCapacity]
};

struct RefuelPlan {
    bool feasible{false};
    double minTotalStopTime{0.0};
    std::vector<int> fuelPurchasedAtStop; // Amount to buy at each stop j
    AlgorithmStats stats;
};

class RefuelDP {
public:
    static RefuelPlan computePlan(const std::vector<RouteStop>& stops,
                                  int tankCapacity = 100,
                                  int startingFuel = 100,
                                  int maxPurchasePerStop = 40,
                                  double fixedStopDelay = 3.0,
                                  std::vector<RefuelTraceStep>* trace = nullptr);
};

} // namespace src

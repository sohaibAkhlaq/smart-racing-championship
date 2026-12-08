#include "algorithms/resources/RefuelDP.hpp"
#include <chrono>
#include <algorithm>
#include <limits>
#include <cmath>

namespace src {

RefuelPlan RefuelDP::computePlan(const std::vector<RouteStop>& stops,
                                 int tankCapacity,
                                 int startingFuel,
                                 int maxPurchasePerStop,
                                 double fixedStopDelay,
                                 std::vector<RefuelTraceStep>* trace) {
    auto startTime = std::chrono::high_resolution_clock::now();
    RefuelPlan plan;
    plan.stats.reset();
    if (trace) trace->clear();

    // Input validation: reject negative capacity, fuel, delays, or consumption
    if (tankCapacity < 0 || startingFuel < 0 || startingFuel > tankCapacity ||
        maxPurchasePerStop < 0 || fixedStopDelay < 0.0 || !std::isfinite(fixedStopDelay)) {
        plan.feasible = false;
        auto endTime = std::chrono::high_resolution_clock::now();
        plan.stats.executionTimeUs = std::chrono::duration<double, std::micro>(endTime - startTime).count();
        return plan;
    }

    for (const auto& s : stops) {
        if (s.fuelNeededToNext < 0) {
            plan.feasible = false;
            auto endTime = std::chrono::high_resolution_clock::now();
            plan.stats.executionTimeUs = std::chrono::duration<double, std::micro>(endTime - startTime).count();
            return plan;
        }
    }

    int m = static_cast<int>(stops.size());
    if (m == 0) {
        // An empty stop list does not describe a route to validate.
        plan.feasible = false;
        auto endTime = std::chrono::high_resolution_clock::now();
        plan.stats.executionTimeUs = std::chrono::duration<double, std::micro>(endTime - startTime).count();
        return plan;
    }

    const double INF = std::numeric_limits<double>::infinity();

    // dp[j][f] = min additional stop time from stop j onwards arriving with fuel f
    // Backward DP: from destination back to start
    std::vector<std::vector<double>> dp(m, std::vector<double>(tankCapacity + 1, INF));
    std::vector<std::vector<int>> bestA(m, std::vector<int>(tankCapacity + 1, 0));

    // Base case at destination (stop m-1): zero additional stop time for any f >= 0
    for (int f = 0; f <= tankCapacity; ++f) {
        dp[m - 1][f] = 0.0;
        plan.stats.dpCells++;
    }
    if (trace) {
        RefuelTraceStep st;
        st.isBackwardStage = true;
        st.stopIndex = m - 1;
        st.stopName = stops[m - 1].name;
        st.isStation = stops[m - 1].isStation;
        st.legBurn = 0;
        st.dpRow = dp[m - 1];
        trace->push_back(std::move(st));
    }

    // Backward transitions from m-2 down to 0
    for (int j = m - 2; j >= 0; --j) {
        int d_j = stops[j].fuelNeededToNext;
        bool isStation = stops[j].isStation;

        for (int f = 0; f <= tankCapacity; ++f) {
            plan.stats.dpCells++;
            double bestTime = INF;
            int bestPurchase = 0;

            int maxBuy = isStation ? std::min(tankCapacity - f, maxPurchasePerStop) : 0;

            for (int a = 0; a <= maxBuy; ++a) {
                int fuelAvailable = f + a;
                if (fuelAvailable >= d_j) {
                    int remainingFuel = fuelAvailable - d_j;
                    remainingFuel = std::min(remainingFuel, tankCapacity);
                    double costAtJ = (a > 0) ? fixedStopDelay : 0.0;
                    double totalTime = costAtJ + dp[j + 1][remainingFuel];

                    if (totalTime < bestTime) {
                        bestTime = totalTime;
                        bestPurchase = a;
                    }
                }
            }

            dp[j][f] = bestTime;
            bestA[j][f] = bestPurchase;
        }
        if (trace) {
            RefuelTraceStep st;
            st.isBackwardStage = true;
            st.stopIndex = j;
            st.stopName = stops[j].name;
            st.isStation = isStation;
            st.legBurn = d_j;
            st.dpRow = dp[j];
            trace->push_back(std::move(st));
        }
    }

    int currentFuel = startingFuel;
    if (std::isfinite(dp[0][currentFuel])) {
        plan.feasible = true;
        plan.minTotalStopTime = dp[0][currentFuel];
        plan.fuelPurchasedAtStop.resize(m, 0);

        // Forward reconstruction
        int f = currentFuel;
        for (int j = 0; j < m - 1; ++j) {
            int a = bestA[j][f];
            plan.fuelPurchasedAtStop[j] = a;
            if (trace) {
                RefuelTraceStep st;
                st.isBackwardStage = false;
                st.stopIndex = j;
                st.stopName = stops[j].name;
                st.isStation = stops[j].isStation;
                st.arrivalFuel = f;
                st.legBurn = stops[j].fuelNeededToNext;
                st.chosenPurchase = a;
                st.bestTotalDelay = dp[j][f];
                st.dpRow = dp[j];
                int d_j = stops[j].fuelNeededToNext;
                int maxBuy = stops[j].isStation ? std::min(tankCapacity - f, maxPurchasePerStop) : 0;
                std::vector<int> sampleAmts = {0};
                for (int cand = 1; cand <= maxBuy; ++cand) {
                    int availPrev = f + cand - 1;
                    int availCurr = f + cand;
                    bool justCrossedLeg = (availPrev < d_j && availCurr >= d_j);
                    bool regimeChanged = false;
                    if (availPrev >= d_j && availCurr >= d_j) {
                        int remP = std::min(tankCapacity, availPrev - d_j);
                        int remC = std::min(tankCapacity, availCurr - d_j);
                        regimeChanged = (std::abs(dp[j + 1][remP] - dp[j + 1][remC]) > 1e-6);
                    }
                    if (cand == a || cand == maxBuy || justCrossedLeg || regimeChanged || cand % 10 == 0) {
                        if (std::find(sampleAmts.begin(), sampleAmts.end(), cand) == sampleAmts.end()) {
                            sampleAmts.push_back(cand);
                        }
                    }
                }
                if (sampleAmts.size() > 8) {
                    std::vector<int> compact;
                    for (int idx = 0; idx < static_cast<int>(sampleAmts.size()); ++idx) {
                        int v = sampleAmts[idx];
                        if (v == 0 || v == a || v == maxBuy || compact.size() < 6) {
                            if (std::find(compact.begin(), compact.end(), v) == compact.end()) compact.push_back(v);
                        }
                    }
                    std::sort(compact.begin(), compact.end());
                    sampleAmts.swap(compact);
                }
                for (int cand : sampleAmts) {
                    RefuelChoiceOption opt;
                    opt.purchaseAmount = cand;
                    int avail = f + cand;
                    if (avail >= d_j) {
                        int nextF = std::min(tankCapacity, avail - d_j);
                        opt.nextFuel = nextF;
                        opt.futureDelay = dp[j + 1][nextF];
                        opt.totalDelay = ((cand > 0) ? fixedStopDelay : 0.0) + opt.futureDelay;
                        opt.feasible = std::isfinite(opt.totalDelay);
                    } else {
                        opt.nextFuel = avail - d_j;
                        opt.feasible = false;
                        opt.futureDelay = INF;
                        opt.totalDelay = INF;
                    }
                    st.options.push_back(opt);
                }
                trace->push_back(std::move(st));
            }
            int nextF = f + a - stops[j].fuelNeededToNext;
            f = std::clamp(nextF, 0, tankCapacity);
        }
    } else {
        plan.feasible = false;
    }

    auto endTime = std::chrono::high_resolution_clock::now();
    plan.stats.executionTimeUs = std::chrono::duration<double, std::micro>(endTime - startTime).count();
    return plan;
}

} // namespace src

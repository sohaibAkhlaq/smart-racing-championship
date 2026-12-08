#pragma once

#include "core/TrackGraph.hpp"
#include "core/Types.hpp"
#include "core/BinaryMinHeap.hpp"
#include "core/CircuitLoader.hpp"
#include "algorithms/resources/KnapsackDP.hpp"
#include "algorithms/resources/GreedyPickup.hpp"
#include "algorithms/resources/RefuelDP.hpp"
#include <vector>
#include <string>
#include <functional>
#include <unordered_set>
#include <unordered_map>
#include <array>

namespace src {

struct RaceNotification {
    double time{0.0};
    std::string message;
    std::string type; // "event", "lap", "finish", "warning"
};

struct CheckpointLapState {
    int lastRacerId{0};
    int clearedCount{0};
    double lastClearTime{-1.0};
    std::vector<int> clearedByIds;
};

struct CheckpointVisualInfo {
    bool visible{false};
    bool isPrimaryNext{false};
    int lastRacerId{0};
    int clearedCount{0};
    int totalActiveRacers{4};
    std::vector<int> clearedByIds;
};

class RaceEngine {
public:
    RaceEngine() = default;

    void initializeRace(const CircuitInfo& circuit,
                        int lapCount = 3,
                        RoutingPreset playerPreset = RoutingPreset::Balanced,
                        const PresetWeights& weights = PresetWeights(),
                        const CostNormalization& norm = CostNormalization());

    void update(double dt);
    bool cancelScheduledEvent(int eventId);

    // Human player control
    void activatePlayerNitro();
    void setPlayerDesiredPreset(RoutingPreset preset);
    void setAllPresetWeights(const PresetWeights& balanced,
                             const PresetWeights& speed,
                             const PresetWeights& economy,
                             const PresetWeights& safety);

    // Getters for rendering & state
    double getCurrentTime() const { return currentTime_; }
    bool isRaceOver() const { return raceOver_; }
    // Print the routing decision log to the terminal when a race ends (on by default; tests switch it off).
    void setDecisionLogPrinting(bool on) { printDecisionLog_ = on; }
    const std::vector<std::string>& getDecisionLog() const { return decisionLog_; }
    const std::vector<Racer>& getRacers() const { return racers_; }
    const Racer* getPlayer() const;
    const TrackGraph& getGraph() const { return circuit_.graph; }
    TrackGraph& getGraphMutable() { return circuit_.graph; }
    const CircuitInfo& getCircuitInfo() const { return circuit_; }
    const std::vector<RaceNotification>& getNotifications() const { return notifications_; }
    const std::vector<RaceResult>& getResults() const { return results_; }
    CheckpointVisualInfo getCheckpointVisualInfo(int checkpointOrder) const;

    struct LiveResourceOptimization {
        int detourBudgetMeters{250};
        KnapsackResult dpPlan;
        KnapsackResult greedyPlan;
        RefuelPlan refuelPlan;
    };
    const LiveResourceOptimization& getLiveResourceOptimization() const { return resourceOpt_; }

    void addNotification(const std::string& msg, const std::string& type = "info");

private:
    CircuitInfo circuit_;
    int totalLaps_{3};
    RoutingPreset playerPreset_{RoutingPreset::Balanced};
    PresetWeights weights_;
    PresetWeights wBalanced_{0.25, 0.35, 0.20, 0.10, 0.10};
    PresetWeights wSpeed_{0.10, 0.70, 0.05, 0.10, 0.05};
    PresetWeights wEconomy_{0.15, 0.15, 0.55, 0.10, 0.05};
    PresetWeights wSafety_{0.10, 0.15, 0.10, 0.35, 0.30};
    CostNormalization norm_;

    const PresetWeights& getWeightsForPreset(RoutingPreset preset) const;

    double currentTime_{0.0};
    bool raceOver_{false};
    bool dnfRecorded_{false};

    // Road open/closed state is DERIVED from independent per-event effects (Section 4.5):
    //   Blocked if any blocking effect is active; else Open if any forced-open effect is active; else the base status.
    // Expiring one effect therefore never erases another effect that is still active on the same edge.
    std::unordered_map<int, EdgeStatus> edgeBaseStatus_;
    std::unordered_map<int, int> edgeBlockCount_;
    std::unordered_map<int, int> edgeOpenCount_;
    std::unordered_map<int, std::pair<int, bool>> edgeEffectOwner_; // eventId -> (edgeId, isBlocking)
    void beginEdgeEffect(int edgeId, int eventId, bool blocking);
    void endEdgeEffect(int eventId);
    void refreshEdgeStatus(int edgeId);

    // Routing decision audit log: queue contents, distances, picked vertex and chosen path for every decision.
    // Collected during the race and printed to the terminal once the race is over.
    std::vector<std::string> decisionLog_;
    bool logDumped_{false};
    bool printDecisionLog_{true};
    std::string timeTag() const;
    void logRaw(const std::string& msg);
    void logRouteResult(const Racer& r, const PathResult& res);
    void logStationChoice(const Racer& r, int stationId, const PathResult& pStation);
    void dumpDecisionLog() const;
    static const char* algoNameFor(const Racer& r);
    // Nitro may be activated only when the car can afford the doubled fuel for the road it is on.
    bool nitroAffordable(const Racer& r) const;
    // Fraction of the tank below which a racer seeks/uses a fuel station (0.25 for all, 0.40 for a human on Economy).
    double refuelThreshold(const Racer& racer) const;
    void recordDnfResults();
    int insertionCounter_{0};

    std::vector<Racer> racers_;
    std::vector<RaceResult> results_;
    std::vector<RaceNotification> notifications_;
    LiveResourceOptimization resourceOpt_;

    BinaryMinHeap<RaceEventRecord, std::less<RaceEventRecord>> eventQueue_;
    std::unordered_set<int> cancelledEventIds_;
    std::unordered_map<int, std::array<CheckpointLapState, 11>> lapCheckpoints_;

    void updateLiveResourceOptimization();
    void recordCheckpointCleared(int lap, int checkpointOrder, int racerId);
    void setupRacers();
    void processDueEvents();
    void updateRacer(Racer& racer, double dt);
    void routeRacerToNextGoal(Racer& racer);
    void computeLookaheadVertex(Racer& racer);
    void updateRacerVisualKinematics(Racer& racer, double dt);
    void computeGuidePointAndAngle(const Racer& racer, double& outX, double& outY, double& outAngle) const;
    void handleRacerArrivalAtVertex(Racer& racer, int vertexId);
    void applyDetourOrRecovery(Racer& racer);
};

} // namespace src

#pragma once

#include <string>
#include <vector>
#include <limits>
#include <cmath>
#include <chrono>
#include <algorithm>

namespace src {

enum class VertexType {
    Start,
    Finish,
    Checkpoint,
    Intersection,
    FuelStation,
    NitroPickup,
    DeadEnd
};

enum class EdgeStatus {
    Open,
    Blocked,
    Restricted
};

enum class RoutingPreset {
    Balanced,
    Speed,
    Economy,
    Safety
};

enum class RacerStrategy {
    Human,
    Opponent1_MainRoute,
    Opponent2_Shortcut,
    Opponent3_MinDistance
};

enum class EventType {
    RoadBlockage,
    ShortcutToggle,
    OilSpill,
    SpeedRestriction,
    FuelStationToggle,
    NitroBoosterToggle,
    CancelEvent // scripted: cancels a scheduled event (targetId = its eventId) that has not yet fired
};

struct PresetWeights {
    double w_d{0.25};
    double w_t{0.35};
    double w_f{0.20};
    double w_r{0.10};
    double w_o{0.10};
};

struct CostNormalization {
    double refDistance{100.0};  // metres: median edge length over the three circuits
    double refTime{2.0};        // seconds: median edge base time
    double refFuel{1.0};        // fuel units: median edge fuel cost (0.9)
    double refDifficulty{2.0};   // median edge difficulty (scale 1..5)
    double refObstacle{4.0};     // one oil-spill obstacle penalty = 1.0
};

struct Vertex {
    int id{0};
    std::string name;
    double x{0.0};
    double y{0.0};
    VertexType type{VertexType::Intersection};
    int checkpointOrder{-1}; // 1..10 for mandatory checkpoints, -1 otherwise
    bool active{true};
    std::string patchSprite;
    float patchRotation{0.0f};
    float patchScale{1.0f};
};

struct Edge {
    int id{0};
    int from{0};
    int to{0};
    double distance{0.0};
    double baseTime{0.0};
    double fuelCost{0.0};
    int difficulty{1}; // 1 to 5
    EdgeStatus status{EdgeStatus::Open};
    bool isShortcut{false};
    bool directed{false};
    // Traffic data (from the circuit file, not hard-coded): 0 = ordinary road; 1,2,... = roundabout ring id.
    int roundaboutId{0};
    // -1 = two-way; otherwise the only vertex a car may enter this road from (one-way ring road).
    int oneWayFrom{-1};
};

struct ActiveEffect {
    int eventId{0};
    EventType type{EventType::OilSpill};
    int targetId{0};
    bool isEdgeTarget{true};
    bool previousVertexActive{true};
    bool appliedVertexActive{true};
    int insertionSequence{0};
    double expiryTime{0.0};
    int difficultyPenalty{0};
    double speedCap{1.0}; // multiplier, e.g. 0.6
};

struct AlgorithmStats {
    long long visitedNodes{0};
    long long expandedNodes{0};
    long long relaxedEdges{0};
    long long heapOperations{0};
    long long comparisons{0};
    long long dpCells{0};
    double executionTimeUs{0.0};

    void reset() {
        visitedNodes = 0;
        expandedNodes = 0;
        relaxedEdges = 0;
        heapOperations = 0;
        comparisons = 0;
        dpCells = 0;
        executionTimeUs = 0.0;
    }
};

// One expansion step of a search, recorded INSIDE the production algorithm (opt-in) so the Algorithm Lab
// can replay exactly what the gameplay implementation did, with cumulative counters at that step.
// One queued vertex at a step: dist = cost from the source (Dijkstra/A*: g; BFS: hops), key = queue priority (A*: f).
struct FrontierEntry {
    int vertexId{-1};
    double dist{0.0};
    double key{0.0};
};

inline void sortFrontier(std::vector<FrontierEntry>& f) {
    std::sort(f.begin(), f.end(), [](const FrontierEntry& a, const FrontierEntry& b) {
        if (a.key != b.key) return a.key < b.key;
        return a.vertexId < b.vertexId;
    });
}

struct SearchStep {
    int vertexId{-1};
    long long expanded{0};
    long long relaxed{0};
    long long heapOps{0};
    double pickedDist{0.0};                 // distance of the vertex that was picked
    double pickedKey{0.0};                  // priority key of the picked vertex (A*: f = g+h)
    int pickedFrom{-1};                     // predecessor vertex (-1 for root)
    int pickedEdgeId{-1};                   // road edge traversed to reach vertexId
    std::vector<FrontierEntry> frontier;    // queue/stack contents AFTER the pick
};

struct SortStep {
    std::vector<int> racerIds; // current permutation / heap racer IDs
    int idxA{-1};              // highlighted index A
    int idxB{-1};              // highlighted index B (e.g. pivot / child / right element)
    int rangeL{-1};            // active subarray left bound
    int rangeR{-1};            // active subarray right bound
    bool didSwap{false};       // whether elements were swapped/moved at this step
    long long comparisons{0};
    long long ops{0};
    std::string note;          // decision summary
};

// Trace recording is off by default so timed benchmarks and gameplay pay nothing for it.
inline bool& searchTraceEnabled() {
    static bool enabled = false;
    return enabled;
}

struct PathResult {
    bool found{false};
    std::vector<int> path;       // Sequence of vertex IDs
    std::vector<int> edgeIds;    // Sequence of edge IDs traversed
    double scalarCost{0.0};
    double distance{0.0};
    double estimatedTime{0.0};
    double estimatedFuel{0.0};
    AlgorithmStats stats;
    std::vector<SearchStep> trace; // filled only while searchTraceEnabled()
};

struct RaceEventRecord {
    int eventId{0};
    EventType type{EventType::RoadBlockage};
    double triggerTime{0.0};
    int priority{1}; // 1 (highest) to 6 (lowest)
    int insertionSequence{0};
    int targetId{0};
    bool isEdgeTarget{true};
    double duration{0.0};
    bool cancelled{false};
    bool isExpiry{false}; // Internal queue record for deterministic temporary-effect expiry.

    // Min-heap ordering: earliest triggerTime -> lowest priority -> lowest insertionSequence
    bool operator>(const RaceEventRecord& other) const {
        return other < *this;
    }

    bool operator<(const RaceEventRecord& other) const {
        // Invalid NaN times are ordered after valid events so the comparator
        // remains a strict weak ordering even before input validation rejects them.
        const bool thisNaN = std::isnan(triggerTime);
        const bool otherNaN = std::isnan(other.triggerTime);
        if (thisNaN != otherNaN) return !thisNaN;
        if (triggerTime != other.triggerTime) {
            return triggerTime < other.triggerTime;
        }
        if (priority != other.priority) {
            return priority < other.priority;
        }
        return insertionSequence < other.insertionSequence;
    }
};

struct RaceResult {
    int raceId{1};
    int racerId{0};
    std::string racerName;
    int finishPosition{1};
    double finishTime{0.0};
    double fastestLap{std::numeric_limits<double>::infinity()};
    int bonusPoints{0};
    int pointsAwarded{0};
    bool isDNF{false};
    int lapsCompleted{0};
    int checkpointsCompleted{0};
};

struct ChampionshipEntry {
    int racerId{0};
    std::string name;
    int totalPoints{0};
    int wins{0};
    int sumOfFinishPositions{0};
    double bestFastestLap{std::numeric_limits<double>::infinity()};

    // Section 4.6 Championship Comparator:
    // 1. Higher total points
    // 2. Higher wins
    // 3. Lower sum of finishing positions
    // 4. Lower best fastest lap
    // 5. Lower racer ID
    static bool compare(const ChampionshipEntry& a, const ChampionshipEntry& b) {
        if (a.totalPoints != b.totalPoints) {
            return a.totalPoints > b.totalPoints;
        }
        if (a.wins != b.wins) {
            return a.wins > b.wins;
        }
        if (a.sumOfFinishPositions != b.sumOfFinishPositions) {
            return a.sumOfFinishPositions < b.sumOfFinishPositions;
        }
        const double aLap = std::isnan(a.bestFastestLap)
            ? std::numeric_limits<double>::infinity() : a.bestFastestLap;
        const double bLap = std::isnan(b.bestFastestLap)
            ? std::numeric_limits<double>::infinity() : b.bestFastestLap;
        if (aLap != bLap) {
            return aLap < bLap;
        }
        return a.racerId < b.racerId;
    }
};

struct Racer {
    int id{0};
    std::string name;
    bool isHuman{false};
    RacerStrategy strategy{RacerStrategy::Human};
    std::string carSprite{"car_red"};
    
    // Physical state along graph
    int currentVertex{0};
    int nextTargetVertex{0};
    int currentEdgeId{-1};
    double edgeProgress{0.0}; // 0.0 to 1.0 along current edge
    double speed{0.0};
    double maxSpeed{80.0};

    // Resources
    double fuel{100.0};
    double maxFuel{100.0};
    int nitroCharges{2};
    int maxNitro{3};
    bool nitroActive{false};
    double nitroTimer{0.0};

    // Pit stop dwell state (Section 4.3 fixed stop delay)
    bool inPitStop{false};
    double pitStopDwellTimer{0.0};

    // Lap & Checkpoint progress
    int currentLap{1};
    int totalLaps{3};
    int nextCheckpointOrder{1}; // 1 to 10
    int totalCheckpointsPassed{0};
    double currentLapTime{0.0};
    double bestLapTime{std::numeric_limits<double>::infinity()};
    double totalRaceTime{0.0};

    // Routing & State
    bool finished{false};
    bool isDNF{false};
    // Stranded (no legal route): the car waits at its vertex until a route reopens. Time keeps counting.
    bool waiting{false};
    double waitTimer{0.0};
    // Elapsed race time at which the racer last cleared a checkpoint (ranking key for unfinished racers).
    double lastProgressTime{0.0};
    // Shortcut Fox loop protection: each designated shortcut is entered at most once per lap.
    std::vector<int> shortcutsUsedThisLap;
    std::string dnfReason;
    std::vector<int> plannedPath;
    int pathIndex{0};

    // Opponent 1 Detour memory
    std::vector<int> fixedDetourPath;

    // Realistic driving & smooth steering visual state
    int lastTraversedEdgeId{-1};
    int previousVertex{-1};
    int lookaheadVertex{-1};
    double displayX{0.0};
    double displayY{0.0};
    double displayAngle{0.0};
    double currentDisplaySpeed{0.0};
    bool displayInitialized{false};
};


} // namespace src

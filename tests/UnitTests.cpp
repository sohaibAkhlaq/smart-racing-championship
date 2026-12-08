#include "core/TrackGraph.hpp"
#include "core/Types.hpp"
#include "algorithms/graph/BFS.hpp"
#include "algorithms/graph/DFS.hpp"
#include "algorithms/graph/Dijkstra.hpp"
#include "algorithms/graph/AStar.hpp"
#include "algorithms/graph/PrimMST.hpp"
#include "algorithms/graph/BacktrackingGenerator.hpp"
#include "algorithms/resources/KnapsackDP.hpp"
#include "algorithms/resources/GreedyPickup.hpp"
#include "algorithms/resources/RefuelDP.hpp"
#include "algorithms/ordering/MergeSort.hpp"
#include "algorithms/ordering/QuickSort.hpp"
#include "algorithms/ordering/HeapSort.hpp"
#include "algorithms/ordering/TopK.hpp"
#include "core/BinaryMinHeap.hpp"
#include "core/CircuitLoader.hpp"
#include "core/RaceEngine.hpp"

#include <iostream>
#include <cassert>
#include <vector>
#include <cmath>
#include <random>
#include <string>
#include <stdexcept>
#include <algorithm>
#include <map>
#include <set>
#include <limits>

using namespace src;

void testBinaryMinHeap() {
    std::cout << "[TEST] BinaryMinHeap: Insertion, Extraction, Peeking, Ordering... ";
    BinaryMinHeap<int> heap;
    assert(heap.empty());

    heap.push(42);
    heap.push(10);
    heap.push(50);
    heap.push(5);
    heap.push(20);

    assert(heap.size() == 5);
    assert(heap.top() == 5);
    assert(heap.pop() == 5);
    assert(heap.pop() == 10);
    assert(heap.pop() == 20);
    assert(heap.pop() == 42);
    assert(heap.pop() == 50);
    assert(heap.empty());
    std::cout << "PASSED\n";
}

void testEventAndChampionshipOrdering() {
    std::cout << "[TEST] Event Ordering & Championship Comparator: Strict Epsilon-Free Transitivity... ";

    // 1. RaceEventRecord ordering: timestamps differing by < 1e-6 must NOT be treated as equal
    RaceEventRecord e1;
    e1.triggerTime = 1.0000001;
    e1.priority = 2;
    e1.insertionSequence = 10;

    RaceEventRecord e2;
    e2.triggerTime = 1.0000002;
    e2.priority = 1;
    e2.insertionSequence = 5;

    // e1 must be strictly less than e2 because triggerTime is smaller, regardless of priority
    assert(e1 < e2);
    assert(!(e2 < e1));

    // Priority tie-breaking when timestamps are exactly equal
    RaceEventRecord e3;
    e3.triggerTime = 2.5;
    e3.priority = 1;
    e3.insertionSequence = 20;

    RaceEventRecord e4;
    e4.triggerTime = 2.5;
    e4.priority = 2;
    e4.insertionSequence = 10;

    assert(e3 < e4);
    assert(!(e4 < e3));

    // Insertion sequence tie-breaking when triggerTime and priority are equal
    RaceEventRecord e5;
    e5.triggerTime = 3.0;
    e5.priority = 1;
    e5.insertionSequence = 100;

    RaceEventRecord e6;
    e6.triggerTime = 3.0;
    e6.priority = 1;
    e6.insertionSequence = 101;

    assert(e5 < e6);
    assert(!(e6 < e5));

    RaceEventRecord invalidTime;
    invalidTime.triggerTime = std::numeric_limits<double>::quiet_NaN();
    assert(e1 < invalidTime); // NaN sorts last; it is rejected by schedule loading.

    // Verify BinaryMinHeap preserves exact key ordering (triggerTime, priority, insertionSequence)
    BinaryMinHeap<RaceEventRecord, std::less<RaceEventRecord>> eventHeap;
    eventHeap.push(e6);
    eventHeap.push(e1);
    eventHeap.push(e4);
    eventHeap.push(e2);
    eventHeap.push(e5);
    eventHeap.push(e3);

    assert(eventHeap.pop().triggerTime == e1.triggerTime);
    assert(eventHeap.pop().triggerTime == e2.triggerTime);
    assert(eventHeap.pop().priority == e3.priority);
    assert(eventHeap.pop().priority == e4.priority);
    assert(eventHeap.pop().insertionSequence == e5.insertionSequence);
    assert(eventHeap.pop().insertionSequence == e6.insertionSequence);

    // 2. Championship comparator: fastest lap differing by < 1e-6
    ChampionshipEntry c1{1, "Racer 1", 50, 2, 5, 75.0000001};
    ChampionshipEntry c2{2, "Racer 2", 50, 2, 5, 75.0000002};

    // c1 must strictly beat c2 because of faster lap time
    assert(ChampionshipEntry::compare(c1, c2));
    assert(!ChampionshipEntry::compare(c2, c1));

    ChampionshipEntry nanLap{4, "NaN lap", 50, 2, 5,
                             std::numeric_limits<double>::quiet_NaN()};
    ChampionshipEntry noLap{3, "No lap", 50, 2, 5,
                            std::numeric_limits<double>::infinity()};
    assert(!ChampionshipEntry::compare(nanLap, noLap));
    assert(ChampionshipEntry::compare(c1, nanLap));
    assert(!ChampionshipEntry::compare(nanLap, c1));

    std::cout << "PASSED\n";
}

void testGraphAndBFS() {
    std::cout << "[TEST] Graph & BFS: Reachability, Min-Edge Count vs Weighted Distance... ";
    TrackGraph g;
    // Direct path: S(0) -> T(3) has length 10
    // Alternative path: S(0) -> A(1) -> B(2) -> T(3) has three edges of length 2 each (total 6)
    Vertex v0{0, "S", 0, 0};
    Vertex v1{1, "A", 2, 0};
    Vertex v2{2, "B", 4, 0};
    Vertex v3{3, "T", 6, 0};
    Vertex v4{4, "Isolated", 10, 10};

    g.addVertex(v0);
    g.addVertex(v1);
    g.addVertex(v2);
    g.addVertex(v3);
    g.addVertex(v4);

    Edge eDirect{1, 0, 3, 10.0, 10.0, 10.0, 1, EdgeStatus::Open, false, false};
    Edge e1{2, 0, 1, 2.0, 2.0, 2.0, 1, EdgeStatus::Open, false, false};
    Edge e2{3, 1, 2, 2.0, 2.0, 2.0, 1, EdgeStatus::Open, false, false};
    Edge e3{4, 2, 3, 2.0, 2.0, 2.0, 1, EdgeStatus::Open, false, false};

    g.addEdge(eDirect);
    g.addEdge(e1);
    g.addEdge(e2);
    g.addEdge(e3);

    // BFS chooses 0 -> 3 directly (1 hop, distance 10)
    PathResult bfsRes = BFS::findMinEdgePath(g, 0, 3);
    assert(bfsRes.found);
    assert(bfsRes.edgeIds.size() == 1);
    assert(bfsRes.path.size() == 2);
    assert(bfsRes.distance == 10.0);

    // Dijkstra chooses 0 -> 1 -> 2 -> 3 (3 hops, total distance 6)
    CostNormalization norm;
    PresetWeights weights{1.0, 0.0, 0.0, 0.0, 0.0}; // distance only
    PathResult dijkstraRes = Dijkstra::findShortestPath(g, 0, 3, RoutingPreset::Balanced, weights, norm);
    assert(dijkstraRes.found);
    assert(dijkstraRes.edgeIds.size() == 3);
    assert(dijkstraRes.distance == 6.0);

    // Unreachable vertex
    PathResult unreach = BFS::findMinEdgePath(g, 0, 4);
    assert(!unreach.found);
    AlgorithmStats reachableStats;
    reachableStats.visitedNodes = 999;
    const auto reachable = BFS::getReachableVertices(g, 0, &reachableStats);
    assert(reachable.size() == 4);
    assert(reachableStats.visitedNodes == 4);
    const auto invalidReachable = BFS::getReachableVertices(g, 999, &reachableStats);
    assert(invalidReachable.empty() && reachableStats.visitedNodes == 0);

    std::cout << "PASSED\n";
}

void testDirectedDFSAndDeadEnds() {
    std::cout << "[TEST] DFS: Directed Semantics, Weakly Connected Components, Dead Ends... ";
    TrackGraph g;

    // Directed line: 0 -> 1 -> 2 (where 2 is finish)
    for (int i = 0; i <= 4; ++i) {
        g.addVertex({i, "V" + std::to_string(i), static_cast<double>(i * 50), 0.0});
    }

    g.addEdge({1, 0, 1, 50.0, 1.0, 1.0, 1, EdgeStatus::Open, false, true}); // directed 0 -> 1
    g.addEdge({2, 1, 2, 50.0, 1.0, 1.0, 1, EdgeStatus::Open, false, true}); // directed 1 -> 2
    // Spur: 1 -> 3 -> 4 (directed branch with no path to 2)
    g.addEdge({3, 1, 3, 50.0, 1.0, 1.0, 1, EdgeStatus::Open, false, true}); // directed 1 -> 3
    g.addEdge({4, 3, 4, 50.0, 1.0, 1.0, 1, EdgeStatus::Open, false, true}); // directed 3 -> 4 (terminal)

    // Weakly connected components must be 1 (treating all active edges as undirected)
    int components = DFS::countConnectedComponents(g);
    assert(components == 1);

    // Dead end analysis with finishVertex = 2:
    // Vertices 3 and 4 cannot reach finishVertex (2) along forward directed edges -> both must be dead ends!
    // Vertices 0, 1, 2 are start/intermediate/finish on path to 2 -> not dead ends.
    auto deadEnds = DFS::findDeadEnds(g, 2);
    assert(deadEnds.size() == 2);
    bool has3 = (std::find(deadEnds.begin(), deadEnds.end(), 3) != deadEnds.end());
    bool has4 = (std::find(deadEnds.begin(), deadEnds.end(), 4) != deadEnds.end());
    assert(has3 && has4);

    // Add isolated vertex 5: weakly connected components becomes 2, and isolated vertex 5 is also a dead end
    g.addVertex({5, "Isolated", 500.0, 500.0});
    assert(DFS::countConnectedComponents(g) == 2);
    auto deadEndsWithIsolated = DFS::findDeadEnds(g, 2);
    assert(deadEndsWithIsolated.size() == 3);
    assert(std::find(deadEndsWithIsolated.begin(), deadEndsWithIsolated.end(), 5) != deadEndsWithIsolated.end());

    assert(DFS::findBoundedAlternativePaths(g, 0, 2, 0, 10).empty());
    assert(DFS::findBoundedAlternativePaths(g, 0, 2, -1, 10).empty());
    assert(DFS::findBoundedAlternativePaths(g, 0, 2, 5, -1).empty());

    TrackGraph directedCycle;
    for (int i = 0; i < 3; ++i) directedCycle.addVertex({i, "D" + std::to_string(i), static_cast<double>(i), 0.0});
    directedCycle.addEdge({10, 0, 1, 1, 1, 1, 1, EdgeStatus::Open, false, true});
    directedCycle.addEdge({11, 1, 2, 1, 1, 1, 1, EdgeStatus::Open, false, true});
    directedCycle.addEdge({12, 2, 0, 1, 1, 1, 1, EdgeStatus::Open, false, true});
    std::vector<int> cycle;
    assert(DFS::detectCycle(directedCycle, cycle));
    assert(cycle.front() == cycle.back());

    std::cout << "PASSED\n";
}

void testGraphMutationValidation() {
    std::cout << "[TEST] TrackGraph: Duplicate IDs and Missing Endpoints Rejected... ";
    TrackGraph graph;
    graph.addVertex({1, "A", 0, 0});
    graph.addVertex({2, "B", 10, 0});

    bool duplicateVertexRejected = false;
    try { graph.addVertex({1, "duplicate", 0, 0}); }
    catch (const std::invalid_argument&) { duplicateVertexRejected = true; }
    assert(duplicateVertexRejected);

    graph.addEdge({1, 1, 2, 10, 1, 1, 1, EdgeStatus::Open, false, false});
    bool duplicateEdgeRejected = false;
    try { graph.addEdge({1, 1, 2, 10, 1, 1, 1, EdgeStatus::Open, false, false}); }
    catch (const std::invalid_argument&) { duplicateEdgeRejected = true; }
    assert(duplicateEdgeRejected);

    bool missingEndpointRejected = false;
    try { graph.addEdge({2, 1, 3, 10, 1, 1, 1, EdgeStatus::Open, false, false}); }
    catch (const std::invalid_argument&) { missingEndpointRejected = true; }
    assert(missingEndpointRejected);
    assert(graph.getEdgeCount() == 1); // Failed insertion leaves graph unchanged.

    bool invalidCostRejected = false;
    try { graph.addEdge({2, 1, 2, -1.0, 1.0, 1.0, 1, EdgeStatus::Open, false, false}); }
    catch (const std::invalid_argument&) { invalidCostRejected = true; }
    assert(invalidCostRejected);
    bool nonFiniteVertexRejected = false;
    try { graph.addVertex({3, "NaN", std::numeric_limits<double>::quiet_NaN(), 0.0}); }
    catch (const std::invalid_argument&) { nonFiniteVertexRejected = true; }
    assert(nonFiniteVertexRejected);

    CostNormalization norm;
    PresetWeights weights;
    const double originalCost = graph.computeEffectiveEdgeCost(1, RoutingPreset::Balanced, weights, norm);
    ActiveEffect first;
    first.eventId = 50;
    first.targetId = 1;
    first.expiryTime = 5.0;
    first.difficultyPenalty = 2;
    first.speedCap = 0.8;
    graph.addTemporaryEffect(first);
    ActiveEffect second = first;
    second.eventId = 51;
    second.expiryTime = 10.0;
    second.speedCap = 0.5;
    graph.addTemporaryEffect(second);
    const double overlappingCost = graph.computeEffectiveEdgeCost(1, RoutingPreset::Balanced, weights, norm);
    assert(overlappingCost > originalCost);
    graph.clearExpiredEffects(6.0);
    assert(graph.getActiveEffects().size() == 1);
    assert(graph.computeEffectiveEdgeCost(1, RoutingPreset::Balanced, weights, norm) > originalCost);
    graph.clearExpiredEffects(11.0);
    assert(graph.computeEffectiveEdgeCost(1, RoutingPreset::Balanced, weights, norm) == originalCost);

    bool missingEffectTargetRejected = false;
    ActiveEffect badEffect;
    badEffect.eventId = 52;
    badEffect.targetId = 999;
    try { graph.addTemporaryEffect(badEffect); }
    catch (const std::invalid_argument&) { missingEffectTargetRejected = true; }
    assert(missingEffectTargetRejected);
    std::cout << "PASSED\n";
}

void testDijkstraAndAStarOptimality() {
    std::cout << "[TEST] Dijkstra vs A*: Admissible Heuristic & Equal Optimal Costs... ";
    CircuitInfo circuit;
    bool loaded = CircuitLoader::loadCircuit("config/circuits/track1_monza.json", "", circuit);
    assert(loaded);

    CostNormalization norm;
    PresetWeights weights;

    for (int targetV = 1; targetV <= 10; ++targetV) {
        PathResult dRes = Dijkstra::findShortestPath(circuit.graph, 0, targetV, RoutingPreset::Balanced, weights, norm);
        PathResult aRes = AStar::findShortestPath(circuit.graph, 0, targetV, RoutingPreset::Balanced, weights, norm);

        assert(dRes.found == aRes.found);
        if (dRes.found) {
            // Optimal costs must match within 1e-4
            assert(std::abs(dRes.scalarCost - aRes.scalarCost) < 1e-4);
            assert(std::abs(dRes.distance - aRes.distance) < 1e-4);
            // Verify heap operations are non-zero and not inflated
            assert(dRes.stats.heapOperations > 0);
            assert(aRes.stats.heapOperations > 0);
        }
    }

    // Every ordered pair on the supplied circuit, including identity paths.
    for (const auto& from : circuit.graph.getAllVertices()) {
        for (const auto& to : circuit.graph.getAllVertices()) {
            PathResult dRes = Dijkstra::findShortestPath(circuit.graph, from.id, to.id,
                                                        RoutingPreset::Balanced, weights, norm);
            PathResult aRes = AStar::findShortestPath(circuit.graph, from.id, to.id,
                                                      RoutingPreset::Balanced, weights, norm);
            assert(dRes.found == aRes.found);
            if (dRes.found) assert(std::abs(dRes.scalarCost - aRes.scalarCost) < 1e-9);
        }
    }
    PathResult identity = AStar::findShortestPath(circuit.graph, 0, 0, RoutingPreset::Balanced, weights, norm);
    assert(identity.found && identity.path == std::vector<int>{0} && identity.edgeIds.empty());
    assert(!AStar::findShortestPath(circuit.graph, -1, 0, RoutingPreset::Balanced, weights, norm).found);

    // A blocked edge must be excluded by both searches.
    TrackGraph blockedGraph = circuit.graph;
    int blockedEdgeId = blockedGraph.getAllEdges().front().id;
    blockedGraph.setEdgeStatus(blockedEdgeId, EdgeStatus::Blocked);
    PathResult blockedD = Dijkstra::findShortestPath(blockedGraph, 0, 1, RoutingPreset::Balanced, weights, norm);
    PathResult blockedA = AStar::findShortestPath(blockedGraph, 0, 1, RoutingPreset::Balanced, weights, norm);
    assert(blockedD.found == blockedA.found);
    if (blockedD.found) assert(std::abs(blockedD.scalarCost - blockedA.scalarCost) < 1e-9);

    // All-zero weights produce zero-cost edges and a safe h=0 fallback.
    PresetWeights zeroWeights{0.0, 0.0, 0.0, 0.0, 0.0};
    PathResult zeroD = Dijkstra::findShortestPath(circuit.graph, 0, 5, RoutingPreset::Balanced, zeroWeights, norm);
    PathResult zeroA = AStar::findShortestPath(circuit.graph, 0, 5, RoutingPreset::Balanced, zeroWeights, norm);
    assert(zeroD.found && zeroA.found && zeroD.scalarCost == 0.0 && zeroA.scalarCost == 0.0);
    std::cout << "PASSED\n";
}

void testCircuitEventLoading() {
    std::cout << "[TEST] Circuit/Event Loader: All Circuits Pass Structural and Event Validation... ";
    const std::vector<std::pair<std::string, std::string>> paths = {
        {"config/circuits/track1_monza.json", "config/events/events_track1.json"},
        {"config/circuits/track2_canyon.json", "config/events/events_track2.json"},
        {"config/circuits/track3_city.json", "config/events/events_track3.json"}
    };
    for (const auto& [circuitPath, eventPath] : paths) {
        CircuitInfo circuit;
        assert(CircuitLoader::loadCircuit(circuitPath, eventPath, circuit));
        assert(circuit.graph.getVertexCount() >= 14);
        assert(!circuit.scheduledEvents.empty());
    }
    CostNormalization norm;
    PresetWeights balanced, speed, economy, safety;
    assert(CircuitLoader::loadGameRules("config/game_rules.json", norm, balanced, speed, economy, safety));
    std::cout << "PASSED\n";
}

void testScheduledEffectExpiry() {
    std::cout << "[TEST] Race Event Heap: Deterministic Temporary-Effect Expiry... ";
    CircuitInfo circuit;
    assert(CircuitLoader::loadCircuit("config/circuits/track1_monza.json", "", circuit));
    const int edgeId = circuit.graph.getAllEdges().front().id;

    RaceEventRecord oilA;
    oilA.eventId = 100;
    oilA.type = EventType::OilSpill;
    oilA.triggerTime = 0.0;
    oilA.priority = 3;
    oilA.targetId = edgeId;
    oilA.isEdgeTarget = true;
    oilA.duration = 2.0;

    RaceEventRecord oilB = oilA;
    oilB.eventId = 101;
    oilB.duration = 5.0;
    circuit.scheduledEvents = {oilA, oilB};

    RaceEngine engine;
    engine.initializeRace(circuit, 3);
    engine.update(0.0);
    assert(engine.getGraph().getActiveEffects().size() == 2);
    engine.update(2.0);
    assert(engine.getGraph().getActiveEffects().size() == 1);
    assert(engine.getGraph().getActiveEffects().front().eventId == 101);
    engine.update(3.0);
    assert(engine.getGraph().getActiveEffects().empty());

    CircuitInfo stationCircuit;
    assert(CircuitLoader::loadCircuit("config/circuits/track1_monza.json", "", stationCircuit));
    int stationId = -1;
    for (const auto& v : stationCircuit.graph.getAllVertices()) {
        if (v.type == VertexType::FuelStation) { stationId = v.id; break; }
    }
    assert(stationId >= 0);
    RaceEventRecord stationEvent;
    stationEvent.eventId = 200;
    stationEvent.type = EventType::FuelStationToggle;
    stationEvent.triggerTime = 0.0;
    stationEvent.priority = 5;
    stationEvent.targetId = stationId;
    stationEvent.isEdgeTarget = false;
    stationEvent.duration = 1.0;
    RaceEventRecord overlappingStation = stationEvent;
    overlappingStation.eventId = 201;
    overlappingStation.triggerTime = 0.5;
    overlappingStation.duration = 2.0;
    stationCircuit.scheduledEvents = {stationEvent, overlappingStation};

    RaceEngine stationEngine;
    stationEngine.initializeRace(stationCircuit, 3);
    stationEngine.update(0.0);
    assert(!stationEngine.getGraph().getVertex(stationId)->active);
    stationEngine.update(0.5);
    assert(stationEngine.getGraph().getVertex(stationId)->active);
    stationEngine.update(0.5); // First expiry must not overwrite the still-active second toggle.
    assert(stationEngine.getGraph().getVertex(stationId)->active);
    stationEngine.update(1.0);
    assert(stationEngine.getGraph().getVertex(stationId)->active);

    CircuitInfo cancelledCircuit;
    assert(CircuitLoader::loadCircuit("config/circuits/track1_monza.json", "", cancelledCircuit));
    RaceEventRecord cancelledOil = oilA;
    cancelledOil.eventId = 300;
    cancelledOil.triggerTime = 5.0;
    cancelledCircuit.scheduledEvents = {cancelledOil};
    RaceEngine cancelEngine;
    cancelEngine.initializeRace(cancelledCircuit, 3);
    assert(cancelEngine.cancelScheduledEvent(300));
    assert(!cancelEngine.cancelScheduledEvent(999));
    cancelEngine.update(5.0);
    assert(cancelEngine.getGraph().getActiveEffects().empty());
    std::cout << "PASSED\n";
}

void testRouteCostInputValidation() {
    std::cout << "[TEST] Route Cost Validation: Non-negative & Finite Weight Checks... ";
    TrackGraph g;
    g.addVertex({0, "A", 0, 0});
    g.addVertex({1, "B", 100, 0});
    g.addEdge({1, 0, 1, 100.0, 2.0, 3.0, 1, EdgeStatus::Open, false, false});

    CostNormalization norm;

    // Test negative weight rejection
    PresetWeights badWeight1{-1.0, 0.0, 0.0, 0.0, 0.0};
    bool caughtNegWeight = false;
    try {
        g.computeEffectiveEdgeCost(1, RoutingPreset::Balanced, badWeight1, norm);
    } catch (const std::invalid_argument&) {
        caughtNegWeight = true;
    }
    assert(caughtNegWeight);

    // Test non-finite (NaN) weight rejection
    PresetWeights badWeight2{std::numeric_limits<double>::quiet_NaN(), 0.0, 0.0, 0.0, 0.0};
    bool caughtNaNWeight = false;
    try {
        g.computeEffectiveEdgeCost(1, RoutingPreset::Balanced, badWeight2, norm);
    } catch (const std::invalid_argument&) {
        caughtNaNWeight = true;
    }
    assert(caughtNaNWeight);

    // Test negative normalization factor rejection
    PresetWeights goodWeights{0.25, 0.25, 0.25, 0.15, 0.10};
    CostNormalization badNorm;
    badNorm.refDistance = -50.0;
    bool caughtBadNorm = false;
    try {
        g.computeEffectiveEdgeCost(1, RoutingPreset::Balanced, goodWeights, badNorm);
    } catch (const std::invalid_argument&) {
        caughtBadNorm = true;
    }
    assert(caughtBadNorm);

    std::cout << "PASSED\n";
}

void testKnapsackAndExhaustiveDP() {
    std::cout << "[TEST] Knapsack DP: Input Validation, Budget 0 & Exhaustive Verification... ";

    // 1. Unsafe input validation: negative budget returns empty
    std::vector<PickupItem> items = {
        {1, "A", 5, 20},
        {2, "B", 10, 50}
    };
    KnapsackResult resNegBudget = KnapsackDP::solve(items, -5);
    assert(resNegBudget.maxBenefit == 0);
    assert(resNegBudget.selectedItems.empty());

    // Unsafe input: negative cost item rejected
    std::vector<PickupItem> badCostItems = {
        {1, "GlitchItem", -5, 100}
    };
    KnapsackResult resNegCost = KnapsackDP::solve(badCostItems, 10);
    assert(resNegCost.maxBenefit == 0);
    assert(resNegCost.selectedItems.empty());

    const std::vector<PickupItem> overflowingBenefit = {
        {1, "Large A", 0, std::numeric_limits<int>::max()}, {2, "Large B", 0, 1}
    };
    assert(KnapsackDP::solve(overflowingBenefit, 0).selectedItems.empty());
    assert(GreedyPickup::solve(overflowingBenefit, 0).selectedItems.empty());
    std::vector<PickupItem> tooManyForBruteForce(21, PickupItem{1, "x", 1, 1});
    assert(KnapsackDP::solveExhaustive(tooManyForBruteForce, 21).selectedItems.empty());

    // 2. Budget zero with positive-benefit zero-cost items
    std::vector<PickupItem> zeroCostItems = {
        {1, "FreeBonus1", 0, 30},
        {2, "FreeBonus2", 0, 15},
        {3, "PaidItem", 5, 100}
    };
    KnapsackResult resZeroBudget = KnapsackDP::solve(zeroCostItems, 0);
    assert(resZeroBudget.maxBenefit == 45); // 30 + 15
    assert(resZeroBudget.totalCostUsed == 0);
    assert(resZeroBudget.selectedItems.size() == 2);

    // 3. Proving Greedy Suboptimality
    GreedyComparisonResult comp = GreedyPickup::compareWithDP(
        {{1, "A", 6, 30}, {2, "B", 5, 24}, {3, "C", 5, 24}}, 10);
    assert(comp.greedyResult.maxBenefit == 30);
    assert(comp.dpResult.maxBenefit == 48);
    assert(comp.isGreedySuboptimal);
    assert(comp.suboptimalityGap == 18);

    const std::vector<PickupItem> freeItems = {
        {10, "Free", 0, 7}, {11, "Paid", 1, 100}
    };
    KnapsackResult greedyZeroBudget = GreedyPickup::solve(freeItems, 0);
    assert(greedyZeroBudget.maxBenefit == 7);
    assert(greedyZeroBudget.selectedItems.size() == 1);

    const std::vector<PickupItem> negativeBenefit = {{12, "Bad value", 1, -5}};
    assert(GreedyPickup::solve(negativeBenefit, 1).maxBenefit == 0);
    const std::vector<PickupItem> invalidGreedy = {{13, "Negative cost", -1, 10}};
    assert(GreedyPickup::solve(invalidGreedy, 2).selectedItems.empty());

    // 4. Exhaustive search comparison on 10 randomized problem instances
    std::mt19937 rng(12345);
    for (int t = 0; t < 10; ++t) {
        int numItems = 8;
        int budget = std::uniform_int_distribution<int>(10, 35)(rng);
        std::vector<PickupItem> randomItems;
        for (int i = 0; i < numItems; ++i) {
            int c = std::uniform_int_distribution<int>(1, 12)(rng);
            int b = std::uniform_int_distribution<int>(5, 40)(rng);
            randomItems.push_back({i + 1, "Item" + std::to_string(i + 1), c, b});
        }

        KnapsackResult dpSol = KnapsackDP::solve(randomItems, budget);
        KnapsackResult exhSol = KnapsackDP::solveExhaustive(randomItems, budget);

        // Optimal benefit must match exactly
        assert(dpSol.maxBenefit == exhSol.maxBenefit);
        assert(dpSol.totalCostUsed <= budget);
    }

    std::cout << "PASSED\n";
}

void testRefuelDPValidation() {
    std::cout << "[TEST] RefuelDP: Feasibility, Delay Minimization & Input Validation... ";

    std::vector<RouteStop> stops = {
        {0, "Start", false, 30},
        {1, "Station A", true, 40},
        {2, "Station B", true, 30},
        {3, "Finish", false, 0}
    };

    // Valid plan
    RefuelPlan validPlan = RefuelDP::computePlan(stops, 100, 50, 40, 3.0);
    assert(validPlan.feasible);
    assert(validPlan.minTotalStopTime >= 0.0);

    // Reject negative tank capacity
    RefuelPlan p1 = RefuelDP::computePlan(stops, -10, 50, 40, 3.0);
    assert(!p1.feasible);

    // Reject negative starting fuel
    RefuelPlan p2 = RefuelDP::computePlan(stops, 100, -5, 40, 3.0);
    assert(!p2.feasible);

    // Reject negative purchase limit
    RefuelPlan p3 = RefuelDP::computePlan(stops, 100, 50, -10, 3.0);
    assert(!p3.feasible);

    // Reject negative stop delay
    RefuelPlan p4 = RefuelDP::computePlan(stops, 100, 50, 40, -1.0);
    assert(!p4.feasible);

    // Reject negative fuelNeededToNext (prevent silent fuel granting)
    std::vector<RouteStop> badStops = stops;
    badStops[1].fuelNeededToNext = -20;
    RefuelPlan p5 = RefuelDP::computePlan(badStops, 100, 50, 40, 3.0);
    assert(!p5.feasible);

    assert(!RefuelDP::computePlan(stops, 10, 11, 4, 1.0).feasible);
    assert(!RefuelDP::computePlan(stops, 10, 5, 4,
                                  std::numeric_limits<double>::quiet_NaN()).feasible);
    assert(!RefuelDP::computePlan({}, 10, 5, 4, 1.0).feasible);

    RefuelPlan zeroTank = RefuelDP::computePlan({{0, "Destination", false, 0}}, 0, 0, 0, 0.0);
    assert(zeroTank.feasible); // A zero-fuel route to the current/destination stop is valid.

    std::cout << "PASSED\n";
}

void testPrimMSTUndirected() {
    std::cout << "[TEST] Prim MST: Undirected Backbone & Directed Rejection... ";
    TrackGraph g;
    for (int i = 0; i < 4; ++i) g.addVertex({i, "V" + std::to_string(i), 0, 0});

    // Valid undirected K4 graph
    g.addEdge({1, 0, 1, 1.0, 1, 1, 1, EdgeStatus::Open, false, false});
    g.addEdge({2, 1, 2, 2.0, 1, 1, 1, EdgeStatus::Open, false, false});
    g.addEdge({3, 2, 3, 3.0, 1, 1, 1, EdgeStatus::Open, false, false});
    g.addEdge({4, 3, 0, 4.0, 1, 1, 1, EdgeStatus::Open, false, false});
    g.addEdge({5, 0, 2, 5.0, 1, 1, 1, EdgeStatus::Open, false, false});
    g.addEdge({6, 1, 3, 6.0, 1, 1, 1, EdgeStatus::Open, false, false});

    MSTResult res = PrimMST::computeMST(g);
    assert(res.isConnectedSpanningTree);
    assert(res.mstEdgeIds.size() == 3);
    assert(res.totalWeight == 6.0); // edges 1.0, 2.0, 3.0
    assert(res.stats.heapOperations > 0);

    // Directed graph must be rejected by Prim
    TrackGraph gDir;
    gDir.addVertex({0, "A", 0, 0});
    gDir.addVertex({1, "B", 10, 0});
    gDir.addEdge({1, 0, 1, 10.0, 1, 1, 1, EdgeStatus::Open, false, true}); // directed!
    MSTResult resDir = PrimMST::computeMST(gDir);
    assert(!resDir.isConnectedSpanningTree);

    TrackGraph empty;
    assert(!PrimMST::computeMST(empty).isConnectedSpanningTree);

    std::cout << "PASSED\n";
}

void testSortingPatternsAndStability() {
    std::cout << "[TEST] Sorting Patterns & MergeSort Stability: All Input Profiles... ";

    // Base test dataset
    std::vector<ChampionshipEntry> baseData = {
        {4, "Racer D", 25, 1, 2, 50.0},
        {1, "Racer A", 25, 1, 2, 48.0}, // lower lap time beats D
        {2, "Racer B", 35, 2, 1, 49.0}, // highest points
        {3, "Racer C", 15, 0, 4, 52.0},
        {5, "Racer E", 25, 1, 2, 50.0}  // ties with D in everything, but racerId 4 < 5
    };

    // Pattern 1: Empty Array
    std::vector<ChampionshipEntry> emptyArr;
    MergeSort::sort(emptyArr);
    QuickSort::sort(emptyArr);
    HeapSort::sort(emptyArr);
    assert(emptyArr.empty());

    // Pattern 2: Single Element
    std::vector<ChampionshipEntry> singleArr = {baseData[0]};
    MergeSort::sort(singleArr);
    QuickSort::sort(singleArr);
    HeapSort::sort(singleArr);
    assert(singleArr.size() == 1);

    // Pattern 3: Already Sorted
    std::vector<ChampionshipEntry> sortedArr = baseData;
    MergeSort::sort(sortedArr);
    std::vector<ChampionshipEntry> sortedCopy = sortedArr;
    QuickSort::sort(sortedCopy);
    HeapSort::sort(sortedArr);
    for (size_t i = 0; i < sortedArr.size(); ++i) {
        assert(sortedArr[i].racerId == sortedCopy[i].racerId);
    }

    // Pattern 4: Reverse Sorted
    std::vector<ChampionshipEntry> revArr = sortedArr;
    std::reverse(revArr.begin(), revArr.end());
    std::vector<ChampionshipEntry> revM = revArr;
    std::vector<ChampionshipEntry> revQ = revArr;
    std::vector<ChampionshipEntry> revH = revArr;
    MergeSort::sort(revM);
    QuickSort::sort(revQ);
    HeapSort::sort(revH);
    for (size_t i = 0; i < sortedArr.size(); ++i) {
        assert(revM[i].racerId == sortedArr[i].racerId);
        assert(revQ[i].racerId == sortedArr[i].racerId);
        assert(revH[i].racerId == sortedArr[i].racerId);
    }

    // Pattern 5: Duplicate-Heavy
    std::vector<ChampionshipEntry> dupData;
    for (int i = 0; i < 20; ++i) {
        dupData.push_back({i, "Racer" + std::to_string(i), (i % 3) * 10, (i % 2), 2, 50.0});
    }
    std::vector<ChampionshipEntry> dupM = dupData;
    std::vector<ChampionshipEntry> dupQ = dupData;
    std::vector<ChampionshipEntry> dupH = dupData;
    MergeSort::sort(dupM);
    QuickSort::sort(dupQ);
    HeapSort::sort(dupH);
    for (size_t i = 0; i < dupData.size(); ++i) {
        assert(dupM[i].racerId == dupQ[i].racerId);
        assert(dupM[i].racerId == dupH[i].racerId);
    }

    // Pattern 6: Random Keys
    std::mt19937 rng(999);
    std::vector<ChampionshipEntry> randData;
    for (int i = 0; i < 30; ++i) {
        randData.push_back({
            i,
            "R" + std::to_string(i),
            static_cast<int>(rng() % 100),
            static_cast<int>(rng() % 5),
            static_cast<int>(rng() % 10),
            40.0 + (rng() % 500) / 10.0
        });
    }
    std::vector<ChampionshipEntry> randM = randData;
    std::vector<ChampionshipEntry> randQ = randData;
    std::vector<ChampionshipEntry> randH = randData;
    MergeSort::sort(randM);
    QuickSort::sort(randQ);
    HeapSort::sort(randH);
    for (size_t i = 0; i < randData.size(); ++i) {
        assert(randM[i].racerId == randQ[i].racerId);
        assert(randM[i].racerId == randH[i].racerId);
    }

    assert(TopK::getTopK(randData, 0).empty());
    assert(TopK::getTopK(randData, -2).empty());
    std::vector<ChampionshipEntry> fullRanking = randData;
    MergeSort::sort(fullRanking);
    for (int k = 1; k <= static_cast<int>(randData.size()); ++k) {
        const auto top = TopK::getTopK(randData, k);
        assert(top.size() == static_cast<size_t>(k));
        for (int i = 0; i < k; ++i) assert(top[i].racerId == fullRanking[i].racerId);
    }
    const auto oversizedTop = TopK::getTopK(randData, static_cast<int>(randData.size()) + 4);
    assert(oversizedTop.size() == randData.size());
    for (size_t i = 0; i < oversizedTop.size(); ++i) {
        assert(oversizedTop[i].racerId == fullRanking[i].racerId);
    }

    // Pattern 7: Merge Sort STABILITY Verification
    // Entries with identical sorting keys must maintain exact initial insertion sequence
    std::vector<ChampionshipEntry> stableTest = {
        {10, "Alpha", 50, 1, 2, 60.0},
        {10, "Beta",  50, 1, 2, 60.0},
        {10, "Gamma", 50, 1, 2, 60.0},
        {10, "Delta", 50, 1, 2, 60.0}
    };
    MergeSort::sort(stableTest);
    assert(stableTest[0].name == "Alpha");
    assert(stableTest[1].name == "Beta");
    assert(stableTest[2].name == "Gamma");
    assert(stableTest[3].name == "Delta");

    std::cout << "PASSED\n";
}

void testBacktrackingGeneratorFailureHandling() {
    std::cout << "[TEST] Backtracking Generator: Failure Handling & Circuit Validation... ";

    // 1. Calling generator with vertexCount < 12 must safely return an invalid graph
    GenerationStats statsSmall;
    TrackGraph smallGraph = BacktrackingGenerator::generateValidTrack(5, 42, &statsSmall);
    assert(smallGraph.getAllVertices().empty());
    assert(statsSmall.rejectedInvalidCandidates > 0);

    // 2. Validate circuit detects missing checkpoints on partial graph
    std::string errReason;
    assert(!BacktrackingGenerator::validateCircuit(smallGraph, &errReason));
    assert(!errReason.empty());

    TrackGraph tooSmallForServices = BacktrackingGenerator::generateValidTrack(13, 42);
    assert(tooSmallForServices.getAllVertices().empty());

    // 3. Valid generation with 14 vertices succeeds and satisfies all circuit invariants
    GenerationStats statsValid;
    TrackGraph validGraph = BacktrackingGenerator::generateValidTrack(14, 42, &statsValid);
    assert(!validGraph.getAllVertices().empty());
    assert(BacktrackingGenerator::validateCircuit(validGraph, &errReason));

    TrackGraph missingService = validGraph;
    auto& mutableVertices = const_cast<std::vector<Vertex>&>(missingService.getAllVertices());
    for (auto& v : mutableVertices) {
        if (v.type == VertexType::FuelStation) {
            v.type = VertexType::Intersection;
            break;
        }
    }
    assert(!BacktrackingGenerator::validateCircuit(missingService, &errReason));

    TrackGraph duplicateCheckpoint = validGraph;
    auto& cpVertices = const_cast<std::vector<Vertex>&>(duplicateCheckpoint.getAllVertices());
    for (auto& v : cpVertices) {
        if (v.checkpointOrder == 10) {
            v.checkpointOrder = 9;
            break;
        }
    }
    assert(!BacktrackingGenerator::validateCircuit(duplicateCheckpoint, &errReason));

    std::cout << "PASSED\n";
}

void testRealisticDrivingDynamicsAndTrafficRules() {
    std::cout << "[TEST] Realistic Driving Dynamics: Smooth Steering, No Mid-Road Snaps, 1..10 Checkpoints... ";
    CircuitInfo circuit;
    assert(CircuitLoader::loadCircuit("config/circuits/track1_monza.json", "config/events/events_track1.json", circuit));

    CostNormalization norm;
    PresetWeights wB, wSp, wE, wSf;
    assert(CircuitLoader::loadGameRules("config/game_rules.json", norm, wB, wSp, wE, wSf));

    RaceEngine engine;
    engine.setAllPresetWeights(wB, wSp, wE, wSf);
    engine.initializeRace(circuit, 3, RoutingPreset::Balanced, wB, norm);

    const double dt = 1.0 / 60.0;
    const size_t nRacers = engine.getRacers().size();
    assert(nRacers == 4);

    std::vector<double> prevX(nRacers), prevY(nRacers), prevAng(nRacers);
    std::vector<int> prevCP(nRacers), prevLap(nRacers);
    for (size_t i = 0; i < nRacers; ++i) {
        const auto& r = engine.getRacers()[i];
        assert(r.displayInitialized);
        prevX[i] = r.displayX;
        prevY[i] = r.displayY;
        prevAng[i] = r.displayAngle;
        prevCP[i] = r.nextCheckpointOrder;
        prevLap[i] = r.currentLap;
    }

    double maxPosJump = 0.0;
    double maxAngJump = 0.0;
    int bfsDivergedEdges = 0;

    // Verify Approach 1 initial state at t=0: ONLY CP 1 and CP 2 visible!
    assert(engine.getCheckpointVisualInfo(1).visible);
    assert(engine.getCheckpointVisualInfo(2).visible);
    for (int cp = 3; cp <= 10; ++cp) {
        assert(!engine.getCheckpointVisualInfo(cp).visible);
    }
    bool sawCP1ColorChange = false;
    bool sawCP1Disappear = false;
    bool sawLap2Reappear = false;

    for (int step = 0; step < 240 * 60 && !engine.isRaceOver(); ++step) {
        // Test mid-road preset switches to confirm zero teleportation/snaps
        if (step == 60 * 5) engine.setPlayerDesiredPreset(RoutingPreset::Speed);
        if (step == 60 * 12) engine.setPlayerDesiredPreset(RoutingPreset::Economy);
        if (step == 60 * 22) engine.setPlayerDesiredPreset(RoutingPreset::Balanced);

        engine.update(dt);

        const auto& racers = engine.getRacers();
        const Racer* pHuman = engine.getPlayer();
        if (pHuman && pHuman->currentLap == 1) {
            auto cp1Info = engine.getCheckpointVisualInfo(1);
            if (cp1Info.visible && cp1Info.lastRacerId > 0 && cp1Info.clearedCount > 0 && cp1Info.clearedCount < 4) {
                sawCP1ColorChange = true;
            }
            if (!cp1Info.visible) {
                sawCP1Disappear = true;
            }
        } else if (pHuman && pHuman->currentLap == 2 && pHuman->nextCheckpointOrder == 1) {
            if (engine.getCheckpointVisualInfo(1).visible && engine.getCheckpointVisualInfo(2).visible) {
                sawLap2Reappear = true;
            }
        }
        if (!racers[0].finished && !racers[1].finished &&
            racers[0].nextCheckpointOrder == racers[1].nextCheckpointOrder &&
            racers[0].currentEdgeId != racers[1].currentEdgeId) {
            bfsDivergedEdges++;
        }

        for (size_t i = 0; i < nRacers; ++i) {
            const auto& r = racers[i];
            if (r.finished || r.isDNF) continue;

            // Strict invariant: NEVER let a checkpoint disappear while ANY active car still needs to cross it!
            if (r.nextCheckpointOrder >= 1 && r.nextCheckpointOrder <= 10) {
                assert(engine.getCheckpointVisualInfo(r.nextCheckpointOrder).visible);
            }

            // Never enter the off-highway dead-end spur (V41)
            assert(r.currentVertex != 41 && r.nextTargetVertex != 41);

            double jump = std::hypot(r.displayX - prevX[i], r.displayY - prevY[i]);
            double dAng = r.displayAngle - prevAng[i];
            while (dAng > 180.0) dAng -= 360.0;
            while (dAng < -180.0) dAng += 360.0;
            double absDAng = std::abs(dAng);

            if (jump > maxPosJump) maxPosJump = jump;
            if (absDAng > maxAngJump) maxAngJump = absDAng;

            // Strict smoothness & no-teleportation guarantees
            assert(jump < 6.0);
            assert(absDAng < 6.5);

            // Strict increasing checkpoint progression 1 -> 2 -> ... -> 10 -> 11 (Finish) -> wrap to 1 on next lap
            if (r.currentLap == prevLap[i]) {
                assert(r.nextCheckpointOrder == prevCP[i] || r.nextCheckpointOrder == prevCP[i] + 1);
            } else {
                assert(r.currentLap == prevLap[i] + 1);
                assert(r.nextCheckpointOrder == 1 || r.nextCheckpointOrder == 2);
            }

            // Roundabout transitions must strictly follow legal one-way CCW direction
            assert(engine.getGraph().isLegalTransition(r.currentEdgeId, r.currentVertex, r.nextTargetVertex));

            prevX[i] = r.displayX;
            prevY[i] = r.displayY;
            prevAng[i] = r.displayAngle;
            prevCP[i] = r.nextCheckpointOrder;
            prevLap[i] = r.currentLap;
        }
    }

    // Verify BFS genuinely diverged onto distinct roads from Dijkstra/A*
    assert(bfsDivergedEdges > 100);
    // Verify Approach 1 progressive checkpoints: color change, disappear after all cars, reappear on Lap 2
    assert(sawCP1ColorChange);
    assert(sawCP1Disappear);
    assert(sawLap2Reappear);

    // All 4 racers must cleanly complete all 3 laps with zero DNFs
    std::cout << "\n[Test 15 Results Check] count: " << engine.getResults().size() << ", isRaceOver=" << engine.isRaceOver() << std::endl;
    for (const auto& r : engine.getRacers()) {
        std::cout << "  " << r.name << ": Lap " << r.currentLap << ", CP " << r.nextCheckpointOrder
                  << ", edge=" << r.currentEdgeId << ", prog=" << r.edgeProgress
                  << ", finished=" << r.finished << ", DNF=" << r.isDNF << " (" << r.dnfReason << ")" << std::endl;
    }
    assert(engine.isRaceOver());
    assert(engine.getResults().size() == 4);
    for (const auto& r : engine.getRacers()) {
        assert(r.finished && !r.isDNF);
        assert(r.totalCheckpointsPassed == 30);
    }

    std::cout << "PASSED (maxStepPos=" << maxPosJump << "px, maxStepAng=" << maxAngJump << "deg, bfsDivergedFrames=" << bfsDivergedEdges << ")\n";
}

// ---------------------------------------------------------------------------
// Suite 16: presets are loaded distinctly and really change routing (Section 3.3)
// Regression: a UTF-8 BOM in game_rules.json once made every preset silently equal the defaults.
// ---------------------------------------------------------------------------
void testPresetsLoadedAndDiffer() {
    std::cout << "[TEST] Presets: Loaded Distinctly, Non-negative, Different Presets Select Different Routes... ";
    CostNormalization norm;
    PresetWeights bal, spd, eco, saf;
    assert(CircuitLoader::loadGameRules("config/game_rules.json", norm, bal, spd, eco, saf));
    // Documented values from config/game_rules.json must be what was loaded (not the struct defaults).
    assert(spd.w_t == 0.70 && eco.w_f == 0.55 && saf.w_r == 0.35 && saf.w_o == 0.30);
    assert(!(spd.w_t == bal.w_t && eco.w_f == bal.w_f));

    // At least one circuit must have a vertex pair where the four presets choose different paths.
    int totalDifferent = 0;
    const char* tracks[] = {"track1_monza", "track2_canyon", "track3_city"};
    for (int t = 0; t < 3; ++t) {
        CircuitInfo c;
        assert(CircuitLoader::loadCircuit(std::string("config/circuits/") + tracks[t] + ".json",
                                          "config/events/events_track" + std::to_string(t + 1) + ".json", c));
        const PresetWeights* ws[] = {&bal, &spd, &eco, &saf};
        for (const auto& a : c.graph.getAllVertices()) {
            for (const auto& z : c.graph.getAllVertices()) {
                if (a.id == z.id) continue;
                PathResult base = Dijkstra::findShortestPath(c.graph, a.id, z.id, RoutingPreset::Balanced, bal, norm);
                for (int i = 1; i < 4; ++i) {
                    PathResult other = Dijkstra::findShortestPath(c.graph, a.id, z.id, RoutingPreset::Balanced, *ws[i], norm);
                    if (base.found && other.found && base.path != other.path) { ++totalDifferent; break; }
                }
            }
        }
        // The cost shown to the player is exactly the cost optimised: A* must match Dijkstra under each preset.
        int s = 0;
        for (const auto& v : c.graph.getAllVertices()) if (v.type == VertexType::Start) s = v.id;
        for (int i = 0; i < 4; ++i) {
            PathResult d = Dijkstra::findShortestPath(c.graph, s, 10, RoutingPreset::Balanced, *ws[i], norm);
            PathResult a = AStar::findShortestPath(c.graph, s, 10, RoutingPreset::Balanced, *ws[i], norm);
            assert(d.found && a.found && std::abs(d.scalarCost - a.scalarCost) < 1e-9);
        }
    }
    assert(totalDifferent > 0);

    // The loader must refuse a rules file that lacks the cost sections instead of silently using defaults.
    assert(!CircuitLoader::loadGameRules("config/circuits/track1_monza.json", norm, bal, spd, eco, saf));
    std::cout << "PASSED (" << totalDifferent << " vertex pairs routed differently by presets)\n";
}

// ---------------------------------------------------------------------------
// Suite 17: full races on every circuit and every player preset complete, are fully classified and score
// consistently (Sections 4.2, 4.6). Regression: the Economy preset used to loop to a fuel station forever.
// ---------------------------------------------------------------------------
void testFullRacesAllCircuitsAndPresets() {
    std::cout << "[TEST] Integration: Full Race on 3 Circuits x 4 Presets, Complete Classification & Points... ";
    const RoutingPreset presets[] = {RoutingPreset::Balanced, RoutingPreset::Speed, RoutingPreset::Economy, RoutingPreset::Safety};
    const int expectedPoints[] = {25, 18, 15, 12};
    for (int t = 1; t <= 3; ++t) {
        for (RoutingPreset preset : presets) {
            CircuitInfo c;
            assert(CircuitLoader::loadCircuit("config/circuits/track" + std::string(t == 1 ? "1_monza" : t == 2 ? "2_canyon" : "3_city") + ".json",
                                              "config/events/events_track" + std::to_string(t) + ".json", c));
            CostNormalization norm;
            PresetWeights b, s, e, f;
            assert(CircuitLoader::loadGameRules("config/game_rules.json", norm, b, s, e, f));
            RaceEngine eng;
            eng.setAllPresetWeights(b, s, e, f);
            eng.initializeRace(c, 3, preset, b, norm);
            eng.setPlayerDesiredPreset(preset);
            double clock = 0.0;
            while (!eng.isRaceOver() && clock < 400.0) { eng.update(1.0 / 60.0); clock += 1.0 / 60.0; }
            assert(eng.isRaceOver());
            // Race must end before the 180 s limit: every racer completed all laps (no stall).
            assert(clock < 179.0);
            const auto& res = eng.getResults();
            assert(res.size() == 4); // every racer, including any DNF, has a result
            for (size_t i = 0; i < res.size(); ++i) {
                assert(res[i].finishPosition == static_cast<int>(i + 1));
                assert(!res[i].isDNF);
                assert(res[i].lapsCompleted == 3);
                assert(res[i].pointsAwarded == expectedPoints[i]);
                if (i > 0) assert(res[i].finishTime >= res[i - 1].finishTime); // finish order == finish time
            }
        }
    }
    std::cout << "PASSED\n";
}

// ---------------------------------------------------------------------------
// Suite 18: overlapping temporary effects, missing targets and lazy cancellation (Section 4.5)
// ---------------------------------------------------------------------------
void testOverlappingEventsAndCancellation() {
    std::cout << "[TEST] Events: Overlapping Blockages, Missing Target, Lazy Cancellation, Same-Time Order... ";
    CircuitInfo c;
    assert(CircuitLoader::loadCircuit("config/circuits/track1_monza.json", "config/events/events_track1.json", c));
    CostNormalization norm;
    PresetWeights b, s, e, f;
    assert(CircuitLoader::loadGameRules("config/game_rules.json", norm, b, s, e, f));

    int edgeId = -1;
    for (const auto& ed : c.graph.getAllEdges()) if (!ed.isShortcut) { edgeId = ed.id; break; }
    assert(edgeId >= 0);

    auto mk = [&](int id, EventType type, double t, int prio, int target, double dur) {
        RaceEventRecord ev;
        ev.eventId = id; ev.type = type; ev.triggerTime = t; ev.priority = prio; ev.targetId = target;
        ev.isEdgeTarget = true; ev.duration = dur;
        return ev;
    };
    c.scheduledEvents.clear();
    c.scheduledEvents.push_back(mk(101, EventType::RoadBlockage, 1.0, 1, edgeId, 10.0));  // blocks 1..11
    c.scheduledEvents.push_back(mk(102, EventType::RoadBlockage, 5.0, 1, edgeId, 10.0));  // blocks 5..15 (overlaps)
    c.scheduledEvents.push_back(mk(103, EventType::RoadBlockage, 2.0, 1, 987654, 10.0));  // missing edge: ignored safely
    c.scheduledEvents.push_back(mk(104, EventType::RoadBlockage, 3.0, 1, edgeId, 50.0));  // cancelled below: must never fire

    RaceEngine eng;
    eng.setAllPresetWeights(b, s, e, f);
    eng.initializeRace(c, 3, RoutingPreset::Balanced, b, norm);
    assert(eng.cancelScheduledEvent(104));

    auto statusAt = [&](double until) {
        static double clock = 0.0;
        while (clock < until) { eng.update(0.05); clock += 0.05; }
        return eng.getGraph().getEdge(edgeId)->status;
    };
    assert(statusAt(0.5)  == EdgeStatus::Open);     // before any event
    assert(statusAt(1.5)  == EdgeStatus::Blocked);  // first blockage active
    assert(statusAt(6.0)  == EdgeStatus::Blocked);  // both active
    assert(statusAt(12.0) == EdgeStatus::Blocked);  // first expired at 11, second still active => stays blocked
    assert(statusAt(16.0) == EdgeStatus::Open);     // second expired at 15 => restored
    assert(statusAt(20.0) == EdgeStatus::Open);     // cancelled 50 s blockage never applied
    std::cout << "PASSED\n";
}

// ---------------------------------------------------------------------------
// Suite 19: realism - no racer ever turns around on a road (only a true dead end allows reversing).
// Checked on every arrival of every racer in complete races on all circuits and presets.
// ---------------------------------------------------------------------------
void testNoUTurnsInRaces() {
    std::cout << "[TEST] Realism: No U-Turns On Roads In Complete Races (3 circuits x 4 presets, all racers)... ";
    const RoutingPreset presets[] = {RoutingPreset::Balanced, RoutingPreset::Speed, RoutingPreset::Economy, RoutingPreset::Safety};
    long long arrivals = 0, uturns = 0;
    size_t logLines = 0;
    for (int t = 1; t <= 3; ++t) {
        for (RoutingPreset preset : presets) {
            CircuitInfo c;
            const std::string tn = (t == 1) ? "track1_monza" : (t == 2) ? "track2_canyon" : "track3_city";
            assert(CircuitLoader::loadCircuit("config/circuits/" + tn + ".json", "config/events/events_track" + std::to_string(t) + ".json", c));
            CostNormalization norm;
            PresetWeights b, s, e, f;
            assert(CircuitLoader::loadGameRules("config/game_rules.json", norm, b, s, e, f));
            RaceEngine eng;
            eng.setDecisionLogPrinting(false);
            eng.setAllPresetWeights(b, s, e, f);
            eng.initializeRace(c, 3, preset, b, norm);
            eng.setPlayerDesiredPreset(preset);

            const TrackGraph& g = eng.getGraph();
            // per racer: cur = vertex it is on, before = vertex it came from to reach cur
            std::map<int, std::pair<int, int>> state;
            for (const auto& r : eng.getRacers()) state[r.id] = {r.currentVertex, -1};
            double clock = 0.0;
            while (!eng.isRaceOver() && clock < 400.0) {
                eng.update(1.0 / 60.0);
                clock += 1.0 / 60.0;
                for (const auto& r : eng.getRacers()) {
                    auto& st = state[r.id];
                    if (r.currentVertex == st.first) continue;
                    ++arrivals;
                    // every road a car drives must be traffic-legal (one-way rings respected) and not reversed
                    assert(g.isLegalTransition(r.lastTraversedEdgeId, st.first, r.currentVertex));
                    // Arrived at new vertex from old vertex (st.first). A U-turn is returning to 'before'
                    // from a vertex that has more than one road.
                    const bool deadEnd = g.getOutgoingEdges(st.first).size() <= 1;
                    if (st.second >= 0 && r.currentVertex == st.second && !deadEnd) ++uturns;
                    st.second = st.first;
                    st.first = r.currentVertex;
                }
            }
            assert(eng.isRaceOver());
            logLines += eng.getDecisionLog().size();
        }
    }
    assert(arrivals > 1000);
    assert(logLines > 1000);     // the decision log recorded every routing decision
    assert(uturns == 0);
    std::cout << "PASSED (" << arrivals << " arrivals checked, 0 U-turns, " << logLines << " decision-log lines)\n";
}

// ---------------------------------------------------------------------------
// Suite 20: optimality of the route planners under the real driving rules.
// Reference = Bellman-Ford over DIRECTED EDGE STATES, which models exactly the rules the planner must obey:
// no immediate reversal, traffic-flow legality, one-way roads. Dijkstra and A* must match it for every pair.
// ---------------------------------------------------------------------------
void testRoutePlannersOptimalUnderDrivingRules() {
    std::cout << "[TEST] Algorithms: Dijkstra & A* Optimal vs Edge-State Reference (all pairs, 3 circuits)... ";
    CostNormalization norm;
    PresetWeights b, s, e, f;
    assert(CircuitLoader::loadGameRules("config/game_rules.json", norm, b, s, e, f));
    const PresetWeights* ws[] = {&b, &s, &e, &f};
    const RoutingPreset ps[] = {RoutingPreset::Balanced, RoutingPreset::Speed, RoutingPreset::Economy, RoutingPreset::Safety};
    int pairsChecked = 0;
    for (int t = 1; t <= 3; ++t) {
        CircuitInfo c;
        const std::string tn = (t == 1) ? "track1_monza" : (t == 2) ? "track2_canyon" : "track3_city";
        assert(CircuitLoader::loadCircuit("config/circuits/" + tn + ".json", "config/events/events_track" + std::to_string(t) + ".json", c));
        const TrackGraph& g = c.graph;
        // directed states: (edge id, from vertex). Undirected roads give both directions.
        struct St { int edge, from, to; };
        std::vector<St> states;
        for (const auto& ed : g.getAllEdges()) {
            if (ed.status == EdgeStatus::Blocked) continue;
            states.push_back({ed.id, ed.from, ed.to});
            if (!ed.directed) states.push_back({ed.id, ed.to, ed.from});
        }
        std::vector<int> verts;
        for (const auto& v : g.getAllVertices()) verts.push_back(v.id);

        for (int pi = 0; pi < 4; ++pi) {
            const PresetWeights& w = *ws[pi];
            for (int src : verts) {
                // Bellman-Ford over states. Start: any legal first road from src. Transition: next road must
                // not reverse (w != u) and must be a legal traffic transition.
                const double INF = std::numeric_limits<double>::infinity();
                std::vector<double> dist(states.size(), INF);
                for (size_t i = 0; i < states.size(); ++i) {
                    if (states[i].from != src) continue;
                    if (!g.isLegalTransition(states[i].edge, states[i].from, states[i].to)) continue;
                    double cst = g.computeEffectiveEdgeCost(states[i].edge, ps[pi], w, norm);
                    if (cst < INF) dist[i] = cst;
                }
                bool changed = true;
                for (int it = 0; it < static_cast<int>(states.size()) + 1 && changed; ++it) {
                    changed = false;
                    for (size_t i = 0; i < states.size(); ++i) {
                        if (dist[i] == INF) continue;
                        for (size_t j = 0; j < states.size(); ++j) {
                            if (states[j].from != states[i].to) continue;     // must continue from where i ends
                            if (states[j].to == states[i].from) continue;      // no U-turn
                            if (!g.isLegalTransition(states[j].edge, states[j].from, states[j].to)) continue;
                            double cst = g.computeEffectiveEdgeCost(states[j].edge, ps[pi], w, norm);
                            if (cst == INF) continue;
                            if (dist[i] + cst < dist[j] - 1e-12) { dist[j] = dist[i] + cst; changed = true; }
                        }
                    }
                }
                for (int dst : verts) {
                    if (dst == src) continue;
                    double ref = INF;
                    for (size_t i = 0; i < states.size(); ++i) if (states[i].to == dst) ref = std::min(ref, dist[i]);

                    PathResult d = Dijkstra::findShortestPath(g, src, dst, ps[pi], w, norm, -1, true);
                    PathResult a = AStar::findShortestPath(g, src, dst, ps[pi], w, norm, -1, true);
                    if (ref == INF) {
                        assert(!d.found && !a.found);
                    } else {
                        assert(d.found && a.found);
                        assert(std::abs(d.scalarCost - ref) < 1e-9);   // Dijkstra optimal
                        assert(std::abs(a.scalarCost - ref) < 1e-9);   // A* returns the same optimal cost
                        // the returned path itself must obey the driving rules and cost what it claims
                        double sum = 0.0;
                        for (size_t k = 0; k + 1 < d.path.size(); ++k) {
                            if (k >= 1) assert(d.path[k + 1] != d.path[k - 1]);   // no U-turn anywhere on the path
                            int eid = d.edgeIds[k];
                            sum += g.computeEffectiveEdgeCost(eid, ps[pi], w, norm);
                        }
                        assert(std::abs(sum - d.scalarCost) < 1e-9);   // displayed cost == cost optimised
                    }
                    ++pairsChecked;
                }
            }
        }
    }
    // Race condition: a car at a junction planning on from the road it just used (no immediate reversal).
    // Dijkstra and A* with that road forbidden must equal the edge-state reference with the same first-step rule.
    {
        int forbiddenChecks = 0;
        for (int t = 1; t <= 3; ++t) {
            CircuitInfo c;
            const std::string tn = (t == 1) ? "track1_monza" : (t == 2) ? "track2_canyon" : "track3_city";
            assert(CircuitLoader::loadCircuit("config/circuits/" + tn + ".json", "config/events/events_track" + std::to_string(t) + ".json", c));
            const TrackGraph& g = c.graph;
            CostNormalization norm;
            PresetWeights wb, ws, we, wf;
            assert(CircuitLoader::loadGameRules("config/game_rules.json", norm, wb, ws, we, wf));
            struct St { int edge, from, to; };
            std::vector<St> states;
            for (const auto& ed : g.getAllEdges()) {
                if (ed.status == EdgeStatus::Blocked) continue;
                states.push_back({ed.id, ed.from, ed.to});
                if (!ed.directed) states.push_back({ed.id, ed.to, ed.from});
            }
            const double INF = std::numeric_limits<double>::infinity();
            for (const auto& sv : g.getAllVertices()) {
                const int src = sv.id;
                for (const auto& out : g.getOutgoingEdges(src)) {
                    if (g.getOutgoingEdges(src).size() < 2) continue; // dead ends allow reversing (planner resets the rule)
                    const int forb = out.edgeId;
                    std::vector<double> dist(states.size(), INF);
                    for (size_t i = 0; i < states.size(); ++i) {
                        if (states[i].from != src || states[i].edge == forb) continue;
                        if (!g.isLegalTransition(states[i].edge, states[i].from, states[i].to)) continue;
                        double cst = g.computeEffectiveEdgeCost(states[i].edge, RoutingPreset::Balanced, wb, norm);
                        if (cst < INF) dist[i] = cst;
                    }
                    bool changed = true;
                    while (changed) {
                        changed = false;
                        for (size_t i = 0; i < states.size(); ++i) {
                            if (dist[i] == INF) continue;
                            for (size_t j = 0; j < states.size(); ++j) {
                                if (states[j].from != states[i].to || states[j].to == states[i].from) continue;
                                if (!g.isLegalTransition(states[j].edge, states[j].from, states[j].to)) continue;
                                double cst = g.computeEffectiveEdgeCost(states[j].edge, RoutingPreset::Balanced, wb, norm);
                                if (cst == INF) continue;
                                if (dist[i] + cst < dist[j] - 1e-12) { dist[j] = dist[i] + cst; changed = true; }
                            }
                        }
                    }
                    for (const auto& dv : g.getAllVertices()) {
                        if (dv.id == src) continue;
                        double ref = INF;
                        for (size_t i = 0; i < states.size(); ++i) if (states[i].to == dv.id) ref = std::min(ref, dist[i]);
                        PathResult d = Dijkstra::findShortestPath(g, src, dv.id, RoutingPreset::Balanced, wb, norm, forb, true);
                        PathResult a = AStar::findShortestPath(g, src, dv.id, RoutingPreset::Balanced, wb, norm, forb, true);
                        if (ref == INF) { assert(!d.found && !a.found); }
                        else {
                            assert(d.found && a.found);
                            assert(std::abs(d.scalarCost - ref) < 1e-9);
                            assert(std::abs(a.scalarCost - ref) < 1e-9);
                            assert(d.edgeIds.empty() || d.edgeIds[0] != forb);   // never leaves by the road just used
                        }
                        ++forbiddenChecks;
                    }
                }
            }
        }
        std::cout << "[" << forbiddenChecks << " forbidden-start checks] ";
    }
    std::cout << "PASSED (" << pairsChecked << " preset/pair checks)\n";
}

// ---------------------------------------------------------------------------
// Suite 21: BFS and DFS on the real circuits, all pairs, against the same edge-state reference (no reversal,
// traffic rules). BFS must return the minimum number of roads; DFS must reach exactly the reachable set.
// ---------------------------------------------------------------------------
void testBfsAndDfsOnCircuits() {
    std::cout << "[TEST] Algorithms: BFS Minimum Hops & DFS Reachability vs Reference (all pairs, 3 circuits)... ";
    int pairs = 0;
    for (int t = 1; t <= 3; ++t) {
        CircuitInfo c;
        const std::string tn = (t == 1) ? "track1_monza" : (t == 2) ? "track2_canyon" : "track3_city";
        assert(CircuitLoader::loadCircuit("config/circuits/" + tn + ".json", "config/events/events_track" + std::to_string(t) + ".json", c));
        const TrackGraph& g = c.graph;
        struct St { int edge, from, to; };
        std::vector<St> states;
        for (const auto& ed : g.getAllEdges()) {
            if (ed.status == EdgeStatus::Blocked) continue;
            states.push_back({ed.id, ed.from, ed.to});
            if (!ed.directed) states.push_back({ed.id, ed.to, ed.from});
        }
        for (const auto& srcV : g.getAllVertices()) {
            const int src = srcV.id;
            const double INF = std::numeric_limits<double>::infinity();
            // unit-cost reference: fewest roads from src to each state's head
            std::vector<double> hops(states.size(), INF);
            for (size_t i = 0; i < states.size(); ++i)
                if (states[i].from == src && g.isLegalTransition(states[i].edge, states[i].from, states[i].to)) hops[i] = 1.0;
            bool changed = true;
            while (changed) {
                changed = false;
                for (size_t i = 0; i < states.size(); ++i) {
                    if (hops[i] == INF) continue;
                    for (size_t j = 0; j < states.size(); ++j) {
                        if (states[j].from != states[i].to || states[j].to == states[i].from) continue;
                        if (!g.isLegalTransition(states[j].edge, states[j].from, states[j].to)) continue;
                        if (hops[i] + 1.0 < hops[j]) { hops[j] = hops[i] + 1.0; changed = true; }
                    }
                }
            }
            // DFS reachability: plain directed reachability over open roads (DFS traversal ignores turn rules,
            // so its reference is the set of vertices reachable along directed open roads).
            std::set<int> plainReach{src};
            std::vector<int> frontier{src};
            while (!frontier.empty()) {
                int u = frontier.back();
                frontier.pop_back();
                for (const auto& st : states) {
                    if (st.from == u && plainReach.insert(st.to).second) frontier.push_back(st.to);
                }
            }
            std::vector<int> visitOrder = DFS::traverse(g, src);
            std::set<int> dfsSet(visitOrder.begin(), visitOrder.end());
            assert(dfsSet == plainReach);
            for (const auto& dstV : g.getAllVertices()) {
                const int dst = dstV.id;
                if (dst == src) continue;
                double ref = INF;
                for (size_t i = 0; i < states.size(); ++i) if (states[i].to == dst) ref = std::min(ref, hops[i]);
                PathResult b = BFS::findMinEdgePath(g, src, dst, -1, true);
                if (ref == INF) {
                    assert(!b.found);
                } else {
                    assert(b.found);
                    assert(static_cast<double>(b.edgeIds.size()) == ref);   // minimum number of roads
                }
                ++pairs;
            }
        }
    }
    // Checkpoint lap routes (fixed routes and generator) must obey the same traffic rules.
    for (int t = 1; t <= 3; ++t) {
        CircuitInfo c;
        const std::string tn = (t == 1) ? "track1_monza" : (t == 2) ? "track2_canyon" : "track3_city";
        assert(CircuitLoader::loadCircuit("config/circuits/" + tn + ".json", "config/events/events_track" + std::to_string(t) + ".json", c));
        CostNormalization norm;
        PresetWeights wb, ws, we, wf;
        assert(CircuitLoader::loadGameRules("config/game_rules.json", norm, wb, ws, we, wf));
        int st = 0;
        std::vector<std::pair<int, int>> cps;
        for (const auto& v : c.graph.getAllVertices()) {
            if (v.type == VertexType::Start) st = v.id;
            if (v.checkpointOrder >= 1) cps.push_back({v.checkpointOrder, v.id});
        }
        std::sort(cps.begin(), cps.end());
        std::vector<int> order;
        for (auto& p : cps) order.push_back(p.second);
        PathResult lap = Dijkstra::planCheckpointRoute(c.graph, st, order, st, RoutingPreset::Balanced, wb, norm);
        assert(lap.found);
        for (size_t k = 0; k + 1 < lap.path.size(); ++k) {
            assert(c.graph.isLegalTransition(lap.edgeIds[k], lap.path[k], lap.path[k + 1]));
            if (k >= 1) assert(lap.path[k + 1] != lap.path[k - 1]);
        }
    }
    std::cout << "PASSED (" << pairs << " BFS pair checks; DFS reachability traversal checked)\n";
}

// ---------------------------------------------------------------------------
// Suite 22: robustness. Overlapping closures that block the only exit of a junction must never disqualify a car:
// the car waits (documented recovery rule) and the race continues. Regression for the stranding defect.
// ---------------------------------------------------------------------------
void testStrandedCarsWaitInsteadOfDNF() {
    std::cout << "[TEST] Robustness: Overlapping Closures Make Cars Wait, Never Disqualify... ";
    CircuitInfo c;
    assert(CircuitLoader::loadCircuit("config/circuits/track1_monza.json", "config/events/events_track1.json", c));
    CostNormalization norm;
    PresetWeights b, s, e, f;
    assert(CircuitLoader::loadGameRules("config/game_rules.json", norm, b, s, e, f));
    // the review's trap: road 10 closed at 10 s for 10 s, and again 15-45 s (overlapping)
    RaceEventRecord first;
    first.eventId = 901; first.type = EventType::RoadBlockage; first.triggerTime = 10.0; first.priority = 1;
    first.targetId = 10; first.isEdgeTarget = true; first.duration = 10.0;
    RaceEventRecord second = first;
    second.eventId = 902; second.triggerTime = 15.0; second.duration = 30.0;
    c.scheduledEvents.push_back(first);
    c.scheduledEvents.push_back(second);

    RaceEngine eng;
    eng.setDecisionLogPrinting(false);
    eng.setAllPresetWeights(b, s, e, f);
    eng.initializeRace(c, 3, RoutingPreset::Balanced, b, norm);
    double clock = 0.0;
    while (!eng.isRaceOver() && clock < 200.0) { eng.update(1.0 / 60.0); clock += 1.0 / 60.0; }
    assert(eng.isRaceOver());
    for (const auto& r : eng.getRacers()) {
        assert(!r.isDNF);                                  // nobody was disqualified by the closures
        assert(r.dnfReason.find("No Route") == std::string::npos);
    }
    assert(eng.getResults().size() == 4);                 // every racer is classified
    std::cout << "PASSED\n";
}

// ---------------------------------------------------------------------------
// Suite 23: data-driven traffic rules, consistent fuel model, and exact dead-end analysis.
// ---------------------------------------------------------------------------
void testDataDrivenTrafficFuelAndDeadEnds() {
    std::cout << "[TEST] Model: Traffic Rules From Data, Planner Fuel = Movement Fuel, Precise Dead Ends... ";
    CostNormalization norm;
    PresetWeights b, s, e, f;
    assert(CircuitLoader::loadGameRules("config/game_rules.json", norm, b, s, e, f));
    for (int t = 1; t <= 3; ++t) {
        CircuitInfo c;
        const std::string tn = (t == 1) ? "track1_monza" : (t == 2) ? "track2_canyon" : "track3_city";
        assert(CircuitLoader::loadCircuit("config/circuits/" + tn + ".json", "config/events/events_track" + std::to_string(t) + ".json", c));
        const TrackGraph& g = c.graph;

        // The roundabout rings are one-way and come from the data: 26->27 is the ring direction, 27->26 is illegal.
        if (t == 1) {
            assert(g.isLegalTransition(21, 27, 26));
            assert(!g.isLegalTransition(21, 26, 27));
            assert(g.getEdge(21)->roundaboutId == 1);
        }
        // Two-way roads are legal both ways.
        for (const auto& ed : g.getAllEdges()) {
            if (ed.oneWayFrom < 0 && !ed.directed) {
                assert(g.isLegalTransition(ed.id, ed.from, ed.to) && g.isLegalTransition(ed.id, ed.to, ed.from));
            }
        }

        // Planner fuel for a route equals the fuel that movement burns for the same roads (same formula).
        int st = 0;
        for (const auto& v : g.getAllVertices()) if (v.type == VertexType::Start) st = v.id;
        for (const auto& v : g.getAllVertices()) {
            if (v.id == st) continue;
            PathResult r = Dijkstra::findShortestPath(g, st, v.id, RoutingPreset::Balanced, b, norm, -1, true);
            if (!r.found) continue;
            double sum = 0.0;
            for (int eid : r.edgeIds) sum += g.effectiveFuelOf(eid);
            assert(std::abs(sum - r.estimatedFuel) < 1e-9);
        }

        // Dead ends: the spur/junction roads are flagged; the open shortcut loop is not (regression: V16 on Monza).
        auto dead = DFS::findDeadEnds(g, st);
        assert(!dead.empty());
        if (t == 1) {
            assert(std::find(dead.begin(), dead.end(), 41) != dead.end());   // authored dead end
            assert(std::find(dead.begin(), dead.end(), 16) == dead.end());   // on the open shortcut loop
        }
    }
    std::cout << "PASSED\n";
}

// ---------------------------------------------------------------------------
// Suite 24: generated tracks are playable (Challenge 1) and Shortcut Fox uses designated shortcuts (Section 4.4).
// ---------------------------------------------------------------------------
void testGeneratedTracksPlayableAndShortcutFox() {
    std::cout << "[TEST] Playability: 5 Generated Tracks Race Without Any DNF; Shortcut Fox Takes Shortcuts... ";
    CostNormalization norm;
    PresetWeights b, s, e, f;
    assert(CircuitLoader::loadGameRules("config/game_rules.json", norm, b, s, e, f));

    for (unsigned seed = 1; seed <= 5; ++seed) {
        CircuitInfo c;
        c.name = "Generated " + std::to_string(seed);
        c.graph = BacktrackingGenerator::generateValidTrack(30, seed);
        std::string why;
        assert(BacktrackingGenerator::validateCircuit(c.graph, &why));
        RaceEngine eng;
        eng.setDecisionLogPrinting(false);
        eng.setAllPresetWeights(b, s, e, f);
        eng.initializeRace(c, 2, RoutingPreset::Balanced, b, norm);
        double clock = 0.0;
        while (!eng.isRaceOver() && clock < 200.0) { eng.update(1.0 / 60.0); clock += 1.0 / 60.0; }
        assert(eng.isRaceOver());
        for (const auto& r : eng.getRacers()) assert(!r.isDNF);   // nobody runs out of fuel or is stranded
        assert(eng.getResults().size() == 4);
    }

    // Shortcut Fox takes an open designated shortcut on Monza (it values shortcut roads at zero cost).
    CircuitInfo m;
    assert(CircuitLoader::loadCircuit("config/circuits/track1_monza.json", "config/events/events_track1.json", m));
    RaceEngine eng;
    eng.setDecisionLogPrinting(false);
    eng.setAllPresetWeights(b, s, e, f);
    eng.initializeRace(m, 3, RoutingPreset::Balanced, b, norm);
    double clock = 0.0;
    while (!eng.isRaceOver() && clock < 200.0) { eng.update(1.0 / 60.0); clock += 1.0 / 60.0; }
    bool tookShortcut = false;
    for (const auto& line : eng.getDecisionLog()) {
        if (line.find("TAKE open, legal shortcut") != std::string::npos) { tookShortcut = true; break; }
    }
    assert(tookShortcut);
    std::cout << "PASSED\n";
}

int main() {
    std::cout << "========================================================\n";
    std::cout << "  SMART RACING CHAMPIONSHIP: CORE ALGORITHM AUDIT SUITE\n";
    std::cout << "========================================================\n\n";

    testBinaryMinHeap();
    testEventAndChampionshipOrdering();
    testGraphAndBFS();
    testGraphMutationValidation();
    testDirectedDFSAndDeadEnds();
    testDijkstraAndAStarOptimality();
    testCircuitEventLoading();
    testScheduledEffectExpiry();
    testRouteCostInputValidation();
    testKnapsackAndExhaustiveDP();
    testRefuelDPValidation();
    testPrimMSTUndirected();
    testSortingPatternsAndStability();
    testBacktrackingGeneratorFailureHandling();
    testRealisticDrivingDynamicsAndTrafficRules();
    testPresetsLoadedAndDiffer();
    testFullRacesAllCircuitsAndPresets();
    testOverlappingEventsAndCancellation();
    testNoUTurnsInRaces();
    testRoutePlannersOptimalUnderDrivingRules();
    testBfsAndDfsOnCircuits();
    testStrandedCarsWaitInsteadOfDNF();
    testDataDrivenTrafficFuelAndDeadEnds();
    testGeneratedTracksPlayableAndShortcutFox();

    std::cout << "\n========================================================\n";
    std::cout << "  ALL 24 COMPREHENSIVE TEST SUITES PASSED!\n";
    std::cout << "========================================================\n";
    return 0;
}

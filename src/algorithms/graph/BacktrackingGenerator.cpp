#include "algorithms/graph/BacktrackingGenerator.hpp"
#include "algorithms/graph/PrimMST.hpp"
#include "algorithms/graph/Dijkstra.hpp"
#include "algorithms/graph/DFS.hpp"
#include <cmath>
#include <chrono>
#include <algorithm>
#include <iostream>
#include <unordered_set>
#include <cmath>

namespace src {

static double calcDist(double x1, double y1, double x2, double y2) {
    return std::hypot(x1 - x2, y1 - y2);
}

bool BacktrackingGenerator::validateCircuit(const TrackGraph& graph, std::string* outFailureReason) {
    if (outFailureReason) outFailureReason->clear();
    const auto& vertices = graph.getAllVertices();
    const auto& edges = graph.getAllEdges();

    // Minimum generated topology: start, 10 distinct checkpoints, station,
    // nitro pickup, and one dead-end vertex.
    if (vertices.size() < 14) {
        if (outFailureReason) *outFailureReason = "Too few vertices (< 14)";
        return false;
    }

    // Validate all vertex values and require exactly one lap-boundary start.
    const Vertex* start = nullptr;
    int startCount = 0;
    int fuelStationCount = 0;
    int nitroPickupCount = 0;
    for (const auto& v : vertices) {
        if (v.type == VertexType::Start) {
            start = &v;
            startCount++;
        }
        if (v.type == VertexType::FuelStation && v.active) fuelStationCount++;
        if (v.type == VertexType::NitroPickup && v.active) nitroPickupCount++;
        if (!std::isfinite(v.x) || !std::isfinite(v.y)) {
            if (outFailureReason) *outFailureReason = "Vertex coordinates must be finite";
            return false;
        }
    }
    if (startCount != 1 || !start) {
        if (outFailureReason) *outFailureReason = "Circuit must have exactly one Start vertex";
        return false;
    }
    if (fuelStationCount == 0 || nitroPickupCount == 0) {
        if (outFailureReason) *outFailureReason = "Circuit must contain at least one fuel station and nitro pickup";
        return false;
    }

    // Require exactly one correctly typed vertex for each mandatory order.
    std::vector<const Vertex*> checkpoints(10, nullptr);
    for (const auto& v : vertices) {
        if (v.checkpointOrder >= 1 && v.checkpointOrder <= 10) {
            if (v.type != VertexType::Checkpoint || checkpoints[v.checkpointOrder - 1] != nullptr) {
                if (outFailureReason) *outFailureReason = "Checkpoint orders must be unique and typed as Checkpoint";
                return false;
            }
            checkpoints[v.checkpointOrder - 1] = &v;
        } else if (v.type == VertexType::Checkpoint) {
            if (outFailureReason) *outFailureReason = "Checkpoint vertex has an invalid checkpoint order";
            return false;
        }
    }
    for (int i = 0; i < 10; ++i) {
        if (!checkpoints[i]) {
            if (outFailureReason) *outFailureReason = "Missing mandatory checkpoint " + std::to_string(i + 1);
            return false;
        }
    }

    // Validate road endpoints and numeric fields before any traversal/routing.
    int shortcutCount = 0;
    for (const auto& e : edges) {
        if (!graph.getVertex(e.from) || !graph.getVertex(e.to) ||
            !std::isfinite(e.distance) || !std::isfinite(e.baseTime) || !std::isfinite(e.fuelCost) ||
            e.distance < 0.0 || e.baseTime < 0.0 || e.fuelCost < 0.0 ||
            e.difficulty < 1 || e.difficulty > 5) {
            if (outFailureReason) *outFailureReason = "Road endpoint or numeric fields are invalid";
            return false;
        }
        if (e.isShortcut) shortcutCount++;
    }
    if (shortcutCount < 2) {
        if (outFailureReason) *outFailureReason = "Fewer than 2 shortcuts found";
        return false;
    }

    // Check dead end exists
    auto deadEnds = DFS::findDeadEnds(graph, start->id);
    if (deadEnds.empty()) {
        if (outFailureReason) *outFailureReason = "No dead end vertex found";
        return false;
    }

    // Check cycle exists
    std::vector<int> cycle;
    if (!DFS::detectCycle(graph, cycle)) {
        if (outFailureReason) *outFailureReason = "No cycle found in track network";
        return false;
    }

    // Check reachability of 1..10 in order and return to Start
    std::vector<int> cpIds;
    for (const auto* cp : checkpoints) {
        cpIds.push_back(cp->id);
    }

    PathResult route = Dijkstra::planCheckpointRoute(graph, start->id, cpIds, start->id);
    if (!route.found) {
        if (outFailureReason) *outFailureReason = "Checkpoints not sequentially reachable to lap boundary";
        return false;
    }

    // Multi-lap fuel feasibility validation (Defect 11 & Section 4.3):
    // Car starts with 100u, traverses all 3 laps across the sequential checkpoint route,
    // burns fuel per edge formula (fuelCost * (1.0 + 0.1*(difficulty-1))),
    // and refuels up to 40u at active fuel stations (capped at 100u). Must not drop below 0.
    const int totalLapsToSimulate = 3;
    double simulatedFuel = 100.0;
    for (int lap = 1; lap <= totalLapsToSimulate; ++lap) {
        for (int eId : route.edgeIds) {
            const Edge* edge = graph.getEdge(eId);
            if (edge) {
                double burn = edge->fuelCost * (1.0 + 0.1 * (edge->difficulty - 1));
                simulatedFuel -= burn;
                if (simulatedFuel < 0.0) {
                    if (outFailureReason) *outFailureReason = "Route fails multi-lap fuel feasibility on Lap " + std::to_string(lap);
                    return false;
                }
                const Vertex* toNode = graph.getVertex(edge->to);
                if (toNode && toNode->type == VertexType::FuelStation && toNode->active) {
                    simulatedFuel = std::min(100.0, simulatedFuel + 40.0);
                }
            }
        }
    }

    return true;
}

// Backtracking recursive placement of checkpoints and services
static bool backtrackPlacement(TrackGraph& graph,
                              const std::vector<int>& candidateVertexIds,
                              size_t currentIndex,
                              int nextCheckpointToAssign,
                              bool fuelStationPlaced,
                              bool nitroPickupPlaced,
                              GenerationStats& stats) {
    stats.statesExplored++;

    // Base condition: all 10 checkpoints placed, plus fuel station and nitro pickup
    if (nextCheckpointToAssign > 10 && fuelStationPlaced && nitroPickupPlaced) {
        // Validate circuit
        std::string err;
        stats.candidatesTested++;
        if (BacktrackingGenerator::validateCircuit(graph, &err)) {
            return true;
        }
        stats.rejectedInvalidCandidates++;
        stats.statesPruned++;
        return false;
    }

    if (currentIndex >= candidateVertexIds.size()) {
        stats.statesPruned++;
        return false;
    }

    int vId = candidateVertexIds[currentIndex];
    const Vertex* v = graph.getVertex(vId);
    if (!v || v->type == VertexType::Start) {
        return backtrackPlacement(graph, candidateVertexIds, currentIndex + 1,
                                  nextCheckpointToAssign, fuelStationPlaced, nitroPickupPlaced, stats);
    }

    // Option 1: Assign as Checkpoint (if <= 10)
    if (nextCheckpointToAssign <= 10) {
        Vertex* vMut = const_cast<Vertex*>(v);
        VertexType oldType = vMut->type;
        int oldOrder = vMut->checkpointOrder;

        vMut->type = VertexType::Checkpoint;
        vMut->checkpointOrder = nextCheckpointToAssign;

        if (backtrackPlacement(graph, candidateVertexIds, currentIndex + 1,
                               nextCheckpointToAssign + 1, fuelStationPlaced, nitroPickupPlaced, stats)) {
            return true;
        }

        // Backtrack
        vMut->type = oldType;
        vMut->checkpointOrder = oldOrder;
    }

    // Option 2: Assign as Fuel Station (if not yet placed)
    if (!fuelStationPlaced) {
        // Pruning rule 1: Spacing - ensure degree >= 2 so not a dead end
        if (graph.getOutgoingEdges(vId).size() >= 2) {
            Vertex* vMut = const_cast<Vertex*>(v);
            VertexType oldType = vMut->type;
            vMut->type = VertexType::FuelStation;

            if (backtrackPlacement(graph, candidateVertexIds, currentIndex + 1,
                                   nextCheckpointToAssign, true, nitroPickupPlaced, stats)) {
                return true;
            }

            vMut->type = oldType;
        } else {
            stats.statesPruned++;
        }
    }

    // Option 3: Assign as Nitro Pickup (if not yet placed)
    if (!nitroPickupPlaced) {
        if (graph.getOutgoingEdges(vId).size() >= 2) {
            Vertex* vMut = const_cast<Vertex*>(v);
            VertexType oldType = vMut->type;
            vMut->type = VertexType::NitroPickup;

            if (backtrackPlacement(graph, candidateVertexIds, currentIndex + 1,
                                   nextCheckpointToAssign, fuelStationPlaced, true, stats)) {
                return true;
            }

            vMut->type = oldType;
        } else {
            stats.statesPruned++;
        }
    }

    // Option 4: Leave as standard Intersection / Transit vertex
    if (backtrackPlacement(graph, candidateVertexIds, currentIndex + 1,
                           nextCheckpointToAssign, fuelStationPlaced, nitroPickupPlaced, stats)) {
        return true;
    }

    stats.statesPruned++;
    return false;
}

TrackGraph BacktrackingGenerator::generateValidTrack(int vertexCount, unsigned int seed, GenerationStats* outStats) {
    auto startTime = std::chrono::high_resolution_clock::now();
    GenerationStats stats;

    // Minimum 14 vertices: start + 10 checkpoints + station + nitro + dead end.
    if (vertexCount < 14) {
        stats.rejectedInvalidCandidates++;
        auto endTime = std::chrono::high_resolution_clock::now();
        stats.generationTimeMs = std::chrono::duration<double, std::milli>(endTime - startTime).count();
        if (outStats) {
            *outStats = stats;
        }
        return TrackGraph();
    }

    const int maxAttempts = 10;
    for (int attempt = 0; attempt < maxAttempts; ++attempt) {
        std::mt19937 rng(seed + attempt * 1013);
        TrackGraph candidateG;

        int ringCount = vertexCount - 1;
        double cx = 500.0, cy = 350.0;
        double rx = 380.0, ry = 250.0;

        for (int i = 0; i < ringCount; ++i) {
            double angle = (2.0 * 3.141592653589793 * i) / ringCount;
            double rJitter = std::uniform_real_distribution<double>(-25.0, 25.0)(rng);
            double vx = cx + (rx + rJitter) * std::cos(angle);
            double vy = cy + (ry + rJitter) * std::sin(angle);

            Vertex v;
            v.id = i;
            v.x = std::round(vx);
            v.y = std::round(vy);
            v.name = "Node " + std::to_string(i);
            v.type = (i == 0) ? VertexType::Start : VertexType::Intersection;
            v.checkpointOrder = -1;
            v.active = true;
            candidateG.addVertex(v);
        }

        // Add 1 Dead End vertex outside the ring
        Vertex deadEnd;
        deadEnd.id = vertexCount - 1;
        deadEnd.x = 500.0;
        deadEnd.y = 50.0;
        deadEnd.name = "Spur Overlook";
        deadEnd.type = VertexType::DeadEnd;
        deadEnd.checkpointOrder = -1;
        deadEnd.active = true;
        candidateG.addVertex(deadEnd);

        int edgeIdCounter = 1;
        std::vector<Edge> candidateEdges;

        // Connect candidate ring roads
        for (int i = 0; i < ringCount; ++i) {
            int next = (i + 1) % ringCount;
            Edge e;
            e.id = edgeIdCounter++;
            e.from = i;
            e.to = next;
            e.difficulty = (i % 3) + 1;
            e.isShortcut = false;
            e.directed = false;
            e.status = EdgeStatus::Open;
            const Vertex* v1 = candidateG.getVertex(e.from);
            const Vertex* v2 = candidateG.getVertex(e.to);
            e.distance = std::round(calcDist(v1->x, v1->y, v2->x, v2->y));
            e.baseTime = std::round(e.distance / 45.0 * 10.0) / 10.0;
            e.fuelCost = std::round(e.distance / 80.0 * 10.0) / 10.0;
            candidateG.addEdge(e);
            candidateEdges.push_back(e);
        }

        // Connect Dead End spur road
        int spurAttach = ringCount / 2;
        Edge deadEdge;
        deadEdge.id = edgeIdCounter++;
        deadEdge.from = spurAttach;
        deadEdge.to = deadEnd.id;
        deadEdge.difficulty = 3;
        deadEdge.isShortcut = false;
        deadEdge.directed = false;
        deadEdge.status = EdgeStatus::Open;
        const Vertex* vDE = candidateG.getVertex(spurAttach);
        deadEdge.distance = std::round(calcDist(vDE->x, vDE->y, deadEnd.x, deadEnd.y));
        deadEdge.baseTime = std::round(deadEdge.distance / 40.0 * 10.0) / 10.0;
        deadEdge.fuelCost = std::round(deadEdge.distance / 25.0 * 10.0) / 10.0;
        candidateG.addEdge(deadEdge);
        candidateEdges.push_back(deadEdge);

        // Add 2 Cross-infield shortcuts
        Edge sc1;
        sc1.id = edgeIdCounter++;
        sc1.from = 2;
        sc1.to = ringCount / 2 - 1;
        sc1.difficulty = 4;
        sc1.isShortcut = true;
        sc1.directed = false;
        sc1.status = EdgeStatus::Open;
        const Vertex* vS1A = candidateG.getVertex(sc1.from);
        const Vertex* vS1B = candidateG.getVertex(sc1.to);
        sc1.distance = std::round(calcDist(vS1A->x, vS1A->y, vS1B->x, vS1B->y));
        sc1.baseTime = std::round(sc1.distance / 40.0 * 10.0) / 10.0;
        sc1.fuelCost = std::round(sc1.distance / 25.0 * 10.0) / 10.0;
        candidateG.addEdge(sc1);
        candidateEdges.push_back(sc1);

        Edge sc2;
        sc2.id = edgeIdCounter++;
        sc2.from = ringCount / 2 + 1;
        sc2.to = ringCount - 2;
        sc2.difficulty = 5;
        sc2.isShortcut = true;
        sc2.directed = false;
        sc2.status = EdgeStatus::Open;
        const Vertex* vS2A = candidateG.getVertex(sc2.from);
        const Vertex* vS2B = candidateG.getVertex(sc2.to);
        sc2.distance = std::round(calcDist(vS2A->x, vS2A->y, vS2B->x, vS2B->y));
        sc2.baseTime = std::round(sc2.distance / 40.0 * 10.0) / 10.0;
        sc2.fuelCost = std::round(sc2.distance / 25.0 * 10.0) / 10.0;
        candidateG.addEdge(sc2);
        candidateEdges.push_back(sc2);

        // 3. Compute Prim's MST backbone to establish connectivity
        MSTResult mst = PrimMST::computeMST(candidateG);
        if (!mst.isConnectedSpanningTree) {
            stats.rejectedInvalidCandidates++;
            continue;
        }

        // 4. Construct final TrackGraph using MST backbone edges first
        TrackGraph g;
        for (const auto& v : candidateG.getAllVertices()) {
            g.addVertex(v);
        }

        std::unordered_set<int> mstEdgeSet(mst.mstEdgeIds.begin(), mst.mstEdgeIds.end());
        int finalEdgeId = 1;

        // Add MST backbone edges
        for (int eid : mst.mstEdgeIds) {
            const Edge* origE = candidateG.getEdge(eid);
            if (origE) {
                Edge e = *origE;
                e.id = finalEdgeId++;
                g.addEdge(e);
            }
        }

        // 5. Add extra candidate roads (cycle closures and shortcuts)
        for (const auto& candE : candidateEdges) {
            if (mstEdgeSet.find(candE.id) == mstEdgeSet.end()) {
                Edge extraE = candE;
                extraE.id = finalEdgeId++;
                g.addEdge(extraE);
            }
        }

        // 6. Backtracking placement of 10 checkpoints along the circuit
        std::vector<int> candidateNodes;
        for (int i = 1; i < ringCount; ++i) {
            candidateNodes.push_back(i);
        }

        // Backtrack to assign Checkpoints 1..10, Fuel Station, and Nitro
        bool placed = backtrackPlacement(g, candidateNodes, 0, 1, false, false, stats);
        if (placed) {
            std::string reason;
            if (validateCircuit(g, &reason)) {
                auto endTime = std::chrono::high_resolution_clock::now();
                stats.generationTimeMs = std::chrono::duration<double, std::milli>(endTime - startTime).count();
                if (outStats) {
                    *outStats = stats;
                }
                // Fuel calibration (applied after validation, so the search is unaffected): scale the track's
                // fuel per metre so that no road needs more than 24 units, i.e. less than the 25-unit refuel
                // threshold. A car holding at least 25% fuel can then always take its next road.
                double maxRoadFuel = 0.0;
                for (const auto& e : g.getAllEdges()) maxRoadFuel = std::max(maxRoadFuel, g.effectiveFuelOf(e.id));
                if (maxRoadFuel > 24.0) {
                    const double scale = 24.0 / maxRoadFuel;
                    for (const auto& e : g.getAllEdges()) {
                        if (Edge* m = g.getEdgeMutable(e.id)) m->fuelCost *= scale;
                    }
                }
                return g;
            }
        }

        stats.rejectedInvalidCandidates++;
    }

    auto endTime = std::chrono::high_resolution_clock::now();
    stats.generationTimeMs = std::chrono::duration<double, std::milli>(endTime - startTime).count();
    if (outStats) {
        *outStats = stats;
    }
    return TrackGraph();
}

} // namespace src

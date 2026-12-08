#include "algorithms/graph/PrimMST.hpp"
#include "core/BinaryMinHeap.hpp"
#include <unordered_map>
#include <algorithm>
#include <chrono>
#include <cmath>

namespace src {

struct PrimHeapEdge {
    int edgeId;
    int u;
    int v;
    double weight;

    bool operator<(const PrimHeapEdge& other) const {
        return weight < other.weight;
    }
    bool operator>(const PrimHeapEdge& other) const {
        return weight > other.weight;
    }
};

MSTResult PrimMST::computeMST(const TrackGraph& graph,
                              std::vector<PrimTraceStep>* trace) {
    auto startTime = std::chrono::high_resolution_clock::now();
    MSTResult result;
    result.stats.reset();
    if (trace) trace->clear();

    const auto& allVertices = graph.getAllVertices();
    if (allVertices.empty()) {
        result.isConnectedSpanningTree = false;
        return result;
    }

    // Validate undirected graph requirement: Prim's algorithm is only defined on undirected graphs
    for (const auto& edge : graph.getAllEdges()) {
        if (edge.status != EdgeStatus::Blocked &&
            (edge.directed || !std::isfinite(edge.distance))) {
            result.isConnectedSpanningTree = false;
            auto endTime = std::chrono::high_resolution_clock::now();
            result.stats.executionTimeUs = std::chrono::duration<double, std::micro>(endTime - startTime).count();
            return result;
        }
    }

    std::unordered_map<int, bool> inMST;
    for (const auto& v : allVertices) {
        inMST[v.id] = false;
    }

    BinaryMinHeap<PrimHeapEdge, std::less<PrimHeapEdge>> pq;
    int startV = allVertices[0].id;
    inMST[startV] = true;
    result.stats.visitedNodes++;

    // Add all edges of startV to pq
    for (const auto& entry : graph.getOutgoingEdges(startV)) {
        const Edge* e = graph.getEdge(entry.edgeId);
        if (e && e->status != EdgeStatus::Blocked) {
            pq.push({e->id, startV, entry.targetVertex, e->distance});
        }
    }

    size_t verticesInMST = 1;

    while (!pq.empty() && verticesInMST < allVertices.size()) {
        PrimHeapEdge bestEdge = pq.pop();

        if (trace) {
            PrimTraceStep step;
            step.chosenEdgeId = bestEdge.edgeId;
            step.u = bestEdge.u;
            step.v = bestEdge.v;
            step.weight = bestEdge.weight;
            step.accepted = !inMST[bestEdge.v];
            step.mstEdgesSoFar = static_cast<int>(result.mstEdgeIds.size()) + (step.accepted ? 1 : 0);
            step.cumulativeWeight = result.totalWeight + (step.accepted ? bestEdge.weight : 0.0);
            std::vector<PrimCandidateEdge> cands;
            cands.reserve(pq.data().size());
            for (const auto& pe : pq.data()) {
                cands.push_back({pe.edgeId, pe.u, pe.v, pe.weight, inMST[pe.v]});
            }
            std::sort(cands.begin(), cands.end(), [](const PrimCandidateEdge& a, const PrimCandidateEdge& b) {
                if (a.formsCycle != b.formsCycle) return !a.formsCycle;
                if (a.weight != b.weight) return a.weight < b.weight;
                return a.edgeId < b.edgeId;
            });
            if (cands.size() > 6) cands.resize(6);
            step.cutCandidates = std::move(cands);
            trace->push_back(std::move(step));
        }

        if (inMST[bestEdge.v]) {
            continue; // Already in MST
        }

        // Include this edge in MST
        inMST[bestEdge.v] = true;
        verticesInMST++;
        result.stats.visitedNodes++;
        result.stats.expandedNodes++;
        result.mstEdgeIds.push_back(bestEdge.edgeId);
        result.totalWeight += bestEdge.weight;

        // Push new candidate edges from bestEdge.v
        for (const auto& entry : graph.getOutgoingEdges(bestEdge.v)) {
            result.stats.relaxedEdges++;
            if (!inMST[entry.targetVertex]) {
                const Edge* e = graph.getEdge(entry.edgeId);
                if (e && e->status != EdgeStatus::Blocked) {
                    pq.push({e->id, bestEdge.v, entry.targetVertex, e->distance});
                }
            }
        }
    }

    result.stats.heapOperations = pq.getOperations();
    result.isConnectedSpanningTree = (verticesInMST == allVertices.size());

    auto endTime = std::chrono::high_resolution_clock::now();
    result.stats.executionTimeUs = std::chrono::duration<double, std::micro>(endTime - startTime).count();
    return result;
}

} // namespace src

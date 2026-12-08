#include "algorithms/graph/AStar.hpp"
#include "core/BinaryMinHeap.hpp"
#include <unordered_map>
#include <chrono>
#include <algorithm>

namespace src {

struct AStarHeapNode {
    int vertexId;
    double fScore; // gScore + hScore

    bool operator<(const AStarHeapNode& other) const {
        return fScore < other.fScore;
    }
    bool operator>(const AStarHeapNode& other) const {
        return fScore > other.fScore;
    }
};

PathResult AStar::findShortestPath(const TrackGraph& graph,
                                     int startVertex,
                                     int targetVertex,
                                     RoutingPreset preset,
                                     const PresetWeights& weights,
                                     const CostNormalization& norm,
                                     int forbiddenFirstEdgeId,
                                     bool enforceTrafficRules) {
    auto startTime = std::chrono::high_resolution_clock::now();
    PathResult res;
    res.stats.reset();

    if (!graph.getVertex(startVertex) || !graph.getVertex(targetVertex)) {
        res.found = false;
        return res;
    }
    if (startVertex == targetVertex) {
        res.found = true;
        res.path = {startVertex};
        res.stats.visitedNodes = 1;
        res.stats.executionTimeUs = std::chrono::duration<double, std::micro>(
            std::chrono::high_resolution_clock::now() - startTime).count();
        return res;
    }
    // A car may turn around only at a dead end (a vertex with a single road).
    if (graph.getOutgoingEdges(startVertex).size() <= 1) forbiddenFirstEdgeId = -1;

    // Exact search over ROAD STATES. A state is a road travelled in one direction, (edge, from, to).
    // Node-based search keeps one arrival per vertex and cannot honour the no-reversal rule exactly, because
    // the legal continuations depend on the road a car arrived by. Searching over states makes every
    // returned path the true optimum under the driving rules (no reversal, one-way roads, traffic rules).
    struct RoadState { int edgeId; int from; int to; };
    struct Node {
        long long key;
        double cost;
        bool operator<(const Node& other) const {
            if (cost != other.cost) return cost < other.cost;
            return key < other.key;
        }
    };
    auto stateKey = [&graph](int edgeId, int from) -> long long {
        const Edge* e = graph.getEdge(edgeId);
        return static_cast<long long>(edgeId) * 2 + ((e && from == e->from) ? 0 : 1);
    };

    std::unordered_map<long long, RoadState> info;
    std::unordered_map<long long, double> dist;
    std::unordered_map<long long, long long> parent;
    std::unordered_map<long long, bool> closed;
    BinaryMinHeap<Node, std::less<Node>> pq;
    const double minRatio = graph.getMinCostPerDistance(preset, weights, norm);
    auto h = [&](int v) { return graph.computeAdmissibleHeuristicWithRatio(v, targetVertex, minRatio); };

    for (const auto& entry : graph.getOutgoingEdges(startVertex)) {
        if (entry.edgeId == forbiddenFirstEdgeId) continue;
        if (enforceTrafficRules && !graph.isLegalTransition(entry.edgeId, startVertex, entry.targetVertex)) continue;
        const Edge* edge = graph.getEdge(entry.edgeId);
        if (!edge || edge->status == EdgeStatus::Blocked) continue;
        const double c = graph.computeEffectiveEdgeCost(entry.edgeId, preset, weights, norm);
        if (c == std::numeric_limits<double>::infinity()) continue;
        res.stats.relaxedEdges++;
        const long long k = stateKey(entry.edgeId, startVertex);
        if (!dist.count(k) || c < dist[k]) {
            dist[k] = c;
            parent[k] = -1;
            info[k] = {entry.edgeId, startVertex, entry.targetVertex};
            pq.push({k, c + h(entry.targetVertex)});
        }
    }

    long long found = -1;
    while (!pq.empty()) {
        const Node top = pq.pop();
        if (closed[top.key]) continue;
        closed[top.key] = true;
        res.stats.expandedNodes++;
        const RoadState st = info[top.key];
        if (searchTraceEnabled()) {
            SearchStep step{st.to, res.stats.expandedNodes, res.stats.relaxedEdges, pq.getOperations()};
            step.pickedDist = dist[top.key];
            step.pickedKey = top.cost;
            step.pickedFrom = st.from;
            step.pickedEdgeId = st.edgeId;
            for (const auto& n : pq.data()) {
                if (closed[n.key]) continue;
                step.frontier.push_back({info[n.key].to, dist[n.key], n.cost});
            }
            sortFrontier(step.frontier);
            res.trace.push_back(std::move(step));
        }
        if (st.to == targetVertex) {
            found = top.key;
            break;
        }
        for (const auto& entry : graph.getOutgoingEdges(st.to)) {
            if (entry.targetVertex == st.from) continue;   // no immediate reversal
            if (enforceTrafficRules && !graph.isLegalTransition(entry.edgeId, st.to, entry.targetVertex)) continue;
            const Edge* edge = graph.getEdge(entry.edgeId);
            if (!edge || edge->status == EdgeStatus::Blocked) continue;
            const double c = graph.computeEffectiveEdgeCost(entry.edgeId, preset, weights, norm);
            if (c == std::numeric_limits<double>::infinity()) continue;
            res.stats.relaxedEdges++;
            const long long k2 = stateKey(entry.edgeId, st.to);
            if (closed[k2]) continue;
            const double nd = dist[top.key] + c;
            if (!dist.count(k2) || nd < dist[k2]) {
                dist[k2] = nd;
                parent[k2] = top.key;
                info[k2] = {entry.edgeId, st.to, entry.targetVertex};
                pq.push({k2, nd + h(entry.targetVertex)});
            }
        }
    }

    res.stats.heapOperations = pq.getOperations();
    res.stats.visitedNodes = static_cast<long long>(closed.size());
    if (found >= 0) {
        std::vector<int> edges, verts;
        for (long long k = found; k != -1; k = parent[k]) {
            edges.push_back(info[k].edgeId);
            verts.push_back(info[k].to);
        }
        std::reverse(edges.begin(), edges.end());
        std::reverse(verts.begin(), verts.end());
        res.found = true;
        res.path.push_back(startVertex);
        res.path.insert(res.path.end(), verts.begin(), verts.end());
        res.edgeIds = edges;
        res.scalarCost = dist[found];
        for (int eid : edges) {
            const Edge* e = graph.getEdge(eid);
            if (!e) continue;
            res.distance += e->distance;
            res.estimatedTime += e->baseTime;
            res.estimatedFuel += graph.effectiveFuelOf(eid);
        }
    } else {
        res.found = false;
    }

    auto endTime = std::chrono::high_resolution_clock::now();
    res.stats.executionTimeUs = std::chrono::duration<double, std::micro>(endTime - startTime).count();
    return res;
}

PathResult AStar::planCheckpointRoute(const TrackGraph& graph,
                                      int currentVertex,
                                      const std::vector<int>& orderedCheckpoints,
                                      int finishVertex,
                                      RoutingPreset preset,
                                      const PresetWeights& weights,
                                      const CostNormalization& norm) {
    auto startTime = std::chrono::high_resolution_clock::now();
    PathResult combined;
    combined.found = true;
    combined.stats.reset();

    if (!graph.getVertex(currentVertex)) {
        combined.found = false;
        return combined;
    }

    std::vector<int> targets = orderedCheckpoints;
    if (finishVertex >= 0 && (targets.empty() || targets.back() != finishVertex)) {
        targets.push_back(finishVertex);
    }
    if (targets.empty()) {
        combined.found = false;
        return combined;
    }

    int from = currentVertex;
    for (int to : targets) {
        if (!graph.getVertex(to)) {
            combined.found = false;
            return combined;
        }
        if (from == to) continue;
        PathResult leg = findShortestPath(graph, from, to, preset, weights, norm, -1, true);
        if (!leg.found) {
            combined.found = false;
            return combined;
        }

        if (combined.path.empty()) {
            combined.path = leg.path;
        } else {
            for (size_t i = 1; i < leg.path.size(); ++i) {
                combined.path.push_back(leg.path[i]);
            }
        }

        for (int eid : leg.edgeIds) {
            combined.edgeIds.push_back(eid);
        }

        combined.scalarCost += leg.scalarCost;
        combined.distance += leg.distance;
        combined.estimatedTime += leg.estimatedTime;
        combined.estimatedFuel += leg.estimatedFuel;

        combined.stats.expandedNodes += leg.stats.expandedNodes;
        combined.stats.visitedNodes += leg.stats.visitedNodes;
        combined.stats.relaxedEdges += leg.stats.relaxedEdges;
        combined.stats.heapOperations += leg.stats.heapOperations;

        from = to;
    }

    if (combined.path.empty() && from == currentVertex) {
        combined.path.push_back(currentVertex);
    }

    auto endTime = std::chrono::high_resolution_clock::now();
    combined.stats.executionTimeUs = std::chrono::duration<double, std::micro>(endTime - startTime).count();
    return combined;
}

} // namespace src

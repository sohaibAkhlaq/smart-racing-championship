#include "algorithms/graph/BFS.hpp"
#include <queue>
#include <unordered_map>
#include <chrono>
#include <algorithm>

namespace src {

PathResult BFS::findMinEdgePath(const TrackGraph& graph, int startVertex, int targetVertex, int forbiddenFirstEdgeId, bool enforceTrafficRules) {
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

    // BFS over ROAD STATES (edge, from, to) so the minimum-road path obeys the same no-reversal and traffic rules
    // as the race. Each state is discovered once; the first discovery is the fewest roads.
    struct RoadState { int edgeId; int from; int to; };
    auto stateKey = [&graph](int edgeId, int from) -> long long {
        const Edge* e = graph.getEdge(edgeId);
        return static_cast<long long>(edgeId) * 2 + ((e && from == e->from) ? 0 : 1);
    };

    std::unordered_map<long long, RoadState> info;
    std::unordered_map<long long, long long> parent;
    std::unordered_map<long long, long long> depth;
    std::unordered_map<long long, bool> seen;
    std::queue<long long> q;

    for (const auto& entry : graph.getOutgoingEdges(startVertex)) {
        if (entry.edgeId == forbiddenFirstEdgeId) continue;
        if (enforceTrafficRules && !graph.isLegalTransition(entry.edgeId, startVertex, entry.targetVertex)) continue;
        const Edge* edge = graph.getEdge(entry.edgeId);
        if (!edge || edge->status == EdgeStatus::Blocked) continue;
        res.stats.relaxedEdges++;
        const long long k = stateKey(entry.edgeId, startVertex);
        if (seen[k]) continue;
        seen[k] = true;
        info[k] = {entry.edgeId, startVertex, entry.targetVertex};
        parent[k] = -1;
        depth[k] = 1;
        res.stats.visitedNodes++;
        q.push(k);
    }

    long long found = -1;
    while (!q.empty()) {
        const long long cur = q.front();
        q.pop();
        const RoadState st = info[cur];
        res.stats.expandedNodes++;
        if (searchTraceEnabled()) {
            SearchStep step{st.to, res.stats.expandedNodes, res.stats.relaxedEdges, 0};
            step.pickedDist = static_cast<double>(depth[cur]);
            step.pickedKey = step.pickedDist;
            step.pickedFrom = st.from;
            step.pickedEdgeId = st.edgeId;
            auto qc = q;
            while (!qc.empty()) {
                const long long k = qc.front();
                qc.pop();
                step.frontier.push_back({info[k].to, static_cast<double>(depth[k]), static_cast<double>(depth[k])});
            }
            res.trace.push_back(std::move(step));
        }
        if (st.to == targetVertex) {
            found = cur;
            break;
        }
        for (const auto& entry : graph.getOutgoingEdges(st.to)) {
            if (entry.targetVertex == st.from) continue;   // no immediate reversal
            if (enforceTrafficRules && !graph.isLegalTransition(entry.edgeId, st.to, entry.targetVertex)) continue;
            const Edge* edge = graph.getEdge(entry.edgeId);
            if (!edge || edge->status == EdgeStatus::Blocked) continue;
            res.stats.relaxedEdges++;
            const long long k2 = stateKey(entry.edgeId, st.to);
            if (seen[k2]) continue;
            seen[k2] = true;
            info[k2] = {entry.edgeId, st.to, entry.targetVertex};
            parent[k2] = cur;
            depth[k2] = depth[cur] + 1;
            res.stats.visitedNodes++;
            q.push(k2);
        }
    }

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

std::vector<int> BFS::getReachableVertices(const TrackGraph& graph, int startVertex, AlgorithmStats* outStats) {
    auto startTime = std::chrono::high_resolution_clock::now();
    std::vector<int> reachable;
    if (outStats) outStats->reset();
    if (!graph.getVertex(startVertex)) {
        if (outStats) {
            outStats->executionTimeUs = std::chrono::duration<double, std::micro>(
                std::chrono::high_resolution_clock::now() - startTime).count();
        }
        return reachable;
    }

    std::queue<int> q;
    std::unordered_map<int, bool> visited;

    q.push(startVertex);
    visited[startVertex] = true;
    reachable.push_back(startVertex);

    long long visitedNodes = 1;
    long long expandedNodes = 0;
    long long examinedEdges = 0;

    while (!q.empty()) {
        int u = q.front();
        q.pop();
        expandedNodes++;

        for (const auto& entry : graph.getOutgoingEdges(u)) {
            examinedEdges++;
            const Edge* edge = graph.getEdge(entry.edgeId);
            if (!edge || edge->status == EdgeStatus::Blocked) {
                continue;
            }

            int v = entry.targetVertex;
            if (!visited[v]) {
                visited[v] = true;
                visitedNodes++;
                reachable.push_back(v);
                q.push(v);
            }
        }
    }

    if (outStats) {
        outStats->visitedNodes = visitedNodes;
        outStats->expandedNodes = expandedNodes;
        outStats->relaxedEdges = examinedEdges;
        auto endTime = std::chrono::high_resolution_clock::now();
        outStats->executionTimeUs = std::chrono::duration<double, std::micro>(endTime - startTime).count();
    }

    return reachable;
}

} // namespace src

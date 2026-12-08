#include "algorithms/graph/DFS.hpp"
#include <unordered_map>
#include <unordered_set>
#include <chrono>
#include <algorithm>

namespace src {

DFSAnalysisResult DFS::analyzeCircuit(const TrackGraph& graph, int startVertex, int finishVertex, int maxAlternativePaths, int maxDepth) {
    auto startTime = std::chrono::high_resolution_clock::now();
    DFSAnalysisResult result;
    result.stats.reset();

    result.hasCycle = detectCycle(graph, result.cycleVertices, &result.stats);
    result.componentCount = countConnectedComponents(graph, &result.stats);
    result.deadEndVertices = findDeadEnds(graph, finishVertex);
    result.alternativePaths = findBoundedAlternativePaths(graph, startVertex, finishVertex, maxAlternativePaths, maxDepth);

    auto endTime = std::chrono::high_resolution_clock::now();
    result.stats.executionTimeUs = std::chrono::duration<double, std::micro>(endTime - startTime).count();
    return result;
}

static bool dfsCycleHelper(const TrackGraph& graph, int u, int parentEdgeId,
                           std::unordered_map<int, int>& color,
                           std::unordered_map<int, int>& parent,
                           std::vector<int>& outCycle,
                           AlgorithmStats* stats) {
    color[u] = 1; // Gray (currently in recursion stack)
    if (stats) stats->visitedNodes++;

    for (const auto& entry : graph.getOutgoingEdges(u)) {
        if (stats) stats->relaxedEdges++;
        if (entry.edgeId == parentEdgeId) {
            continue; // Ignore immediate back-edge along undirected road
        }

        const Edge* edge = graph.getEdge(entry.edgeId);
        if (!edge || edge->status == EdgeStatus::Blocked) {
            continue;
        }

        int v = entry.targetVertex;
        if (color[v] == 1) {
            // Cycle detected! Reconstruct cycle path
            outCycle.clear();
            outCycle.push_back(v);
            int curr = u;
            while (curr != v && curr != -1) {
                outCycle.push_back(curr);
                curr = parent[curr];
            }
            outCycle.push_back(v);
            std::reverse(outCycle.begin(), outCycle.end());
            return true;
        } else if (color[v] == 0) {
            parent[v] = u;
            if (dfsCycleHelper(graph, v, entry.edgeId, color, parent, outCycle, stats)) {
                return true;
            }
        }
    }

    color[u] = 2; // Black (finished)
    return false;
}

std::vector<int> DFS::traverse(const TrackGraph& graph, int startVertex,
                               AlgorithmStats* stats, std::vector<SearchStep>* trace) {
    auto t0 = std::chrono::high_resolution_clock::now();
    std::vector<int> order;
    if (stats) stats->reset();
    if (!graph.getVertex(startVertex)) return order;

    struct StackFrame { int v; int from; int edgeId; int depth; };
    std::unordered_map<int, bool> visited;
    std::vector<StackFrame> stack;
    stack.push_back({startVertex, -1, -1, 0});
    long long expanded = 0, relaxed = 0;
    while (!stack.empty()) {
        StackFrame frame = stack.back();
        int u = frame.v;
        stack.pop_back();
        if (visited[u]) continue;
        visited[u] = true;
        order.push_back(u);
        ++expanded;
        if (stats) stats->visitedNodes++;
        const auto& out = graph.getOutgoingEdges(u);
        // push in reverse so the first adjacency entry is explored first (conventional recursive order)
        for (auto it = out.rbegin(); it != out.rend(); ++it) {
            ++relaxed;
            const Edge* e = graph.getEdge(it->edgeId);
            if (!e || e->status == EdgeStatus::Blocked) continue;
            if (!visited[it->targetVertex]) stack.push_back({it->targetVertex, u, it->edgeId, frame.depth + 1});
        }
        if (trace) {
            SearchStep step{u, expanded, relaxed, static_cast<long long>(stack.size())};
            step.pickedDist = static_cast<double>(frame.depth);
            step.pickedKey = step.pickedDist;
            step.pickedFrom = frame.from;
            step.pickedEdgeId = frame.edgeId;
            std::unordered_set<int> seenTop;
            for (auto sit = stack.rbegin(); sit != stack.rend(); ++sit) {
                if (!visited[sit->v] && seenTop.insert(sit->v).second) {
                    step.frontier.push_back({sit->v, static_cast<double>(sit->depth), static_cast<double>(sit->depth)});
                }
            }
            trace->push_back(std::move(step));
        }
    }
    if (stats) {
        stats->expandedNodes = expanded;
        stats->relaxedEdges = relaxed;
        stats->executionTimeUs = std::chrono::duration<double, std::micro>(std::chrono::high_resolution_clock::now() - t0).count();
    }
    return order;
}

bool DFS::detectCycle(const TrackGraph& graph, std::vector<int>& outCycle, AlgorithmStats* stats) {
    std::unordered_map<int, int> color; // 0=white, 1=gray, 2=black
    std::unordered_map<int, int> parent;

    for (const auto& v : graph.getAllVertices()) {
        color[v.id] = 0;
        parent[v.id] = -1;
    }

    for (const auto& v : graph.getAllVertices()) {
        if (color[v.id] == 0) {
            if (dfsCycleHelper(graph, v.id, -1, color, parent, outCycle, stats)) {
                return true;
            }
        }
    }
    return false;
}

int DFS::countConnectedComponents(const TrackGraph& graph, AlgorithmStats* stats) {
    const auto& vertices = graph.getAllVertices();
    if (vertices.empty()) return 0;

    std::unordered_map<int, std::vector<int>> weakAdj;
    std::unordered_map<int, bool> visited;
    for (const auto& v : vertices) {
        weakAdj[v.id] = {};
        visited[v.id] = false;
    }

    // Build weakly-connected undirected adjacency from all active edges
    for (const auto& edge : graph.getAllEdges()) {
        if (edge.status != EdgeStatus::Blocked) {
            weakAdj[edge.from].push_back(edge.to);
            weakAdj[edge.to].push_back(edge.from);
        }
    }

    int components = 0;
    for (const auto& v : vertices) {
        if (!visited[v.id]) {
            components++;
            std::vector<int> stack;
            stack.push_back(v.id);
            visited[v.id] = true;
            if (stats) stats->visitedNodes++;

            while (!stack.empty()) {
                int curr = stack.back();
                stack.pop_back();

                for (int neighbor : weakAdj[curr]) {
                    if (stats) stats->relaxedEdges++;
                    if (!visited[neighbor]) {
                        visited[neighbor] = true;
                        if (stats) stats->visitedNodes++;
                        stack.push_back(neighbor);
                    }
                }
            }
        }
    }
    return components;
}

static bool canReachFinishWithoutReversing(const TrackGraph& graph, int startVertex, int finishVertex) {
    if (startVertex == finishVertex) return true;

    // Reachability search along active forward edges to finishVertex
    std::unordered_set<int> visited;
    std::vector<int> q;
    q.push_back(startVertex);
    visited.insert(startVertex);

    size_t head = 0;
    while (head < q.size()) {
        int curr = q[head++];
        if (curr == finishVertex) {
            return true;
        }

        for (const auto& entry : graph.getOutgoingEdges(curr)) {
            const Edge* edge = graph.getEdge(entry.edgeId);
            if (!edge || edge->status == EdgeStatus::Blocked) continue;

            int next = entry.targetVertex;
            if (visited.find(next) == visited.end()) {
                visited.insert(next);
                q.push_back(next);
            }
        }
    }
    return false;
}

std::vector<int> DFS::findDeadEnds(const TrackGraph& graph, int finishVertex) {
    // Dead end (Section 5.1): a non-mandatory vertex from which the finish cannot be reached WITHOUT reversing.
    // Exact test on directed road states (edge, from, to) that respect one-way roads and traffic rules:
    //   canFinish(s) = s ends at the finish, or some legal next state continues without reversing and canFinish.
    // A vertex is a dead end if the roads entering it all fail canFinish (or, if nothing enters it, the roads
    // leaving it all fail). Vertices typed DeadEnd in the circuit data are always listed.
    std::vector<int> deadEnds;
    struct State { int edge, from, to; };
    std::vector<State> states;
    for (const auto& e : graph.getAllEdges()) {
        if (e.status == EdgeStatus::Blocked) continue;
        if (graph.isLegalTransition(e.id, e.from, e.to)) states.push_back({e.id, e.from, e.to});
        if (!e.directed && graph.isLegalTransition(e.id, e.to, e.from)) states.push_back({e.id, e.to, e.from});
    }
    std::vector<char> canFinish(states.size(), 0);
    if (finishVertex >= 0) {
        for (size_t i = 0; i < states.size(); ++i) canFinish[i] = (states[i].to == finishVertex);
        bool changed = true;
        while (changed) {
            changed = false;
            for (size_t i = 0; i < states.size(); ++i) {
                if (canFinish[i]) continue;
                for (size_t j = 0; j < states.size(); ++j) {
                    if (states[j].from == states[i].to && states[j].to != states[i].from && canFinish[j]) {
                        canFinish[i] = 1;
                        changed = true;
                        break;
                    }
                }
            }
        }
    }

    const Vertex* fV = (finishVertex >= 0) ? graph.getVertex(finishVertex) : nullptr;
    (void)fV;
    for (const auto& v : graph.getAllVertices()) {
        if (v.type == VertexType::DeadEnd) {
            deadEnds.push_back(v.id);
            continue;
        }
        if (finishVertex < 0) continue;
        // Mandatory race waypoints, Start, and Finish are never dead ends
        if (v.checkpointOrder > 0 || v.type == VertexType::Start || v.type == VertexType::Finish || v.id == finishVertex) {
            continue;
        }
        bool hasIncoming = false, incomingCanFinish = false;
        bool hasOutgoing = false, outgoingCanFinish = false;
        for (size_t i = 0; i < states.size(); ++i) {
            if (states[i].to == v.id) {
                hasIncoming = true;
                if (canFinish[i]) incomingCanFinish = true;
            }
            if (states[i].from == v.id) {
                hasOutgoing = true;
                if (canFinish[i]) outgoingCanFinish = true;
            }
        }
        const bool deadEnd = hasIncoming ? !incomingCanFinish : (hasOutgoing && !outgoingCanFinish) || !hasOutgoing;
        if (deadEnd) deadEnds.push_back(v.id);
    }
    return deadEnds;
}

static void dfsPathHelper(const TrackGraph& graph, int u, int target, int depth, int maxDepth,
                          std::vector<int>& currentPath,
                          std::unordered_set<int>& onPath,
                          std::vector<std::vector<int>>& allPaths,
                          int maxPaths) {
    if (allPaths.size() >= static_cast<size_t>(maxPaths) || depth > maxDepth) {
        return;
    }

    if (u == target) {
        allPaths.push_back(currentPath);
        return;
    }

    for (const auto& entry : graph.getOutgoingEdges(u)) {
        if (allPaths.size() >= static_cast<size_t>(maxPaths)) {
            return;
        }

        const Edge* edge = graph.getEdge(entry.edgeId);
        if (!edge || edge->status == EdgeStatus::Blocked) {
            continue;
        }

        int v = entry.targetVertex;
        if (onPath.find(v) == onPath.end()) {
            onPath.insert(v);
            currentPath.push_back(v);
            dfsPathHelper(graph, v, target, depth + 1, maxDepth, currentPath, onPath, allPaths, maxPaths);
            currentPath.pop_back();
            onPath.erase(v);
        }
    }
}

std::vector<std::vector<int>> DFS::findBoundedAlternativePaths(const TrackGraph& graph, int startVertex, int targetVertex, int maxPaths, int maxDepth) {
    std::vector<std::vector<int>> paths;
    if (maxPaths <= 0 || maxDepth < 0 ||
        !graph.getVertex(startVertex) || !graph.getVertex(targetVertex)) {
        return paths;
    }

    std::vector<int> currentPath = {startVertex};
    std::unordered_set<int> onPath = {startVertex};
    dfsPathHelper(graph, startVertex, targetVertex, 0, maxDepth, currentPath, onPath, paths, maxPaths);
    return paths;
}

PathResult DFS::findPathWithTrace(const TrackGraph& graph,
                                  int startVertex,
                                  int targetVertex,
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
    if (graph.getOutgoingEdges(startVertex).size() <= 1) forbiddenFirstEdgeId = -1;

    struct RoadState { int edgeId; int from; int to; };
    auto stateKey = [&graph](int edgeId, int from) -> long long {
        const Edge* e = graph.getEdge(edgeId);
        return static_cast<long long>(edgeId) * 2 + ((e && from == e->from) ? 0 : 1);
    };

    std::unordered_map<long long, RoadState> info;
    std::unordered_map<long long, long long> parent;
    std::unordered_map<long long, int> depth;
    std::unordered_map<long long, bool> closed;
    std::vector<long long> stack;

    const auto& startOut = graph.getOutgoingEdges(startVertex);
    for (auto it = startOut.rbegin(); it != startOut.rend(); ++it) {
        if (it->edgeId == forbiddenFirstEdgeId) continue;
        if (enforceTrafficRules && !graph.isLegalTransition(it->edgeId, startVertex, it->targetVertex)) continue;
        const Edge* edge = graph.getEdge(it->edgeId);
        if (!edge || edge->status == EdgeStatus::Blocked) continue;
        res.stats.relaxedEdges++;
        const long long k = stateKey(it->edgeId, startVertex);
        info[k] = {it->edgeId, startVertex, it->targetVertex};
        parent[k] = -1;
        depth[k] = 1;
        stack.push_back(k);
    }

    long long found = -1;
    while (!stack.empty()) {
        const long long cur = stack.back();
        stack.pop_back();
        if (closed[cur]) continue;
        closed[cur] = true;
        const RoadState st = info[cur];
        res.stats.expandedNodes++;
        res.stats.visitedNodes++;

        if (st.to == targetVertex) {
            if (searchTraceEnabled()) {
                SearchStep step{st.to, res.stats.expandedNodes, res.stats.relaxedEdges, static_cast<long long>(stack.size())};
                step.pickedDist = static_cast<double>(depth[cur]);
                step.pickedKey = step.pickedDist;
                step.pickedFrom = st.from;
                step.pickedEdgeId = st.edgeId;
                res.trace.push_back(std::move(step));
            }
            found = cur;
            break;
        }

        const auto& out = graph.getOutgoingEdges(st.to);
        for (auto it = out.rbegin(); it != out.rend(); ++it) {
            if (it->targetVertex == st.from) continue; // no immediate U-turn
            if (enforceTrafficRules && !graph.isLegalTransition(it->edgeId, st.to, it->targetVertex)) continue;
            const Edge* edge = graph.getEdge(it->edgeId);
            if (!edge || edge->status == EdgeStatus::Blocked) continue;
            res.stats.relaxedEdges++;
            const long long k2 = stateKey(it->edgeId, st.to);
            if (closed[k2]) continue;
            info[k2] = {it->edgeId, st.to, it->targetVertex};
            parent[k2] = cur;
            depth[k2] = depth[cur] + 1;
            stack.push_back(k2);
        }

        if (searchTraceEnabled()) {
            SearchStep step{st.to, res.stats.expandedNodes, res.stats.relaxedEdges, static_cast<long long>(stack.size())};
            step.pickedDist = static_cast<double>(depth[cur]);
            step.pickedKey = step.pickedDist;
            step.pickedFrom = st.from;
            step.pickedEdgeId = st.edgeId;
            std::unordered_set<int> seenTop;
            for (auto sit = stack.rbegin(); sit != stack.rend(); ++sit) {
                if (closed[*sit]) continue;
                int vId = info[*sit].to;
                if (seenTop.insert(vId).second) {
                    step.frontier.push_back({vId, static_cast<double>(depth[*sit]), static_cast<double>(depth[*sit])});
                }
            }
            res.trace.push_back(std::move(step));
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

} // namespace src

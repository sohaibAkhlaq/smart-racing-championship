#pragma once

#include "core/Types.hpp"
#include <vector>
#include <unordered_map>
#include <algorithm>
#include <cmath>

namespace src {

class TrackGraph {
public:
    TrackGraph() = default;

    void addVertex(const Vertex& v);
    void addEdge(const Edge& e);

    const Vertex* getVertex(int id) const;
    Vertex* getVertexMutable(int id);
    const Vertex* getStartVertex() const;
    const Edge* getEdge(int id) const;
    Edge* getEdgeMutable(int id);
    int getEffectiveDifficulty(int edgeId) const;
    // Fuel the car will burn over this road under current effects (same formula as movement).
    double effectiveFuelOf(int edgeId) const;
    // Traffic rule: may a car enter edgeId from fromVertex and leave towards toVertex? (one-way roads from data)
    bool isLegalTransition(int edgeId, int fromVertex, int toVertex) const;
    // Centre of a roundabout ring (centroid of its ring vertices), from data. Returns false if id is 0/unknown.
    bool roundaboutCentre(int roundaboutId, double& cx, double& cy) const;

    const std::vector<Vertex>& getAllVertices() const { return vertices_; }
    const std::vector<Edge>& getAllEdges() const { return edges_; }

    struct GraphAdjEntry {
        int edgeId;
        int targetVertex;
    };

    const std::vector<GraphAdjEntry>& getOutgoingEdges(int vertexId) const;

    // Dynamic graph updates
    void setEdgeStatus(int edgeId, EdgeStatus status);
    void setVertexActive(int vertexId, bool active);

    void addTemporaryEffect(const ActiveEffect& effect);
    bool removeTemporaryEffect(int eventId, ActiveEffect* removed = nullptr);
    void clearExpiredEffects(double currentTime);
    const std::vector<ActiveEffect>& getActiveEffects() const { return activeEffects_; }

    // Cost computation and normalization
    double computeEffectiveEdgeCost(int edgeId,
                                    RoutingPreset preset,
                                    const PresetWeights& weights,
                                    const CostNormalization& norm) const;

    double computeAdmissibleHeuristic(int u, int target,
                                      RoutingPreset preset,
                                      const PresetWeights& weights,
                                      const CostNormalization& norm) const;

    double computeAdmissibleHeuristicWithRatio(int u, int target, double minRatio) const;

    double getMinCostPerDistance(RoutingPreset preset,
                                 const PresetWeights& weights,
                                 const CostNormalization& norm) const;

    void resetDynamicState();

    int getVertexCount() const { return static_cast<int>(vertices_.size()); }
    int getEdgeCount() const { return static_cast<int>(edges_.size()); }

private:
    std::vector<Vertex> vertices_;
    std::vector<Edge> edges_;
    std::unordered_map<int, size_t> vertexIndexMap_;
    std::unordered_map<int, size_t> edgeIndexMap_;
    std::vector<std::vector<GraphAdjEntry>> adj_;
    std::vector<ActiveEffect> activeEffects_;
    std::unordered_map<int, EdgeStatus> initialEdgeStatuses_;
    std::unordered_map<int, bool> initialVertexActives_;
};

} // namespace src

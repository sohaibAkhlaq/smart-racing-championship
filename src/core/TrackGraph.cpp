#include "core/TrackGraph.hpp"
#include <algorithm>
#include <cmath>
#include <stdexcept>

namespace src {

void TrackGraph::addVertex(const Vertex& v) {
    if (!std::isfinite(v.x) || !std::isfinite(v.y)) {
        throw std::invalid_argument("Vertex coordinates must be finite");
    }
    if (vertexIndexMap_.find(v.id) != vertexIndexMap_.end()) {
        throw std::invalid_argument("Duplicate vertex ID: " + std::to_string(v.id));
    }
    size_t idx = vertices_.size();
    vertices_.push_back(v);
    vertexIndexMap_[v.id] = idx;
    initialVertexActives_[v.id] = v.active;
    if (adj_.size() <= idx) {
        adj_.resize(idx + 1);
    }
}

void TrackGraph::addEdge(const Edge& e) {
    if (!std::isfinite(e.distance) || !std::isfinite(e.baseTime) || !std::isfinite(e.fuelCost) ||
        e.distance < 0.0 || e.baseTime < 0.0 || e.fuelCost < 0.0 ||
        e.difficulty < 1 || e.difficulty > 5) {
        throw std::invalid_argument("Road costs must be finite, non-negative, and difficulty must be 1..5");
    }
    if (edgeIndexMap_.find(e.id) != edgeIndexMap_.end()) {
        throw std::invalid_argument("Duplicate edge ID: " + std::to_string(e.id));
    }
    auto fromIt = vertexIndexMap_.find(e.from);
    auto toIt = vertexIndexMap_.find(e.to);
    if (fromIt == vertexIndexMap_.end() || toIt == vertexIndexMap_.end()) {
        throw std::invalid_argument("Edge endpoints must exist before adding an edge");
    }

    size_t idx = edges_.size();
    edges_.push_back(e);
    edgeIndexMap_[e.id] = idx;
    initialEdgeStatuses_[e.id] = e.status;

    size_t u = fromIt->second;
    size_t v = toIt->second;
    adj_[u].push_back({e.id, e.to});
    if (!e.directed) {
        adj_[v].push_back({e.id, e.from});
    }
}

const Vertex* TrackGraph::getVertex(int id) const {
    auto it = vertexIndexMap_.find(id);
    if (it != vertexIndexMap_.end()) {
        return &vertices_[it->second];
    }
    return nullptr;
}

const Vertex* TrackGraph::getStartVertex() const {
    for (const auto& v : vertices_) {
        if (v.type == VertexType::Start) return &v;
    }
    return vertices_.empty() ? nullptr : &vertices_[0];
}

int TrackGraph::getEffectiveDifficulty(int edgeId) const {
    const Edge* e = getEdge(edgeId);
    if (!e) return 1;
    // One rule for everyone: the strongest active edge penalty (oil spill = +2) is added, clamped to 1..5.
    // computeEffectiveEdgeCost (planner) and movement both use this value.
    int maxPenalty = 0;
    for (const auto& eff : activeEffects_) {
        if (eff.isEdgeTarget && eff.targetId == edgeId) maxPenalty = std::max(maxPenalty, eff.difficultyPenalty);
    }
    return std::clamp(e->difficulty + maxPenalty, 1, 5);
}

double TrackGraph::effectiveFuelOf(int edgeId) const {
    const Edge* e = getEdge(edgeId);
    if (!e) return 0.0;
    return e->fuelCost * (1.0 + 0.1 * (getEffectiveDifficulty(edgeId) - 1));
}

bool TrackGraph::isLegalTransition(int edgeId, int fromVertex, int toVertex) const {
    const Edge* e = getEdge(edgeId);
    if (!e) return false;
    if (e->oneWayFrom >= 0 && fromVertex != e->oneWayFrom) return false;
    return (fromVertex == e->from && toVertex == e->to) || (fromVertex == e->to && toVertex == e->from);
}

bool TrackGraph::roundaboutCentre(int roundaboutId, double& cx, double& cy) const {
    if (roundaboutId <= 0) return false;
    double sx = 0.0, sy = 0.0;
    int n = 0;
    for (const auto& ed : edges_) {
        if (ed.roundaboutId != roundaboutId) continue;
        for (int vid : {ed.from, ed.to}) {
            const Vertex* v = getVertex(vid);
            if (!v) continue;
            sx += v->x; sy += v->y; ++n;
        }
    }
    if (n == 0) return false;
    // each ring vertex is counted once per adjacent ring road; the centroid is unaffected by that weighting
    cx = sx / n; cy = sy / n;
    return true;
}

Vertex* TrackGraph::getVertexMutable(int id) {
    auto it = vertexIndexMap_.find(id);
    if (it != vertexIndexMap_.end()) {
        return &vertices_[it->second];
    }
    return nullptr;
}

const Edge* TrackGraph::getEdge(int id) const {
    auto it = edgeIndexMap_.find(id);
    if (it != edgeIndexMap_.end()) {
        return &edges_[it->second];
    }
    return nullptr;
}

Edge* TrackGraph::getEdgeMutable(int id) {
    auto it = edgeIndexMap_.find(id);
    if (it != edgeIndexMap_.end()) {
        return &edges_[it->second];
    }
    return nullptr;
}

const std::vector<TrackGraph::GraphAdjEntry>& TrackGraph::getOutgoingEdges(int vertexId) const {
    static const std::vector<TrackGraph::GraphAdjEntry> empty;
    auto it = vertexIndexMap_.find(vertexId);
    if (it != vertexIndexMap_.end()) {
        return adj_[it->second];
    }
    return empty;
}

void TrackGraph::setEdgeStatus(int edgeId, EdgeStatus status) {
    Edge* e = getEdgeMutable(edgeId);
    if (e) {
        e->status = status;
    }
}

void TrackGraph::setVertexActive(int vertexId, bool active) {
    auto it = vertexIndexMap_.find(vertexId);
    if (it != vertexIndexMap_.end()) {
        vertices_[it->second].active = active;
    }
}

void TrackGraph::addTemporaryEffect(const ActiveEffect& effect) {
    const bool targetExists = effect.isEdgeTarget
        ? getEdge(effect.targetId) != nullptr
        : getVertex(effect.targetId) != nullptr;
    if (!targetExists || !std::isfinite(effect.expiryTime) || effect.expiryTime < 0.0 ||
        !std::isfinite(effect.speedCap) || effect.speedCap <= 0.0 || effect.difficultyPenalty < 0) {
        throw std::invalid_argument("Temporary effect has an invalid target or value");
    }
    for (const auto& active : activeEffects_) {
        if (active.eventId == effect.eventId) {
            throw std::invalid_argument("Duplicate active effect ID");
        }
    }
    activeEffects_.push_back(effect);
}

bool TrackGraph::removeTemporaryEffect(int eventId, ActiveEffect* removed) {
    auto it = std::find_if(activeEffects_.begin(), activeEffects_.end(),
                           [eventId](const ActiveEffect& effect) { return effect.eventId == eventId; });
    if (it == activeEffects_.end()) return false;
    if (removed) *removed = *it;
    activeEffects_.erase(it);
    return true;
}

void TrackGraph::clearExpiredEffects(double currentTime) {
    activeEffects_.erase(
        std::remove_if(activeEffects_.begin(), activeEffects_.end(),
                       [currentTime](const ActiveEffect& eff) {
                           return eff.expiryTime <= currentTime;
                       }),
        activeEffects_.end()
    );
}

void TrackGraph::resetDynamicState() {
    activeEffects_.clear();
    for (auto& e : edges_) {
        auto it = initialEdgeStatuses_.find(e.id);
        if (it != initialEdgeStatuses_.end()) {
            e.status = it->second;
        } else {
            e.status = EdgeStatus::Open;
        }
    }
    for (auto& v : vertices_) {
        auto it = initialVertexActives_.find(v.id);
        if (it != initialVertexActives_.end()) {
            v.active = it->second;
        } else {
            v.active = true;
        }
    }
}

double TrackGraph::computeEffectiveEdgeCost(int edgeId,
                                            RoutingPreset preset,
                                            const PresetWeights& weights,
                                            const CostNormalization& norm) const {
    const Edge* e = getEdge(edgeId);
    if (!e || e->status == EdgeStatus::Blocked) {
        return std::numeric_limits<double>::infinity();
    }

    // Validate weights: must be non-negative and finite
    if (weights.w_d < 0.0 || weights.w_t < 0.0 || weights.w_f < 0.0 ||
        weights.w_r < 0.0 || weights.w_o < 0.0 ||
        !std::isfinite(weights.w_d) || !std::isfinite(weights.w_t) ||
        !std::isfinite(weights.w_f) || !std::isfinite(weights.w_r) || !std::isfinite(weights.w_o)) {
        throw std::invalid_argument("Preset weights must be non-negative and finite");
    }

    // Validate normalization reference values
    if (norm.refDistance <= 0.0 || norm.refTime <= 0.0 || norm.refFuel <= 0.0 ||
        norm.refDifficulty <= 0.0 || norm.refObstacle <= 0.0 ||
        !std::isfinite(norm.refDistance) || !std::isfinite(norm.refTime) ||
        !std::isfinite(norm.refFuel) || !std::isfinite(norm.refDifficulty) || !std::isfinite(norm.refObstacle)) {
        throw std::invalid_argument("Cost normalization reference values must be positive and finite");
    }

    // Validate edge metrics: non-negative and finite
    if (e->distance < 0.0 || e->baseTime < 0.0 || e->fuelCost < 0.0 ||
        e->difficulty < 1 || e->difficulty > 5 ||
        !std::isfinite(e->distance) || !std::isfinite(e->baseTime) || !std::isfinite(e->fuelCost)) {
        return std::numeric_limits<double>::infinity();
    }

    // Determine active temporary effects on this edge
    int maxDifficultyPenalty = 0;
    double strictestSpeedCap = 1.0;
    double obstaclePenalty = 0.0;

    for (const auto& eff : activeEffects_) {
        if (eff.isEdgeTarget && eff.targetId == edgeId) {
            maxDifficultyPenalty = std::max(maxDifficultyPenalty, eff.difficultyPenalty);
            strictestSpeedCap = std::min(strictestSpeedCap, eff.speedCap);
            if (eff.type == EventType::OilSpill) {
                obstaclePenalty += 4.0;
            } else if (eff.type == EventType::SpeedRestriction) {
                obstaclePenalty += 2.0;
            }
        }
    }

    if (e->status == EdgeStatus::Restricted) {
        strictestSpeedCap = std::min(strictestSpeedCap, 0.5);
        obstaclePenalty += 5.0;
    }

    int effectiveDifficulty = std::clamp(e->difficulty + maxDifficultyPenalty, 1, 5);
    double effectiveSpeed = std::max(0.1, strictestSpeedCap);
    double effectiveTime = e->baseTime / effectiveSpeed;
    double fuelMultiplier = 1.0 + 0.1 * (effectiveDifficulty - 1);
    double effectiveFuel = e->fuelCost * fuelMultiplier;

    // Normalize each component
    double d_norm = e->distance / norm.refDistance;
    double t_norm = effectiveTime / norm.refTime;
    double f_norm = effectiveFuel / norm.refFuel;
    double r_norm = effectiveDifficulty / norm.refDifficulty;
    double o_norm = obstaclePenalty / norm.refObstacle;

    double cost = weights.w_d * d_norm +
                  weights.w_t * t_norm +
                  weights.w_f * f_norm +
                  weights.w_r * r_norm +
                  weights.w_o * o_norm;

    if (!std::isfinite(cost) || cost < 0.0) {
        return std::numeric_limits<double>::infinity();
    }

    return cost;
}

double TrackGraph::getMinCostPerDistance(RoutingPreset preset,
                                         const PresetWeights& weights,
                                         const CostNormalization& norm) const {
    double minRatio = std::numeric_limits<double>::infinity();
    for (const auto& e : edges_) {
        if (e.status != EdgeStatus::Blocked) {
            const Vertex* vu = getVertex(e.from);
            const Vertex* vv = getVertex(e.to);
            if (!vu || !vv) continue;

            double dx = vu->x - vv->x;
            double dy = vu->y - vv->y;
            double euclidDist = std::sqrt(dx * dx + dy * dy);
            double refDist = std::max(e.distance, euclidDist);

            if (refDist > 0.0) {
                double cost = computeEffectiveEdgeCost(e.id, preset, weights, norm);
                if (std::isfinite(cost) && cost >= 0.0) {
                    double ratio = cost / refDist;
                    if (ratio < minRatio) {
                        minRatio = ratio;
                    }
                }
            }
        }
    }
    if (minRatio == std::numeric_limits<double>::infinity() || minRatio <= 0.0 || !std::isfinite(minRatio)) {
        return 0.0;
    }
    return minRatio;
}

double TrackGraph::computeAdmissibleHeuristic(int u, int target,
                                              RoutingPreset preset,
                                              const PresetWeights& weights,
                                              const CostNormalization& norm) const {
    double minRatio = getMinCostPerDistance(preset, weights, norm);
    return computeAdmissibleHeuristicWithRatio(u, target, minRatio);
}

double TrackGraph::computeAdmissibleHeuristicWithRatio(int u, int target, double minRatio) const {
    const Vertex* vu = getVertex(u);
    const Vertex* vt = getVertex(target);
    if (!vu || !vt) {
        return 0.0;
    }

    double dx = vu->x - vt->x;
    double dy = vu->y - vt->y;
    double euclideanDist = std::sqrt(dx * dx + dy * dy);

    return euclideanDist * minRatio;
}

} // namespace src

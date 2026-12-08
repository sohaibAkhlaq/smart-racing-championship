#include "core/RaceEngine.hpp"
#include "algorithms/graph/Dijkstra.hpp"
#include "algorithms/graph/BFS.hpp"
#include "algorithms/graph/AStar.hpp"
#include "algorithms/resources/RefuelDP.hpp"
#include "algorithms/resources/KnapsackDP.hpp"
#include <algorithm>
#include <sstream>
#include <iostream>
#include <iomanip>
#include <cmath>

namespace src {

namespace {
    std::string f2(double v) { std::ostringstream o; o << std::fixed << std::setprecision(2) << v; return o.str(); }
    std::string f4(double v) { std::ostringstream o; o << std::fixed << std::setprecision(4) << v; return o.str(); }
}

void RaceEngine::initializeRace(const CircuitInfo& circuit,
                                int lapCount,
                                RoutingPreset playerPreset,
                                const PresetWeights& weights,
                                const CostNormalization& norm) {
    circuit_ = circuit;
    totalLaps_ = lapCount;
    playerPreset_ = playerPreset;
    weights_ = weights;
    wBalanced_ = weights;
    norm_ = norm;

    currentTime_ = 0.0;
    raceOver_ = false;
    insertionCounter_ = 0;
    racers_.clear();
    results_.clear();
    dnfRecorded_ = false;
    decisionLog_.clear();
    logDumped_ = false;
    edgeBaseStatus_.clear();
    edgeBlockCount_.clear();
    edgeOpenCount_.clear();
    edgeEffectOwner_.clear();
    notifications_.clear();
    eventQueue_.clear();
    eventQueue_.resetStats();
    cancelledEventIds_.clear();
    lapCheckpoints_.clear();

    circuit_.graph.resetDynamicState();

    // Enqueue all scheduled events into min-heap
    for (auto ev : circuit_.scheduledEvents) {
        ev.insertionSequence = insertionCounter_++;
        ev.isExpiry = false;
        eventQueue_.push(ev);
    }

    // Process events scheduled at t = 0.0 (e.g. permanent roadblocks at race start)
    processDueEvents();

    setupRacers();
    updateLiveResourceOptimization();
    addNotification("Race initialized: " + circuit_.name + " (" + std::to_string(totalLaps_) + " Laps)", "info");
}

void RaceEngine::updateLiveResourceOptimization() {
    std::vector<PickupItem> items;
    for (const auto& v : circuit_.graph.getAllVertices()) {
        if (v.type == VertexType::NitroPickup && v.active) {
            int detourCost = static_cast<int>(std::round(v.x * 0.15 + v.y * 0.1));
            items.push_back({v.id, "Nitro @" + v.name, detourCost, 100});
        }
    }
    resourceOpt_.detourBudgetMeters = 250;
    resourceOpt_.dpPlan = KnapsackDP::solve(items, resourceOpt_.detourBudgetMeters);
    resourceOpt_.greedyPlan = GreedyPickup::solve(items, resourceOpt_.detourBudgetMeters);

    std::stringstream ss;
    ss << "Resource Optimization: Knapsack DP Benefit=" << resourceOpt_.dpPlan.maxBenefit 
       << " (Detour " << resourceOpt_.dpPlan.totalCostUsed << "m) vs Greedy Benefit=" 
       << resourceOpt_.greedyPlan.maxBenefit;
    addNotification(ss.str(), "info");
}

bool RaceEngine::cancelScheduledEvent(int eventId) {
    for (const auto& event : eventQueue_.data()) {
        if (event.eventId == eventId && !event.isExpiry && !event.cancelled) {
            cancelledEventIds_.insert(eventId);
            return true;
        }
    }
    return false;
}

void RaceEngine::setupRacers() {
    int startVertexId = 0;
    for (const auto& v : circuit_.graph.getAllVertices()) {
        if (v.type == VertexType::Start) {
            startVertexId = v.id;
            break;
        }
    }

    // 1. Human Player (Controlled via interactive Routing Presets: Balanced / Speed / Economy / Safety)
    Racer player;
    player.id = 1;
    player.name = "Player (Human)";
    player.isHuman = true;
    player.strategy = RacerStrategy::Human;
    player.carSprite = "car_red";
    player.currentVertex = startVertexId;
    player.nextTargetVertex = startVertexId;
    player.totalLaps = totalLaps_;
    player.speed = 100.0;
    player.maxSpeed = 100.0;
    racers_.push_back(player);

    // 2. Opponent 1: Apex Cruiser (AI) powered by BFS (Breadth-First Search for minimum turns & open boulevards)
    Racer opp1;
    opp1.id = 2;
    opp1.name = "Apex Cruiser (BFS)";
    opp1.isHuman = false;
    opp1.strategy = RacerStrategy::Opponent1_MainRoute;
    opp1.carSprite = "car_blue";
    opp1.currentVertex = startVertexId;
    opp1.nextTargetVertex = startVertexId;
    opp1.totalLaps = totalLaps_;
    opp1.speed = 100.0;
    opp1.maxSpeed = 100.0;
    racers_.push_back(opp1);

    // 3. Opponent 2: Shortcut Fox (AI) powered by A* Search (Aggressive goal-directed heuristic taking all open shortcuts)
    Racer opp2;
    opp2.id = 3;
    opp2.name = "Shortcut Fox (A*)";
    opp2.isHuman = false;
    opp2.strategy = RacerStrategy::Opponent2_Shortcut;
    opp2.carSprite = "car_yellow";
    opp2.currentVertex = startVertexId;
    opp2.nextTargetVertex = startVertexId;
    opp2.totalLaps = totalLaps_;
    opp2.speed = 100.0;
    opp2.maxSpeed = 100.0;
    racers_.push_back(opp2);

    // 4. Opponent 3: Eco Optimizer (AI) powered by Dijkstra & Refueling DP (Conserves fuel and targets pit stops)
    Racer opp3;
    opp3.id = 4;
    opp3.name = "Eco Optimizer (DP)";
    opp3.isHuman = false;
    opp3.strategy = RacerStrategy::Opponent3_MinDistance;
    opp3.carSprite = "car_green";
    opp3.currentVertex = startVertexId;
    opp3.nextTargetVertex = startVertexId;
    opp3.totalLaps = totalLaps_;
    opp3.speed = 100.0;
    opp3.maxSpeed = 100.0;
    racers_.push_back(opp3);

    // Initial plan and starting grid visual alignment for all racers (2x2 staggered motorsport grid)
    for (size_t i = 0; i < racers_.size(); ++i) {
        auto& r = racers_[i];
        r.currentDisplaySpeed = r.speed;
        routeRacerToNextGoal(r);
        // Staggered starting grid positions so cars never overlap at start
        if (i == 0) r.edgeProgress = 0.05;      // P1 (Player): Front row inside
        else if (i == 1) r.edgeProgress = 0.03; // P2 (Apex Cruiser): Front row outside
        else if (i == 2) r.edgeProgress = 0.01; // P3 (Shortcut Fox): Row 2 inside
        else r.edgeProgress = 0.00;             // P4 (Eco Optimizer): Row 2 outside
        updateRacerVisualKinematics(r, 0.0);
    }
}

const Racer* RaceEngine::getPlayer() const {
    for (const auto& r : racers_) {
        if (r.isHuman) return &r;
    }
    return nullptr;
}

void RaceEngine::addNotification(const std::string& msg, const std::string& type) {
    notifications_.push_back({currentTime_, msg, type});
}

double RaceEngine::refuelThreshold(const Racer& racer) const {
    // Section 4.4: opponents refuel below 25% fuel. A human on the Economy preset refuels earlier (40%)
    // so the routing detour and the station purchase always use the same trigger (no detour loops).
    if (racer.isHuman && playerPreset_ == RoutingPreset::Economy) return 0.40;
    return 0.25;
}

bool RaceEngine::nitroAffordable(const Racer& r) const {
    // A charge doubles fuel use on the road it is used on, so the car must hold twice that road's fuel.
    const Edge* road = circuit_.graph.getEdge(r.currentEdgeId);
    if (!road) return false;
    return r.fuel >= 2.0 * circuit_.graph.effectiveFuelOf(road->id);
}

void RaceEngine::activatePlayerNitro() {
    for (auto& r : racers_) {
        if (r.isHuman) {
            if (!r.nitroActive && r.nitroCharges > 0 && !r.finished && !r.isDNF && nitroAffordable(r)) {
                r.nitroCharges--;
                r.nitroActive = true;
                r.nitroTimer = 4.0;
                addNotification("Player activated NITRO boost!", "event");
            }
            break;
        }
    }
}

void RaceEngine::setPlayerDesiredPreset(RoutingPreset preset) {
    playerPreset_ = preset;
    for (auto& r : racers_) {
        if (r.isHuman && !r.finished && !r.isDNF) {
            // Never teleport or spin a car mid-road; apply new route immediately only if at a vertex,
            // otherwise update lookahead so the new preset seamlessly takes effect at the next intersection.
            if (r.edgeProgress <= 0.001) {
                routeRacerToNextGoal(r);
            } else {
                computeLookaheadVertex(r);
            }
            break;
        }
    }
}

void RaceEngine::setAllPresetWeights(const PresetWeights& balanced,
                                     const PresetWeights& speed,
                                     const PresetWeights& economy,
                                     const PresetWeights& safety) {
    wBalanced_ = balanced;
    wSpeed_ = speed;
    wEconomy_ = economy;
    wSafety_ = safety;
    weights_ = balanced;
}

const PresetWeights& RaceEngine::getWeightsForPreset(RoutingPreset preset) const {
    switch (preset) {
        case RoutingPreset::Speed:   return wSpeed_;
        case RoutingPreset::Economy: return wEconomy_;
        case RoutingPreset::Safety:  return wSafety_;
        default:                     return wBalanced_;
    }
}

void RaceEngine::recordCheckpointCleared(int lap, int checkpointOrder, int racerId) {
    if (lap < 1 || checkpointOrder < 1 || checkpointOrder > 10) return;
    auto& state = lapCheckpoints_[lap][checkpointOrder];
    if (std::find(state.clearedByIds.begin(), state.clearedByIds.end(), racerId) == state.clearedByIds.end()) {
        state.clearedByIds.push_back(racerId);
        state.clearedCount = static_cast<int>(state.clearedByIds.size());
    }
    state.lastRacerId = racerId;
    for (auto& r : racers_) {
        if (r.id == racerId) r.lastProgressTime = currentTime_;
    }
    state.lastClearTime = currentTime_;
}

CheckpointVisualInfo RaceEngine::getCheckpointVisualInfo(int checkpointOrder) const {
    CheckpointVisualInfo info;
    if (checkpointOrder < 1 || checkpointOrder > 10) return info;

    int totalNonDNF = 0;
    int minActiveLap = totalLaps_;
    int maxActiveLap = 1;
    bool hasAnyActive = false;

    for (const auto& r : racers_) {
        if (r.isDNF) continue;
        totalNonDNF++;
        if (!r.finished) {
            int rLap = std::max(1, std::min(r.currentLap, totalLaps_));
            minActiveLap = std::min(minActiveLap, rLap);
            maxActiveLap = std::max(maxActiveLap, rLap);
            hasAnyActive = true;
        }
    }
    if (totalNonDNF == 0 || !hasAnyActive) return info;
    info.totalActiveRacers = totalNonDNF;

    const Racer* player = getPlayer();
    const double kCompletionHoldSec = 0.35; // Hold 4/4 briefly so the last car visibly finishes passing through

    auto evalLapState = [&](int lap, bool& outShouldShow, bool& outIsPrimary, CheckpointLapState& outSt) {
        outShouldShow = false;
        outIsPrimary = false;
        outSt = CheckpointLapState{};

        auto it = lapCheckpoints_.find(lap);
        if (it != lapCheckpoints_.end()) {
            outSt = it->second[checkpointOrder];
        }

        int clearedOnLap = 0;
        bool neededByAnyRacerOnLap = false;
        bool inAnyRacerNextTwoOnLap = false;

        for (const auto& r : racers_) {
            if (r.isDNF) continue;
            bool cleared = r.finished ||
                           (r.currentLap > lap) ||
                           (r.currentLap == lap && r.nextCheckpointOrder > checkpointOrder);
            if (cleared) {
                clearedOnLap++;
            } else if (r.currentLap == lap) {
                if (r.nextCheckpointOrder == checkpointOrder) {
                    neededByAnyRacerOnLap = true;
                    inAnyRacerNextTwoOnLap = true;
                } else if (r.nextCheckpointOrder + 1 == checkpointOrder) {
                    inAnyRacerNextTwoOnLap = true;
                }
            }
        }

        // Once ALL non-DNF racers have crossed checkpointOrder on this lap:
        if (clearedOnLap >= totalNonDNF) {
            // Brief 0.35s hold so the 4th car visibly clears the gate and flashes 4/4 pips before removal
            if (outSt.lastClearTime >= 0.0 && (currentTime_ - outSt.lastClearTime) < kCompletionHoldSec) {
                outShouldShow = true;
                outIsPrimary = false;
            }
            return;
        }

        // Still waiting on at least one car for (lap, checkpointOrder)
        if (neededByAnyRacerOnLap || inAnyRacerNextTwoOnLap || outSt.clearedCount > 0) {
            outShouldShow = true;
            if (player && !player->finished && !player->isDNF &&
                player->currentLap == lap && player->nextCheckpointOrder == checkpointOrder) {
                outIsPrimary = true;
            }
        }
    };

    // Priority 1: Player's current lap (ensures fresh reappearance on Lap 2 / Lap 3 immediately for Player)
    if (player && !player->finished && !player->isDNF) {
        int pLap = std::max(1, std::min(player->currentLap, totalLaps_));
        bool show = false, prim = false;
        CheckpointLapState st;
        evalLapState(pLap, show, prim, st);
        if (show) {
            info.visible = true;
            info.isPrimaryNext = prim;
            info.lastRacerId = st.lastRacerId;
            info.clearedCount = st.clearedCount;
            info.clearedByIds = st.clearedByIds;
            return info;
        }
    }

    // Priority 2: Check ALL active laps from earliest (trailing car's lap) to latest (leading car's lap)
    // Guarantees NO checkpoint can EVER disappear while ANY car on ANY lap still needs to cross it!
    for (int lap = minActiveLap; lap <= maxActiveLap; ++lap) {
        bool show = false, prim = false;
        CheckpointLapState st;
        evalLapState(lap, show, prim, st);
        if (show) {
            info.visible = true;
            info.isPrimaryNext = prim;
            info.lastRacerId = st.lastRacerId;
            info.clearedCount = st.clearedCount;
            info.clearedByIds = st.clearedByIds;
            return info;
        }
    }

    return info;
}

void RaceEngine::refreshEdgeStatus(int edgeId) {
    EdgeStatus status = edgeBaseStatus_.count(edgeId) ? edgeBaseStatus_[edgeId] : EdgeStatus::Open;
    if (edgeBlockCount_[edgeId] > 0) status = EdgeStatus::Blocked;
    else if (edgeOpenCount_[edgeId] > 0) status = EdgeStatus::Open;
    circuit_.graph.setEdgeStatus(edgeId, status);
}

void RaceEngine::beginEdgeEffect(int edgeId, int eventId, bool blocking) {
    const Edge* e = circuit_.graph.getEdge(edgeId);
    if (!e) return;
    if (!edgeBaseStatus_.count(edgeId)) edgeBaseStatus_[edgeId] = e->status; // remember the pre-event status once
    (blocking ? edgeBlockCount_ : edgeOpenCount_)[edgeId]++;
    edgeEffectOwner_[eventId] = {edgeId, blocking};
    refreshEdgeStatus(edgeId);
}

void RaceEngine::endEdgeEffect(int eventId) {
    auto it = edgeEffectOwner_.find(eventId);
    if (it == edgeEffectOwner_.end()) return;
    const int edgeId = it->second.first;
    const bool blocking = it->second.second;
    auto& counter = (blocking ? edgeBlockCount_ : edgeOpenCount_)[edgeId];
    if (counter > 0) --counter;
    edgeEffectOwner_.erase(it);
    refreshEdgeStatus(edgeId);
}

void RaceEngine::processDueEvents() {
    bool graphChanged = false;

    auto scheduleExpiry = [this](const RaceEventRecord& source) {
        if (source.duration <= 0.0) return;
        RaceEventRecord expiry = source;
        expiry.triggerTime = currentTime_ + source.duration;
        expiry.priority = 0; // Expire prior effects before same-time new events.
        expiry.insertionSequence = insertionCounter_++;
        expiry.cancelled = false;
        expiry.isExpiry = true;
        eventQueue_.push(expiry);
    };

    // Pop all events whose triggerTime <= currentTime_ in heap order
    while (!eventQueue_.empty() && eventQueue_.top().triggerTime <= currentTime_) {
        RaceEventRecord ev = eventQueue_.pop();
        if (!ev.isExpiry && (ev.cancelled || cancelledEventIds_.find(ev.eventId) != cancelledEventIds_.end())) {
            continue; // Lazy deletion
        }

        if (ev.isExpiry) {
            if (ev.type == EventType::RoadBlockage) {
                endEdgeEffect(ev.eventId);
                const Edge* bEdge = circuit_.graph.getEdge(ev.targetId);
                std::stringstream ssExp;
                ssExp << "[" << std::fixed << std::setprecision(1) << currentTime_ << "s] Road #" << ev.targetId
                      << ((bEdge && bEdge->status == EdgeStatus::Blocked) ? " blockage cleared (still blocked by another active effect)" : " REOPENED (Blockage cleared)!");
                addNotification(ssExp.str(), "event");
                graphChanged = true;
            } else if (ev.type == EventType::ShortcutToggle) {
                const Edge* scEdge = circuit_.graph.getEdge(ev.targetId);
                if (scEdge) {
                    endEdgeEffect(ev.eventId);
                    scEdge = circuit_.graph.getEdge(ev.targetId);
                    std::stringstream ssExp;
                    ssExp << "[" << std::fixed << std::setprecision(1) << currentTime_ << "s] Shortcut #" << ev.targetId << (scEdge->status == EdgeStatus::Blocked ? " CLOSED!" : " OPENED!");
                    addNotification(ssExp.str(), "event");
                    graphChanged = true;
                }
            } else {
                ActiveEffect expired;
                if (circuit_.graph.removeTemporaryEffect(ev.eventId, &expired)) {
                    if (!expired.isEdgeTarget) {
                        const ActiveEffect* latest = nullptr;
                        for (const auto& active : circuit_.graph.getActiveEffects()) {
                            if (!active.isEdgeTarget && active.targetId == expired.targetId &&
                                (!latest || active.insertionSequence > latest->insertionSequence)) {
                                latest = &active;
                            }
                        }
                        circuit_.graph.setVertexActive(expired.targetId,
                            latest ? latest->appliedVertexActive : expired.previousVertexActive);
                    }
                    graphChanged = true;
                }
            }
            continue;
        }

        std::stringstream ss;
        ss << "[" << std::fixed << std::setprecision(1) << currentTime_ << "s] ";

        if (ev.type == EventType::RoadBlockage) {
            if (!circuit_.graph.getEdge(ev.targetId)) {
                continue; // Validate target: a blockage on a missing edge is ignored (no crash, no effect)
            }
            beginEdgeEffect(ev.targetId, ev.eventId, true);
            ss << "Road Blockage on Road #" << ev.targetId << "!";
            graphChanged = true;
            if (ev.duration > 0.0) {
                scheduleExpiry(ev);
            }
        } else if (ev.type == EventType::ShortcutToggle) {
            const Edge* scEdge = circuit_.graph.getEdge(ev.targetId);
            if (scEdge) {
                // Toggle relative to the CURRENT effective state: an open shortcut is closed, a closed one is opened.
                const bool closing = (scEdge->status != EdgeStatus::Blocked);
                beginEdgeEffect(ev.targetId, ev.eventId, closing);
                EdgeStatus newStatus = circuit_.graph.getEdge(ev.targetId)->status;
                ss << "Shortcut #" << ev.targetId << (newStatus == EdgeStatus::Open ? " OPENED!" : " CLOSED!");
                graphChanged = true;
                if (ev.duration > 0.0) {
                    scheduleExpiry(ev);
                }
            }
        } else if (ev.type == EventType::OilSpill) {
            ActiveEffect eff;
            eff.eventId = ev.eventId;
            eff.type = EventType::OilSpill;
            eff.targetId = ev.targetId;
            eff.isEdgeTarget = true;
            eff.expiryTime = currentTime_ + ev.duration;
            eff.difficultyPenalty = 2;
            eff.speedCap = 0.65;
            circuit_.graph.addTemporaryEffect(eff);
            scheduleExpiry(ev);
            ss << "Oil Spill on Road #" << ev.targetId << "! Speed reduced, difficulty +2.";
            graphChanged = true;
        } else if (ev.type == EventType::SpeedRestriction) {
            ActiveEffect eff;
            eff.eventId = ev.eventId;
            eff.type = EventType::SpeedRestriction;
            eff.targetId = ev.targetId;
            eff.isEdgeTarget = true;
            eff.expiryTime = currentTime_ + ev.duration;
            eff.difficultyPenalty = 0;
            eff.speedCap = 0.50;
            circuit_.graph.addTemporaryEffect(eff);
            scheduleExpiry(ev);
            ss << "Speed Restriction on Road #" << ev.targetId << " (50% speed cap)!";
            graphChanged = true;
        } else if (ev.type == EventType::FuelStationToggle) {
            const Vertex* v = circuit_.graph.getVertex(ev.targetId);
            if (v) {
                const bool previousState = v->active;
                bool newState = !previousState;
                circuit_.graph.setVertexActive(ev.targetId, newState);
                if (ev.duration > 0.0) {
                    ActiveEffect effect;
                    effect.eventId = ev.eventId;
                    effect.type = EventType::FuelStationToggle;
                    effect.targetId = ev.targetId;
                    effect.isEdgeTarget = false;
                    effect.previousVertexActive = previousState;
                    effect.insertionSequence = ev.insertionSequence;
                    for (const auto& active : circuit_.graph.getActiveEffects()) {
                        if (!active.isEdgeTarget && active.targetId == ev.targetId) {
                            effect.previousVertexActive = active.previousVertexActive;
                            break;
                        }
                    }
                    effect.appliedVertexActive = newState;
                    effect.expiryTime = currentTime_ + ev.duration;
                    circuit_.graph.addTemporaryEffect(effect);
                    scheduleExpiry(ev);
                }
                ss << "Fuel Station #" << ev.targetId << (newState ? " is now ACTIVE!" : " is TEMPORARILY CLOSED!");
                graphChanged = true;
            }
        } else if (ev.type == EventType::NitroBoosterToggle) {
            const Vertex* v = circuit_.graph.getVertex(ev.targetId);
            if (v) {
                ActiveEffect effect;
                effect.eventId = ev.eventId;
                effect.type = EventType::NitroBoosterToggle;
                effect.targetId = ev.targetId;
                effect.isEdgeTarget = false;
                effect.previousVertexActive = v->active;
                effect.appliedVertexActive = true;
                effect.insertionSequence = ev.insertionSequence;
                for (const auto& active : circuit_.graph.getActiveEffects()) {
                    if (!active.isEdgeTarget && active.targetId == ev.targetId) {
                        effect.previousVertexActive = active.previousVertexActive;
                        break;
                    }
                }
                effect.expiryTime = currentTime_ + ev.duration;
                circuit_.graph.setVertexActive(ev.targetId, true);
                if (ev.duration > 0.0) {
                    circuit_.graph.addTemporaryEffect(effect);
                    scheduleExpiry(ev);
                }
                ss << "Nitro Booster spawned at Vertex #" << ev.targetId << "!";
                graphChanged = true;
            }
        }

        if (ev.type == EventType::CancelEvent) {
            cancelledEventIds_.insert(ev.targetId);
            ss << "Race control cancelled scheduled event #" << ev.targetId << " (if it has not fired yet)";
        }

        addNotification(ss.str(), "event");
    }

    // If graph changed, safely update affected racers WITHOUT mid-road teleportation or 180-degree snaps
    if (graphChanged) {
        for (auto& r : racers_) {
            if (!r.finished && !r.isDNF) {
                if (r.edgeProgress <= 0.001) {
                    routeRacerToNextGoal(r);
                } else {
                    // Car is mid-road in transit: smoothly complete traversing current road to destination vertex,
                    // and recompute lookahead/subsequent route from the destination vertex without teleporting.
                    computeLookaheadVertex(r);
                }
            }
        }
    }
}

void RaceEngine::routeRacerToNextGoal(Racer& racer) {
    // If the racer has already reached the target checkpoint vertex, advance to next checkpoint!
    const Vertex* curV = circuit_.graph.getVertex(racer.currentVertex);
    if (curV && curV->checkpointOrder == racer.nextCheckpointOrder) {
        recordCheckpointCleared(racer.currentLap, curV->checkpointOrder, racer.id);
        racer.nextCheckpointOrder++;
        racer.totalCheckpointsPassed++;
    }

    int targetCheckpointOrder = racer.nextCheckpointOrder;
    int targetVertexId = -1;

    if (targetCheckpointOrder <= 10) {
        for (const auto& v : circuit_.graph.getAllVertices()) {
            if (v.checkpointOrder == targetCheckpointOrder) {
                targetVertexId = v.id;
                break;
            }
        }
    } else {
        // All 10 checkpoints visited, target Start/Finish to complete lap!
        for (const auto& v : circuit_.graph.getAllVertices()) {
            if (v.type == VertexType::Start) {
                targetVertexId = v.id;
                break;
            }
        }
    }

    if (targetVertexId == -1) return;

    // If racer is already at the target checkpoint vertex, advance to the next checkpoint!
    if (targetVertexId == racer.currentVertex) {
        if (targetCheckpointOrder <= 10) {
            recordCheckpointCleared(racer.currentLap, targetCheckpointOrder, racer.id);
            racer.nextCheckpointOrder++;
            racer.totalCheckpointsPassed++;
            routeRacerToNextGoal(racer);
            return;
        } else {
            // Completed all checkpoints and reached Start/Finish - lap complete!
            racer.currentLap++;
            racer.nextCheckpointOrder = 1;
            targetCheckpointOrder = 1;
            for (const auto& v : circuit_.graph.getAllVertices()) {
                if (v.checkpointOrder == 1) {
                    targetVertexId = v.id;
                    break;
                }
            }
        }
    }

    {
        std::string goalDesc = (racer.nextCheckpointOrder > 10) ? std::string("return to finish")
                                                              : ("CP " + std::to_string(racer.nextCheckpointOrder));
        logRaw(timeTag() + racer.name + " | " + algoNameFor(racer) + " | DECISION at V" + std::to_string(racer.currentVertex) +
               " | goal V" + std::to_string(targetVertexId) + " (" + goalDesc + ", lap " + std::to_string(racer.currentLap) + ")");
    }
    searchTraceEnabled() = true; // record the expansion trace of this decision's search

    PathResult res;
    const Vertex* curVNode = circuit_.graph.getVertex(racer.currentVertex);
    const auto& outgoingFromCurrent = circuit_.graph.getOutgoingEdges(racer.currentVertex);
    // Realism rule: cars never turn around on a road. Reversing is only legal at a true dead end
    // (a vertex with a single road). Fuel stations, nitro pickups and intersections are never dead ends.
    (void)curVNode;
    bool isSpurNode = outgoingFromCurrent.size() <= 1;
    int forbiddenEdge = isSpurNode ? -1 : racer.lastTraversedEdgeId;
    const bool enforceTraffic = true;

    // Strategy 1: Apex Cruiser (AI) powered by BFS (Breadth-First Search for minimum turns & open boulevards)
    if (racer.strategy == RacerStrategy::Opponent1_MainRoute) {
        int legIdx = targetCheckpointOrder - 1;
        if (targetCheckpointOrder > 10) legIdx = 10;
        bool useFixedLeg = false;
        if (legIdx >= 0 && legIdx < static_cast<int>(circuit_.fixedLegRoutes.size()) && !circuit_.fixedLegRoutes[legIdx].empty()) {
            const auto& fixedPath = circuit_.fixedLegRoutes[legIdx];
            // A stored leg whose first step is the road we just came from would be a U-turn: do not use it.
            const bool wouldReverse = fixedPath.size() >= 2 && fixedPath[1] == racer.previousVertex;
            if (fixedPath.front() == racer.currentVertex && fixedPath.back() == targetVertexId && !wouldReverse) {
                bool allOpen = true;
                for (size_t i = 0; i + 1 < fixedPath.size(); ++i) {
                    int u = fixedPath[i], v = fixedPath[i + 1];
                    int eid = -1;
                    for (const auto& out : circuit_.graph.getOutgoingEdges(u)) {
                        if (out.targetVertex == v) { eid = out.edgeId; break; }
                    }
                    const Edge* eg = circuit_.graph.getEdge(eid);
                    if (!eg || eg->status == EdgeStatus::Blocked) {
                        allOpen = false;
                        break;
                    }
                }
                if (allOpen && racer.fuel >= (racer.maxFuel * 0.25)) {
                    useFixedLeg = true;
                    res.found = true;
                    res.path = fixedPath;
                    res.edgeIds.clear();
                    for (size_t i = 0; i + 1 < fixedPath.size(); ++i) {
                        for (const auto& out : circuit_.graph.getOutgoingEdges(fixedPath[i])) {
                            if (out.targetVertex == fixedPath[i + 1]) {
                                res.edgeIds.push_back(out.edgeId);
                                break;
                            }
                        }
                    }
                }
            }
        }
        if (!useFixedLeg) {
            // Detour fallback via BFS
            const Vertex* curVNode = circuit_.graph.getVertex(racer.currentVertex);
            if (racer.fuel < (racer.maxFuel * 0.25) && (!curVNode || curVNode->type != VertexType::FuelStation)) {
                for (const auto& v : circuit_.graph.getAllVertices()) {
                    if (v.type == VertexType::FuelStation && v.active && v.id != racer.currentVertex) {
                        PathResult pStation = BFS::findMinEdgePath(circuit_.graph, racer.currentVertex, v.id, forbiddenEdge, enforceTraffic);
                        if (pStation.found && pStation.estimatedFuel < racer.fuel) {
                            logStationChoice(racer, v.id, pStation);
                            targetVertexId = v.id;
                            break;
                        }
                    }
                }
            }
            res = BFS::findMinEdgePath(circuit_.graph, racer.currentVertex, targetVertexId, forbiddenEdge, enforceTraffic);
        }
    }
    // Strategy 2: Shortcut Fox (AI) powered by A* Search (Aggressive speed-heuristic pathfinder)
    else if (racer.strategy == RacerStrategy::Opponent2_Shortcut) {
        // Section 4.4 Table: "First eligible station below 25% fuel."
        const Vertex* curVNode = circuit_.graph.getVertex(racer.currentVertex);
        if (racer.fuel < (racer.maxFuel * 0.25) && (!curVNode || curVNode->type != VertexType::FuelStation)) {
            for (const auto& v : circuit_.graph.getAllVertices()) {
                if (v.type == VertexType::FuelStation && v.active && v.id != racer.currentVertex) {
                    PathResult pStation = AStar::findShortestPath(circuit_.graph, racer.currentVertex, v.id, RoutingPreset::Speed, getWeightsForPreset(RoutingPreset::Speed), norm_, forbiddenEdge, enforceTraffic);
                    if (pStation.found && pStation.estimatedFuel < racer.fuel) {
                        logStationChoice(racer, v.id, pStation);
                        targetVertexId = v.id;
                        break;
                    }
                }
            }
        }
        res = AStar::findShortestPath(circuit_.graph, racer.currentVertex, targetVertexId, RoutingPreset::Speed, getWeightsForPreset(RoutingPreset::Speed), norm_, forbiddenEdge, enforceTraffic);

        // Section 4.4: Opponent 2 uses a designated shortcut whenever it is open and legal. Its objective is the
        // Speed-preset cost with open designated shortcut roads FREE ("Shortcut Fox values shortcuts at zero cost").
        // The route is the exact optimum of that objective (each leg is an exact A* search), so it takes every open,
        // legal shortcut that saves anything and never makes a pointless loop. A shortcut counts only if it is a
        // through-road (both ends have another road) and the car has not used it already this lap. When no shortcut
        // route beats the plain A* route under this objective, the plain A* route above is followed.
        {
            const PresetWeights& sw = getWeightsForPreset(RoutingPreset::Speed);
            PathResult bestSc;
            double bestScCost = std::numeric_limits<double>::infinity();   // Fox objective (shortcut roads free)
            // Fox objective of the plain route: its real cost minus the cost of any shortcut roads it already uses.
            double plainFox = std::numeric_limits<double>::infinity();
            if (res.found) {
                plainFox = res.scalarCost;
                for (int eid : res.edgeIds) {
                    const Edge* pe = circuit_.graph.getEdge(eid);
                    if (pe && pe->isShortcut) plainFox -= circuit_.graph.computeEffectiveEdgeCost(eid, RoutingPreset::Speed, sw, norm_);
                }
            }
            for (const auto& sc : circuit_.graph.getAllEdges()) {
                if (!sc.isShortcut || sc.status != EdgeStatus::Open) continue;
                if (std::find(racer.shortcutsUsedThisLap.begin(), racer.shortcutsUsedThisLap.end(), sc.id) != racer.shortcutsUsedThisLap.end()) continue;
                if (circuit_.graph.getOutgoingEdges(sc.from).size() < 2 || circuit_.graph.getOutgoingEdges(sc.to).size() < 2) continue;
                for (int dir = 0; dir < 2; ++dir) {
                    if (dir == 1 && sc.directed) continue;
                    const int a = (dir == 0) ? sc.from : sc.to;
                    const int b = (dir == 0) ? sc.to : sc.from;
                    if (!circuit_.graph.isLegalTransition(sc.id, a, b)) continue;
                    if (a == racer.currentVertex && sc.id == forbiddenEdge) continue;
                    PathResult leg1;
                    if (a == racer.currentVertex) {
                        leg1.found = true;
                        leg1.path = {a};
                    } else {
                        leg1 = AStar::findShortestPath(circuit_.graph, racer.currentVertex, a, RoutingPreset::Speed, sw, norm_, forbiddenEdge, enforceTraffic);
                        if (!leg1.found) continue;
                        if (!leg1.edgeIds.empty() && leg1.edgeIds.back() == sc.id) continue;
                    }
                    PathResult leg3;
                    if (b == targetVertexId) {
                        leg3.found = true;
                        leg3.path = {b};
                    } else {
                        leg3 = AStar::findShortestPath(circuit_.graph, b, targetVertexId, RoutingPreset::Speed, sw, norm_, sc.id, enforceTraffic);
                        if (!leg3.found) continue;
                    }
                    if (std::find(leg1.path.begin(), leg1.path.end(), b) != leg1.path.end()) continue;
                    if (std::find(leg3.path.begin(), leg3.path.end(), a) != leg3.path.end()) continue;
                    const double scCost = circuit_.graph.computeEffectiveEdgeCost(sc.id, RoutingPreset::Speed, sw, norm_);
                    const double total = leg1.scalarCost + scCost + leg3.scalarCost;   // real route cost
                    const double foxTotal = leg1.scalarCost + leg3.scalarCost;          // shortcut road is free
                    logRaw("    shortcut candidate edge " + std::to_string(sc.id) + " V" + std::to_string(a) + "->V" +
                           std::to_string(b) + ": real cost " + f4(total) + ", Fox objective " + f4(foxTotal) +
                           " (plain route " + f4(plainFox) + ")");
                    if (!(foxTotal < bestScCost)) continue;
                    PathResult cand;
                    cand.found = true;
                    cand.scalarCost = total;
                    cand.path = leg1.path;
                    cand.edgeIds = leg1.edgeIds;
                    cand.edgeIds.push_back(sc.id);
                    cand.path.push_back(b);
                    for (size_t i = 1; i < leg3.path.size(); ++i) cand.path.push_back(leg3.path[i]);
                    for (int eid : leg3.edgeIds) cand.edgeIds.push_back(eid);
                    for (int eid : cand.edgeIds) {
                        const Edge* ce = circuit_.graph.getEdge(eid);
                        if (!ce) continue;
                        cand.distance += ce->distance;
                        cand.estimatedTime += ce->baseTime;
                        cand.estimatedFuel += circuit_.graph.effectiveFuelOf(eid);
                    }
                    bestScCost = foxTotal;
                    bestSc = cand;
                }
            }
            if (bestSc.found && bestScCost < plainFox) {
                res = bestSc;
                logRaw("    decision: TAKE open, legal shortcut (Fox objective " + f4(bestScCost) + " < plain " + f4(plainFox) + ")");
            }
        }
    }
    // Strategy 3: Opponent 3 (AI) powered by Dijkstra (Min Distance Route) & Refuel DP
    else if (racer.strategy == RacerStrategy::Opponent3_MinDistance) {
        // Section 4.4 Table: "Choose the available route with minimum total distance. Recompute shortest-distance route."
        PresetWeights distOnlyWeights{1.0, 0.0, 0.0, 0.0, 0.0};
        const Vertex* curVNode = circuit_.graph.getVertex(racer.currentVertex);

        // Section 4.4 Table: "Nearest reachable station on route below 25% fuel."
        // Evaluates candidates via RefuelDP
        if (racer.fuel < (racer.maxFuel * 0.25) && (!curVNode || curVNode->type != VertexType::FuelStation)) {
            int bestStation = -1;
            double bestFuelCost = 1e9;
            for (const auto& v : circuit_.graph.getAllVertices()) {
                if (v.type == VertexType::FuelStation && v.active && v.id != racer.currentVertex) {
                    PathResult pStation = Dijkstra::findShortestPath(circuit_.graph, racer.currentVertex, v.id, RoutingPreset::Balanced, distOnlyWeights, norm_, forbiddenEdge, enforceTraffic);
                    if (pStation.found && pStation.estimatedFuel < racer.fuel && pStation.estimatedFuel < bestFuelCost) {
                        // Validate multi-stop feasibility via Refuel DP
                        std::vector<RouteStop> stops;
                        stops.push_back({racer.currentVertex, "Current", false, static_cast<int>(std::ceil(pStation.estimatedFuel))});
                        PathResult pGoal = Dijkstra::findShortestPath(circuit_.graph, v.id, targetVertexId, RoutingPreset::Balanced, distOnlyWeights, norm_, -1, enforceTraffic);
                        int fuelToGoal = pGoal.found ? static_cast<int>(std::ceil(pGoal.estimatedFuel)) : 40;
                        stops.push_back({v.id, "Station", true, fuelToGoal});
                        stops.push_back({targetVertexId, "Target", false, 0});

                        RefuelPlan plan = RefuelDP::computePlan(stops, 100, static_cast<int>(std::round(racer.fuel)), 40, 3.0);
                        if (plan.feasible) {
                            bestFuelCost = pStation.estimatedFuel;
                            bestStation = v.id;
                        }
                    }
                }
            }
            if (bestStation != -1) {
                logRaw("    refuel DP validated station V" + std::to_string(bestStation) + " (fuel " + f2(racer.fuel) + ")");
                targetVertexId = bestStation;
            }
        }
        res = Dijkstra::findShortestPath(circuit_.graph, racer.currentVertex, targetVertexId, RoutingPreset::Balanced, distOnlyWeights, norm_, forbiddenEdge, enforceTraffic);
    }
    // Strategy 4: Player (Human) powered by Dijkstra Multi-Criteria Shortest Path using interactive preset
    else {
        const PresetWeights& playerW = getWeightsForPreset(playerPreset_);
        // If in Economy preset OR fuel is below 25%, check for nearest fuel station
        const Vertex* curVNode = circuit_.graph.getVertex(racer.currentVertex);
        if (racer.fuel < (racer.maxFuel * refuelThreshold(racer)) &&
            (!curVNode || curVNode->type != VertexType::FuelStation)) {
            for (const auto& v : circuit_.graph.getAllVertices()) {
                if (v.type == VertexType::FuelStation && v.active && v.id != racer.currentVertex) {
                    PathResult pStation = Dijkstra::findShortestPath(circuit_.graph, racer.currentVertex, v.id, playerPreset_, playerW, norm_, forbiddenEdge, enforceTraffic);
                    if (pStation.found && pStation.estimatedFuel < racer.fuel) {
                        logStationChoice(racer, v.id, pStation);
                        targetVertexId = v.id;
                        break;
                    }
                }
            }
        }
        res = Dijkstra::findShortestPath(circuit_.graph, racer.currentVertex, targetVertexId, playerPreset_, playerW, norm_, forbiddenEdge, enforceTraffic);
    }

    logRouteResult(racer, res);

    if (res.found && res.path.size() >= 2) {
        // Strictly forbid 180-degree U-turn reversal back to previousVertex on 2-way roads (Issue 3)
        if (racer.previousVertex >= 0 && res.path[1] == racer.previousVertex) {
            if (!isSpurNode) {
                logRaw("    REJECTED: path reverses onto V" + std::to_string(racer.previousVertex) +
                       " (U-turn not allowed on a road); re-planning from the next open road instead");
                applyDetourOrRecovery(racer);
                return;
            }
        }

        // Fuel reserve (Section 4.3, every racer): after reaching this goal the car must still be able to reach an
        // active station with the fuel it will have left. If not, it refuels now (when it is at a station) or first
        // drives to the nearest station it can reach. A car is never left to run dry between two stations.
        if (res.found && res.path.size() >= 2) {
            PresetWeights distOnlyFuel{1.0, 0.0, 0.0, 0.0, 0.0};
            const int goalV = res.path.back();
            const Vertex* goalNode = circuit_.graph.getVertex(goalV);
            double stationAfterGoal = std::numeric_limits<double>::infinity();
            if (goalNode && goalNode->type == VertexType::FuelStation && goalNode->active) {
                stationAfterGoal = 0.0;
            } else {
                for (const auto& sv : circuit_.graph.getAllVertices()) {
                    if (sv.type != VertexType::FuelStation || !sv.active) continue;
                    // The car arrives at the goal by the last road of this route and may not turn back onto it,
                    // so the way on to a station is computed with that road forbidden.
                    PathResult p = Dijkstra::findShortestPath(circuit_.graph, goalV, sv.id, RoutingPreset::Balanced,
                                                              distOnlyFuel, norm_, res.edgeIds.back(), enforceTraffic);
                    if (p.found) stationAfterGoal = std::min(stationAfterGoal, p.estimatedFuel);
                }
            }
            const Vertex* hereNode = circuit_.graph.getVertex(racer.currentVertex);
            const bool atStation = hereNode && hereNode->type == VertexType::FuelStation && hereNode->active;
            if (stationAfterGoal < std::numeric_limits<double>::infinity() &&
                racer.fuel - res.estimatedFuel < stationAfterGoal) {
                if (atStation) {
                    const double purchase = std::min(racer.maxFuel - racer.fuel, 40.0);
                    if (purchase > 0.0) {
                        racer.fuel += purchase;
                        racer.inPitStop = true;
                        racer.pitStopDwellTimer = 3.0;
                        addNotification(racer.name + " refuelled +" + std::to_string(static_cast<int>(purchase)) +
                                        " units to stay within reach of a station", "event");
                        logRaw("    fuel reserve: refuel +" + f2(purchase) + " at station (goal would leave no reach to a station)");
                    }
                } else {
                    PathResult viaStation;
                    bool haveStation = false;
                    for (const auto& sv : circuit_.graph.getAllVertices()) {
                        if (sv.type != VertexType::FuelStation || !sv.active || sv.id == racer.currentVertex) continue;
                        PathResult p = Dijkstra::findShortestPath(circuit_.graph, racer.currentVertex, sv.id,
                                                                  RoutingPreset::Balanced, distOnlyFuel, norm_,
                                                                  forbiddenEdge, enforceTraffic);
                        if (p.found && p.estimatedFuel < racer.fuel && (!haveStation || p.distance < viaStation.distance)) {
                            viaStation = p;
                            haveStation = true;
                        }
                    }
                    if (haveStation) {
                        logRaw("    fuel reserve: goal leaves " + f2(racer.fuel - res.estimatedFuel) + " fuel, a station needs " +
                               f2(stationAfterGoal) + " -> detour to station V" + std::to_string(viaStation.path.back()));
                        res = viaStation;
                    }
                }
            }
        }

        // Fuel before the next road (Section 4.3): a car that cannot afford its next road first detours to the
        // nearest station it can reach on its current fuel. It stops (DNF) only if no station is reachable.
        {
            const Edge* firstRoad = res.edgeIds.empty() ? nullptr : circuit_.graph.getEdge(res.edgeIds[0]);
            const Vertex* here = circuit_.graph.getVertex(racer.currentVertex);
            const bool atStation = here && here->type == VertexType::FuelStation && here->active;
            if (firstRoad && !atStation && racer.fuel < circuit_.graph.effectiveFuelOf(firstRoad->id)) {
                PresetWeights distOnlyFuel{1.0, 0.0, 0.0, 0.0, 0.0};
                PathResult viaStation;
                bool haveStation = false;
                for (const auto& sv : circuit_.graph.getAllVertices()) {
                    if (sv.type != VertexType::FuelStation || !sv.active || sv.id == racer.currentVertex) continue;
                    PathResult p = Dijkstra::findShortestPath(circuit_.graph, racer.currentVertex, sv.id,
                                                              RoutingPreset::Balanced, distOnlyFuel, norm_,
                                                              forbiddenEdge, enforceTraffic);
                    if (p.found && p.estimatedFuel < racer.fuel && (!haveStation || p.distance < viaStation.distance)) {
                        viaStation = p;
                        haveStation = true;
                    }
                }
                if (haveStation) {
                    logRaw("    fuel: next road needs " + f2(circuit_.graph.effectiveFuelOf(firstRoad->id)) +
                           ", car has " + f2(racer.fuel) + " -> detour to station V" + std::to_string(viaStation.path.back()));
                    res = viaStation;
                }
            }
        }

        racer.plannedPath = res.path;
        racer.pathIndex = 1;
        racer.nextTargetVertex = racer.plannedPath[1];
        if (!res.edgeIds.empty()) {
            racer.currentEdgeId = res.edgeIds[0];
        }
        // Pre-edge fuel feasibility check (Defect 6)
        const Edge* nextEdge = circuit_.graph.getEdge(racer.currentEdgeId);
        if (nextEdge) {
            // Normal fuel for the road. Nitro cannot be activated unless the car can afford it (nitroAffordable).
            const double requiredFuel = circuit_.graph.effectiveFuelOf(nextEdge->id);
            if (racer.fuel < requiredFuel) {
                const Vertex* curV = circuit_.graph.getVertex(racer.currentVertex);
                if (curV && curV->type == VertexType::FuelStation && curV->active) {
                    double purchase = std::min(racer.maxFuel - racer.fuel, 40.0);
                    racer.fuel += purchase;
                    racer.inPitStop = true;
                    racer.pitStopDwellTimer = 3.0;
                    addNotification(racer.name + " emergency refueled +" + std::to_string(static_cast<int>(purchase)) + " units at vertex!", "event");
                } else {
                    racer.isDNF = true;
                    racer.dnfReason = "Out of Fuel";
                    racer.edgeProgress = 0.0;
                    addNotification(racer.name + " stopped safely at Vertex #" + std::to_string(racer.currentVertex) + " (Insufficient fuel for next road)! DNF", "warning");
                    return;
                }
            }
        }
        computeLookaheadVertex(racer);
    } else {
        applyDetourOrRecovery(racer);
    }
}

void RaceEngine::computeLookaheadVertex(Racer& racer) {
    racer.lookaheadVertex = -1;
    if (racer.plannedPath.size() >= 3) {
        racer.lookaheadVertex = racer.plannedPath[2];
        return;
    }

    // Peek 1 step past nextTargetVertex so checkpoint corners & roundabout exits also curve smoothly!
    const Vertex* nextV = circuit_.graph.getVertex(racer.nextTargetVertex);
    if (!nextV) return;

    int nextGoalOrder = racer.nextCheckpointOrder;
    if (nextV->checkpointOrder == racer.nextCheckpointOrder) {
        nextGoalOrder = racer.nextCheckpointOrder + 1;
    } else if ((nextV->type == VertexType::Start || nextV->type == VertexType::Finish) && racer.nextCheckpointOrder > 10) {
        nextGoalOrder = 1;
    }

    int nextGoalVertex = -1;
    if (nextGoalOrder <= 10) {
        for (const auto& v : circuit_.graph.getAllVertices()) {
            if (v.checkpointOrder == nextGoalOrder) {
                nextGoalVertex = v.id;
                break;
            }
        }
    } else {
        for (const auto& v : circuit_.graph.getAllVertices()) {
            if (v.type == VertexType::Start) {
                nextGoalVertex = v.id;
                break;
            }
        }
    }
    if (nextGoalVertex == -1 || nextGoalVertex == racer.nextTargetVertex) return;

    PathResult peek;
    if (racer.strategy == RacerStrategy::Opponent1_MainRoute) {
        peek = BFS::findMinEdgePath(circuit_.graph, racer.nextTargetVertex, nextGoalVertex, racer.currentEdgeId, true);
    } else if (racer.strategy == RacerStrategy::Opponent2_Shortcut) {
        peek = AStar::findShortestPath(circuit_.graph, racer.nextTargetVertex, nextGoalVertex, RoutingPreset::Speed, getWeightsForPreset(RoutingPreset::Speed), norm_, racer.currentEdgeId, true);
    } else if (racer.strategy == RacerStrategy::Opponent3_MinDistance) {
        PresetWeights distOnlyWeights{1.0, 0.0, 0.0, 0.0, 0.0};
        peek = Dijkstra::findShortestPath(circuit_.graph, racer.nextTargetVertex, nextGoalVertex, RoutingPreset::Balanced, distOnlyWeights, norm_, racer.currentEdgeId, true);
    } else {
        peek = Dijkstra::findShortestPath(circuit_.graph, racer.nextTargetVertex, nextGoalVertex, playerPreset_, getWeightsForPreset(playerPreset_), norm_, racer.currentEdgeId, true);
    }

    if (peek.found && peek.path.size() >= 2) {
        racer.lookaheadVertex = peek.path[1];
    }
}

void RaceEngine::applyDetourOrRecovery(Racer& racer) {
    // If no path to immediate target, try alternative open legal outgoing edge avoiding immediate bounce-back
    const auto& outgoing = circuit_.graph.getOutgoingEdges(racer.currentVertex);
    for (const auto& entry : outgoing) {
        const Edge* e = circuit_.graph.getEdge(entry.edgeId);
        if (e && e->status != EdgeStatus::Blocked && entry.edgeId != racer.lastTraversedEdgeId &&
            entry.targetVertex != racer.previousVertex &&
            circuit_.graph.isLegalTransition(entry.edgeId, racer.currentVertex, entry.targetVertex)) {
            racer.plannedPath = {racer.currentVertex, entry.targetVertex};
            racer.pathIndex = 1;
            racer.nextTargetVertex = entry.targetVertex;
            racer.currentEdgeId = entry.edgeId;
            racer.edgeProgress = 0.0;
            computeLookaheadVertex(racer);
            return;
        }
    }
    // Only dead-end spur or single-degree road permits reversing back along the entry road
    const Vertex* curV = circuit_.graph.getVertex(racer.currentVertex);
    (void)curV;
    bool isSpur = outgoing.size() <= 1; // true dead end only
    if (isSpur) {
        for (const auto& entry : outgoing) {
            const Edge* e = circuit_.graph.getEdge(entry.edgeId);
            if (e && e->status != EdgeStatus::Blocked) {
                racer.plannedPath = {racer.currentVertex, entry.targetVertex};
                racer.pathIndex = 1;
                racer.nextTargetVertex = entry.targetVertex;
                racer.currentEdgeId = entry.edgeId;
                racer.edgeProgress = 0.0;
                computeLookaheadVertex(racer);
                return;
            }
        }
    }

    // No legal route from this vertex (closed roads, and no U-turn allowed). Documented recovery rule: the car
    // waits here and re-plans every 0.5 s until a route reopens. Time keeps counting; the 180 s limit still applies.
    if (racer.fuel <= 0.0) {
        racer.isDNF = true;
        racer.dnfReason = "Out of Fuel";
        addNotification(racer.name + " DNF: " + racer.dnfReason, "warning");
        return;
    }
    if (!racer.waiting) {
        addNotification(racer.name + " is waiting at V" + std::to_string(racer.currentVertex) + " for a route to reopen", "warning");
    }
    racer.waiting = true;
    racer.waitTimer = 0.0;
    racer.plannedPath.clear();
}

void RaceEngine::handleRacerArrivalAtVertex(Racer& racer, int vertexId) {
    // Record incoming edge & vertex BEFORE switching so No-U-Turn and entry fillets stay exact
    racer.previousVertex = racer.currentVertex;
    racer.lastTraversedEdgeId = racer.currentEdgeId;
    racer.currentVertex = vertexId;
    racer.edgeProgress = 0.0;
    if (const Edge* justUsed = circuit_.graph.getEdge(racer.lastTraversedEdgeId)) {
        if (justUsed->isShortcut) racer.shortcutsUsedThisLap.push_back(justUsed->id);
    }
    const Vertex* v = circuit_.graph.getVertex(vertexId);
    if (!v) return;

    // Checkpoint progression
    if (v->checkpointOrder == racer.nextCheckpointOrder) {
        recordCheckpointCleared(racer.currentLap, v->checkpointOrder, racer.id);
        racer.nextCheckpointOrder++;
        racer.totalCheckpointsPassed++;
        if (racer.isHuman) {
            addNotification("Player cleared Checkpoint " + std::to_string(v->checkpointOrder) + "/10", "lap");
        }
    }

    // Fuel Station stop - refuels up to 40 units per stop with fixed 3.0s dwell delay (Section 4.3 & Defect 12)
    if (v->type == VertexType::FuelStation && v->active) {
        if (racer.fuel < (racer.maxFuel * refuelThreshold(racer))) {
            double purchase = std::min(racer.maxFuel - racer.fuel, 40.0);
            if (purchase > 0.0) {
                racer.fuel += purchase;
                racer.inPitStop = true;
                racer.pitStopDwellTimer = 3.0; // 3.0s fixed dwell delay per Section 4.3 & game_rules.json
                addNotification(racer.name + " PIT STOP: Refueled +" + std::to_string(static_cast<int>(purchase)) + " units (3.0s dwell)!", "event");
            }
        }
    }

    // Nitro Pickup
    if (v->type == VertexType::NitroPickup && v->active) {
        if (racer.nitroCharges < racer.maxNitro) {
            racer.nitroCharges++;
            addNotification(racer.name + " picked up NITRO booster! (" + std::to_string(racer.nitroCharges) + "/" + std::to_string(racer.maxNitro) + ")", "event");
        }
        // Pickups are consumed even when the racer is already at capacity.
        circuit_.graph.setVertexActive(vertexId, false);
        std::vector<int> consumedEffects;
        for (const auto& effect : circuit_.graph.getActiveEffects()) {
            if (!effect.isEdgeTarget && effect.type == EventType::NitroBoosterToggle &&
                effect.targetId == vertexId) {
                consumedEffects.push_back(effect.eventId);
            }
        }
        for (int eventId : consumedEffects) {
            circuit_.graph.removeTemporaryEffect(eventId);
        }
    }

    // Lap / Finish line check
    if (v->type == VertexType::Start || v->type == VertexType::Finish) {
        if (racer.nextCheckpointOrder > 10) {
            // Lap complete!
            double lapTime = racer.currentLapTime;
            if (lapTime < racer.bestLapTime) {
                racer.bestLapTime = lapTime;
            }
            racer.currentLapTime = 0.0;
            racer.currentLap++;
            racer.nextCheckpointOrder = 1;

            racer.shortcutsUsedThisLap.clear(); // loop protection is per lap
            if (racer.currentLap > totalLaps_) {
                // Finished race!
                racer.finished = true;
                int pos = static_cast<int>(results_.size()) + 1;
                static const int pointsTable[] = {25, 18, 15, 12, 10, 8, 6, 4, 2, 1};
                int pts = (pos <= 10) ? pointsTable[pos - 1] : 0;

                RaceResult res;
                res.raceId = 1;
                res.racerId = racer.id;
                res.racerName = racer.name;
                res.finishPosition = pos;
                res.finishTime = currentTime_;
                res.fastestLap = racer.bestLapTime;
                res.pointsAwarded = pts;
                res.lapsCompleted = totalLaps_;
                res.checkpointsCompleted = racer.totalCheckpointsPassed;
                results_.push_back(res);

                // Tie-break any same-frame finishes strictly by lower racer ID (Defect 5)
                std::sort(results_.begin(), results_.end(), [](const RaceResult& a, const RaceResult& b) {
                    if (a.finishTime != b.finishTime) return a.finishTime < b.finishTime;
                    return a.racerId < b.racerId;
                });
                for (size_t i = 0; i < results_.size(); ++i) {
                    results_[i].finishPosition = static_cast<int>(i + 1);
                    results_[i].pointsAwarded = (i < 10) ? pointsTable[i] : 0;
                }

                std::stringstream ss;
                ss << racer.name << " FINISHED in P" << pos << "! Time: " << std::fixed << std::setprecision(2) << currentTime_ << "s (+" << pts << " pts)";
                addNotification(ss.str(), "finish");

                // Check if all racers finished
                bool allDone = true;
                for (const auto& r : racers_) {
                    if (!r.finished && !r.isDNF) allDone = false;
                }
                if (allDone) {
                    raceOver_ = true;
                }
                return;
            } else {
                addNotification(racer.name + " completed Lap " + std::to_string(racer.currentLap - 1) + " (" + std::to_string(lapTime) + "s)", "lap");
            }
        }
    }

    // Route towards next goal
    routeRacerToNextGoal(racer);
}

void RaceEngine::computeGuidePointAndAngle(const Racer& racer, double& outX, double& outY, double& outAngle) const {
    const double PI = 3.14159265358979323846;

    auto getLaneOffset = [](int racerId) -> double {
        switch (racerId) {
            case 1: return  7.5;  // Player (Red): Right lane
            case 2: return -7.5;  // Opponent 1 (Blue): Left lane
            case 3: return  2.5;  // Opponent 2 (Yellow): Center-right lane
            default: return -2.5; // Opponent 3 (Green): Center-left lane
        }
    };

    auto getRoundaboutGroup = [this](int edgeId, double& cx, double& cy) -> int {
        const Edge* re = circuit_.graph.getEdge(edgeId);
        if (!re || re->roundaboutId <= 0) return 0;
        return circuit_.graph.roundaboutCentre(re->roundaboutId, cx, cy) ? re->roundaboutId : 0;
    };

    auto findEdgeIdBetween = [this](int u, int v) -> int {
        if (u < 0 || v < 0) return -1;
        for (const auto& entry : circuit_.graph.getOutgoingEdges(u)) {
            if (entry.targetVertex == v) return entry.edgeId;
        }
        return -1;
    };

    auto evalEdgePointAndTangent = [&](int fromId, int toId, int edgeId, double t, double laneOff,
                                       double& px, double& py, double& tx, double& ty) -> bool {
        const Vertex* v1 = circuit_.graph.getVertex(fromId);
        const Vertex* v2 = circuit_.graph.getVertex(toId);
        if (!v1 || !v2) return false;
        t = std::max(0.0, std::min(1.0, t));

        double rcx = 0.0, rcy = 0.0;
        if (getRoundaboutGroup(edgeId, rcx, rcy) != 0) {
            double r1 = std::hypot(v1->x - rcx, v1->y - rcy);
            double r2 = std::hypot(v2->x - rcx, v2->y - rcy);
            double radius = (r1 > 1.0 && r2 > 1.0) ? ((1.0 - t) * r1 + t * r2) : 36.0;

            double theta1 = std::atan2(v1->y - rcy, v1->x - rcx);
            double theta2 = std::atan2(v2->y - rcy, v2->x - rcx);
            double deltaTheta = theta2 - theta1;
            while (deltaTheta > PI) deltaTheta -= 2.0 * PI;
            while (deltaTheta < -PI) deltaTheta += 2.0 * PI;

            double theta = theta1 + t * deltaTheta;
            double vx = -std::sin(theta) * deltaTheta;
            double vy =  std::cos(theta) * deltaTheta;
            double vLen = std::hypot(vx, vy);
            if (vLen > 1e-6) {
                tx = vx / vLen;
                ty = vy / vLen;
            } else {
                tx = -std::sin(theta);
                ty =  std::cos(theta);
            }
            double nx = -ty;
            double ny =  tx;
            double rLane = laneOff * 0.65;
            px = rcx + radius * std::cos(theta) + nx * rLane;
            py = rcy + radius * std::sin(theta) + ny * rLane;
            return true;
        }

        double dx = v2->x - v1->x;
        double dy = v2->y - v1->y;
        double len = std::hypot(dx, dy);
        if (len > 1e-6) {
            tx = dx / len;
            ty = dy / len;
        } else {
            tx = 1.0;
            ty = 0.0;
        }
        double nx = -ty;
        double ny =  tx;
        px = (1.0 - t) * v1->x + t * v2->x + nx * laneOff;
        py = (1.0 - t) * v1->y + t * v2->y + ny * laneOff;
        return true;
    };

    auto getVisualEdgeLen = [&](int fromId, int toId, int edgeId) -> double {
        const Vertex* v1 = circuit_.graph.getVertex(fromId);
        const Vertex* v2 = circuit_.graph.getVertex(toId);
        if (!v1 || !v2) return 1.0;
        double rcx = 0.0, rcy = 0.0;
        if (getRoundaboutGroup(edgeId, rcx, rcy) != 0) {
            double r = 0.5 * (std::hypot(v1->x - rcx, v1->y - rcy) + std::hypot(v2->x - rcx, v2->y - rcy));
            double th1 = std::atan2(v1->y - rcy, v1->x - rcx);
            double th2 = std::atan2(v2->y - rcy, v2->x - rcx);
            double dth = th2 - th1;
            while (dth > PI) dth -= 2.0 * PI;
            while (dth < -PI) dth += 2.0 * PI;
            return std::max(1.0, r * std::abs(dth));
        }
        return std::max(1.0, std::hypot(v2->x - v1->x, v2->y - v1->y));
    };

    const Vertex* vA = circuit_.graph.getVertex(racer.currentVertex);
    const Vertex* vB = circuit_.graph.getVertex(racer.nextTargetVertex);
    if (!vA || !vB) {
        if (vA) { outX = vA->x; outY = vA->y; }
        return;
    }

    double laneOff = getLaneOffset(racer.id);
    int currEdgeId = racer.currentEdgeId;
    double currLen = getVisualEdgeLen(racer.currentVertex, racer.nextTargetVertex, currEdgeId);
    double s = std::max(0.0, std::min(1.0, racer.edgeProgress)) * currLen;

    double dummyCx = 0.0, dummyCy = 0.0;
    int currRaGroup = getRoundaboutGroup(currEdgeId, dummyCx, dummyCy);

    // 1. Check Entry Corner Fillet (smooth C1 curve out of previous edge across currentVertex)
    if (racer.previousVertex >= 0 && racer.lastTraversedEdgeId >= 0) {
        int prevEdgeId = racer.lastTraversedEdgeId;
        int prevRaGroup = getRoundaboutGroup(prevEdgeId, dummyCx, dummyCy);
        bool sameRoundabout = (currRaGroup != 0 && currRaGroup == prevRaGroup);

        if (!sameRoundabout) {
            double prevLen = getVisualEdgeLen(racer.previousVertex, racer.currentVertex, prevEdgeId);
            double rFillet = std::min({22.0, 0.42 * prevLen, 0.42 * currLen});
            if (rFillet > 2.0 && s < rFillet) {
                double inEndX, inEndY, inTx, inTy;
                double outStartX, outStartY, outTx, outTy;
                if (evalEdgePointAndTangent(racer.previousVertex, racer.currentVertex, prevEdgeId, 1.0, laneOff, inEndX, inEndY, inTx, inTy) &&
                    evalEdgePointAndTangent(racer.currentVertex, racer.nextTargetVertex, currEdgeId, 0.0, laneOff, outStartX, outStartY, outTx, outTy)) {
                    double dot = std::max(-1.0, std::min(1.0, inTx * outTx + inTy * outTy));
                    double turnDeg = std::acos(dot) * 180.0 / PI;
                    if (turnDeg > 12.0 && turnDeg < 170.0) {
                        double p0x, p0y, p2x, p2y, dtx, dty;
                        evalEdgePointAndTangent(racer.previousVertex, racer.currentVertex, prevEdgeId, 1.0 - rFillet / prevLen, laneOff, p0x, p0y, dtx, dty);
                        evalEdgePointAndTangent(racer.currentVertex, racer.nextTargetVertex, currEdgeId, rFillet / currLen, laneOff, p2x, p2y, dtx, dty);
                        double p1x = 0.5 * (inEndX + outStartX);
                        double p1y = 0.5 * (inEndY + outStartY);

                        double u = 0.5 + 0.5 * (s / rFillet); // [0.5, 1.0]
                        double omt = 1.0 - u;
                        outX = omt * omt * p0x + 2.0 * omt * u * p1x + u * u * p2x;
                        outY = omt * omt * p0y + 2.0 * omt * u * p1y + u * u * p2y;
                        double bx = 2.0 * omt * (p1x - p0x) + 2.0 * u * (p2x - p1x);
                        double by = 2.0 * omt * (p1y - p0y) + 2.0 * u * (p2y - p1y);
                        if (std::hypot(bx, by) > 1e-6) {
                            outAngle = std::atan2(by, bx) * 180.0 / PI + 90.0;
                            return;
                        }
                    }
                }
            }
        }
    }

    // 2. Check Exit Corner Fillet (smooth C1 curve approaching nextTargetVertex toward lookaheadVertex)
    if (racer.lookaheadVertex >= 0) {
        int nextEdgeId = findEdgeIdBetween(racer.nextTargetVertex, racer.lookaheadVertex);
        if (nextEdgeId >= 0) {
            int nextRaGroup = getRoundaboutGroup(nextEdgeId, dummyCx, dummyCy);
            bool sameRoundabout = (currRaGroup != 0 && currRaGroup == nextRaGroup);

            if (!sameRoundabout) {
                double nextLen = getVisualEdgeLen(racer.nextTargetVertex, racer.lookaheadVertex, nextEdgeId);
                double rFillet = std::min({22.0, 0.42 * currLen, 0.42 * nextLen});
                if (rFillet > 2.0 && (currLen - s) < rFillet) {
                    double inEndX, inEndY, inTx, inTy;
                    double outStartX, outStartY, outTx, outTy;
                    if (evalEdgePointAndTangent(racer.currentVertex, racer.nextTargetVertex, currEdgeId, 1.0, laneOff, inEndX, inEndY, inTx, inTy) &&
                        evalEdgePointAndTangent(racer.nextTargetVertex, racer.lookaheadVertex, nextEdgeId, 0.0, laneOff, outStartX, outStartY, outTx, outTy)) {
                        double dot = std::max(-1.0, std::min(1.0, inTx * outTx + inTy * outTy));
                        double turnDeg = std::acos(dot) * 180.0 / PI;
                        if (turnDeg > 12.0 && turnDeg < 170.0) {
                            double p0x, p0y, p2x, p2y, dtx, dty;
                            evalEdgePointAndTangent(racer.currentVertex, racer.nextTargetVertex, currEdgeId, 1.0 - rFillet / currLen, laneOff, p0x, p0y, dtx, dty);
                            evalEdgePointAndTangent(racer.nextTargetVertex, racer.lookaheadVertex, nextEdgeId, rFillet / nextLen, laneOff, p2x, p2y, dtx, dty);
                            double p1x = 0.5 * (inEndX + outStartX);
                            double p1y = 0.5 * (inEndY + outStartY);

                            double u = 0.5 * (1.0 - (currLen - s) / rFillet); // [0.0, 0.5]
                            double omt = 1.0 - u;
                            outX = omt * omt * p0x + 2.0 * omt * u * p1x + u * u * p2x;
                            outY = omt * omt * p0y + 2.0 * omt * u * p1y + u * u * p2y;
                            double bx = 2.0 * omt * (p1x - p0x) + 2.0 * u * (p2x - p1x);
                            double by = 2.0 * omt * (p1y - p0y) + 2.0 * u * (p2y - p1y);
                            if (std::hypot(bx, by) > 1e-6) {
                                outAngle = std::atan2(by, bx) * 180.0 / PI + 90.0;
                                return;
                            }
                        }
                    }
                }
            }
        }
    }

    // 3. Pure Straight or Exact Circular Roundabout Segment
    double tx = 1.0, ty = 0.0;
    evalEdgePointAndTangent(racer.currentVertex, racer.nextTargetVertex, currEdgeId, racer.edgeProgress, laneOff, outX, outY, tx, ty);
    outAngle = std::atan2(ty, tx) * 180.0 / PI + 90.0;
}

void RaceEngine::updateRacerVisualKinematics(Racer& racer, double dt) {
    double gx = racer.displayX;
    double gy = racer.displayY;
    double gAngle = racer.displayAngle;
    computeGuidePointAndAngle(racer, gx, gy, gAngle);

    if (!racer.displayInitialized || dt <= 0.0) {
        racer.displayX = gx;
        racer.displayY = gy;
        racer.displayAngle = gAngle;
        racer.displayInitialized = true;
        return;
    }

    // High-stiffness smooth positional tracking (silky motion, stays tightly on painted road)
    double posAlpha = 1.0 - std::exp(-22.0 * dt);
    racer.displayX += (gx - racer.displayX) * posAlpha;
    racer.displayY += (gy - racer.displayY) * posAlpha;

    // Shortest-arc realistic steering angular smoothing (guarantees zero 360-degree spins or snaps)
    double diff = gAngle - racer.displayAngle;
    while (diff > 180.0) diff -= 360.0;
    while (diff < -180.0) diff += 360.0;

    double angAlpha = 1.0 - std::exp(-14.0 * dt);
    double step = diff * angAlpha;
    double maxTurnStep = 320.0 * dt;
    if (step > maxTurnStep) step = maxTurnStep;
    if (step < -maxTurnStep) step = -maxTurnStep;
    racer.displayAngle += step;

    while (racer.displayAngle >= 360.0) racer.displayAngle -= 360.0;
    while (racer.displayAngle < 0.0) racer.displayAngle += 360.0;
}

void RaceEngine::updateRacer(Racer& racer, double dt) {
    if (racer.finished || racer.isDNF) return;

    racer.totalRaceTime += dt;
    racer.currentLapTime += dt;

    // Stranded car: re-plan every 0.5 s; it stays put (no movement) until a legal route exists.
    if (racer.waiting) {
        racer.waitTimer += dt;
        if (racer.waitTimer >= 0.5) {
            racer.waitTimer = 0.0;
            racer.waiting = false;
            routeRacerToNextGoal(racer); // sets waiting again if still no route
            if (racer.isDNF) return;
            if (!racer.waiting) addNotification(racer.name + " resumed: route reopened", "event");
        }
        if (racer.waiting) {
            updateRacerVisualKinematics(racer, dt);
            return;
        }
    }

    // Fixed 3.0s Pit Stop dwell delay handling (Section 4.3)
    if (racer.inPitStop) {
        racer.pitStopDwellTimer -= dt;
        racer.currentDisplaySpeed = 0.0;
        if (racer.pitStopDwellTimer <= 0.0) {
            racer.inPitStop = false;
            racer.pitStopDwellTimer = 0.0;
            addNotification(racer.name + " completed pit stop, returning to race!", "event");
        }
        updateRacerVisualKinematics(racer, dt);
        return; // Car remains stationary at fuel station during pit stop dwell
    }

    // AI Nitro activation heuristic (Shortcut Fox uses nitro aggressively on straights; others conserve)
    if (!racer.isHuman && !racer.nitroActive && racer.nitroCharges >= 1 && nitroAffordable(racer)) {
        const Edge* currE = circuit_.graph.getEdge(racer.currentEdgeId);
        if (currE && currE->distance > 130.0) {
            if (racer.strategy == RacerStrategy::Opponent2_Shortcut ||
                (racer.nitroCharges >= 2 && racer.currentLap == totalLaps_)) {
                racer.nitroCharges--;
                racer.nitroActive = true;
                racer.nitroTimer = 4.0; // same 4.0s nitro rule for every racer (Section 4.3)
            }
        }
    }

    // Nitro duration handling
    if (racer.nitroActive) {
        racer.nitroTimer -= dt;
        if (racer.nitroTimer <= 0.0) {
            racer.nitroActive = false;
            racer.nitroTimer = 0.0;
        }
    }

    // Edge traversal
    const Edge* e = circuit_.graph.getEdge(racer.currentEdgeId);
    // A car part-way along a road cannot re-plan from the road's origin (that would reverse it mid-road).
    // It keeps driving to the far vertex; a closure only affects the route chosen from that vertex on.
    const bool midRoad = racer.edgeProgress > 0.001;
    if (!e || (!midRoad && e->status == EdgeStatus::Blocked)) {
        routeRacerToNextGoal(racer);
        e = circuit_.graph.getEdge(racer.currentEdgeId);
        if (!e || e->status == EdgeStatus::Blocked) {
            applyDetourOrRecovery(racer);
            return;
        }
    }

    double desiredSpeed = racer.speed * (racer.nitroActive ? 1.5 : 1.0);
    double minCap = 999999.0;

    // Check active speed cap from effects (Defect 8: unified strictest speed cap std::min)
    for (const auto& eff : circuit_.graph.getActiveEffects()) {
        if (eff.isEdgeTarget && eff.targetId == e->id) {
            minCap = std::min(minCap, racer.speed * eff.speedCap);
        }
    }

    // Realistic cornering & roundabout speed modulation
    bool onRoundabout = e->roundaboutId > 0;
    if (onRoundabout) {
        minCap = std::min(minCap, racer.speed * 0.78);
    } else if (racer.edgeProgress > 0.72 && racer.lookaheadVertex >= 0) {
        const Vertex* vA = circuit_.graph.getVertex(racer.currentVertex);
        const Vertex* vB = circuit_.graph.getVertex(racer.nextTargetVertex);
        const Vertex* vC = circuit_.graph.getVertex(racer.lookaheadVertex);
        if (vA && vB && vC) {
            double d1x = vB->x - vA->x, d1y = vB->y - vA->y;
            double d2x = vC->x - vB->x, d2y = vC->y - vB->y;
            double l1 = std::hypot(d1x, d1y), l2 = std::hypot(d2x, d2y);
            if (l1 > 1.0 && l2 > 1.0) {
                double cosA = (d1x * d2x + d1y * d2y) / (l1 * l2);
                if (cosA < 0.75) { // Approaching > 40 deg corner
                    minCap = std::min(minCap, racer.speed * 0.84);
                }
            }
        }
    }

    double targetSpeed = std::min(desiredSpeed, minCap);

    // Anti-overlap car spacing: if another car is immediately in front on the same edge, maintain drafting distance
    for (const auto& other : racers_) {
        if (other.id != racer.id && !other.finished && !other.isDNF && other.currentEdgeId == racer.currentEdgeId) {
            double progDiff = other.edgeProgress - racer.edgeProgress;
            if (progDiff > 0.0 && progDiff < (20.0 / std::max(1.0, e->distance))) {
                double safeFollowSpeed = other.currentDisplaySpeed * 0.96;
                if (targetSpeed > safeFollowSpeed) {
                    targetSpeed = safeFollowSpeed;
                }
            }
        }
    }

    if (racer.currentDisplaySpeed <= 0.0) {
        racer.currentDisplaySpeed = targetSpeed;
    } else {
        racer.currentDisplaySpeed += (targetSpeed - racer.currentDisplaySpeed) * (1.0 - std::exp(-6.0 * dt));
    }

    // Progress along edge
    double edgeLen = std::max(1.0, e->distance);
    double distTravelled = racer.currentDisplaySpeed * dt;
    racer.edgeProgress += distTravelled / edgeLen;

    // Fuel consumption: fuelCost * (1.0 + 0.1*(effDiff-1)) * portion * (nitro ? 2.0 : 1.0) (Defect 9)
    int effDiff = circuit_.graph.getEffectiveDifficulty(e->id);
    double fuelRate = e->fuelCost * (1.0 + 0.1 * (effDiff - 1));
    double fuelUsed = fuelRate * (distTravelled / edgeLen) * (racer.nitroActive ? 2.0 : 1.0);
    racer.fuel -= fuelUsed;

    if (racer.fuel <= 0.0) {
        racer.fuel = 0.0;
        racer.isDNF = true;
        racer.dnfReason = "Out of Fuel";
        addNotification(racer.name + " ran OUT OF FUEL! DNF", "warning");
        return;
    }

    // Check arrival at target vertex (carry tiny overshoot cleanly onto next segment for zero stutter)
    if (racer.edgeProgress >= 1.0) {
        double overshootDist = (racer.edgeProgress - 1.0) * edgeLen;
        handleRacerArrivalAtVertex(racer, racer.nextTargetVertex);
        if (!racer.finished && !racer.isDNF && overshootDist > 0.0) {
            const Edge* nextE = circuit_.graph.getEdge(racer.currentEdgeId);
            if (nextE && nextE->distance > 1.0) {
                racer.edgeProgress = std::min(0.35, overshootDist / nextE->distance);
            }
        }
    }

    // Update silky-smooth world coordinates & steering heading
    updateRacerVisualKinematics(racer, dt);
}

void RaceEngine::update(double dt) {
    if (raceOver_) return;

    currentTime_ += dt;

    // 1. Process due events
    processDueEvents();

    // 2. Update each racer
    for (auto& racer : racers_) {
        updateRacer(racer, dt);
    }

    // 2b. Race ends as soon as every racer has either finished or is DNF
    if (!raceOver_) {
        bool allSettled = true;
        for (const auto& r : racers_) {
            if (!r.finished && !r.isDNF) { allSettled = false; break; }
        }
        if (allSettled) raceOver_ = true;
    }

    // 3. Time limit check (180s) & Rule 8 Classification (Defect 5)
    if (currentTime_ >= 180.0) {
        raceOver_ = true;
        addNotification("Race Time Limit Reached (180s) - Rule 8 Classification!", "warning");
        std::vector<Racer*> unfin;
        for (auto& r : racers_) {
            if (!r.finished && !r.isDNF) {
                unfin.push_back(&r);
            }
        }
        // Rule 8: Classify un-finished racers by currentLap desc, totalCheckpointsPassed desc, edgeProgress desc, id asc
        std::sort(unfin.begin(), unfin.end(), [](const Racer* a, const Racer* b) {
            if (a->currentLap != b->currentLap) return a->currentLap > b->currentLap;
            if (a->totalCheckpointsPassed != b->totalCheckpointsPassed) return a->totalCheckpointsPassed > b->totalCheckpointsPassed;
            if (a->lastProgressTime != b->lastProgressTime) return a->lastProgressTime < b->lastProgressTime; // elapsed time
            return a->id < b->id; // Tie-break by lower racer ID
        });
        static const int pointsTable[] = {25, 18, 15, 12, 10, 8, 6, 4, 2, 1};
        for (auto* r : unfin) {
            r->finished = true;
            int pos = static_cast<int>(results_.size()) + 1;
            int pts = (pos <= 10) ? pointsTable[pos - 1] : 0;
            RaceResult res;
            res.raceId = 1;
            res.racerId = r->id;
            res.racerName = r->name;
            res.finishPosition = pos;
            res.finishTime = 180.0;
            res.fastestLap = r->bestLapTime;
            res.pointsAwarded = pts;
            res.lapsCompleted = r->currentLap - 1;
            res.checkpointsCompleted = r->totalCheckpointsPassed;
            results_.push_back(res);
        }
    }

    if (raceOver_) {
        recordDnfResults();
        if (!logDumped_) {
            logDumped_ = true;
            if (printDecisionLog_) dumpDecisionLog();
        }
    }
}

// ---------------------------------------------------------------------------
// Decision audit log
// ---------------------------------------------------------------------------
std::string RaceEngine::timeTag() const {
    std::ostringstream o;
    o << "[t=" << std::fixed << std::setprecision(2) << currentTime_ << "s] ";
    return o.str();
}

void RaceEngine::logRaw(const std::string& msg) {
    decisionLog_.push_back(msg);
}

const char* RaceEngine::algoNameFor(const Racer& r) {
    switch (r.strategy) {
        case RacerStrategy::Opponent1_MainRoute: return "BFS";
        case RacerStrategy::Opponent2_Shortcut: return "A*";
        case RacerStrategy::Opponent3_MinDistance: return "Dijkstra+RefuelDP";
        default: return "Dijkstra(preset)";
    }
}

void RaceEngine::logStationChoice(const Racer& r, int stationId, const PathResult& pStation) {
    logRaw("    station candidate V" + std::to_string(stationId) + ": distance " + f2(pStation.distance) +
           " m, fuel needed " + f2(pStation.estimatedFuel) + " (racer has " + f2(r.fuel) + ") -> chosen as refuel stop");
}

void RaceEngine::logRouteResult(const Racer& r, const PathResult& res) {
    searchTraceEnabled() = false;
    const bool isBfs = (r.strategy == RacerStrategy::Opponent1_MainRoute);
    // Opponent 1 normally follows its stored fixed route (no search). For the audit log only, re-run the same
    // BFS on the same endpoints with tracing on, so its queue is shown. The route taken is not affected.
    std::vector<SearchStep> auditTrace;
    if (res.trace.empty() && isBfs && res.found && !res.path.empty()) {
        searchTraceEnabled() = true;
        const bool atDeadEnd = circuit_.graph.getOutgoingEdges(r.currentVertex).size() <= 1;
        PathResult audit = BFS::findMinEdgePath(circuit_.graph, r.currentVertex, res.path.back(),
                                                atDeadEnd ? -1 : r.lastTraversedEdgeId, true);
        searchTraceEnabled() = false;
        auditTrace = audit.trace;
    }
    const std::vector<SearchStep>& steps = res.trace.empty() ? auditTrace : res.trace;
    if (res.trace.empty()) {
        logRaw(std::string("    ") + (res.found ? "stored fixed route (BFS queue re-run for audit only)" : "no route found"));
    }
    for (size_t i = 0; i < steps.size(); ++i) {
        const SearchStep& st = steps[i];
        std::ostringstream o;
        o << "    step " << (i + 1) << ": PICK V" << st.vertexId << " (" << (isBfs ? "hops " : "cost ")
          << f4(st.pickedDist) << ") | queue after pick [" << st.frontier.size() << "]: ";
        if (st.frontier.empty()) o << "empty";
        for (const auto& fe : st.frontier) {
            o << "V" << fe.vertexId << "=" << f4(fe.dist);
            if (std::abs(fe.key - fe.dist) > 1e-12) o << " (f=" << f4(fe.key) << ")";
            o << "  ";
        }
        logRaw(o.str());
    }
    if (res.found) {
        std::ostringstream o;
        o << "    => CHOSEN PATH ";
        for (size_t i = 0; i < res.path.size(); ++i) o << "V" << res.path[i] << (i + 1 < res.path.size() ? " -> " : "");
        if (isBfs) o << " | hops " << res.edgeIds.size();
        else o << " | cost " << f4(res.scalarCost) << " | distance " << f2(res.distance) << " m | edges " << res.edgeIds.size();
        logRaw(o.str());
    } else {
        logRaw("    => NO PATH");
    }
}

void RaceEngine::dumpDecisionLog() const {
    std::cout << "\n==================== ROUTING DECISION LOG: " << circuit_.name << " ====================\n";
    for (const auto& line : decisionLog_) std::cout << line << "\n";
    std::cout << "==================== END OF DECISION LOG (" << decisionLog_.size() << " lines) ====================\n" << std::flush;
}

// DNF racers are ranked after every classified racer (laps, checkpoints desc, then racer ID) and
// score 0 points. Policy: time-limit-classified racers DO score points; DNF racers do not.
void RaceEngine::recordDnfResults() {
    if (dnfRecorded_) return;
    dnfRecorded_ = true;
    std::vector<const Racer*> dnf;
    for (const auto& r : racers_) {
        bool listed = false;
        for (const auto& res : results_) if (res.racerId == r.id) { listed = true; break; }
        if (!listed) dnf.push_back(&r);
    }
    std::sort(dnf.begin(), dnf.end(), [](const Racer* a, const Racer* b) {
        if (a->currentLap != b->currentLap) return a->currentLap > b->currentLap;
        if (a->totalCheckpointsPassed != b->totalCheckpointsPassed) return a->totalCheckpointsPassed > b->totalCheckpointsPassed;
        if (a->lastProgressTime != b->lastProgressTime) return a->lastProgressTime < b->lastProgressTime;
        return a->id < b->id;
    });
    for (const Racer* r : dnf) {
        RaceResult res;
        res.raceId = 1;
        res.racerId = r->id;
        res.racerName = r->name;
        res.finishPosition = static_cast<int>(results_.size()) + 1;
        res.finishTime = r->totalRaceTime;
        res.fastestLap = r->bestLapTime;
        res.pointsAwarded = 0;
        res.isDNF = true;
        res.lapsCompleted = std::max(0, r->currentLap - 1);
        res.checkpointsCompleted = r->totalCheckpointsPassed;
        results_.push_back(res);
    }
}

} // namespace src

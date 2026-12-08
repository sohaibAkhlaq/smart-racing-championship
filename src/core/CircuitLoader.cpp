#include "core/CircuitLoader.hpp"
#include <fstream>
#include <sstream>
#include <iostream>
#include <cctype>
#include <map>
#include <cmath>
#include <stdexcept>
#include <unordered_set>
#include "algorithms/graph/BacktrackingGenerator.hpp"
#include "algorithms/graph/Dijkstra.hpp"
#include "algorithms/graph/BFS.hpp"

namespace src {

// Simple lightweight JSON token parser
struct SimpleJsonValue {
    enum Type { Null, Bool, Number, String, Array, Object } type{Null};
    bool boolVal{false};
    double numVal{0.0};
    std::string strVal;
    std::vector<SimpleJsonValue> arrVal;
    std::map<std::string, SimpleJsonValue> objVal;

    const SimpleJsonValue& operator[](const std::string& key) const {
        static const SimpleJsonValue nullVal;
        auto it = objVal.find(key);
        if (it != objVal.end()) return it->second;
        return nullVal;
    }

    const SimpleJsonValue& operator[](size_t idx) const {
        static const SimpleJsonValue nullVal;
        if (idx < arrVal.size()) return arrVal[idx];
        return nullVal;
    }

    bool asBool(bool def = false) const { return (type == Bool) ? boolVal : def; }
    int asInt(int def = 0) const { return (type == Number) ? static_cast<int>(numVal) : def; }
    double asDouble(double def = 0.0) const { return (type == Number) ? numVal : def; }
    std::string asString(const std::string& def = "") const { return (type == String) ? strVal : def; }
};

class SimpleJsonParser {
public:
    static SimpleJsonValue parse(const std::string& text) {
        size_t pos = 0;
        // Skip a UTF-8 byte-order mark (EF BB BF) if an editor added one; otherwise the whole document
        // would silently parse as empty and every setting would fall back to defaults.
        if (text.size() >= 3 && static_cast<unsigned char>(text[0]) == 0xEF &&
            static_cast<unsigned char>(text[1]) == 0xBB && static_cast<unsigned char>(text[2]) == 0xBF) {
            pos = 3;
        }
        skipWhitespace(text, pos);
        return parseValue(text, pos);
    }

private:
    static void skipWhitespace(const std::string& s, size_t& pos) {
        while (pos < s.size() && (std::isspace(static_cast<unsigned char>(s[pos])) || s[pos] == '\r' || s[pos] == '\n')) {
            pos++;
        }
    }

    static SimpleJsonValue parseValue(const std::string& s, size_t& pos) {
        skipWhitespace(s, pos);
        SimpleJsonValue val;
        if (pos >= s.size()) return val;

        char c = s[pos];
        if (c == '{') {
            return parseObject(s, pos);
        } else if (c == '[') {
            return parseArray(s, pos);
        } else if (c == '"') {
            return parseString(s, pos);
        } else if (c == 't' || c == 'f') {
            return parseBool(s, pos);
        } else if (std::isdigit(static_cast<unsigned char>(c)) || c == '-') {
            return parseNumber(s, pos);
        }
        return val;
    }

    static SimpleJsonValue parseObject(const std::string& s, size_t& pos) {
        SimpleJsonValue val;
        val.type = SimpleJsonValue::Object;
        pos++; // skip '{'
        skipWhitespace(s, pos);

        while (pos < s.size() && s[pos] != '}') {
            skipWhitespace(s, pos);
            if (s[pos] != '"') break;
            std::string key = parseString(s, pos).strVal;
            skipWhitespace(s, pos);
            if (pos < s.size() && s[pos] == ':') pos++;
            skipWhitespace(s, pos);
            val.objVal[key] = parseValue(s, pos);
            skipWhitespace(s, pos);
            if (pos < s.size() && s[pos] == ',') pos++;
            skipWhitespace(s, pos);
        }
        if (pos < s.size() && s[pos] == '}') pos++;
        return val;
    }

    static SimpleJsonValue parseArray(const std::string& s, size_t& pos) {
        SimpleJsonValue val;
        val.type = SimpleJsonValue::Array;
        pos++; // skip '['
        skipWhitespace(s, pos);

        while (pos < s.size() && s[pos] != ']') {
            val.arrVal.push_back(parseValue(s, pos));
            skipWhitespace(s, pos);
            if (pos < s.size() && s[pos] == ',') pos++;
            skipWhitespace(s, pos);
        }
        if (pos < s.size() && s[pos] == ']') pos++;
        return val;
    }

    static SimpleJsonValue parseString(const std::string& s, size_t& pos) {
        SimpleJsonValue val;
        val.type = SimpleJsonValue::String;
        pos++; // skip opening '"'
        std::string res;
        while (pos < s.size() && s[pos] != '"') {
            if (s[pos] == '\\' && pos + 1 < s.size()) {
                pos++;
                if (s[pos] == 'n') res += '\n';
                else if (s[pos] == 't') res += '\t';
                else res += s[pos];
            } else {
                res += s[pos];
            }
            pos++;
        }
        if (pos < s.size() && s[pos] == '"') pos++;
        val.strVal = res;
        return val;
    }

    static SimpleJsonValue parseNumber(const std::string& s, size_t& pos) {
        SimpleJsonValue val;
        val.type = SimpleJsonValue::Number;
        size_t start = pos;
        while (pos < s.size() && (std::isdigit(static_cast<unsigned char>(s[pos])) || s[pos] == '.' || s[pos] == '-' || s[pos] == '+' || s[pos] == 'e' || s[pos] == 'E')) {
            pos++;
        }
        try {
            val.numVal = std::stod(s.substr(start, pos - start));
        } catch (...) {
            val.numVal = 0.0;
        }
        return val;
    }

    static SimpleJsonValue parseBool(const std::string& s, size_t& pos) {
        SimpleJsonValue val;
        val.type = SimpleJsonValue::Bool;
        if (s.compare(pos, 4, "true") == 0) {
            val.boolVal = true;
            pos += 4;
        } else if (s.compare(pos, 5, "false") == 0) {
            val.boolVal = false;
            pos += 5;
        }
        return val;
    }
};

static VertexType stringToVertexType(const std::string& s) {
    if (s == "Start") return VertexType::Start;
    if (s == "Finish") return VertexType::Finish;
    if (s == "Checkpoint") return VertexType::Checkpoint;
    if (s == "FuelStation") return VertexType::FuelStation;
    if (s == "NitroPickup") return VertexType::NitroPickup;
    if (s == "DeadEnd") return VertexType::DeadEnd;
    return VertexType::Intersection;
}

static EdgeStatus stringToEdgeStatus(const std::string& s) {
    if (s == "Blocked") return EdgeStatus::Blocked;
    if (s == "Restricted") return EdgeStatus::Restricted;
    return EdgeStatus::Open;
}

static EventType stringToEventType(const std::string& s) {
    if (s == "ShortcutToggle") return EventType::ShortcutToggle;
    if (s == "OilSpill") return EventType::OilSpill;
    if (s == "SpeedRestriction") return EventType::SpeedRestriction;
    if (s == "FuelStationToggle") return EventType::FuelStationToggle;
    if (s == "NitroBoosterToggle") return EventType::NitroBoosterToggle;
    if (s == "CancelEvent") return EventType::CancelEvent;
    return EventType::RoadBlockage;
}

bool CircuitLoader::loadCircuit(const std::string& circuitJsonPath,
                                const std::string& eventsJsonPath,
                                CircuitInfo& outCircuit) {
    outCircuit = CircuitInfo{};
    auto failLoad = [&outCircuit]() {
        outCircuit = CircuitInfo{};
        return false;
    };
    std::ifstream f(circuitJsonPath);
    if (!f.is_open()) {
        std::cerr << "Failed to open circuit file: " << circuitJsonPath << std::endl;
        return false;
    }

    std::stringstream buffer;
    buffer << f.rdbuf();
    SimpleJsonValue root = SimpleJsonParser::parse(buffer.str());

    outCircuit.name = root["name"].asString("Grand Prix Circuit");
    outCircuit.description = root["description"].asString("");
    outCircuit.laps = root["laps"].asInt(3);

    // Parse vertices
    const auto& verts = root["vertices"].arrVal;
    for (const auto& vVal : verts) {
        Vertex v;
        v.id = vVal["id"].asInt();
        v.name = vVal["name"].asString();
        v.x = vVal["x"].asDouble();
        v.y = vVal["y"].asDouble();
        const std::string vertexType = vVal["type"].asString();
        if (vertexType != "Start" && vertexType != "Finish" && vertexType != "Checkpoint" &&
            vertexType != "Intersection" && vertexType != "FuelStation" &&
            vertexType != "NitroPickup" && vertexType != "DeadEnd") return failLoad();
        v.type = stringToVertexType(vertexType);
        v.checkpointOrder = vVal["checkpointOrder"].asInt(-1);
        v.active = vVal["active"].asBool(true);
        v.patchSprite = vVal["patchSprite"].asString("");
        v.patchRotation = static_cast<float>(vVal["patchRotation"].asDouble(0.0));
        v.patchScale = static_cast<float>(vVal["patchScale"].asDouble(1.0));
        try {
            outCircuit.graph.addVertex(v);
        } catch (const std::invalid_argument&) {
            return failLoad();
        }
    }

    // Parse edges
    const auto& edges = root["edges"].arrVal;
    for (const auto& eVal : edges) {
        Edge e;
        e.id = eVal["id"].asInt();
        e.from = eVal["from"].asInt();
        e.to = eVal["to"].asInt();
        e.distance = eVal["distance"].asDouble();
        e.baseTime = eVal["baseTime"].asDouble();
        e.fuelCost = eVal["fuelCost"].asDouble();
        e.difficulty = eVal["difficulty"].asInt(1);
        const std::string edgeStatus = eVal["status"].asString("Open");
        if (edgeStatus != "Open" && edgeStatus != "Blocked" && edgeStatus != "Restricted") return failLoad();
        e.status = stringToEdgeStatus(edgeStatus);
        e.isShortcut = eVal["isShortcut"].asBool(false);
        e.directed = eVal["directed"].asBool(false);
        e.roundaboutId = eVal["roundaboutId"].asInt(0);
        e.oneWayFrom = eVal["oneWayFrom"].asInt(-1);
        try {
            outCircuit.graph.addEdge(e);
        } catch (const std::invalid_argument&) {
            return failLoad();
        }
    }

    // Default patchSprite remains empty as the authentic city map background renders roads directly

    // Parse events if provided
    if (!eventsJsonPath.empty()) {
        std::ifstream ef(eventsJsonPath);
        if (!ef.is_open()) return failLoad();
        {
            std::stringstream ebuffer;
            ebuffer << ef.rdbuf();
            SimpleJsonValue evRoot = SimpleJsonParser::parse(ebuffer.str());
            int seq = 0;
            std::unordered_set<int> seenEventIds;
            for (const auto& evVal : evRoot.arrVal) {
                RaceEventRecord ev;
                ev.eventId = evVal["eventId"].asInt();
                const std::string eventType = evVal["type"].asString();
                if (eventType != "RoadBlockage" && eventType != "ShortcutToggle" &&
                    eventType != "OilSpill" && eventType != "SpeedRestriction" &&
                    eventType != "FuelStationToggle" && eventType != "NitroBoosterToggle" &&
                    eventType != "CancelEvent") return failLoad();
                ev.type = stringToEventType(eventType);
                ev.triggerTime = evVal["triggerTime"].asDouble();
                ev.priority = evVal["priority"].asInt(1);
                ev.insertionSequence = seq++;
                ev.targetId = evVal["target"].asInt();
                const std::string targetType = evVal["targetType"].asString("Edge");
                if (targetType != "Edge" && targetType != "Vertex" && targetType != "Event") return failLoad();
                ev.isEdgeTarget = (targetType == "Edge");
                ev.duration = evVal["duration"].asDouble(20.0);
                ev.cancelled = false;
                const bool targetExists = (ev.type == EventType::CancelEvent) ? true
                    : ev.isEdgeTarget
                    ? outCircuit.graph.getEdge(ev.targetId) != nullptr
                    : outCircuit.graph.getVertex(ev.targetId) != nullptr;
                int requiredPriority = 1;
                switch (ev.type) {
                    case EventType::RoadBlockage: requiredPriority = 1; break;
                    case EventType::ShortcutToggle: requiredPriority = 2; break;
                    case EventType::OilSpill: requiredPriority = 3; break;
                    case EventType::SpeedRestriction: requiredPriority = 4; break;
                    case EventType::FuelStationToggle: requiredPriority = 5; break;
                    case EventType::NitroBoosterToggle: requiredPriority = 6; break;
                    case EventType::CancelEvent: requiredPriority = 1; break;
                }
                const bool timedEffect = ev.type == EventType::OilSpill ||
                    ev.type == EventType::SpeedRestriction ||
                    ev.type == EventType::FuelStationToggle ||
                    ev.type == EventType::NitroBoosterToggle;
                bool targetTypeMatches = ev.isEdgeTarget || ev.type == EventType::CancelEvent;
                if (ev.type == EventType::FuelStationToggle || ev.type == EventType::NitroBoosterToggle) {
                    targetTypeMatches = !ev.isEdgeTarget;
                    const Vertex* target = outCircuit.graph.getVertex(ev.targetId);
                    targetTypeMatches = targetTypeMatches && target &&
                        ((ev.type == EventType::FuelStationToggle && target->type == VertexType::FuelStation) ||
                         (ev.type == EventType::NitroBoosterToggle && target->type == VertexType::NitroPickup));
                } else if (ev.type == EventType::ShortcutToggle) {
                    const Edge* target = outCircuit.graph.getEdge(ev.targetId);
                    targetTypeMatches = ev.isEdgeTarget && target && target->isShortcut;
                }
                if (!seenEventIds.insert(ev.eventId).second ||
                    !std::isfinite(ev.triggerTime) || ev.triggerTime < 0.0 ||
                    !std::isfinite(ev.duration) || ev.duration < 0.0 || (timedEffect && ev.duration <= 0.0) ||
                    ev.priority != requiredPriority || !targetExists || !targetTypeMatches) {
                    return failLoad();
                }
                outCircuit.scheduledEvents.push_back(ev);
            }
        }
    }

    // Populate stored fixed leg routes for Opponent 1 (Section 4.4 & Defect 4)
    std::vector<int> cps(10);
    for (const auto& v : outCircuit.graph.getAllVertices()) {
        if (v.checkpointOrder >= 1 && v.checkpointOrder <= 10) {
            cps[v.checkpointOrder - 1] = v.id;
        }
    }
    const Vertex* startNode = outCircuit.graph.getStartVertex();
    if (startNode) {
        PathResult pr = Dijkstra::planCheckpointRoute(outCircuit.graph, startNode->id, cps, startNode->id);
        if (pr.found) {
            outCircuit.fixedMainRoute = pr.path;
        }
        outCircuit.fixedLegRoutes.resize(11);
        std::vector<int> tour = {startNode->id};
        tour.insert(tour.end(), cps.begin(), cps.end());
        tour.push_back(startNode->id);
        for (int leg = 0; leg < 11; ++leg) {
            PathResult legPr = BFS::findMinEdgePath(outCircuit.graph, tour[leg], tour[leg + 1], -1, true);
            if (legPr.found) {
                outCircuit.fixedLegRoutes[leg] = legPr.path;
            }
        }
    }

    std::string validationError;
    if (!BacktrackingGenerator::validateCircuit(outCircuit.graph, &validationError)) {
        std::cerr << "Invalid circuit '" << outCircuit.name << "': " << validationError << std::endl;
        return failLoad();
    }
    return true;
}

bool CircuitLoader::loadGameRules(const std::string& rulesJsonPath,
                                  CostNormalization& outNorm,
                                  PresetWeights& outBalanced,
                                  PresetWeights& outSpeed,
                                  PresetWeights& outEconomy,
                                  PresetWeights& outSafety) {
    std::ifstream f(rulesJsonPath);
    if (!f.is_open()) return false;

    std::stringstream buffer;
    buffer << f.rdbuf();
    SimpleJsonValue root = SimpleJsonParser::parse(buffer.str());

    // Required sections must be present: never silently fall back to defaults for the cost model.
    if (root.type != SimpleJsonValue::Object ||
        root["costNormalization"].type != SimpleJsonValue::Object ||
        root["presets"].type != SimpleJsonValue::Object) {
        return false;
    }

    const auto& norm = root["costNormalization"];
    outNorm.refDistance = norm["refDistance"].asDouble(100.0);
    outNorm.refTime = norm["refTime"].asDouble(2.0);
    outNorm.refFuel = norm["refFuel"].asDouble(1.0);
    outNorm.refDifficulty = norm["refDifficulty"].asDouble(2.0);
    outNorm.refObstacle = norm["refObstacle"].asDouble(4.0);

    const auto& presets = root["presets"];

    auto loadPreset = [](const SimpleJsonValue& p, PresetWeights& w) {
        w.w_d = p["w_d"].asDouble(w.w_d);
        w.w_t = p["w_t"].asDouble(w.w_t);
        w.w_f = p["w_f"].asDouble(w.w_f);
        w.w_r = p["w_r"].asDouble(w.w_r);
        w.w_o = p["w_o"].asDouble(w.w_o);
    };

    loadPreset(presets["Balanced"], outBalanced);
    loadPreset(presets["Speed"], outSpeed);
    loadPreset(presets["Economy"], outEconomy);
    loadPreset(presets["Safety"], outSafety);

    const bool validNorm = std::isfinite(outNorm.refDistance) && outNorm.refDistance > 0.0 &&
        std::isfinite(outNorm.refTime) && outNorm.refTime > 0.0 &&
        std::isfinite(outNorm.refFuel) && outNorm.refFuel > 0.0 &&
        std::isfinite(outNorm.refDifficulty) && outNorm.refDifficulty > 0.0 &&
        std::isfinite(outNorm.refObstacle) && outNorm.refObstacle > 0.0;
    auto validWeights = [](const PresetWeights& w) {
        return std::isfinite(w.w_d) && w.w_d >= 0.0 &&
               std::isfinite(w.w_t) && w.w_t >= 0.0 &&
               std::isfinite(w.w_f) && w.w_f >= 0.0 &&
               std::isfinite(w.w_r) && w.w_r >= 0.0 &&
               std::isfinite(w.w_o) && w.w_o >= 0.0;
    };

    return validNorm && validWeights(outBalanced) && validWeights(outSpeed) &&
           validWeights(outEconomy) && validWeights(outSafety);
}

} // namespace src

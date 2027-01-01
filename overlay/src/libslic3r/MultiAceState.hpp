#pragma once
// Native (C++) normalization of multiACE printer state for the durable
// Snapmaker Orca based slicer. Read-only: parses the JSON already
// fetched from /multiace/api/state (+ head_ctx from
// /multiace/api/preflight/livedata, + print_task_config) into lanes.
// No network, no GUI, no printer setting touched, no plugin Python
// (Snapmaker Orca 2.4.x has none). Shapes mirror the field-proven
// Sync 0.3.15 logic: ace_heads/feeders are authoritative in Head mode
// (head_ace always carries all 4 heads, feeder heads defaulting to
// head->head); a head wired to a disconnected ACE is dead and gets
// no lane; empty lanes never get an invented color.
#include "MultiAceLanes.hpp"

#include <cctype>
#include <map>
#include <set>
#include <string>
#include <vector>

#include <nlohmann/json.hpp>

namespace multiace {

using Json = nlohmann::json;

struct ParsedState {
    Mode mode = Mode::Normal;
    std::vector<Lane> lanes;      // Prepare order
    std::set<int> dead_heads;     // Head only
    bool has_ace = false;
};

namespace detail {

inline std::optional<int> as_int(const Json& v) {
    if (v.is_number_integer() || v.is_number_unsigned())
        return static_cast<int>(v.get<long long>());
    if (v.is_number_float()) return static_cast<int>(v.get<double>());
    if (v.is_string()) {
        try { return std::stoi(v.get<std::string>()); } catch (...) {}
    }
    return std::nullopt;
}
inline std::string as_str(const Json& v) {
    return v.is_string() ? v.get<std::string>() : std::string();
}
inline bool truthy(const Json& v) {
    if (v.is_array() || v.is_object()) return !v.empty();
    if (v.is_boolean()) return v.get<bool>();
    if (v.is_number()) return v.get<double>() != 0.0;
    if (v.is_string()) {
        std::string s = v.get<std::string>();
        for (char& c : s) c = static_cast<char>(std::tolower(c));
        return s == "1" || s == "true" || s == "yes" || s == "on";
    }
    return false;
}
inline std::string lower(std::string s) {
    for (char& c : s) c = static_cast<char>(std::tolower(c));
    return s;
}
// "#RRGGBB" normalized, empty when unknown/invalid (never invented).
inline std::optional<std::string> norm_color(const Json& v) {
    std::string s = as_str(v);
    size_t b = s.find_first_not_of(" \t");
    if (b == std::string::npos) return std::nullopt;
    s = s.substr(b, s.find_last_not_of(" \t") - b + 1);
    if (!s.empty() && s[0] == '#') s = s.substr(1);
    if (s.size() == 8) s = s.substr(0, 6);
    if (s.size() != 6) return std::nullopt;
    for (char c : s)
        if (!std::isxdigit(static_cast<unsigned char>(c))) return std::nullopt;
    std::string out = "#";
    for (char c : s) out += static_cast<char>(std::toupper(c));
    return out;
}
// Rows from a JSON array or an object keyed by index (idx injected).
inline std::vector<Json> rows(const Json& v) {
    std::vector<Json> out;
    if (v.is_array()) {
        for (const auto& item : v) if (item.is_object()) out.push_back(item);
    } else if (v.is_object()) {
        for (auto it = v.begin(); it != v.end(); ++it)
            if (it.value().is_object()) {
                Json row = it.value();
                if (!row.contains("idx")) row["idx"] = it.key();
                out.push_back(row);
            }
    }
    return out;
}
// 1-based idx lists (1..4, no 0) are shifted to 0-based, as in Sync.
inline int idx_shift(const std::vector<Json>& rs) {
    bool any = false, has_zero = false, all_1_4 = true;
    for (const auto& r : rs) {
        auto i = as_int(r.value("idx", Json()));
        if (!i) continue;
        any = true;
        if (*i == 0) has_zero = true;
        if (*i < 1 || *i > 4) all_1_4 = false;
    }
    return (any && !has_zero && all_1_4) ? 1 : 0;
}
inline std::optional<std::string> first_str(const Json& a, const Json& b,
                                            const char* key) {
    std::string s = as_str(a.value(key, Json()));
    if (s.empty()) s = as_str(b.value(key, Json()));
    if (s.empty()) return std::nullopt;
    return s;
}
inline std::optional<double> weight_of(const Json& a, const Json& b) {
    for (const Json* src : {&a, &b})
        for (const char* key : {"weight_g", "weight", "remaining_g", "remaining"}) {
            const Json& v = (*src).value(key, Json());
            if (v.is_number() && v.get<double>() >= 0) return v.get<double>();
        }
    return std::nullopt;
}

} // namespace detail

inline Mode detect_mode(const Json& state) {
    using namespace detail;
    std::vector<const Json*> sources{&state};
    if (state.contains("head_ctx") && state["head_ctx"].is_object())
        sources.push_back(&state["head_ctx"]);
    for (const Json* src : sources)
        for (const char* key : {"mode", "routing_mode", "topology"}) {
            std::string t = lower(as_str(src->value(key, Json())));
            if (t.find("head") != std::string::npos ||
                t.find("dedicated") != std::string::npos ||
                t.find("per_tool") != std::string::npos)
                return Mode::Head;
            if (t.find("multi") != std::string::npos || t == "single")
                return Mode::Multi;
        }
    // Real Head installs may carry no mode string: wiring fields only
    // exist in Head mode.
    for (const Json* src : sources) {
        if (truthy(src->value("head_mode", Json()))) return Mode::Head;
        for (const char* key : {"ace_heads", "ace_on_head", "head_ace",
                                "head_feeder", "wiring"})
            if (src->contains(key) && truthy((*src)[key])) return Mode::Head;
    }
    return Mode::Multi; // refined by caller when no ACE at all
}

// Rev48 standard sans ACE: the multiACE service is absent when its
// state endpoint answers 404 (route not installed). A 502/timeout
// is a service that exists but is down: callers keep the old
// disconnected behaviour then, an ACE install is never silently
// switched to Normal.
inline bool multiace_service_absent(unsigned http_status) {
    // Rev50: field return -- rev49 still dead-ended in Normal
    // while the Device tab (which never gates on the state
    // answer) detected the 4 heads fine. A stock web server
    // answers an unknown multiACE path with a redirect to its
    // own page, a refusal, or an empty 200 (callers only ask
    // when no body came back): all absent. 502/503/0 stay
    // "service down": an ACE install is never silently
    // switched to Normal.
    switch (http_status) {
    case 200: case 204: // empty answer, no state body
    case 301: case 302: case 303: case 307: case 308:
    case 403: case 404: case 405: case 410:
        return true;
    default:
        return false;
    }
}

// Rev50: a palette whose lane ids are all EXTERNAL is a Normal
// palette (Sync Normal button): print/sync then read the 4
// original heads directly and never call the multiACE state
// endpoint. Any ACE lane id (or none) keeps the ACE path exact.
inline bool multiace_palette_is_normal(
        const std::vector<std::string>& lane_ids) {
    if (lane_ids.empty()) return false;
    for (const std::string& id : lane_ids)
        if (id.find("|EXTERNAL:") == std::string::npos)
            return false;
    return true;
}

// Rev49: a stock U1 (no ACE, no paxx12) does not 404 the state
// path: it answers 200 with an unreadable page (field photo
// 2027-01-01, Sync refused with "Réponse illisible de la U1").
// A body that is not a multiACE state object is therefore also
// "service absent" and callers fall back to the 4 original
// heads. No body at all (502/timeout, service down) never
// reaches this check and keeps the disconnected behaviour.
inline bool multiace_state_body_unusable(const std::string& body) {
    try {
        const Json state = Json::parse(body);
        return !state.is_object() || !state.contains("aces");
    } catch (const std::exception&) {
        return true;
    }
}

// Rev48: Normal state from the stock print_task_config object
// (Moonraker query), for a U1 with no ACE and no multiACE service.
// Exactly the 4 original heads T1-T4; real color/material when the
// printer reports them, nothing invented when it does not (a head
// reported empty keeps no color/material). Lanes stay ready like
// parse_state Normal: the head itself is the spool choice.
inline ParsedState parse_normal_print_task_config(
        const Json& ptc, const std::string& printer_id = "U1") {
    using namespace detail;
    ParsedState out;
    out.mode = Mode::Normal;
    out.has_ace = false;
    auto at = [&ptc](const char* key, int head) -> Json {
        const Json arr = ptc.is_object() ? ptc.value(key, Json())
                                         : Json();
        return (arr.is_array() && head < static_cast<int>(arr.size()))
            ? arr[head] : Json();
    };
    for (int head = 0; head < kHeads; ++head) {
        Lane lane;
        lane.kind = LaneKind::External;
        lane.head = head;
        lane.ready = true;
        lane.stable_id = printer_id + "|EXTERNAL:" +
                         std::to_string(head);
        const Json exist = at("filament_exist", head);
        if (!(exist.is_boolean() && !exist.get<bool>())) {
            lane.color = norm_color(at("filament_color_rgba", head));
            const std::string material =
                as_str(at("filament_type", head));
            if (!material.empty()) lane.material = material;
            const std::string brand =
                as_str(at("filament_vendor", head));
            if (!brand.empty()) lane.brand = brand;
            const std::string subtype =
                as_str(at("filament_sub_type", head));
            if (!subtype.empty()) lane.subtype = subtype;
        }
        out.lanes.push_back(lane);
    }
    return out;
}

// Parse merged state JSON into Prepare lanes. Throws std::invalid_argument
// on structurally impossible input; caller keeps existing palette then.
inline ParsedState parse_state(const Json& state,
                               const std::string& printer_id = "U1") {
    using namespace detail;
    if (!state.is_object() || !state.contains("aces"))
        throw std::invalid_argument("multiACE state absent");
    ParsedState out;
    const Json ctx = state.value("head_ctx", Json::object());
    std::vector<const Json*> sources{&state};
    if (ctx.is_object() && !ctx.empty()) sources.push_back(&ctx);

    // ACE units and slots (spool binding identity as fallback).
    auto ace_rows = rows(state["aces"]);
    int ace_shift = idx_shift(ace_rows);
    std::map<int, Json> aces;
    for (const auto& row : ace_rows) {
        auto idx = as_int(row.value("idx", Json()));
        if (idx) idx = *idx - ace_shift;
        if (idx && *idx >= 0 && *idx < kMaxAce) aces[*idx] = row;
    }
    out.has_ace = !aces.empty();
    Mode mode = detect_mode(state);
    if (!out.has_ace) mode = Mode::Normal;
    out.mode = mode;

    const Json spools = state.value("spools", Json::object());
    const Json binding = state.value("spool_binding", Json::object());
    auto slot_identity = [&](int unit, int slot, const Json& slot_row,
                             Lane& lane) {
        Json spool = Json::object();
        std::string key = std::to_string(unit) + "_" + std::to_string(slot);
        if (binding.is_object() && binding.contains(key)) {
            std::string sid = binding[key].is_string()
                ? binding[key].get<std::string>()
                : std::to_string(binding[key].get<long long>());
            lane.spool_id = sid; // rev8 Device weight edit (ACE_SPOOL_SET)
            if (spools.is_object() && spools.contains(sid) &&
                spools[sid].is_object())
                spool = spools[sid];
        }
        lane.color = norm_color(slot_row.value("color", Json()));
        if (!lane.color) lane.color = norm_color(spool.value("color", Json()));
        lane.material = first_str(slot_row, spool, "material");
        lane.brand = first_str(slot_row, spool, "brand");
        lane.subtype = first_str(slot_row, spool, "subtype");
        lane.weight_g = weight_of(slot_row, spool);
        lane.ready = lane.color.has_value() || lane.material.has_value();
        if (!lane.ready) { // empty lane: no invented identity
            lane.color.reset(); lane.material.reset();
            lane.brand.reset(); lane.subtype.reset(); lane.weight_g.reset();
        }
    };
    auto ace_lane = [&](int unit, int slot, int head) {
        Lane lane;
        lane.kind = LaneKind::Ace;
        lane.unit = unit; lane.slot = slot; lane.head = head;
        lane.stable_id = printer_id + "|ACE:" + std::to_string(unit) +
                         ":" + std::to_string(slot);
        Json slot_row = Json::object();
        auto it = aces.find(unit);
        if (it != aces.end()) {
            auto slot_rows = rows(it->second.value("slots", Json()));
            int shift = idx_shift(slot_rows);
            for (const auto& r : slot_rows) {
                auto si = as_int(r.value("idx", Json()));
                if (si && *si - shift == slot) slot_row = r;
            }
            if (slot_row.empty() && slot < static_cast<int>(slot_rows.size()) &&
                !slot_rows[slot].contains("idx"))
                slot_row = slot_rows[slot];
        }
        slot_identity(unit, slot, slot_row, lane);
        return lane;
    };
    auto external_lane = [&](int head) {
        Lane lane;
        lane.kind = LaneKind::External;
        lane.head = head;
        lane.ready = true;
        lane.stable_id = printer_id + "|EXTERNAL:" + std::to_string(head);
        return lane;
    };

    if (mode == Mode::Normal) {
        for (int h = 0; h < kHeads; ++h) out.lanes.push_back(external_lane(h));
        return out;
    }
    if (mode == Mode::Multi) {
        for (const auto& [unit, row] : aces) {
            if (row.contains("connected") && !truthy(row["connected"]))
                continue; // disconnected unit: no lanes, caller keeps palette if empty
            for (int slot = 0; slot < kSlotsPerAce; ++slot)
                out.lanes.push_back(ace_lane(unit, slot, slot));
        }
        return out;
    }

    // Head: authoritative ace_heads + connected_aces (dead heads),
    // head_ace only for the unit of an allowed head.
    std::set<int> allowed, dead;
    bool authoritative = false;
    std::map<int, int> head_unit; // head -> ACE unit
    for (const Json* src : sources) {
        if (!src->contains("ace_heads") || !(*src)["ace_heads"].is_array())
            continue;
        authoritative = true;
        for (const auto& item : (*src)["ace_heads"]) {
            auto head = item.is_object()
                ? as_int(item.value("head", item.value("idx", Json())))
                : as_int(item);
            if (head && *head >= 0 && *head < kHeads) allowed.insert(*head);
        }
        if (allowed.empty()) {
            auto legacy = as_int(src->value("ace_head", Json()));
            if (legacy && *legacy >= 0 && *legacy < kHeads)
                allowed.insert(*legacy);
        }
        std::set<int> connected;
        bool has_connected = src->contains("connected_aces") &&
                             (*src)["connected_aces"].is_array();
        if (has_connected)
            for (const auto& item : (*src)["connected_aces"]) {
                auto ace = item.is_object()
                    ? as_int(item.value("idx", Json())) : as_int(item);
                if (ace) connected.insert(*ace);
            }
        const Json head_ace = src->value("head_ace", Json::object());
        int order = 0;
        for (int head : allowed) {
            std::optional<int> unit;
            if (head_ace.is_object())
                unit = as_int(head_ace.value(std::to_string(head), Json()));
            if (!unit) unit = order;
            head_unit[head] = *unit;
            if (has_connected && !connected.count(*unit)) dead.insert(head);
            ++order;
        }
        break;
    }
    if (!authoritative) {
        // Pro fallback: toolheads rows (ace/slot = ACE, else feeder).
        auto tool_rows = rows(state.value("toolheads",
                             state.value("tool_heads", state.value("heads", Json()))));
        int shift = idx_shift(tool_rows);
        for (const auto& row : tool_rows) {
            auto head = as_int(row.value("idx",
                               row.value("index", row.value("head", Json()))));
            if (!head) continue;
            head = *head - shift;
            auto ace = as_int(row.value("ace", row.value("ace_index", Json())));
            if (ace) ace = *ace - ace_shift;
            if (*head >= 0 && *head < kHeads && ace && *ace >= 0 &&
                *ace < kMaxAce && !truthy(row.value("feeder", Json())) &&
                !truthy(row.value("manual", Json()))) {
                allowed.insert(*head);
                head_unit[*head] = *ace;
            }
        }
    }
    out.dead_heads = dead;

    // Feeder identity: livedata feeders, manual_heads, toolheads,
    // then print_task_config parallel arrays (index = head).
    auto feeder_identity = [&](int head, Lane& lane) {
        Json ident = Json::object();
        auto merge = [&](const Json& row) {
            if (!row.is_object()) return;
            for (const char* nest : {"filament", "identity", "spool",
                                     "bound_spool", "manual", "override"})
                if (row.contains(nest) && row[nest].is_object())
                    for (auto it = row[nest].begin(); it != row[nest].end(); ++it)
                        if (!ident.contains(it.key())) ident[it.key()] = it.value();
            for (auto it = row.begin(); it != row.end(); ++it)
                if (!ident.contains(it.key()) || ident[it.key()].is_null())
                    ident[it.key()] = it.value();
        };
        for (const Json* src : sources) {
            for (const auto& row : rows(src->value("feeders", Json())))
                if (as_int(row.value("head", row.value("idx", Json()))) == head)
                    merge(row);
            const Json manual = src->value("manual_heads", Json());
            if (manual.is_array())
                for (size_t i = 0; i < manual.size() && i < 4; ++i)
                    if (manual[i].is_object() &&
                        as_int(manual[i].value("head",
                               manual[i].value("idx", Json(static_cast<int>(i))))) == head)
                        merge(manual[i]);
        }
        for (const auto& row : rows(state.value("toolheads", Json()))) {
            auto h = as_int(row.value("idx",
                            row.value("index", row.value("head", Json()))));
            if (h == head) merge(row);
        }
        const Json ptc = state.value("print_task_config", Json::object());
        if (ptc.is_object()) {
            auto at = [&](const char* key) -> Json {
                const Json& arr = ptc.value(key, Json());
                return (arr.is_array() && head < static_cast<int>(arr.size()))
                    ? arr[head] : Json();
            };
            if (!(at("filament_exist").is_boolean() &&
                  !at("filament_exist").get<bool>())) {
                if (!ident.contains("color"))
                    ident["color"] = at("filament_color_rgba");
                if (!ident.contains("material"))
                    ident["material"] = at("filament_type");
                if (!ident.contains("brand"))
                    ident["brand"] = at("filament_vendor");
                if (!ident.contains("subtype"))
                    ident["subtype"] = at("filament_sub_type");
            }
        }
        lane.color = norm_color(ident.value("color",
                               ident.value("colour", Json())));
        lane.material = first_str(ident, Json::object(), "material");
        if (!lane.material)
            lane.material = first_str(ident, Json::object(), "type");
        lane.brand = first_str(ident, Json::object(), "brand");
        lane.subtype = first_str(ident, Json::object(), "subtype");
        lane.weight_g = weight_of(ident, Json::object());
        lane.ready = lane.color.has_value() || lane.material.has_value();
        if (!lane.ready) {
            lane.color.reset(); lane.material.reset();
            lane.brand.reset(); lane.subtype.reset(); lane.weight_g.reset();
        }
    };

    // Prepare order by head T1..T4: ACE lanes or one feeder lane;
    // dead heads get nothing. Unwired connected units appended last.
    std::set<int> wired_units;
    for (int head = 0; head < kHeads; ++head) {
        if (dead.count(head)) continue;
        auto it = head_unit.find(head);
        if (allowed.count(head) && it != head_unit.end()) {
            wired_units.insert(it->second);
            for (int slot = 0; slot < kSlotsPerAce; ++slot)
                out.lanes.push_back(ace_lane(it->second, slot, head));
        } else {
            Lane lane = external_lane(head);
            feeder_identity(head, lane);
            out.lanes.push_back(lane);
        }
    }
    std::set<int> dead_units;
    for (int head : dead) dead_units.insert(head_unit[head]);
    for (const auto& [unit, row] : aces)
        if (!wired_units.count(unit) && !dead_units.count(unit) &&
            !(row.contains("connected") && !truthy(row["connected"])))
            for (int slot = 0; slot < kSlotsPerAce; ++slot)
                out.lanes.push_back(ace_lane(unit, slot, -1));
    return out;
}

} // namespace multiace

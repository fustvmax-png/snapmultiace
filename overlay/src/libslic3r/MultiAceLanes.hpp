#pragma once
// Pure MultiACE lane logic for the durable Snapmaker Orca based slicer.
// No network, no GUI, no printer settings touched. This header is the
// testable core to integrate into the C++ fork (Snapmaker Orca 2.4.x has
// no Python plugin system, so the current Pro plugin cannot run there).
// Lane counts: Normal 4; Multi 1-4 ACE = 4/8/12/16;
// Head 1-4 ACE = 7/10/13/16 (original feeders included).
#include <algorithm>
#include <array>
#include <cctype>
#include <cmath>
#include <cstdint>
#include <map>
#include <optional>
#include <stdexcept>
#include <string>
#include <vector>

namespace multiace {

inline constexpr int kMaxAce = 4;
inline constexpr int kSlotsPerAce = 4;
inline constexpr int kHeads = 4;

enum class Mode { Normal, Multi, Head };
enum class LaneKind { Ace, External };

struct Slot {
    std::optional<std::string> color;    // "#RRGGBB", empty = unknown, never invented
    std::optional<std::string> material; // e.g. "PLA"
    bool ready = false;
};

struct AceUnit {
    bool connected = false;
    std::array<Slot, kSlotsPerAce> slots{};
};

struct Lane {
    LaneKind kind = LaneKind::External;
    int unit = -1;   // ACE unit 0..3, -1 for external
    int slot = -1;   // ACE slot 0..3, -1 for external
    int head = -1;   // toolhead/nozzle 0..3 when known
    std::optional<std::string> color;
    std::optional<std::string> material;
    std::optional<std::string> brand;
    std::optional<std::string> subtype;
    std::optional<double> weight_g;
    bool ready = false;
    std::string stable_id; // "<printer>|ACE:<unit>:<slot>" or "<printer>|EXTERNAL:<head>"
    std::string spool_id;  // bound spool id when known (weight edit), else empty
};

inline int expected_count(Mode mode, int ace_count) {
    if (ace_count < 0 || ace_count > kMaxAce)
        throw std::invalid_argument("ace_count out of range");
    if (ace_count == 0 || mode == Mode::Normal) return kHeads;
    if (mode == Mode::Multi) return kSlotsPerAce * ace_count;
    return kSlotsPerAce * ace_count + std::max(0, kHeads - ace_count); // Head
}

// ace_heads: toolheads wired to an ACE, in unit order (Head only).
// feeders: toolheads on the original feeder (Head only). Authoritative:
// a head in neither list is dead (disconnected ACE) and gets no lane;
// a head wired to a disconnected ACE is dead too, never a feeder.
inline std::vector<Lane> build_lanes(Mode mode, const std::vector<AceUnit>& aces,
                                     const std::vector<int>& ace_heads = {},
                                     const std::vector<int>& feeders = {},
                                     const std::string& printer_id = "U1") {
    if (static_cast<int>(aces.size()) > kMaxAce)
        throw std::invalid_argument("more than 4 ACE units");
    auto external = [&](int head) {
        Lane lane;
        lane.kind = LaneKind::External;
        lane.head = head;
        lane.ready = true;
        lane.stable_id = printer_id + "|EXTERNAL:" + std::to_string(head);
        return lane;
    };
    std::vector<int> connected;
    for (int i = 0; i < static_cast<int>(aces.size()); ++i)
        if (aces[i].connected) connected.push_back(i);

    // No ACE installed at all (or Normal mode): 4 original heads.
    // Units present but disconnected are different: Head keeps only its
    // feeders (dead heads get no lane), Multi yields no ACE lane and the
    // caller must keep the existing palette instead of replacing it.
    if (aces.empty() || mode == Mode::Normal) {
        std::vector<Lane> lanes;
        for (int h = 0; h < kHeads; ++h) lanes.push_back(external(h));
        return lanes;
    }

    std::vector<Lane> lanes;
    if (mode == Mode::Multi) {
        // Transposed: slot N of every unit feeds nozzle N.
        for (int unit : connected)
            for (int slot = 0; slot < kSlotsPerAce; ++slot) {
                const Slot& s = aces[unit].slots[slot];
                Lane lane;
                lane.kind = LaneKind::Ace;
                lane.unit = unit;
                lane.slot = slot;
                lane.head = slot;
                lane.color = s.color;
                lane.material = s.material;
                lane.ready = s.ready;
                lane.stable_id = printer_id + "|ACE:" + std::to_string(unit) +
                                 ":" + std::to_string(slot);
                lanes.push_back(lane);
            }
        return lanes;
    }

    // Head: one ACE per toolhead, then original feeders.
    for (int idx = 0; idx < static_cast<int>(aces.size()); ++idx) {
        if (!aces[idx].connected) continue; // dead head, no lane
        int head = idx < static_cast<int>(ace_heads.size()) ? ace_heads[idx] : -1;
        for (int slot = 0; slot < kSlotsPerAce; ++slot) {
            const Slot& s = aces[idx].slots[slot];
            Lane lane;
            lane.kind = LaneKind::Ace;
            lane.unit = idx;
            lane.slot = slot;
            lane.head = head;
            lane.color = s.color;
            lane.material = s.material;
            lane.ready = s.ready;
            lane.stable_id = printer_id + "|ACE:" + std::to_string(idx) +
                             ":" + std::to_string(slot);
            lanes.push_back(lane);
        }
    }
    for (int head : feeders) {
        if (head < 0 || head >= kHeads) throw std::invalid_argument("feeder head out of range");
        if (std::find(ace_heads.begin(), ace_heads.end(), head) == ace_heads.end())
            lanes.push_back(external(head));
    }
    return lanes;
}

struct ProjectColor {
    std::optional<std::string> color;
    std::optional<std::string> material;
};

inline std::array<int, 3> parse_rgb(const std::string& hex) {
    if (hex.size() != 7 || hex[0] != '#') throw std::invalid_argument("bad color: " + hex);
    auto part = [&](int at) { return std::stoi(hex.substr(at, 2), nullptr, 16); };
    return {part(1), part(3), part(5)};
}

// Cost of printing one project color from one lane. Material first,
// exact color next, ready lanes preferred, unknown color penalized
// but never treated as a known match.
inline double assignment_cost(const ProjectColor& want, const Lane& lane) {
    double cost = 0.0;
    if (want.material && lane.material && *want.material != *lane.material) cost += 100000.0;
    if (want.material && !lane.material) cost += 1000.0;
    auto valid_rgb = [](const std::string& hex) {
        if (hex.size() != 7 || hex[0] != '#') return false;
        for (size_t i = 1; i < hex.size(); ++i)
            if (!std::isxdigit(static_cast<unsigned char>(hex[i])))
                return false;
        return true;
    };
    if (want.color && lane.color && valid_rgb(*want.color) &&
        valid_rgb(*lane.color)) {
        auto a = parse_rgb(*want.color);
        auto b = parse_rgb(*lane.color);
        double d = 0.0;
        for (int i = 0; i < 3; ++i) d += std::pow(double(a[i] - b[i]), 2);
        cost += std::sqrt(d);
    } else if (want.color && (!lane.color || !valid_rgb(*want.color) ||
                               !valid_rgb(*lane.color))) {
        cost += 500.0; // unknown/unreadable color: penalized, no crash
    }
    if (!lane.ready) cost += 50.0;
    return cost;
}

// Minimum-total-cost injective assignment project color -> lane index.
// Manual choices (project index -> lane index) always win and are
// removed from the optimization. Exact DP over lane subsets (<=16 lanes).
// Portable popcount (MSVC lacks the GNU builtin; rev1 keeps the
// branch fix inside the package so a fresh extraction still builds).
inline int popcount_u(unsigned v) {
    int c = 0;
    while (v) { v &= v - 1; ++c; }
    return c;
}

inline std::vector<int> assign_colors(const std::vector<ProjectColor>& project,
                                      const std::vector<Lane>& lanes,
                                      const std::map<int, int>& manual = {}) {
    int n = static_cast<int>(project.size());
    int m = static_cast<int>(lanes.size());
    // Rev8 crash fix (the tester 2026-12-29): unsliced plate shows ALL
    // project colors; when there are more colors than spools this
    // used to throw uncaught in the Sync dialog = crash before
    // slicing, while the sliced subset worked. Now: manual choices
    // first, then best matches fill the spools, extra colors stay
    // -1 (no menu selection, clear message, Direct Override still
    // available). Never throws for a color/spool count mismatch.
    std::vector<int> result(n, -1);
    std::vector<bool> lane_used(m, false);
    std::vector<int> todo;
    for (int i = 0; i < n; ++i) {
        auto it = manual.find(i);
        if (it != manual.end()) {
            if (it->second < 0 || it->second >= m || lane_used[it->second])
                throw std::invalid_argument("bad manual assignment");
            result[i] = it->second;
            lane_used[it->second] = true;
        } else {
            todo.push_back(i);
        }
    }
    if (n > m) {
        // Greedy best-match fill (exact DP path below is unchanged
        // for the normal n <= m case, sliced plates included).
        std::vector<int> order = todo;
        std::sort(order.begin(), order.end(), [&](int a, int b) {
            auto best = [&](int i) {
                double best_cost = 1e18;
                for (int j = 0; j < m; ++j)
                    if (!lane_used[j])
                        best_cost = std::min(best_cost,
                            assignment_cost(project[i], lanes[j]));
                return best_cost;
            };
            return best(a) < best(b);
        });
        for (int i : order) {
            int best_lane = -1;
            double best_cost = 1e18;
            for (int j = 0; j < m; ++j) {
                if (lane_used[j]) continue;
                const double c = assignment_cost(project[i], lanes[j]);
                if (c < best_cost) { best_cost = c; best_lane = j; }
            }
            if (best_lane < 0) break; // spools exhausted: rest stay -1
            result[i] = best_lane;
            lane_used[best_lane] = true;
        }
        return result;
    }
    std::vector<int> free_lanes;
    for (int j = 0; j < m; ++j) if (!lane_used[j]) free_lanes.push_back(j);
    int t = static_cast<int>(todo.size());
    int f = static_cast<int>(free_lanes.size());
    const double INF = 1e18;
    std::vector<double> dp(1u << f, INF);
    std::vector<int> choice(1u << f, -1);
    dp[0] = 0.0;
    for (int mask = 0; mask < (1 << f); ++mask) {
        int k = popcount_u(static_cast<unsigned>(mask)); // colors placed
        if (k >= t || dp[mask] >= INF) continue;
        for (int j = 0; j < f; ++j) {
            if (mask & (1 << j)) continue;
            double c = dp[mask] + assignment_cost(project[todo[k]], lanes[free_lanes[j]]);
            int next = mask | (1 << j);
            if (c < dp[next]) { dp[next] = c; choice[next] = j; }
        }
    }
    int best_mask = -1;
    double best = INF;
    for (int mask = 0; mask < (1 << f); ++mask)
        if (popcount_u(static_cast<unsigned>(mask)) == t && dp[mask] < best) {
            best = dp[mask];
            best_mask = mask;
        }
    for (int mask = best_mask; mask != 0;) {
        int j = choice[mask];
        int k = popcount_u(static_cast<unsigned>(mask)) - 1;
        result[todo[k]] = free_lanes[j];
        mask &= ~(1 << j);
    }
    return result;
}

// G-code header identity the U1/Moonraker recognizes (thumbnail shown on
// the original screen). The displayed app name stays our own; only the
// file header uses the recognized slicer identity, as in the build 35 fix.
inline std::string gcode_header_identity(const std::string& version) {
    return "OrcaSlicer " + version;
}
inline bool gcode_identity_recognized(const std::string& header_line) {
    return header_line.rfind("; generated by OrcaSlicer ", 0) == 0;
}
inline constexpr std::array<std::pair<int, int>, 2> kThumbnailSizes{{{48, 48}, {300, 300}}};

} // namespace multiace

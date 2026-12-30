#pragma once
// Transactional Prepare-sync planner + printer address guard for the
// durable Snapmaker Orca based slicer. Pure logic, no GUI/network:
// the GUI layer fetches state on a worker thread, then asks here for a
// plan and applies it in one Undo step, or discards it untouched.
// Rules: real lane colors in Prepare badges AND object, empty lane
// = no invented color, stale reply or project edited during fetch =
// abandon, palette stays intact. Rev9 (the tester 2026-12-29 22:34,
// "11 filaments dans Préparer, 8 voies" -- "quand j'ai plus de
// couleur sur le projet il devrait synchroniser que celle que
// j'ai"): direct sync / Direct Override gives EXACTLY the spools
// present for the installation (Normal 4, Multi 4/8/12/16, Head
// 7/10/13/16). No project/manual extra row is preserved any more.
// Palette reduction needs a clear confirmation; objects using a
// removed filament are remapped to the closest present spool
// (material first, then color), never left on a deleted index.
#include "MultiAceState.hpp"

#include <cctype>
#include <cstdint>
#include <string>
#include <vector>

namespace multiace {

// --- Address guard: LAN private + Tailscale only, read-only endpoints.
inline bool ipv4_private_or_tailscale(const std::string& host) {
    int part[4] = {0, 0, 0, 0};
    size_t pos = 0;
    for (int i = 0; i < 4; ++i) {
        size_t dot = (i < 3) ? host.find('.', pos) : std::string::npos;
        std::string seg = host.substr(pos, dot == std::string::npos
                                               ? std::string::npos
                                               : dot - pos);
        if (seg.empty() || seg.size() > 3) return false;
        for (char c : seg) if (!std::isdigit(static_cast<unsigned char>(c))) return false;
        part[i] = std::stoi(seg);
        if (part[i] > 255) return false;
        if (i < 3) {
            if (dot == std::string::npos) return false;
            pos = dot + 1;
        }
    }
    if (part[0] == 10) return true;                              // 10/8
    if (part[0] == 172 && part[1] >= 16 && part[1] <= 31) return true;
    if (part[0] == 192 && part[1] == 168) return true;
    if (part[0] == 100 && part[1] >= 64 && part[1] <= 127) return true; // Tailscale CGNAT
    if (part[0] == 127) return true;                             // loopback (dev)
    return false;
}

// Accepts "192.168.1.50", "100.x.y.z:7125", "printer.local",
// "name.tailnet.ts.net". Rejects public IPs, URLs with credentials,
// paths and anything that would send state reads off the home net.
inline bool printer_host_allowed(const std::string& raw) {
    std::string host = raw;
    size_t b = host.find_first_not_of(" \t");
    if (b == std::string::npos) return false;
    host = host.substr(b, host.find_last_not_of(" \t") - b + 1);
    if (host.find("://") != std::string::npos) return false;
    if (host.find_first_of("/@?# \t") != std::string::npos) return false;
    size_t colon = host.rfind(':');
    if (colon != std::string::npos) {
        std::string port = host.substr(colon + 1);
        if (port.empty() || port.size() > 5) return false;
        for (char c : port) if (!std::isdigit(static_cast<unsigned char>(c))) return false;
        int p = std::stoi(port);
        if (p < 1 || p > 65535) return false;
        host = host.substr(0, colon);
    }
    if (host.empty()) return false;
    bool numeric = true;
    for (char c : host) if (!std::isdigit(static_cast<unsigned char>(c)) && c != '.') numeric = false;
    if (numeric) return ipv4_private_or_tailscale(host);
    std::string low;
    for (char c : host) low += static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    auto ends = [&](const char* suffix) {
        std::string s = suffix;
        return low.size() > s.size() && low.compare(low.size() - s.size(), s.size(), s) == 0;
    };
    return ends(".local") || ends(".ts.net") || ends(".lan") || ends(".home");
}

// Rev5 tab: normalize a user/preset printer address the same way the
// GUI always has (strip scheme, credentials and path), then build the
// stock MultiACE site URL. The page is the printer's own
// http://<host>/multiace/ (same origin as /multiace/api/state; the
// tablet app loads exactly origin + "/multiace/"). Empty when the
// LAN/Tailscale guard refuses the host: nothing is loaded then.
inline std::string normalize_printer_host(std::string host) {
    const size_t scheme = host.find("://");
    if (scheme != std::string::npos)
        host = host.substr(scheme + 3);
    const size_t at = host.rfind('@');
    if (at != std::string::npos)
        host = host.substr(at + 1);
    const size_t slash = host.find('/');
    if (slash != std::string::npos)
        host = host.substr(0, slash);
    const size_t b = host.find_first_not_of(" \t");
    if (b == std::string::npos)
        return std::string();
    return host.substr(b, host.find_last_not_of(" \t") - b + 1);
}

inline std::string multiace_page_url(const std::string& raw_host) {
    const std::string host = normalize_printer_host(raw_host);
    if (!printer_host_allowed(host))
        return std::string();
    return "http://" + host + "/multiace/";
}

inline constexpr const char* kStatePath = "/multiace/api/state";
inline constexpr const char* kLiveDataPath = "/multiace/api/preflight/livedata";
inline constexpr int kConnectTimeoutSec = 3;
inline constexpr int kTotalTimeoutSec = 6;
inline constexpr size_t kMaxStateBytes = 1024 * 1024;

// --- Palette merge plan -------------------------------------------------
struct PaletteRow {
    std::string stable_id; // multiace_lane_id, empty = outside ACE / manual
    std::optional<std::string> color;
    std::optional<std::string> material;
    bool manual = false;   // user-edited row: never overwritten by sync
};

struct SyncPlan {
    bool apply = false;
    std::string reason;                 // shown to user when not applying
    std::vector<PaletteRow> rows;       // full new palette when applying
    std::vector<int> old_to_new;        // remap for objects/paint, -1 = dropped
    int lane_count = 0;
    // Rev9 exact direct sync:
    bool exact = false;                 // rows == present spools only
    bool needs_confirmation = false;    // palette shrinks / used remap
    int dropped_count = 0;              // old rows not kept as lanes
    int remapped_used_count = 0;        // used filaments moved to a spool
};

// Generation ticket: fetch started at gen N; apply only if the project
// is still at gen N (not edited, no newer sync) when the reply lands.
struct SyncTicket {
    uint64_t generation = 0;
    bool still_valid(uint64_t current) const { return generation == current; }
};

namespace detail {
inline bool sync_hex_rgb(const std::optional<std::string>& hex,
                         double rgb[3]) {
    if (!hex || hex->size() != 7 || (*hex)[0] != '#') return false;
    auto nibble = [](char c) -> int {
        if (c >= '0' && c <= '9') return c - '0';
        if (c >= 'a' && c <= 'f') return c - 'a' + 10;
        if (c >= 'A' && c <= 'F') return c - 'A' + 10;
        return -1;
    };
    for (int k = 0; k < 3; ++k) {
        const int hi = nibble((*hex)[1 + 2 * k]);
        const int lo = nibble((*hex)[2 + 2 * k]);
        if (hi < 0 || lo < 0) return false;
        rgb[k] = hi * 16 + lo;
    }
    return true;
}
} // namespace detail

// Exact direct sync / Direct Override (rev9). used_old_indices =
// project filament indexes really used by objects/paint/config on
// any plate (0-based); the GUI collects them before planning.
//   * rows = exactly the present lanes, in lane order;
//   * a row already carrying a lane identity maps to that lane
//     (preset preserved by the GUI through old_to_new);
//   * a USED row with no lane identity maps to the closest present
//     ready spool (same material first, then nearest color), so no
//     object is ever left pointing at a deleted filament;
//   * an unused extra row is dropped (-1);
//   * needs_confirmation when the palette shrinks, rows are dropped
//     or a used filament moves: the GUI asks clearly, cancel =
//     nothing written;
//   * refusal (palette intact) when a used filament cannot be
//     remapped (no ready spool) or a used index is out of range
//     (mixed/virtual filament: never guess, never corrupt).
inline SyncPlan plan_exact_sync(const std::vector<PaletteRow>& current,
                                const ParsedState& state,
                                const std::vector<size_t>& used_old_indices) {
    SyncPlan plan;
    plan.exact = true;
    plan.lane_count = static_cast<int>(state.lanes.size());
    if (state.lanes.empty()) {
        plan.reason = "Aucune voie ACE lisible : palette gardée telle quelle.";
        return plan;
    }
    for (size_t idx : used_old_indices) {
        if (idx >= current.size()) {
            plan.reason =
                "Filament mixte/virtuel utilisé par un objet : synchro "
                "exacte refusée pour ne rien corrompre, palette gardée "
                "telle quelle. Utilise Match Mapping.";
            return plan;
        }
    }
    for (const Lane& lane : state.lanes) {
        PaletteRow row;
        row.stable_id = lane.stable_id;
        row.color = lane.color;
        row.material = lane.material;
        plan.rows.push_back(row);
    }
    plan.old_to_new.assign(current.size(), -1);
    std::vector<bool> lane_matched(state.lanes.size(), false);
    for (size_t i = 0; i < current.size(); ++i) {
        if (current[i].stable_id.empty()) continue;
        for (size_t j = 0; j < state.lanes.size(); ++j) {
            if (!lane_matched[j] &&
                current[i].stable_id == state.lanes[j].stable_id) {
                plan.old_to_new[i] = static_cast<int>(j);
                lane_matched[j] = true;
                break;
            }
        }
    }
    for (size_t i = 0; i < current.size(); ++i)
        if (plan.old_to_new[i] < 0)
            ++plan.dropped_count;
    // Used filaments without a lane: closest present ready spool.
    for (size_t idx : used_old_indices) {
        if (plan.old_to_new[idx] >= 0) continue;
        double want_rgb[3] = {0, 0, 0};
        const bool have_color =
            detail::sync_hex_rgb(current[idx].color, want_rgb);
        int best = -1;
        double best_score = 1e18;
        for (size_t j = 0; j < state.lanes.size(); ++j) {
            const Lane& lane = state.lanes[j];
            if (!lane.ready || !lane.color) continue;
            double score = 0.0;
            if (current[idx].material && lane.material &&
                *current[idx].material != *lane.material)
                score += 100000.0; // material first
            double lane_rgb[3] = {0, 0, 0};
            if (have_color && detail::sync_hex_rgb(lane.color, lane_rgb)) {
                for (int k = 0; k < 3; ++k) {
                    const double d = want_rgb[k] - lane_rgb[k];
                    score += d * d;
                }
            } else {
                score += 50000.0;
            }
            if (score < best_score) {
                best_score = score;
                best = static_cast<int>(j);
            }
        }
        if (best < 0) {
            plan.rows.clear();
            plan.reason =
                "Un filament utilisé par un objet n'a aucune bobine "
                "présente où aller : palette gardée telle quelle.";
            return plan;
        }
        plan.old_to_new[idx] = best;
        ++plan.remapped_used_count;
    }
    plan.needs_confirmation =
        plan.rows.size() < current.size() || plan.dropped_count > 0 ||
        plan.remapped_used_count > 0;
    plan.apply = true;
    return plan;
}

// Kept name for existing callers: now the exact rev9 plan (no used
// list = extras dropped, confirmation still required on shrink).
inline SyncPlan plan_sync(const std::vector<PaletteRow>& current,
                          const ParsedState& state) {
    return plan_exact_sync(current, state, {});
}

// --- Rev4 Sync window (replaces stock Sync Filament Information) -----
// the tester 2026-12-29: source cards = only colors present/used on the
// object/plate (same slice-volume source as rev3, fallback all when
// unsliced), printer menus = spools present on the printer, every
// ACE lane / Head feeder. No absent color imposed.
//
// Match Mapping: palette count unchanged; each shown source row takes
// the chosen lane's real color/material/identity. Rows not shown
// (unused on this plate) stay byte-identical. One lane cannot be
// mapped twice (duplicate identity would corrupt later syncs), and
// an empty / colorless lane cannot be mapped (no invented color).
// assignment is full project size, -1 for rows not shown.
inline SyncPlan plan_match_mapping(const std::vector<PaletteRow>& current,
                                   const std::vector<size_t>& shown,
                                   const std::vector<Lane>& lanes,
                                   const std::vector<int>& assignment) {
    SyncPlan plan;
    plan.lane_count = static_cast<int>(lanes.size());
    if (lanes.empty()) {
        plan.reason = "Aucune voie lisible : palette gardée telle quelle.";
        return plan;
    }
    if (shown.empty() || assignment.size() != current.size()) {
        plan.reason = "Aucune couleur présente à associer : palette gardée telle quelle.";
        return plan;
    }
    plan.rows = current;
    plan.old_to_new.resize(current.size());
    for (size_t i = 0; i < current.size(); ++i)
        plan.old_to_new[i] = static_cast<int>(i);
    std::vector<bool> lane_taken(lanes.size(), false);
    for (size_t idx : shown) {
        if (idx >= current.size()) {
            plan.rows.clear();
            plan.reason = "Couleur source inconnue : palette gardée telle quelle.";
            return plan;
        }
        const int lane_idx = assignment[idx];
        if (lane_idx < 0 || lane_idx >= static_cast<int>(lanes.size())) {
            plan.rows.clear();
            plan.reason = "Choisis une bobine pour chaque couleur présente.";
            return plan;
        }
        if (lane_taken[lane_idx]) {
            plan.rows.clear();
            plan.reason = "La même bobine est choisie deux fois : "
                          "une bobine par couleur présente.";
            return plan;
        }
        lane_taken[lane_idx] = true;
        const Lane& lane = lanes[lane_idx];
        if (!lane.ready || !lane.color) {
            plan.rows.clear();
            plan.reason = "Bobine vide choisie : choisis une bobine présente.";
            return plan;
        }
        PaletteRow& row = plan.rows[idx];
        row.stable_id = lane.stable_id;
        row.color = lane.color;
        row.material = lane.material;
        row.manual = false;
    }
    plan.apply = true;
    return plan;
}

// Direct Override = exact direct sync (rev9): palette becomes
// exactly every lane present on the printer (Normal 4, Multi
// 4/8/12/16, Head 7/10/13/16 feeders included), no extra row kept.
inline SyncPlan plan_direct_override(
    const std::vector<PaletteRow>& current, const ParsedState& state,
    const std::vector<size_t>& used_old_indices = {}) {
    return plan_exact_sync(current, state, used_old_indices);
}

// --- Rev7 Sync routing (the tester 2026-12-29, real photos) ------------
// "Sans projet comme avant ça met toutes les couleurs synchronisées.
// Avec projet ça ouvre la fenêtre attribuée." So Sync never blocks:
//   * no prepared project (no object on any plate): direct sync, the
//     Prepare palette becomes every spool present on the printer for
//     the installation (Normal 4, Multi 4/8/12/16, Head 7/10/13/16),
//     no attribution window;
//   * prepared project (object on a plate + real project filaments):
//     the attribution window opens on the colors present.
// Default palette rows alone (empty project) never count as a project.
inline bool sync_project_prepared(size_t objects_on_plates,
                                  size_t project_filament_count) {
    return objects_on_plates > 0 && project_filament_count > 0;
}

// First plate the attribution window should show: the current plate
// when it holds objects, else the first plate that does (project
// prepared on another plate opens on its real plate). -1 = no project,
// direct sync route.
inline int first_prepared_plate(const std::vector<size_t>& objects_per_plate,
                                int current_plate) {
    if (current_plate >= 0 &&
        current_plate < static_cast<int>(objects_per_plate.size()) &&
        objects_per_plate[current_plate] > 0)
        return current_plate;
    for (size_t i = 0; i < objects_per_plate.size(); ++i)
        if (objects_per_plate[i] > 0)
            return static_cast<int>(i);
    return -1;
}

// Rev7 window fit (the tester 2026-12-29, laptop photo): with a project
// the Sync window worked but was cut off on his laptop screen. The
// window must always fit entirely inside the usable screen area
// (taskbar excluded), whatever the resolution / DPI scaling: size =
// desired size capped to client area minus a small margin, never
// larger than the client area itself. Tabs and the Sync Now / Cancel
// buttons live outside the scrolled middle, so they stay visible at
// any height; the card grid drops from 4 to 3 to 2 columns on narrow
// screens so nothing is cut sideways either. Unit-agnostic: the GUI
// passes wx coordinates (desired/margin/thresholds already DIP-scaled).
struct SyncWindowFit {
    int width = 0;
    int height = 0;
    int columns = 2;
};

inline SyncWindowFit sync_window_fit(int client_width, int client_height,
                                     int desired_width, int desired_height,
                                     int margin, int wide_threshold,
                                     int medium_threshold) {
    SyncWindowFit fit;
    const int avail_w = client_width > margin ? client_width - margin
                                              : client_width;
    const int avail_h = client_height > margin ? client_height - margin
                                               : client_height;
    fit.width = desired_width < avail_w ? desired_width : avail_w;
    fit.height = desired_height < avail_h ? desired_height : avail_h;
    if (fit.width < 0) fit.width = 0;
    if (fit.height < 0) fit.height = 0;
    fit.columns = fit.width >= wide_threshold ? 4
                  : fit.width >= medium_threshold ? 3 : 2;
    return fit;
}

} // namespace multiace

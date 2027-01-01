#pragma once
// Pure MultiACE direct-print planning for the durable Snapmaker Orca
// based slicer, step 2. No network, no GUI, no printer settings touched.
// Assignment covers every synced lane (ACE spools and, in Head mode,
// original feeders). Manual choices win, material first, exact color
// next (see assign_colors in MultiAceLanes.hpp).
#include "MultiAceLanes.hpp"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdint>
#include <map>
#include <optional>
#include <string>
#include <vector>

namespace multiace {

struct PrintOptions {
    bool bed_leveling = false; // Nivellement, off by default, remembered
    bool dynamic_flow = false; // Dynamic flow, off by default, remembered
    bool timelapse = false;    // Timelapse, off by default, remembered
    bool any() const { return bed_leveling || dynamic_flow || timelapse; }
};

// Body for POST /multiace/api/preflight/prefs (same keys as the proven
// Pro path). Refusal by the printer must cancel the launch.
inline std::string prefs_json(const PrintOptions& o) {
    auto b = [](bool v) { return v ? "true" : "false"; };
    return std::string("{\"bed_mesh\":") + b(o.bed_leveling) +
           ",\"camera\":" + b(o.timelapse) +
           ",\"flow_cal\":" + b(o.dynamic_flow) + "}";
}

inline std::string lane_label(const Lane& lane) {
    std::string out;
    if (lane.stable_id.rfind("PROJECT:", 0) == 0)
        out = "Bobine du projet"; // rev12 disconnected placeholder
    else if (lane.kind == LaneKind::Ace)
        out = "ACE " + std::to_string(lane.unit + 1) + " · " +
              std::to_string(lane.slot + 1);
    else
        out = "Feeder T" + std::to_string(lane.head + 1);
    if (lane.material) out += " · " + *lane.material;
    if (lane.color) out += " · " + *lane.color;
    else out += " · couleur inconnue";
    if (!lane.ready) out += " (vide)";
    return out;
}

// Displayed printer name: a Snapmaker U1 is never shown as "Artisan"
// (stale device name seen in the direct-print window, build 37).
inline std::string printer_display_name(const std::string& model,
                                        const std::string& device_name) {
    auto contains = [](std::string s, const std::string& needle) {
        for (char& c : s) c = char(std::tolower((unsigned char)c));
        return s.find(needle) != std::string::npos;
    };
    if (contains(model, "snapmaker") && contains(model, "u1"))
        return "Snapmaker U1";
    return device_name.empty() ? model : device_name;
}

// Stable-id suffix ("ACE:0:2" / "EXTERNAL:1"), host-independent so a
// project synced on one address still matches its lanes on another.
inline std::string lane_id_suffix(const std::string& stable_id) {
    const size_t bar = stable_id.rfind('|');
    return bar == std::string::npos ? stable_id : stable_id.substr(bar + 1);
}

// Default assignment: palette rows still describing their synced
// spool are choices and win; every other color (project original
// colors included) is optimized over all lanes, material first,
// nearest color, exact color present chosen. Rev13: two palette
// rows synced onto the same spool (Match Mapping duplicate, both
// rows carry that spool's color) both preselect that spool on the
// print page; the automatic fill for the other colors still
// prefers distinct spools (assign_colors). Same function behind
// Sync Match Mapping and the print window: both preselect alike,
// and the thumbnail recolors from this assignment.
inline std::vector<int> default_assignment(
    const std::vector<ProjectColor>& project, const std::vector<Lane>& lanes,
    const std::vector<std::string>& palette_lane_ids) {
    std::map<int, int> manual;
    for (size_t i = 0; i < project.size() && i < palette_lane_ids.size(); ++i) {
        if (palette_lane_ids[i].empty()) continue;
        const std::string want = lane_id_suffix(palette_lane_ids[i]);
        for (size_t j = 0; j < lanes.size(); ++j) {
            if (lane_id_suffix(lanes[j].stable_id) == want) {
                if (palette_identity_is_choice(project[i], lanes[j]))
                    manual[int(i)] = int(j); // duplicates kept (rev13)
                break;
            }
        }
    }
    return assign_colors(project, lanes, manual);
}


// Rev3 (2026-12-29 real feedback): the print window shows only the
// filaments really used on the sliced plate in progress. One color on
// the object = one card; N colors = N cards. Source: the slice
// result's total volumes per extruder (model + support + wipe tower,
// as the original preview computes grams), so a painted color with a
// tiny volume still counts, and a support-only filament is shown too
// because it will really be extruded. Strictly positive volume only.
// Safe fallback: no usable slice data (empty map, all zero, indexes
// out of range) shows every project filament, never hides a used one.
struct UsedFilaments {
    std::vector<size_t> indices; // original project indexes, ascending
    bool from_slice = false;     // true = slice volumes decided
    bool from_plate = false;     // true = plate objects decided
};

inline UsedFilaments used_filaments(
    const std::map<size_t, double>& volumes_per_extruder,
    size_t project_count) {
    UsedFilaments out;
    for (const auto& [idx, volume] : volumes_per_extruder) {
        if (idx < project_count && volume > 0.0)
            out.indices.push_back(idx);
    }
    if (!out.indices.empty()) {
        out.from_slice = true;
        return out;
    }
    for (size_t i = 0; i < project_count; ++i) out.indices.push_back(i);
    return out;
}

// Rev9 (Fabrice 2026-12-29 22:30: Sync before slicing showed no
// thumbnail, "on peut pas faire avant découpe, plateau par
// plateau"). Colors present on an UNSLICED plate, from the plate's
// own extruder list (PartPlate::get_extruders, 1-based: objects /
// volumes / painting on that plate, support included). Valid,
// deduplicated, ascending; empty or unreadable list = fallback to
// every project filament, never hides a color.
inline UsedFilaments present_filaments(
    const std::vector<int>& extruders_1based, size_t project_count) {
    UsedFilaments out;
    for (int extruder : extruders_1based) {
        if (extruder < 1 || size_t(extruder) > project_count)
            continue;
        const size_t idx = size_t(extruder - 1);
        if (std::find(out.indices.begin(), out.indices.end(), idx) ==
            out.indices.end())
            out.indices.push_back(idx);
    }
    std::sort(out.indices.begin(), out.indices.end());
    if (!out.indices.empty()) {
        out.from_plate = true;
        return out;
    }
    for (size_t i = 0; i < project_count; ++i) out.indices.push_back(i);
    return out;
}

// Plate model thumbnail (PartPlate::thumbnail_data, rendered by the
// stock GL canvas from the unsliced objects on that plate, the same
// source the stock Sync AMS dialog shows plate by plate) converted
// to a top-down RGBA buffer for display/recolor: GL readback rows
// are bottom-up, so rows are flipped exactly like the stock dialog
// does. Strict validation (dimensions, exact pixel count): anything
// unreadable yields nullopt and the GUI shows its clear message,
// never an invented or black image. Pure function, no GUI/GL here.
inline std::optional<std::vector<uint8_t>> plate_thumbnail_rgba(
    const std::vector<unsigned char>& pixels, unsigned int width,
    unsigned int height) {
    if (width == 0 || height == 0 || width > 4096 || height > 4096)
        return std::nullopt;
    if (pixels.size() != size_t(width) * size_t(height) * 4)
        return std::nullopt;
    std::vector<uint8_t> out(pixels.size());
    const size_t row = size_t(width) * 4;
    for (unsigned int y = 0; y < height; ++y) {
        const unsigned char* src =
            pixels.data() + size_t(height - 1 - y) * row;
        std::copy(src, src + row, out.data() + size_t(y) * row);
    }
    return out;
}

// Default assignment for the used filaments only, expanded back to a
// full project-size vector: unused filaments keep -1 (no spool), so
// original indexes never shift in the direct-launch job.
inline std::vector<int> default_assignment_used(
    const std::vector<ProjectColor>& project, const std::vector<Lane>& lanes,
    const std::vector<std::string>& palette_lane_ids,
    const std::vector<size_t>& used_indices) {
    std::vector<ProjectColor> sub_project;
    std::vector<std::string> sub_ids;
    for (size_t idx : used_indices) {
        // Bounds-guarded (rev8): a stale index can never crash the
        // Sync dialog, sliced or not.
        sub_project.push_back(idx < project.size() ? project[idx]
                                                   : ProjectColor{});
        sub_ids.push_back(idx < palette_lane_ids.size()
                              ? palette_lane_ids[idx] : "");
    }
    const std::vector<int> sub =
        default_assignment(sub_project, lanes, sub_ids);
    std::vector<int> out(project.size(), -1);
    for (size_t k = 0; k < used_indices.size() && k < sub.size(); ++k)
        if (used_indices[k] < out.size())
            out[used_indices[k]] = sub[k];
    return out;
}

// Rev12 (Fabrice 2026-12-30, capture Select Printer Snapmaker U1
// Mode Head 7 voies: "pouvoir reconnecter l'imprimante si elle se
// deconnecte"). Pure link state for the print window's Select
// Printer block. The GUI only renders this and, on Reconnecter,
// re-reads the configured LAN/Tailscale address and the read-only
// multiACE/printer state; no printer setting is ever touched here.
// Connected = state just read; Disconnected = last known lanes
// shown, printing disabled until a reconnect succeeds;
// Insufficient = printer answered with no usable lane at all,
// printing disabled too. Rev13: fewer lanes than colors used on
// the plate is NOT insufficient any more -- the same spool may
// serve several present colors, at print time too.
enum class PrinterLink { Connected, Disconnected, Reconnecting, Insufficient };

inline std::string printer_mode_label(Mode mode) {
    return mode == Mode::Head ? "Head"
         : mode == Mode::Multi ? "Multi" : "Normal";
}

inline std::string printer_link_label(PrinterLink link, Mode mode,
                                      bool mode_known, size_t lane_count,
                                      size_t used_count = 0) {
    const std::string lanes = std::to_string(lane_count) +
        (lane_count > 1 ? " voies" : " voie");
    const std::string mode_part = mode_known
        ? "Mode " + printer_mode_label(mode) + " · " : "";
    switch (link) {
    case PrinterLink::Connected:
        return "● Connectée · " + mode_part + lanes;
    case PrinterLink::Reconnecting:
        return "◌ Reconnexion…";
    case PrinterLink::Insufficient:
        return "● Connectée · " + lanes + ", " +
               std::to_string(used_count) + " couleurs";
    case PrinterLink::Disconnected:
    default:
        return "○ Déconnectée · " + mode_part + lanes;
    }
}

// Last known lanes for a print window opened while the U1 is
// unreachable, so the window (and its Reconnecter button) can open
// instead of a dead-end error. Source, in order: the lane identities
// already synced into the palette (multiace_lane_id, e.g. Head 7 =
// 3 feeders + ACE 4 slots, with their synced colors/materials), else
// one placeholder per project filament. These lanes are display
// only: the GUI keeps Imprimer / Envoyer sans imprimer disabled
// while disconnected, and a successful reconnect replaces them with
// the freshly read lanes before anything can be sent.
struct LastKnownLanes {
    std::vector<Lane> lanes;
    Mode mode = Mode::Normal;
    bool mode_known = false; // true only for a mixed feeder+ACE sync
    bool from_sync = false;
};

inline LastKnownLanes last_known_lanes(
    const std::vector<std::string>& colors,
    const std::vector<std::string>& types,
    const std::vector<std::string>& lane_ids, size_t project_count) {
    LastKnownLanes out;
    auto identity = [](const std::string& id, Lane& lane) {
        const std::string suffix = lane_id_suffix(id);
        auto number = [](const std::string& text, size_t& pos) {
            int value = 0;
            bool any = false;
            while (pos < text.size() &&
                   std::isdigit((unsigned char)text[pos])) {
                value = value * 10 + (text[pos++] - '0');
                any = true;
            }
            return any ? value : -1;
        };
        if (suffix.rfind("ACE:", 0) == 0) {
            size_t pos = 4;
            const int unit = number(suffix, pos);
            if (unit < 0 || unit >= kMaxAce || pos >= suffix.size() ||
                suffix[pos] != ':')
                return false;
            ++pos;
            const int slot = number(suffix, pos);
            if (slot < 0 || slot >= kSlotsPerAce || pos != suffix.size())
                return false;
            lane.kind = LaneKind::Ace;
            lane.unit = unit;
            lane.slot = slot;
            lane.head = slot;
            return true;
        }
        if (suffix.rfind("EXTERNAL:", 0) == 0) {
            size_t pos = 9;
            const int head = number(suffix, pos);
            if (head < 0 || head >= kHeads || pos != suffix.size())
                return false;
            lane.kind = LaneKind::External;
            lane.head = head;
            return true;
        }
        return false;
    };
    bool any_ace = false, any_external = false;
    std::vector<std::string> seen;
    for (size_t i = 0; i < project_count && i < lane_ids.size(); ++i) {
        Lane lane;
        if (!identity(lane_ids[i], lane))
            continue; // manual / outside-ACE row: not a known lane
        const std::string suffix = lane_id_suffix(lane_ids[i]);
        if (std::find(seen.begin(), seen.end(), suffix) != seen.end())
            continue;
        seen.push_back(suffix);
        lane.stable_id = lane_ids[i];
        if (i < colors.size() && colors[i].size() == 7)
            lane.color = colors[i];
        if (i < types.size() && !types[i].empty())
            lane.material = types[i];
        lane.ready = lane.color.has_value() || lane.material.has_value();
        any_ace = any_ace || lane.kind == LaneKind::Ace;
        any_external = any_external || lane.kind == LaneKind::External;
        out.lanes.push_back(lane);
    }
    if (!out.lanes.empty()) {
        out.from_sync = true;
        out.mode = any_ace && any_external ? Mode::Head
                 : any_ace ? Mode::Multi : Mode::Normal;
        // Only a mixed feeder+ACE palette proves Head; ACE-only
        // could be Multi or Head with every head on an ACE.
        out.mode_known = any_ace && any_external;
        return out;
    }
    for (size_t i = 0; i < project_count; ++i) {
        Lane lane;
        lane.kind = LaneKind::External;
        lane.head = -1;
        lane.stable_id = "PROJECT:" + std::to_string(i);
        if (i < colors.size() && colors[i].size() == 7)
            lane.color = colors[i];
        if (i < types.size() && !types[i].empty())
            lane.material = types[i];
        lane.ready = lane.color.has_value() || lane.material.has_value();
        out.lanes.push_back(lane);
    }
    return out;
}

// Assignment after a successful reconnect: the spool the user had
// chosen in each menu wins by lane identity (ACE unit/slot or feeder
// head, host-independent) when that lane still exists on the freshly
// read printer, even if its color/material changed meanwhile (the
// menus then show the new color). A chosen lane that disappeared
// (mode changed, ACE unplugged) falls back to the synced palette
// identity, then to the usual material/color optimization over the
// remaining lanes. Rev13: a spool chosen twice stays chosen twice
// after reconnect, and fewer fresh lanes than colors used is fine
// (extra colors reuse their best spool); only an empty fresh lane
// list refuses, nothing assigned halfway.
struct ReconnectAssignment {
    bool ok = false;
    std::vector<int> assignment; // project size, -1 = unused on plate
    int preserved = 0;           // user choices kept by identity
    int reassigned = 0;          // colors given a (new) lane
    std::string error;
};

inline ReconnectAssignment remap_assignment_after_reconnect(
    const std::vector<ProjectColor>& project,
    const std::vector<Lane>& old_lanes,
    const std::vector<int>& old_assignment,
    const std::vector<Lane>& new_lanes,
    const std::vector<std::string>& palette_lane_ids,
    const std::vector<size_t>& used_indices) {
    ReconnectAssignment out;
    out.assignment.assign(project.size(), -1);
    if (new_lanes.empty()) {
        out.error = "Aucune voie lisible sur la U1 reconnectée.";
        return out;
    }
    auto find_lane = [&](const std::string& stable_id) {
        const std::string want = lane_id_suffix(stable_id);
        for (size_t j = 0; j < new_lanes.size(); ++j)
            if (lane_id_suffix(new_lanes[j].stable_id) == want)
                return int(j);
        return -1;
    };
    std::vector<ProjectColor> sub_project;
    std::map<int, int> manual;
    for (size_t k = 0; k < used_indices.size(); ++k) {
        const size_t idx = used_indices[k];
        sub_project.push_back(idx < project.size() ? project[idx]
                                                   : ProjectColor{});
        int lane = -1;
        bool kept_choice = false;
        if (idx < old_assignment.size() && old_assignment[idx] >= 0 &&
            old_assignment[idx] < int(old_lanes.size())) {
            lane = find_lane(old_lanes[old_assignment[idx]].stable_id);
            kept_choice = lane >= 0;
        }
        if (lane < 0 && idx < palette_lane_ids.size() &&
            !palette_lane_ids[idx].empty()) {
            // Rev14: same rule as the opening preselection -- a
            // palette identity whose spool no longer matches the
            // project color/material is a positional leftover, not
            // a choice; fall through to the nearest-spool fill
            // instead of reintroducing the by-position assignment
            // after a reconnect.
            const int palette_lane = find_lane(palette_lane_ids[idx]);
            if (palette_lane >= 0 &&
                palette_identity_is_choice(sub_project[k],
                                           new_lanes[palette_lane]))
                lane = palette_lane;
        }
        if (lane >= 0) {
            manual[int(k)] = lane; // duplicates kept (rev13)
            if (kept_choice)
                ++out.preserved;
        }
    }
    const std::vector<int> sub = assign_colors(sub_project, new_lanes, manual);
    for (size_t k = 0; k < used_indices.size() && k < sub.size(); ++k) {
        if (sub[k] < 0) {
            out.error = "Attribution impossible après reconnexion.";
            out.assignment.assign(project.size(), -1);
            return out;
        }
        if (used_indices[k] < out.assignment.size())
            out.assignment[used_indices[k]] = sub[k];
    }
    out.reassigned = int(used_indices.size()) - out.preserved;
    out.ok = true;
    return out;
}

struct AssignmentCheck {
    bool ok = false;
    std::string error;
    std::vector<int> empty_lanes; // project indexes on a not-ready lane
};

inline AssignmentCheck check_assignment(size_t project_count,
                                        const std::vector<Lane>& lanes,
                                        const std::vector<int>& assignment) {
    AssignmentCheck out;
    if (assignment.size() != project_count) {
        out.error = "attribution incomplète";
        return out;
    }
    for (size_t i = 0; i < assignment.size(); ++i) {
        const int j = assignment[i];
        if (j < 0 || j >= int(lanes.size())) {
            out.error = "voie choisie inconnue pour le filament " +
                        std::to_string(i + 1);
            return out;
        }
        // Rev13: same spool for several colors = allowed, at
        // print time too; only unknown / empty lanes refuse.
        if (!lanes[j].ready) out.empty_lanes.push_back(int(i));
    }
    out.ok = true;
    return out;
}


// Assignment check for the used filaments only: every used filament
// needs a valid lane (rev13: the same spool may serve several used
// filaments); unused filaments must stay -1.
inline AssignmentCheck check_assignment_used(
    size_t project_count, const std::vector<Lane>& lanes,
    const std::vector<int>& assignment,
    const std::vector<size_t>& used_indices) {
    AssignmentCheck out;
    if (assignment.size() != project_count) {
        out.error = "attribution incomplète";
        return out;
    }
    std::vector<bool> is_used(project_count, false);
    for (size_t idx : used_indices) {
        if (idx >= project_count) {
            out.error = "filament utilisé inconnu";
            return out;
        }
        is_used[idx] = true;
    }
    for (size_t i = 0; i < project_count; ++i) {
        const int j = assignment[i];
        if (!is_used[i]) {
            if (j != -1) {
                out.error = "filament non utilisé attribué";
                return out;
            }
            continue;
        }
        if (j < 0 || j >= int(lanes.size())) {
            out.error = "voie choisie inconnue pour le filament " +
                        std::to_string(i + 1);
            return out;
        }
        if (!lanes[j].ready) out.empty_lanes.push_back(int(i));
    }
    out.ok = true;
    return out;
}

// Forced-spool mapping in the printer code's own terms, as the proven
// Pro direct path builds it: Multi {t: ace*4+slot}; Head/Normal keep
// the exact lane descriptor so a feeder target is never confused with
// an ACE spool. Rev13: two filaments on the same spool both appear,
// with the same target. This is the plan handed to the preparation
// step; it is not, by itself, a launch.
inline std::string forced_plan_json(Mode mode, const std::vector<Lane>& lanes,
                                    const std::vector<int>& assignment) {
    std::string out = "{\"mode\":\"";
    out += mode == Mode::Head ? "head" : mode == Mode::Multi ? "multi" : "normal";
    out += "\",\"forced\":{";
    bool first = true;
    for (size_t i = 0; i < assignment.size(); ++i) {
        if (assignment[i] < 0) continue; // unused on this plate
        const Lane& lane = lanes[assignment[i]];
        if (!first) out += ",";
        first = false;
        out += "\"" + std::to_string(i) + "\":";
        if (mode == Mode::Multi && lane.kind == LaneKind::Ace)
            out += std::to_string(lane.unit * kSlotsPerAce + lane.slot);
        else if (lane.kind == LaneKind::Ace)
            out += "{\"kind\":\"ace\",\"ace\":" + std::to_string(lane.unit) +
                   ",\"slot\":" + std::to_string(lane.slot) +
                   ",\"head\":" + std::to_string(lane.head) + "}";
        else
            out += "{\"kind\":\"pin\",\"head\":" + std::to_string(lane.head) + "}";
    }
    out += "}}";
    return out;
}

inline std::string sanitize_upload_name(std::string name) {
    for (char& c : name) {
        const unsigned char u = (unsigned char)c;
        if (u < 0x20 || c == '"' || c == '\\' || c == '/') c = '_';
    }
    if (name.size() > 180) name = name.substr(name.size() - 180);
    if (name.empty()) name = "multiace.gcode";
    return name;
}


// Thumbnail recolor (rev3, completed rev7 after Fabrice real report
// 2026-12-29: "quand je modifie les couleurs avant imprimer ça
// modifie pas totalement, certain marche d'autre non"). Every zone
// of each present filament must take the chosen spool color: flat,
// deep shadow, highlight/specular, anti-aliased edges, pale colors
// (white/beige/grey/black) and close colors (red/orange, blue/teal).
// Background and plate never change.
//
// Why rev3 was partial: fit error cap 36 rejected real rendered
// pixels (gamma/ambient/specular lighting is not exactly
// a*source+b*white), a >= 0.2 excluded deep shadows, and pale
// sources fell into a grey-only branch that misclassified beige and
// white zones. Rev7 classification per opaque, non-background pixel:
//   * saturated source: chromatic direction (pixel minus its grey
//     mean) must align with the source direction (cosine >= 0.88),
//     any shading a in [0.02, 2.6] (deep shadow to highlight);
//   * pale source (white/beige/grey/black): small fit error, tint
//     ordering preserved (warm stays warm, cool stays cool), output
//     by luminance ratio so shading survives;
//   * close colors: lowest score wins (fit error + direction
//     penalty; a mostly-white-term saturated fit is penalized so it
//     cannot steal a beige/white zone).
// Background/plate protection: transparent pixels never change, and
// the near-uniform achromatic region connected to the image border
// (plate/background) is protected by flood fill, so a white/beige
// object zone inside the frame still recolors while the plate does
// not. Pure function on an RGBA buffer with its dimensions.
inline bool parse_hex_color(const std::string& hex, double rgb[3]) {
    if (hex.size() != 7 || hex[0] != '#') return false;
    auto nibble = [](char c) -> int {
        if (c >= '0' && c <= '9') return c - '0';
        if (c >= 'a' && c <= 'f') return c - 'a' + 10;
        if (c >= 'A' && c <= 'F') return c - 'A' + 10;
        return -1;
    };
    for (int k = 0; k < 3; ++k) {
        const int hi = nibble(hex[1 + 2 * k]);
        const int lo = nibble(hex[2 + 2 * k]);
        if (hi < 0 || lo < 0) return false;
        rgb[k] = hi * 16 + lo;
    }
    return true;
}

inline void recolor_rgba(std::vector<uint8_t>& rgba, int width, int height,
                         const std::vector<std::pair<std::string, std::string>>& from_to) {
    struct Pair { double from[3]; double to[3]; };
    std::vector<Pair> pairs;
    for (const auto& ft : from_to) {
        Pair pr;
        if (!parse_hex_color(ft.first, pr.from) ||
            !parse_hex_color(ft.second, pr.to))
            continue;
        bool duplicate = false;
        for (const Pair& kept : pairs)
            if (kept.from[0] == pr.from[0] && kept.from[1] == pr.from[1] &&
                kept.from[2] == pr.from[2])
                duplicate = true; // same source twice: first wins
        // Rev13: two DIFFERENT sources onto the same target color
        // (same spool chosen twice) are both kept, so both zones
        // of the thumbnail take that spool color.
        if (!duplicate)
            pairs.push_back(pr);
    }
    if (pairs.empty() || width <= 0 || height <= 0 ||
        rgba.size() < size_t(width) * size_t(height) * 4)
        return;
    auto chroma = [](const double c[3]) {
        return std::max(c[0], std::max(c[1], c[2])) -
               std::min(c[0], std::min(c[1], c[2]));
    };
    auto luminance = [](const double c[3]) {
        return 0.299 * c[0] + 0.587 * c[1] + 0.114 * c[2];
    };

    // Background/plate mask: flood fill from the border through
    // transparent or near-uniform achromatic pixels close to the
    // border reference color. Saturated object pixels never expand.
    const size_t npix = size_t(width) * size_t(height);
    std::vector<bool> protected_px(npix, false);
    {
        double ref[3] = {0, 0, 0};
        size_t ref_count = 0;
        auto border_pixel = [&](int x, int y) {
            const size_t i = (size_t(y) * width + x) * 4;
            if (rgba[i + 3] < 16) return;
            const double px[3] = {double(rgba[i]), double(rgba[i + 1]),
                                  double(rgba[i + 2])};
            if (chroma(px) <= 22.0) {
                ref[0] += px[0]; ref[1] += px[1]; ref[2] += px[2];
                ++ref_count;
            }
        };
        for (int x = 0; x < width; ++x) {
            border_pixel(x, 0);
            border_pixel(x, height - 1);
        }
        for (int y = 0; y < height; ++y) {
            border_pixel(0, y);
            border_pixel(width - 1, y);
        }
        const bool have_ref = ref_count > 0;
        if (have_ref) {
            ref[0] /= ref_count; ref[1] /= ref_count; ref[2] /= ref_count;
        }
        auto expandable = [&](size_t idx) {
            const size_t i = idx * 4;
            if (rgba[i + 3] < 16) return true;
            if (!have_ref) return false;
            const double px[3] = {double(rgba[i]), double(rgba[i + 1]),
                                  double(rgba[i + 2])};
            if (chroma(px) > 22.0) return false;
            double dist = 0.0;
            for (int c = 0; c < 3; ++c) {
                const double d = px[c] - ref[c];
                dist += d * d;
            }
            return std::sqrt(dist) <= 42.0;
        };
        std::vector<size_t> stack;
        auto seed = [&](int x, int y) {
            const size_t idx = size_t(y) * width + x;
            if (!protected_px[idx] && expandable(idx)) {
                protected_px[idx] = true;
                stack.push_back(idx);
            }
        };
        for (int x = 0; x < width; ++x) { seed(x, 0); seed(x, height - 1); }
        for (int y = 0; y < height; ++y) { seed(0, y); seed(width - 1, y); }
        while (!stack.empty()) {
            const size_t idx = stack.back();
            stack.pop_back();
            const int x = int(idx % size_t(width));
            const int y = int(idx / size_t(width));
            const int dx[4] = {1, -1, 0, 0};
            const int dy[4] = {0, 0, 1, -1};
            for (int dir = 0; dir < 4; ++dir) {
                const int nx = x + dx[dir], ny = y + dy[dir];
                if (nx < 0 || ny < 0 || nx >= width || ny >= height)
                    continue;
                const size_t nidx = size_t(ny) * width + nx;
                if (protected_px[nidx] || !expandable(nidx))
                    continue;
                // Gradual plate gradient yes, sharp object edge no.
                const size_t i = idx * 4, j = nidx * 4;
                if (rgba[i + 3] >= 16 && rgba[j + 3] >= 16) {
                    double step = 0.0;
                    for (int c = 0; c < 3; ++c) {
                        const double d = double(rgba[j + c]) - rgba[i + c];
                        step += d * d;
                    }
                    if (std::sqrt(step) > 20.0)
                        continue;
                }
                protected_px[nidx] = true;
                stack.push_back(nidx);
            }
        }
    }

    for (size_t idx = 0; idx < npix; ++idx) {
        const size_t i = idx * 4;
        if (rgba[i + 3] < 16 || protected_px[idx])
            continue; // transparent background / plate: untouched
        const double px[3] = {double(rgba[i]), double(rgba[i + 1]),
                              double(rgba[i + 2])};
        const double px_mean = (px[0] + px[1] + px[2]) / 3.0;
        const double px_chroma = chroma(px);
        double px_dir[3] = {px[0] - px_mean, px[1] - px_mean,
                            px[2] - px_mean};
        const double px_dir_len = std::sqrt(px_dir[0] * px_dir[0] +
                                            px_dir[1] * px_dir[1] +
                                            px_dir[2] * px_dir[2]);
        int best = -1;
        double best_score = 1e18, best_a = 0.0, best_b = 0.0;
        for (size_t k = 0; k < pairs.size(); ++k) {
            const double* f = pairs[k].from;
            const double f_chroma = chroma(f);
            const double ff = f[0]*f[0] + f[1]*f[1] + f[2]*f[2];
            const double f1 = f[0] + f[1] + f[2];
            const double fp = f[0]*px[0] + f[1]*px[1] + f[2]*px[2];
            const double p1 = px[0] + px[1] + px[2];
            const double det = ff * 3.0 - f1 * f1;
            double a, b;
            if (det > 1.0) {
                a = (fp * 3.0 - f1 * p1) / det;
                b = (ff * p1 - f1 * fp) / det;
            } else {
                a = ff > 1.0 ? fp / ff : 0.0;
                b = px_mean - a * (f1 / 3.0);
            }
            double err = 0.0;
            for (int c = 0; c < 3; ++c) {
                const double d = px[c] - (a * f[c] + b);
                err += d * d;
            }
            err = std::sqrt(err);
            double score;
            if (f_chroma >= 36.0) {
                // Saturated source: direction decides, deep shadow
                // (tiny a) and highlight (large b) included.
                if (px_chroma < 9.0 || px_dir_len < 1.0) continue;
                const double f_mean = f1 / 3.0;
                const double f_dir[3] = {f[0] - f_mean, f[1] - f_mean,
                                         f[2] - f_mean};
                const double f_dir_len = std::sqrt(
                    f_dir[0] * f_dir[0] + f_dir[1] * f_dir[1] +
                    f_dir[2] * f_dir[2]);
                if (f_dir_len < 1.0) continue;
                const double cosine =
                    (px_dir[0] * f_dir[0] + px_dir[1] * f_dir[1] +
                     px_dir[2] * f_dir[2]) / (px_dir_len * f_dir_len);
                if (cosine < 0.88 || a < 0.02 || a > 2.6 ||
                    b < -100.0 || b > 248.0)
                    continue;
                score = err + (1.0 - cosine) * 220.0;
                // Mostly-white fit = weak evidence (beige/white zone
                // must not be stolen by a saturated source).
                if (b > 120.0 && a < 0.35)
                    score += (b - 120.0) * 0.45;
            } else {
                // Pale source: white / beige / grey / black.
                if (err > 58.0 || a < -0.2 || a > 2.4 ||
                    b < -110.0 || b > 248.0)
                    continue;
                const double f_warm = f[0] - f[2];
                const double px_warm = px[0] - px[2];
                if (f_warm >= 12.0 && px_warm < -6.0) continue;
                if (f_warm <= -12.0 && px_warm > 6.0) continue;
                if (std::abs(f_warm) < 12.0 && px_chroma > 40.0) continue;
                score = err + 6.0;
            }
            if (score < best_score) {
                best_score = score; best = int(k); best_a = a; best_b = b;
            }
        }
        if (best < 0)
            continue;
        const Pair& pair = pairs[best];
        double out[3];
        if (chroma(pair.from) >= 36.0) {
            for (int c = 0; c < 3; ++c)
                out[c] = best_a * pair.to[c] + best_b;
        } else {
            // Pale source: luminance-ratio shading toward the target,
            // highlight mixed back toward white.
            const double src_lum = std::max(luminance(pair.from), 32.0);
            const double ratio = std::max(
                0.0, std::min(1.7, luminance(px) / src_lum));
            const double white_mix = std::max(
                0.0, std::min(0.55,
                              (luminance(px) - luminance(pair.from)) /
                                  255.0));
            for (int c = 0; c < 3; ++c)
                out[c] = pair.to[c] * ratio * (1.0 - white_mix) +
                         255.0 * white_mix;
        }
        for (int c = 0; c < 3; ++c)
            rgba[i + c] = uint8_t(
                std::max(0.0, std::min(255.0, out[c] + 0.5)));
    }
}

// Largest valid PNG thumbnail block from a G-code header, as bytes.
// Declared base64 length and PNG dimensions must match the announced
// size, exactly as the proven build 35/39 .ufp fix requires; the
// Moonraker of the U1 looks for /Metadata/thumbnail.png inside a .ufp.
inline std::optional<std::vector<uint8_t>> thumbnail_png_from_gcode_head(
    const std::string& head) {
    auto b64val = [](char c) -> int {
        if (c >= 'A' && c <= 'Z') return c - 'A';
        if (c >= 'a' && c <= 'z') return c - 'a' + 26;
        if (c >= '0' && c <= '9') return c - '0' + 52;
        if (c == '+') return 62;
        if (c == '/') return 63;
        return -1;
    };
    std::optional<std::vector<uint8_t>> best;
    size_t best_area = 0;
    const std::string begin = "; thumbnail begin ";
    size_t pos = 0;
    while ((pos = head.find(begin, pos)) != std::string::npos) {
        size_t p = pos + begin.size();
        auto number = [&]() -> long {
            long v = 0; bool any = false;
            while (p < head.size() && std::isdigit((unsigned char)head[p])) {
                v = v * 10 + (head[p++] - '0'); any = true;
            }
            return any ? v : -1;
        };
        const long w = number();
        if (p >= head.size() || head[p] != 'x') { pos = p; continue; }
        ++p;
        const long h = number();
        if (p >= head.size() || head[p] != ' ') { pos = p; continue; }
        ++p;
        const long declared = number();
        const size_t line_end = head.find('\n', p);
        if (w <= 0 || h <= 0 || declared <= 0 || line_end == std::string::npos) {
            pos = p; continue;
        }
        std::string payload;
        size_t q = line_end + 1;
        bool closed = false;
        while (q < head.size()) {
            const size_t eol = head.find('\n', q);
            if (eol == std::string::npos) break;
            std::string line = head.substr(q, eol - q);
            if (!line.empty() && line.back() == '\r') line.pop_back();
            q = eol + 1;
            if (line.rfind("; thumbnail end", 0) == 0) { closed = true; break; }
            if (line.rfind("; ", 0) != 0) break;
            payload += line.substr(2);
        }
        pos = q;
        if (!closed || long(payload.size()) != declared) continue;
        std::vector<uint8_t> data;
        int acc = 0, bits = 0; bool bad = false;
        for (char c : payload) {
            if (c == '=') break;
            const int v = b64val(c);
            if (v < 0) { bad = true; break; }
            acc = (acc << 6) | v; bits += 6;
            if (bits >= 8) { bits -= 8; data.push_back(uint8_t((acc >> bits) & 0xFF)); }
        }
        if (bad || data.size() < 24) continue;
        static const uint8_t png_sig[8] = {0x89, 'P', 'N', 'G', 0x0D, 0x0A, 0x1A, 0x0A};
        bool sig = true;
        for (int i = 0; i < 8; ++i) sig = sig && data[i] == png_sig[i];
        auto be32 = [&](size_t at) {
            return (uint32_t(data[at]) << 24) | (uint32_t(data[at + 1]) << 16) |
                   (uint32_t(data[at + 2]) << 8) | uint32_t(data[at + 3]);
        };
        if (!sig || be32(16) != uint32_t(w) || be32(20) != uint32_t(h)) continue;
        if (size_t(w) * size_t(h) > best_area) {
            best_area = size_t(w) * size_t(h);
            best = std::move(data);
        }
    }
    return best;
}

inline const char* kUfpModelEntry = "/3D/model.gcode";
inline const char* kUfpThumbnailEntry = "/Metadata/thumbnail.png";


// Rev9 (Fabrice 2026-12-29 22:23: at print launch a message said not
// to close the slicer; he wants a progress bar on the print page and
// the window to close by itself when done). Pure progress logic for
// the direct launch, shared by the dialog (labels, percent, cancel
// allowed) and fed by the runner's progress file (stage + upload
// bytes). No GUI, no network here: the dialog only renders this.
//
// Stages in order: spools (lecture bobines) -> prepare (preparation
// fichier) -> prefs (options) -> upload (envoi, real bytes) ->
// starting (demarrage) -> done. Cancel is only allowed before the
// upload starts: once bytes may have reached the printer, cancelling
// could leave an unknown outcome, so the button is disabled then.
// Percent is stage based, with the upload slice (60..95) driven by
// real sent/total bytes; it never goes backwards (the .ufp
// compression pass reuses the same byte callback before the upload).
enum class PrintStage {
    Idle, Spools, Prepare, Prefs, Upload, Starting, Waiting, Done,
    Failed, Cancelled
};

struct PrintProgress {
    PrintStage stage = PrintStage::Idle;
    int percent = 0;            // 0..100
    std::string label;          // French, shown on the print page
    bool cancel_allowed = false;
};

inline PrintStage print_stage_from_name(const std::string& name) {
    if (name == "spools" || name == "check") return PrintStage::Spools;
    if (name == "prepare") return PrintStage::Prepare;
    if (name == "prefs") return PrintStage::Prefs;
    if (name == "upload") return PrintStage::Upload;
    if (name == "starting" || name == "launch") return PrintStage::Starting;
    if (name == "waiting") return PrintStage::Waiting;
    if (name == "done") return PrintStage::Done;
    if (name == "cancelled") return PrintStage::Cancelled;
    if (name == "failed" || name == "network" ||
        name == "upload_http" || name == "upload_unknown")
        return PrintStage::Failed;
    return PrintStage::Idle;
}

// Rev11 send-without-printing ("envoyer sans imprimer, en attente"):
// same stages and percents, send_only only changes the wording where
// "launched" would be wrong (waiting instead of starting, sent
// waiting instead of launched, nothing sent instead of nothing
// launched). Default false = validated rev9/rev10 labels exactly.
inline PrintProgress print_progress(PrintStage stage,
                                    long long sent = -1,
                                    long long total = -1,
                                    bool send_only = false) {
    PrintProgress out;
    out.stage = stage;
    switch (stage) {
    case PrintStage::Spools:
        out.percent = 10;
        out.label = "Lecture des bobines…";
        out.cancel_allowed = true;
        break;
    case PrintStage::Prepare:
        out.percent = 35;
        out.label = "Préparation du fichier…";
        out.cancel_allowed = true;
        break;
    case PrintStage::Prefs:
        out.percent = 57;
        out.label = "Options de lancement…";
        out.cancel_allowed = true;
        break;
    case PrintStage::Upload: {
        double frac = 0.0;
        if (sent >= 0 && total > 0)
            frac = std::max(0.0, std::min(1.0, double(sent) / double(total)));
        out.percent = 60 + int(35.0 * frac + 0.5);
        out.label = "Envoi du fichier à la U1…";
        out.cancel_allowed = false; // bytes may already be there
        break;
    }
    case PrintStage::Starting:
        out.percent = 97;
        out.label = "Démarrage de l'impression…";
        out.cancel_allowed = false;
        break;
    case PrintStage::Waiting:
        out.percent = 97;
        out.label = "Mise en file MultiACE (Print Hub)…"; // rev16
        out.cancel_allowed = false;
        break;
    case PrintStage::Done:
        out.percent = 100;
        out.label = send_only
            ? "Envoyé sans imprimer : en attente dans la file "
              "MultiACE (Print Hub), lance-le depuis le site "
              "MultiACE ou l'imprimante."
            : "Impression lancée.";
        out.cancel_allowed = false;
        break;
    case PrintStage::Cancelled:
        out.percent = 0;
        out.label = send_only
            ? "Annulé avant envoi : rien n'a été envoyé."
            : "Annulé avant envoi : rien n'a été lancé.";
        out.cancel_allowed = false;
        break;
    case PrintStage::Failed:
        out.percent = 0;
        out.label = send_only ? "Échec de l'envoi."
                              : "Échec du lancement.";
        out.cancel_allowed = false;
        break;
    case PrintStage::Idle:
    default:
        out.percent = 0;
        out.label = "";
        out.cancel_allowed = false;
        break;
    }
    return out;
}

// The bar only moves forward within one launch (compression pass,
// stage re-reads); a fresh launch resets it explicitly.
inline int print_percent_monotonic(int previous, int next) {
    return std::max(0, std::min(100, std::max(previous, next)));
}

// Minimal field extraction from the runner's small JSON files
// (progress + result), written by our own helper only. Strings are
// unescaped (\" \\ \/ \n \r \t \b \f \uXXXX to UTF-8); anything
// unreadable yields empty/false, never a guess.
inline std::string json_string_field(const std::string& text,
                                     const std::string& key) {
    const std::string needle = "\"" + key + "\"";
    size_t pos = text.find(needle);
    if (pos == std::string::npos) return "";
    pos = text.find(':', pos + needle.size());
    if (pos == std::string::npos) return "";
    ++pos;
    while (pos < text.size() &&
           (text[pos] == ' ' || text[pos] == '\t' ||
            text[pos] == '\n' || text[pos] == '\r'))
        ++pos;
    if (pos >= text.size() || text[pos] != '"') return "";
    ++pos;
    std::string out;
    auto hex4 = [&](size_t at) -> int {
        if (at + 4 > text.size()) return -1;
        int v = 0;
        for (int i = 0; i < 4; ++i) {
            const char c = text[at + i];
            v <<= 4;
            if (c >= '0' && c <= '9') v |= c - '0';
            else if (c >= 'a' && c <= 'f') v |= c - 'a' + 10;
            else if (c >= 'A' && c <= 'F') v |= c - 'A' + 10;
            else return -1;
        }
        return v;
    };
    while (pos < text.size() && text[pos] != '"') {
        const char c = text[pos++];
        if (c != '\\' || pos >= text.size()) { out += c; continue; }
        const char esc = text[pos++];
        switch (esc) {
        case 'n': out += '\n'; break;
        case 'r': out += '\r'; break;
        case 't': out += '\t'; break;
        case 'b': out += '\b'; break;
        case 'f': out += '\f'; break;
        case 'u': {
            int cp = hex4(pos);
            if (cp < 0) break;
            pos += 4;
            if (cp >= 0xD800 && cp <= 0xDBFF && pos + 6 <= text.size() &&
                text[pos] == '\\' && text[pos + 1] == 'u') {
                const int lo = hex4(pos + 2);
                if (lo >= 0xDC00 && lo <= 0xDFFF) {
                    cp = 0x10000 + ((cp - 0xD800) << 10) + (lo - 0xDC00);
                    pos += 6;
                }
            }
            if (cp < 0x80) {
                out += char(cp);
            } else if (cp < 0x800) {
                out += char(0xC0 | (cp >> 6));
                out += char(0x80 | (cp & 0x3F));
            } else if (cp < 0x10000) {
                out += char(0xE0 | (cp >> 12));
                out += char(0x80 | ((cp >> 6) & 0x3F));
                out += char(0x80 | (cp & 0x3F));
            } else {
                out += char(0xF0 | (cp >> 18));
                out += char(0x80 | ((cp >> 12) & 0x3F));
                out += char(0x80 | ((cp >> 6) & 0x3F));
                out += char(0x80 | (cp & 0x3F));
            }
            break;
        }
        default: out += esc; break; // \" \\ \/ and anything else
        }
    }
    return out;
}

inline bool json_bool_field(const std::string& text,
                            const std::string& key) {
    const std::string needle = "\"" + key + "\"";
    size_t pos = text.find(needle);
    if (pos == std::string::npos) return false;
    pos = text.find(':', pos + needle.size());
    if (pos == std::string::npos) return false;
    ++pos;
    while (pos < text.size() && (text[pos] == ' ' || text[pos] == '\t'))
        ++pos;
    return text.compare(pos, 4, "true") == 0;
}

inline long long json_int_field(const std::string& text,
                                const std::string& key,
                                long long fallback = -1) {
    const std::string needle = "\"" + key + "\"";
    size_t pos = text.find(needle);
    if (pos == std::string::npos) return fallback;
    pos = text.find(':', pos + needle.size());
    if (pos == std::string::npos) return fallback;
    ++pos;
    while (pos < text.size() && (text[pos] == ' ' || text[pos] == '\t'))
        ++pos;
    bool negative = false;
    if (pos < text.size() && text[pos] == '-') { negative = true; ++pos; }
    long long value = 0;
    bool any = false;
    while (pos < text.size() &&
           std::isdigit((unsigned char)text[pos])) {
        value = value * 10 + (text[pos++] - '0');
        any = true;
    }
    return any ? (negative ? -value : value) : fallback;
}

// Runner progress file: {"stage":"upload","sent":N,"total":M}.
inline std::optional<PrintProgress> parse_progress_json(
        const std::string& text, bool send_only = false) {
    const std::string stage = json_string_field(text, "stage");
    if (stage.empty()) return std::nullopt;
    const PrintStage parsed = print_stage_from_name(stage);
    if (parsed == PrintStage::Idle) return std::nullopt;
    return print_progress(parsed, json_int_field(text, "sent"),
                          json_int_field(text, "total"), send_only);
}

// Runner result file, as the dialog needs it to decide what happens
// next on the print page (close, retry, Preflight fallback, or stop
// without a blind resend).
struct DirectResult {
    bool present = false;       // result file read and parsed
    bool ok = false;
    bool fallback_inbox = false;
    bool print_started = false; // rev11: false on a waiting send
    bool send_only = false;     // rev11: sent without printing
    bool waiting = false;       // rev11: file waiting on the printer
    std::string stage;
    std::string error;
};

inline DirectResult parse_direct_result(const std::string& text) {
    DirectResult out;
    if (text.find("\"ok\"") == std::string::npos) return out;
    out.present = true;
    out.ok = json_bool_field(text, "ok");
    out.fallback_inbox = json_bool_field(text, "fallback_inbox");
    out.print_started = json_bool_field(text, "print_started");
    out.send_only = json_bool_field(text, "send_only");
    out.waiting = json_bool_field(text, "waiting");
    out.stage = json_string_field(text, "stage");
    out.error = json_string_field(text, "error");
    return out;
}

enum class DirectOutcome {
    SuccessClose,        // launched: bar 100%, window closes itself
    CancelledStay,       // cancelled before send: page usable again
    FailureFallback,     // refused before send: Preflight secours offered
    FailureUnknownStop   // outcome unknown: no blind resend from here
};

inline DirectOutcome direct_outcome(const DirectResult& result) {
    if (result.present && result.ok) return DirectOutcome::SuccessClose;
    if (result.stage == "cancelled") return DirectOutcome::CancelledStay;
    if (!result.present) return DirectOutcome::FailureUnknownStop;
    if (result.fallback_inbox) return DirectOutcome::FailureFallback;
    // No fallback means the file may have arrived / started: the
    // runner only clears fallback_inbox for upload_unknown and
    // launch failures, never for a clean pre-send refusal.
    return DirectOutcome::FailureUnknownStop;
}

} // namespace multiace

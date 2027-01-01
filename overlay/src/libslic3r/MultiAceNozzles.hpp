#pragma once
// SnapMultiACE rev46 (separate version, base rev37 Release):
// mixed nozzle sizes on the U1, size only. Feature copied /
// adapted from FOrcaSlicer (jiyang1018/FOrcaSlicer,
// https://github.com/jiyang1018/FOrcaSlicer, AGPL-3.0: one
// nozzle size per head, per-nozzle tabs, stored per-head
// choice) and Snorca MultiAce (Mnemonic3D/Snorca-MultiAce,
// https://github.com/Mnemonic3D/Snorca-MultiAce, AGPL-3.0:
// filament-to-nozzle map and per-nozzle slot grid, itself
// built on FOrcaSlicer). Credits kept here and in
// NOTICE-MULTIACE.md; this file is AGPL-3.0 like the rest of
// SnapMultiACE, source in the test zip. No Snorca Companion
// SSH printer patch is used or needed. ACE colours/lanes
// stay exactly as MultiACE Sync recorded them (rev37).
// Logic first prepared as rev40+rev44+rev45, regrouped here
// alone on the rev37 base (no cost/device changes).
// size only. Pure logic, no GUI, no network, no printer setting
// touched. The stock slicer forces one diameter for the four
// toolheads (changing one nozzle tab syncs the other three and
// selects the matching uniform printer preset, and a printer
// reporting mixed diameters is refused with "select one nozzle
// for this print"). Here each head T1..T4 keeps its own size,
// chosen before slicing; nothing else is changed (no process,
// filament, layer-height or temperature setting is rewritten).
//
// The slicing engine indexes nozzle_diameter by filament, not by
// head, and falls back to the first value past the end of the
// vector. With ACE lanes the palette holds more filaments than
// heads, so the composed print config expands the four head
// sizes to one diameter per filament, each filament taking the
// size of the head its lane is wired to (lane head recorded at
// MultiACE Sync time). When a lane head is unknown (project
// synced before rev40, never re-synced) and the sizes are mixed,
// no diameter is guessed: the expansion refuses and the caller
// keeps the stock vector, the GUI telling the user to re-run
// MultiACE Sync before slicing.
//
// Rev45 (Fabrice: size back to 0.4 after slicing; do like
// FOrcaSlicer, AGPL-3.0, where the per-head choice is stored
// and survives restart / printer switch): the four head sizes
// are PERSISTED per head, not only written into the edited
// printer preset. That edited preset is unsaved dirty state:
// any preset reload (slicing included) restored the stock
// uniform 0.4 preset and the chosen sizes were lost. Now the
// sizes live in two stores the GUI keeps in sync on every
// change and re-applies on every read (Prepare T1..T4 tabs,
// Buses tab, composed print config): the project itself
// (multiace_nozzle_diameter, saved in the 3MF, travels with
// it) and the app config (multiace/nozzle_sizes_t1_t4,
// survives restart and a new project, like FOrca's stored
// profile choice; idea adapted, no FOrca code copied). ACE
// colours are untouched: lane heads / colours keep coming
// from MultiACE Sync exactly as in rev40/rev44.

#include <array>
#include <cmath>
#include <cstdlib>
#include <optional>
#include <stdexcept>
#include <string>
#include <vector>

namespace multiace {

// The four U1 nozzle sizes, as offered by the stock diameter
// combos and the printer itself.
inline constexpr std::array<double, 4> kNozzleSizes{{0.2, 0.4, 0.6, 0.8}};
inline constexpr double kDefaultNozzleSize = 0.4;

// Snap a diameter to one of the four U1 sizes (tolerance covers
// "0.40" round-trips and printer reports). Anything else is not
// a U1 nozzle size and is refused, never rounded into one.
inline std::optional<double> snap_nozzle_size(double value)
{
    for (double size : kNozzleSizes)
        if (std::abs(value - size) < 0.001)
            return size;
    return std::nullopt;
}

// Parse a diameter as written by the stock combos and the
// printer: "0.4", "0.4mm", " 0.40 mm ". Refuses anything that is
// not exactly one U1 size.
inline std::optional<double> parse_nozzle_size(const std::string& text)
{
    const size_t begin = text.find_first_not_of(" \t");
    if (begin == std::string::npos)
        return std::nullopt;
    const char* start = text.c_str() + begin;
    char* end = nullptr;
    const double value = std::strtod(start, &end);
    if (end == start)
        return std::nullopt;
    std::string rest(end);
    const size_t rest_begin = rest.find_first_not_of(" \t");
    rest = rest_begin == std::string::npos ? std::string()
                                           : rest.substr(rest_begin);
    const size_t rest_end = rest.find_last_not_of(" \t");
    rest = rest_end == std::string::npos
               ? std::string()
               : rest.substr(0, rest_end + 1);
    if (!rest.empty() && rest != "mm" && rest != "MM")
        return std::nullopt;
    return snap_nozzle_size(value);
}

// "0.4" -- the form the stock combos show as "0.4mm" and the
// printer_variant values use.
inline std::string format_nozzle_size(double value)
{
    const auto size = snap_nozzle_size(value);
    if (!size)
        throw std::invalid_argument("not a U1 nozzle size");
    // One decimal, exact for the four sizes.
    std::string out = "0.";
    out += char('0' + int(std::lround(*size * 10.0)) % 10);
    return out;
}

// The four head sizes from a printer config nozzle_diameter
// vector. A short vector (uniform preset stored once, legacy
// project) pads with its first size; an empty or unreadable one
// falls back to 0.4 everywhere. Values past the fourth head are
// a per-filament expansion, not head sizes, and are ignored.
inline std::array<double, 4> head_nozzle_sizes(
    const std::vector<double>& config_values)
{
    std::array<double, 4> sizes;
    sizes.fill(kDefaultNozzleSize);
    std::optional<double> first;
    for (size_t i = 0; i < config_values.size() && i < sizes.size(); ++i) {
        if (auto size = snap_nozzle_size(config_values[i])) {
            sizes[i] = *size;
            if (!first)
                first = size;
        }
    }
    if (first) {
        for (size_t i = config_values.size(); i < sizes.size(); ++i)
            sizes[i] = *first;
    }
    return sizes;
}

inline bool mixed_nozzle_sizes(const std::array<double, 4>& sizes)
{
    for (size_t i = 1; i < sizes.size(); ++i)
        if (sizes[i] != sizes[0])
            return true;
    return false;
}

// Change ONE head's size, the other three untouched. This is
// the whole user gesture: T1..T4, size only, before slicing.
inline std::array<double, 4> set_head_nozzle_size(
    std::array<double, 4> sizes, int head, double size)
{
    if (head < 0 || head >= 4)
        throw std::invalid_argument("head out of range");
    const auto snapped = snap_nozzle_size(size);
    if (!snapped)
        throw std::invalid_argument("not a U1 nozzle size");
    sizes[size_t(head)] = *snapped;
    return sizes;
}


// ------------------------------------------------------------------
// Rev45: persisted head sizes (see header). Pure logic only:
// the GUI owns the two stores, this decides what wins.
// ------------------------------------------------------------------

// A persisted vector is valid only as exactly four U1 sizes.
// The project option defaults to {0,0,0,0} = never set, and a
// short / unreadable vector is never padded into a guess.
inline std::optional<std::array<double, 4>> persisted_nozzle_sizes(
    const std::vector<double>& values)
{
    if (values.size() != 4)
        return std::nullopt;
    std::array<double, 4> sizes;
    for (size_t i = 0; i < sizes.size(); ++i) {
        const auto size = snap_nozzle_size(values[i]);
        if (!size)
            return std::nullopt;
        sizes[i] = *size;
    }
    return sizes;
}

// App-config form: "0.2,0.4,0.6,0.8" (T1,T2,T3,T4).
inline std::string serialize_nozzle_sizes(
    const std::array<double, 4>& sizes)
{
    std::string out;
    for (size_t i = 0; i < sizes.size(); ++i) {
        if (i)
            out += ",";
        out += format_nozzle_size(sizes[i]);
    }
    return out;
}

// Strict inverse of serialize_nozzle_sizes (separators , ; or
// space, optional "mm" per value). Anything else = no stored
// sizes, never a partial guess.
inline std::optional<std::array<double, 4>> parse_nozzle_sizes(
    const std::string& text)
{
    std::vector<double> values;
    std::string token;
    auto flush = [&]() -> bool {
        const size_t begin = token.find_first_not_of(" \t");
        if (begin == std::string::npos) {
            token.clear();
            return true; // empty gap between separators
        }
        const auto size = parse_nozzle_size(token);
        token.clear();
        if (!size)
            return false;
        values.push_back(*size);
        return true;
    };
    for (char c : text) {
        if (c == ',' || c == ';') {
            if (!flush())
                return std::nullopt;
        } else {
            token += c;
        }
    }
    if (!flush())
        return std::nullopt;
    return persisted_nozzle_sizes(values);
}

enum class NozzleSizeSource {
    Project, // saved in the project (3MF): wins, travels with it
    App,     // remembered in the app config: survives restart
    Preset,  // nothing persisted yet: stock preset diameters
};

struct ResolvedNozzleSizes {
    std::array<double, 4> sizes{{kDefaultNozzleSize, kDefaultNozzleSize,
                                 kDefaultNozzleSize, kDefaultNozzleSize}};
    NozzleSizeSource source = NozzleSizeSource::Preset;
    // True when a persisted store exists: the caller must
    // re-apply these sizes over the (possibly reloaded, stock
    // 0.4) edited preset instead of trusting it. This is the
    // rev45 fix for "back to 0.4 after slicing".
    bool persisted = false;
};

// Resolution order: project, then app config, then the preset
// vector as before rev45 (uniform stored once pads, empty
// falls back to 0.4). A persisted choice therefore survives
// slicing, a preset reload, a restart and a new project, and
// is changed only where it is shown: Buses / Prepare T1..T4
// (or a printer nozzle sync reporting readable sizes).
inline ResolvedNozzleSizes resolve_nozzle_sizes(
    const std::vector<double>& project_values,
    const std::string& app_text,
    const std::vector<double>& preset_values)
{
    ResolvedNozzleSizes out;
    if (const auto project = persisted_nozzle_sizes(project_values)) {
        out.sizes = *project;
        out.source = NozzleSizeSource::Project;
        out.persisted = true;
        return out;
    }
    if (const auto app = parse_nozzle_sizes(app_text)) {
        out.sizes = *app;
        out.source = NozzleSizeSource::App;
        out.persisted = true;
        return out;
    }
    out.sizes = head_nozzle_sizes(preset_values);
    return out;
}

// Head of a lane from its stable identity alone. Only an
// original feeder ("<printer>|EXTERNAL:<head>") names its head;
// an ACE lane's head depends on the wiring (Multi slot = head,
// Head unit = its wired head), which the identity does not
// carry, so it stays unknown here and is recorded at Sync time
// instead (multiace_lane_head). -1 = unknown, never guessed.
inline int lane_head_from_id(const std::string& stable_id)
{
    const std::string marker = "|EXTERNAL:";
    const size_t at = stable_id.rfind(marker);
    if (at == std::string::npos)
        return -1;
    const std::string tail = stable_id.substr(at + marker.size());
    if (tail.size() != 1 || tail[0] < '0' || tail[0] > '3')
        return -1;
    return tail[0] - '0';
}

// Effective head per palette row: the head recorded at Sync
// time when present, else the feeder identity, else unknown.
inline std::vector<int> effective_lane_heads(
    const std::vector<std::string>& lane_ids,
    const std::vector<int>& lane_heads, size_t filament_count)
{
    std::vector<int> heads(filament_count, -1);
    for (size_t i = 0; i < filament_count; ++i) {
        if (i < lane_heads.size() && lane_heads[i] >= 0 &&
            lane_heads[i] < 4)
            heads[i] = lane_heads[i];
        else if (i < lane_ids.size())
            heads[i] = lane_head_from_id(lane_ids[i]);
    }
    return heads;
}

// One nozzle diameter per filament for the composed print
// config: each filament takes the size of the head that will
// print it. Rows without a known lane head are the first four
// filaments = T1..T4 themselves (Normal / no sync yet). Past
// the fourth filament an unknown head with mixed sizes refuses
// (nullopt): slicing those lanes at a guessed size is exactly
// the silent wrong-width print this feature must not produce.
// Uniform sizes expand trivially, known heads or not.
inline std::optional<std::vector<double>> filament_nozzle_diameters(
    const std::array<double, 4>& head_sizes,
    const std::vector<int>& lane_heads, size_t filament_count)
{
    std::vector<double> diameters;
    diameters.reserve(filament_count);
    const bool mixed = mixed_nozzle_sizes(head_sizes);
    for (size_t i = 0; i < filament_count; ++i) {
        int head = i < lane_heads.size() ? lane_heads[i] : -1;
        if (head < 0 && i < head_sizes.size())
            head = int(i);
        if (head < 0 || head >= 4) {
            if (mixed)
                return std::nullopt;
            head = 0;
        }
        diameters.push_back(head_sizes[size_t(head)]);
    }
    return diameters;
}

// ------------------------------------------------------------------
// Rev44: "Buses" tab view model, like FOrcaSlicer
// (jiyang1018/FOrcaSlicer, AGPL-3.0: per-nozzle tabs on the U1).
// Idea adapted, no FOrca code copied, and size only here: no
// per-nozzle line width/speed, no outer/inner wall split (rev40
// rule kept). The tab shows, per head T1..T4, its size AND the
// colours/filaments affected to that head, so the assignment is
// visible before slicing instead of hidden in the palette order.
// A filament past T4 whose lane head is unknown is listed as
// unknown, never silently affected to a head.
// ------------------------------------------------------------------

struct NozzleTabFilament {
    int index = -1;        // 0-based palette row
    std::string color;     // "#RRGGBB" uppercase, empty = unknown
};

struct NozzleTabHead {
    int head = -1;         // 0..3 (T1..T4)
    double size = kDefaultNozzleSize;
    std::vector<NozzleTabFilament> filaments;
};

struct NozzleTabView {
    std::array<NozzleTabHead, 4> heads;
    std::vector<NozzleTabFilament> unknown; // head not recorded
    bool mixed = false;
};

// "#rrggbb" / "#RRGGBBAA" -> "#RRGGBB" uppercase. Anything else
// is unknown (empty), never invented.
inline std::string normalize_filament_color(const std::string& text)
{
    if ((text.size() != 7 && text.size() != 9) || text[0] != '#')
        return std::string();
    std::string out = "#";
    for (size_t i = 1; i < 7; ++i) {
        const char c = text[i];
        if (c >= '0' && c <= '9')
            out += c;
        else if (c >= 'a' && c <= 'f')
            out += char(c - 'a' + 'A');
        else if (c >= 'A' && c <= 'F')
            out += c;
        else
            return std::string();
    }
    if (text.size() == 9) { // alpha must still be hex
        for (size_t i = 7; i < 9; ++i) {
            const char c = text[i];
            const bool hex = (c >= '0' && c <= '9') ||
                             (c >= 'a' && c <= 'f') ||
                             (c >= 'A' && c <= 'F');
            if (!hex)
                return std::string();
        }
    }
    return out;
}

// "T1 - 0.4 mm" card title (ASCII dash: GUI adds its own text).
inline std::string nozzle_tab_head_label(int head, double size)
{
    if (head < 0 || head >= 4)
        throw std::invalid_argument("head out of range");
    return "T" + std::to_string(head + 1) + " - " +
           format_nozzle_size(size) + " mm";
}

// Group every palette filament under the head that will print
// it. lane_heads is the effective head per row (recorded at
// Sync / feeder identity, -1 unknown); rows 1..4 without a
// recorded head are T1..T4 themselves (Normal / no sync yet),
// exactly like filament_nozzle_diameters. Past T4, unknown
// stays unknown and visible as such.
inline NozzleTabView nozzle_tab_view(
    const std::array<double, 4>& head_sizes,
    const std::vector<int>& lane_heads, size_t filament_count,
    const std::vector<std::string>& filament_colors)
{
    NozzleTabView view;
    view.mixed = mixed_nozzle_sizes(head_sizes);
    for (int head = 0; head < 4; ++head) {
        view.heads[size_t(head)].head = head;
        view.heads[size_t(head)].size = head_sizes[size_t(head)];
    }
    for (size_t i = 0; i < filament_count; ++i) {
        NozzleTabFilament filament;
        filament.index = int(i);
        if (i < filament_colors.size())
            filament.color = normalize_filament_color(filament_colors[i]);
        int head = i < lane_heads.size() ? lane_heads[i] : -1;
        if (head < 0 && i < head_sizes.size())
            head = int(i);
        if (head >= 0 && head < 4)
            view.heads[size_t(head)].filaments.push_back(filament);
        else
            view.unknown.push_back(filament);
    }
    return view;
}

} // namespace multiace

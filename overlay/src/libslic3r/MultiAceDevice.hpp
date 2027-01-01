#pragma once
// MultiACE durable rev8+rev10 pure logic: (1) single-block compact layout
// plans for the Sync and direct-print windows (Fabrice 2026-12-29:
// whole window visible on his laptop, scrolling only as a fallback
// for small screens / many colors), and (2) Device-tab ACE panel
// commands, mirroring the field-proven U1 Home Android contracts
// (slot-override label, ACE_LOAD_HEAD / ACE_UNLOAD_HEAD, ACE_DRY /
// ACE_STOP_DRYING, ACE_SPOOL_SET weight, MULTIACE_REFRESH_OVERRIDES).
// No network, no GUI, no multiACE/firmware setting touched: commands
// are the stock multiACE user controls only, sent after explicit
// confirmation in the GUI. No code copied from any other slicer.
#include "MultiAceState.hpp"

#include <algorithm>
#include <array>
#include <cctype>
#include <cmath>
#include <initializer_list>
#include <optional>
#include <stdexcept>
#include <string>
#include <vector>

namespace multiace {

// ------------------------------------------------------------------
// Compact single-block layout plans (all sizes in DIP, i.e. already
// scaled by the GUI through FromDIP). The GUI must use these exact
// heights for the big blocks so est_height stays honest: when
// fits == true the whole dialog content is visible with no
// scrolling; when false the GUI keeps its scroll fallback.
// ------------------------------------------------------------------
struct CompactPlan {
    int columns = 2;    // filament cards per row
    int thumb = 150;    // model thumbnail side
    int card_h = 58;    // one filament card: swatch row + menu
    int choice_h = 34;  // spool menu height inside a card
    int swatch = 20;    // color swatch side (readable, rev9 reduced)
    int choice_w = 164; // minimum spool menu / card width
    int gap = 8;
    int button_h = 46;  // main action buttons row
    int font_delta = 0; // added to the dialog base font
    int est_height = 0; // estimated whole content height (honest)
    int est_width = 0;  // estimated whole content width
    bool fits = false;  // est fits the available area, no scrolling
};

namespace detail {
inline int ceil_div(int a, int b) { return b <= 0 ? 0 : (a + b - 1) / b; }
} // namespace detail

// Rev9 (Fabrice 2026-12-29 22:32, real photo print window 8 colors:
// top cut, still scrolling, "reduce the color displays"): cards are
// ONE compact header row (swatch + number/material/grams) over the
// spool menu -- the old rev8 card stacked a full color band, a big
// swatch row AND the menu, while the plan only budgeted card_h for
// part of it, so est_height lied and the window scrolled. The plans
// below budget every real block (titles, paddings, printer visual,
// options, note, buttons, safety margin) and search tier x columns
// for the largest readable layout that fits BOTH dimensions.
// Readability floor: swatch >= 20, menu >= 30 high (32 in the
// common 8-color case), buttons >= 42.
struct CompactTier {
    int thumb, choice_h, swatch, choice_w, gap, button_h, font;
};

// Sync window: tabs + status header, then ONE main row (filament
// cards left, Original/Mapped thumbnails + plate navigation right),
// one note, buttons. Models beside the cards = one visible block.
inline CompactPlan sync_compact_plan(int avail_w, int avail_h, int colors) {
    colors = std::max(colors, 1);
    const CompactTier tiers[] = {{240, 40, 26, 176, 10, 52, 1},
                                 {205, 38, 24, 172, 9, 50, 1},
                                 {175, 36, 22, 168, 8, 48, 0},
                                 {150, 34, 22, 164, 8, 46, 0},
                                 {128, 32, 20, 160, 7, 46, 0},
                                 {110, 32, 20, 158, 6, 44, 0},
                                 {96, 30, 20, 156, 6, 42, 0}};
    CompactPlan best;
    for (size_t ti = 0; ti < sizeof(tiers) / sizeof(tiers[0]); ++ti) {
        const CompactTier& t = tiers[ti];
        const bool last_tier = ti + 1 == sizeof(tiers) / sizeof(tiers[0]);
        const int card_h = t.swatch + 4 + t.choice_h;
        for (int columns : {4, 3, 2, 1}) {
            if (columns > colors) continue;
            if (colors <= 4 && columns > 2) continue;
            if (colors <= 2 && columns > colors) continue;
            const int rows = detail::ceil_div(colors, columns);
            const int header = 84; // tabs row + status line
            const int cards_h = 26 + rows * card_h +
                                (rows - 1) * t.gap + 16;
            // Note sits under the plate navigation (right column),
            // so it only costs height when the models side is the
            // taller one.
            const int models_h = 26 + t.thumb + 46 + 16 + 36;
            const int est_h = header + std::max(cards_h, models_h) +
                              t.button_h + 24 + 16;
            const int est_w = columns * t.choice_w +
                              (columns - 1) * t.gap + 2 * t.thumb + 64;
            CompactPlan plan;
            plan.columns = columns;
            plan.thumb = t.thumb;
            plan.card_h = card_h;
            plan.choice_h = t.choice_h;
            plan.swatch = t.swatch;
            plan.choice_w = t.choice_w;
            plan.gap = t.gap;
            plan.button_h = t.button_h;
            plan.font_delta = t.font;
            plan.est_height = est_h;
            plan.est_width = est_w;
            plan.fits = est_h <= avail_h && est_w <= avail_w;
            if (last_tier && (columns == 2 || colors == 1))
                best = plan; // fallback: smallest tier (scroll)
            if (plan.fits)
                return plan; // largest tier that fits entirely
        }
    }
    return best; // fits == false: scroll fallback, never cut
}

// Direct-print window: Model left, Printer + Print Preferences
// stacked right, compact filament cards below, Imprimer always
// visible. The right stack (printer visual + options + note) is
// budgeted at its real height, not just the thumbnail height.
inline CompactPlan print_compact_plan(int avail_w, int avail_h, int colors) {
    colors = std::max(colors, 1);
    const CompactTier tiers[] = {{200, 40, 26, 176, 10, 54, 1},
                                 {175, 38, 24, 172, 9, 52, 1},
                                 {152, 36, 22, 168, 8, 50, 0},
                                 {132, 34, 22, 164, 8, 48, 0},
                                 {114, 32, 20, 160, 7, 46, 0},
                                 {98, 32, 20, 158, 6, 44, 0},
                                 {84, 30, 20, 156, 6, 42, 0}};
    CompactPlan best;
    for (size_t ti = 0; ti < sizeof(tiers) / sizeof(tiers[0]); ++ti) {
        const CompactTier& t = tiers[ti];
        const bool last_tier = ti + 1 == sizeof(tiers) / sizeof(tiers[0]);
        const int card_h = t.swatch + 4 + t.choice_h;
        const int visual_h = std::min(t.thumb * 62 / 100, 110);
        for (int columns : {4, 3, 2, 1}) {
            if (columns > colors) continue;
            const int rows = detail::ceil_div(colors, columns);
            // Rev42: tariffs moved elsewhere (MultiACE tab
            // bar + Help menu), so the Model card is back to
            // thumbnail + infos only, cost on the existing
            // matiere line (no extra line, no extra row):
            // infos (name + time + matiere/cout) 96, and
            // 8 colors fit the 886x461 laptop, 16 colors the
            // 1069x558 one, no scroll, as in rev40.
            const int model_h = 26 + std::max(t.thumb, 96) + 12;
            // Printer card + options card (no note line in rev9:
            // the direct/Preflight wording lives on the buttons).
            // Rev12: Select Printer also carries the connection
            // status line and the Reconnecter button beside the U1
            // image / name, budgeted at 62 DIP (name + status +
            // padding) so the card never grows past the plan: the
            // button sits in that same row, no extra height, and
            // 8/16 colors still fit the laptop without scrolling.
            const int right_h = (26 + std::max(visual_h, 62) + 12) +
                                (26 + 34 + 6);
            const int top_row = std::max(model_h, right_h);
            const int cards_h = 26 + rows * card_h +
                                (rows - 1) * t.gap + 10;
            const int est_h = top_row + cards_h + t.button_h + 16 + 16;
            const int est_w = columns * t.choice_w +
                              (columns - 1) * t.gap + 40;
            CompactPlan plan;
            plan.columns = columns;
            plan.thumb = t.thumb;
            plan.card_h = card_h;
            plan.choice_h = t.choice_h;
            plan.swatch = t.swatch;
            plan.choice_w = t.choice_w;
            plan.gap = t.gap;
            plan.button_h = t.button_h;
            plan.font_delta = t.font;
            plan.est_height = est_h;
            plan.est_width = est_w;
            plan.fits = est_h <= avail_h && est_w <= avail_w;
            if (last_tier && (columns == 2 || colors == 1))
                best = plan;
            if (plan.fits)
                return plan;
        }
    }
    return best;
}

// ------------------------------------------------------------------
// Device panel: what is loaded / actually printing. Only the spool
// really feeding a running print rotates in the GUI; a merely loaded
// spool gets the green frame, nothing rotates when idle or unknown.
// ------------------------------------------------------------------
struct DeviceView {
    ParsedState parsed;
    std::vector<int> loaded_lanes; // lane indices loaded on a head
    int active_lane = -1;          // lane actually printing, -1 unknown
    bool printing = false;
    bool paused = false; // rev43: attached head frozen, Android pause
    bool swap_in_progress = false;
    std::vector<bool> dryer_active; // per ACE unit index 0..3
    // Rev10 (Fabrice 2026-12-30, "comme application"): Android
    // dryerRow state per ACE + loaded head per lane for T badges.
    std::vector<bool> dryer_known;       // dryer state reported
    std::vector<double> dryer_temp_c;    // NaN when unknown
    std::vector<double> dryer_target_c;  // NaN when unknown
    std::vector<double> dryer_remaining_s; // -1 when unknown
    std::vector<double> humidity_pct;    // NaN when unknown
    std::vector<double> ace_temp_c;      // NaN when unknown
    std::vector<int> loaded_head;        // per lane, -1 not loaded
};

// Rev10 exact Android AcePhotoLogic geometry (ace_photo 1160x750,
// drawn 400x258 per ACE in MultiAceProLiveView): same bay/spool
// fractions, same touch boundaries, same printer image aspect
// (u1_photo 856x701). The GUI must use these, not approximations.
inline constexpr double kAcePhotoAspect = 258.0 / 400.0; // h / w
inline constexpr double kPrinterAspect = 701.0 / 856.0;  // h / w
inline constexpr double kBayLeft[4] = {0.102, 0.318, 0.532, 0.722};
inline constexpr double kBayRight[4] = {0.312, 0.518, 0.716, 0.900};
inline constexpr double kBayTop = 0.105;
inline constexpr double kBayBottom = 0.502;
inline constexpr double kSpoolLeft[4] = {0.132, 0.345, 0.552, 0.730};
inline constexpr double kSpoolRight[4] = {0.290, 0.465, 0.690, 0.868};
inline constexpr double kSpoolTop = 0.165;
inline constexpr double kSpoolBottom = 0.497;
inline constexpr double kSpoolCenterX[4] = {0.211, 0.405, 0.621, 0.799};
// Android slotAt(): whole bay + label, boundaries between centers.
inline int ace_slot_at(double fraction_x, double fraction_y) {
    if (fraction_y < 0.06 || fraction_y > 0.60 || fraction_x < 0.06 ||
        fraction_x > 0.94)
        return -1;
    if (fraction_x < 0.308) return 0;
    if (fraction_x < 0.513) return 1;
    if (fraction_x < 0.710) return 2;
    return 3;
}
// Android inAction(): only the active head's spool, only printing.
inline bool spool_in_action(int head_fed, bool print_active,
                            int active_head) {
    return print_active && head_fed >= 0 && head_fed == active_head;
}
// Android dryerRow button: separate per ACE, stop when active.
inline const char* dryer_button_label(bool known, bool active) {
    return known && active ? "Arrêter" : "Sécher";
}

// Rev42 (Fabrice: "Appareil ACE comme Android memes images"):
// exact Android MultiAceProLiveView sprite crops in
// multiace_live_original.jpg (945x1215, the same file the
// Android app ships, bundled as-is), head/white geometry in
// the 725x594 printer space, and the Android origin panel
// geometry (MultiAceProLayoutLogic.originPanelPlacement +
// originSpoolGeometry, extraVirtual = 0 on the desktop).
// The GUI must use these, not approximations.
inline constexpr int kHeadSpriteRect[4][4] = {
    {232, 788, 338, 928}, {330, 788, 436, 928},
    {408, 788, 518, 928}, {520, 788, 626, 928}};
inline constexpr int kWhiteSpriteRect[4] = {408, 852, 518, 1018};
inline constexpr double kWhiteRect[4] = {316, 95, 408, 233};
inline constexpr double kWhiteHomeX = 375.0 - (408.0 - 316.0) / 2.0;
inline constexpr double kHeadTopY = 16.0;
inline constexpr double kHeadCenters[4] = {251, 316, 381, 452};

// Origin panel {x, y, width, height} in the 945 virtual
// space, or nullopt when Android shows none (0 or 4 ACE).
inline std::optional<std::array<double, 4>> origin_panel_placement(
    int ace_count) {
    switch (ace_count) {
    case 1: return std::array<double, 4>{42, 62, 408, 378};
    case 2: return std::array<double, 4>{42, 62, 180, 378};
    case 3: return std::array<double, 4>{42, 54, 180, 537};
    default: return std::nullopt;
    }
}

struct OriginSpoolGeometry {
    double cx, cy, w, h, label_cx, label_cy;
};

// One origin spool, Android originSpoolGeometry exactly:
// 1 ACE = vertical spools side by side in the wide panel,
// 2 ACE = narrower, 3 ACE = one big vertical spool.
inline std::optional<OriginSpoolGeometry> origin_spool_geometry(
    int ace_count, int index, int count) {
    const auto panel = origin_panel_placement(ace_count);
    if (!panel || index < 0 || count < 1 || index >= count)
        return std::nullopt;
    const double px = (*panel)[0], py = (*panel)[1];
    const double pw = (*panel)[2];
    if (ace_count == 1) {
        const double cell_w = pw / count;
        const double cx = px + cell_w * (index + 0.5);
        return OriginSpoolGeometry{cx, py + 188,
                                   std::min(104.0, cell_w - 24),
                                   216, cx, py + 332};
    }
    if (ace_count == 2) {
        const double cell_w = pw / count;
        const double cx = px + cell_w * (index + 0.5);
        return OriginSpoolGeometry{cx, py + 188,
                                   std::min(76.0, cell_w - 14),
                                   216, cx, py + 332};
    }
    const double cx = px + pw / 2;
    return OriginSpoolGeometry{cx, py + 262, 104, 360, cx,
                               py + 486};
}

// Rev43 (Fabrice: "animation Android exacte Appareil bobine
// bon sens tetes bougent imprimante dessous meme page"):
// the exact U1 Home Android choreography
// (MultiAceProLiveView.headPositions / drawSpool /
// drawOriginSpoolVertical, NormalHeadsLiveView same), as pure
// functions of time so the GUI only draws. The current Device
// page is kept as-is (stock page beside, ACE above, printer
// below on the same panel); only the motion becomes Android's:
// the white shuttle slides to the active head (1.45 s,
// smoothstep, 4-unit lift), takes it (active head hidden
// behind the white), comes back to centre (1.2 s), then
// oscillates left/right with pauses at the ends
// (amp * sign(sin) * |sin|^0.72) while the one spool really
// feeding turns in the Android direction: stripes travel
// left-to-right (+x, offset grows with t) and the ACE hub
// spokes rotate clockwise on screen (angle grows, y down).
// Paused = attached at centre, immobile, nothing turns
// (Android pause). Idle/unknown head = white at home, head 3
// hidden behind it, nothing moves.
inline constexpr int kAnimFrameMs = 16; // Android FRAME_MS
inline constexpr double kAttachSeconds = 1.45;
inline constexpr double kReturnSeconds = 1.2;

struct HeadAnimPositions {
    double black_x = 0, black_y = 0;   // taken head (hidden)
    double white_x = kWhiteHomeX;      // white shuttle
    double white_y = kWhiteRect[1];
    bool attached = false;             // white has taken the head
};

inline HeadAnimPositions head_anim_positions(int head,
                                             double elapsed_s,
                                             bool swap,
                                             bool command_busy,
                                             bool paused) {
    HeadAnimPositions pos;
    if (head < 0 || head > 3)
        return pos; // white at home, nothing attached
    const double black_home_x = kHeadCenters[head] - 30.0;
    const double white_pick_x =
        kHeadCenters[head] - (kWhiteRect[2] - kWhiteRect[0]) / 2.0;
    const double white_centre_x = kWhiteHomeX;
    const double black_centre_x = white_centre_x + 19.0;
    if (paused) {
        pos.black_x = black_centre_x;
        pos.black_y = kHeadTopY;
        pos.white_x = white_centre_x;
        pos.white_y = kWhiteRect[1];
        pos.attached = true;
        return pos;
    }
    const double elapsed = std::max(0.0, elapsed_s);
    const double p = std::min(1.0, elapsed / kAttachSeconds);
    const double e = p * p * (3.0 - 2.0 * p); // smoothstep
    if (p < 1.0) {
        pos.black_x = black_home_x;
        pos.black_y = kHeadTopY;
        pos.white_x = kWhiteHomeX + (white_pick_x - kWhiteHomeX) * e;
        pos.white_y = kWhiteRect[1] -
                      4.0 * std::sin(3.141592653589793 * p);
        return pos; // not attached yet
    }
    pos.attached = true;
    const double q =
        std::min(1.0, (elapsed - kAttachSeconds) / kReturnSeconds);
    const double qe = q * q * (3.0 - 2.0 * q);
    pos.black_x = black_home_x + (black_centre_x - black_home_x) * qe;
    pos.black_y = kHeadTopY;
    pos.white_x = white_pick_x + (white_centre_x - white_pick_x) * qe;
    pos.white_y = kWhiteRect[1];
    if (q >= 1.0) {
        const double move_t = elapsed - kAttachSeconds - kReturnSeconds;
        double amp, speed, lift;
        if (swap) {
            amp = 54; speed = 2.55; lift = 4;
        } else if (command_busy) {
            amp = 48; speed = 2.3; lift = 3;
        } else {
            amp = 52; speed = 2.75; lift = 2.5;
        }
        // Wide slide with pauses at the ends, as the Android video.
        const double wave = std::sin(move_t * speed);
        const double dx = amp * (wave > 0 ? 1.0 : wave < 0 ? -1.0 : 0.0) *
                          std::pow(std::abs(wave), 0.72);
        const double dy = lift * std::sin(move_t * speed * 2.0);
        pos.black_x += dx;
        pos.black_y += dy;
        pos.white_x += dx;
        pos.white_y += dy;
    }
    return pos;
}

// Android drawSpool (ACE spool really feeding): stripe offset
// grows with t, stripes travel left-to-right in the spool
// window; swap turns faster. Hub spokes: angle grows with t,
// clockwise on screen (y down), 4 spokes a quarter turn apart.
inline double ace_spool_stripe_offset(double t_s, bool swap) {
    const double speed = swap ? 2.4 : 1.5;
    return std::fmod(std::max(0.0, t_s) * speed * 26.0, 16.0);
}
inline double ace_spool_hub_angle(double t_s, bool swap, int spoke) {
    const double speed = swap ? 2.4 : 1.5;
    return std::max(0.0, t_s) * speed * 3.4 +
           spoke * 3.141592653589793 / 2.0;
}
// Android origin/Normal spool stripes: offset grows with t
// (left-to-right), period 11 vertical / 13 horizontal.
inline double origin_spool_stripe_offset(double t_s, bool vertical) {
    return std::fmod(std::max(0.0, t_s) * 46.0, vertical ? 11.0 : 13.0);
}
// Android filament dots: 7 dots travelling spool -> head.
inline double filament_dot_fraction(double t_s, int dot) {
    return std::fmod(std::max(0.0, t_s) * 0.30 + dot / 7.0, 1.0);
}
// Android active frame pulse: ACE 0.04, origin/Normal 0.012.
inline double ace_frame_pulse(double t_s) {
    return 1.0 + 0.04 * std::sin(std::max(0.0, t_s) * 7.0);
}
inline double origin_frame_pulse(double t_s) {
    return 1.0 + 0.012 * std::sin(std::max(0.0, t_s) * 7.0);
}

inline DeviceView parse_device_view(const Json& state,
                                    const std::string& printer_id = "U1") {
    using namespace detail;
    DeviceView view;
    view.parsed = parse_state(state, printer_id);
    view.dryer_active.assign(kMaxAce, false);
    view.dryer_known.assign(kMaxAce, false);
    view.dryer_temp_c.assign(kMaxAce, NAN);
    view.dryer_target_c.assign(kMaxAce, NAN);
    view.dryer_remaining_s.assign(kMaxAce, -1);
    view.humidity_pct.assign(kMaxAce, NAN);
    view.ace_temp_c.assign(kMaxAce, NAN);
    const std::string pstate =
        lower(as_str(state.value("printer_state",
                                 state.value("print_state", Json()))));
    view.printing = pstate == "printing" || pstate == "paused";
    view.paused = pstate == "paused";
    view.swap_in_progress = truthy(state.value("swap_in_progress", Json()));

    // Dryer state per unit, Android AceStateParser contract:
    // dryer{active/running/on/is_drying/drying/enabled, state,
    // temperature/temp/current_temp, target/target_temp/set_temp,
    // remaining_seconds/remaining/time_left/remaining_minutes} or
    // flat dryer_active/drying/dryer_temp/dryer_target variants.
    // Unknown stays unknown: no invented temperature or state.
    auto as_double = [](const Json& v) -> double {
        if (v.is_number()) return v.get<double>();
        if (v.is_string()) {
            try { return std::stod(v.get<std::string>()); }
            catch (...) { return std::nan(""); }
        }
        return std::nan("");
    };
    auto first_double = [&](const Json& obj,
                            std::initializer_list<const char*> keys) {
        for (const char* key : keys) {
            const double v = as_double(obj.value(key, Json()));
            if (!std::isnan(v)) return v;
        }
        return std::nan("");
    };
    for (const Json& row : rows(state.value("aces", Json()))) {
        auto idx = as_int(row.value("idx", Json()));
        if (!idx || *idx < 0 || *idx >= kMaxAce) continue;
        const int unit = *idx;
        view.humidity_pct[unit] = first_double(
            row, {"humidity", "humidity_percent", "rh", "humidity_pct"});
        view.ace_temp_c[unit] = first_double(
            row, {"temp", "temperature", "temperature_c", "temp_c"});
        const Json dryer = row.value("dryer", Json());
        if (dryer.is_boolean()) {
            view.dryer_known[unit] = true;
            view.dryer_active[unit] = dryer.get<bool>();
        } else if (dryer.is_string()) {
            const std::string st = lower(dryer.get<std::string>());
            view.dryer_known[unit] = true;
            view.dryer_active[unit] = st == "running" || st == "active" ||
                                      st == "drying" || st == "on";
        } else if (dryer.is_object() && !dryer.empty()) {
            view.dryer_known[unit] = true;
            bool found = false;
            for (const char* key :
                 {"active", "running", "on", "is_drying", "drying",
                  "enabled"}) {
                if (dryer.contains(key)) {
                    view.dryer_active[unit] = truthy(dryer[key]);
                    found = true;
                    break;
                }
            }
            if (!found) {
                const std::string st = lower(as_str(
                    dryer.value("state", dryer.value("status", Json()))));
                view.dryer_active[unit] = st == "running" ||
                                          st == "active" ||
                                          st == "drying" || st == "on";
            }
            view.dryer_temp_c[unit] = first_double(
                dryer, {"temperature", "temp", "current_temp"});
            view.dryer_target_c[unit] =
                first_double(dryer, {"target", "target_temp", "set_temp"});
            double remain = first_double(
                dryer, {"remaining_seconds", "remaining", "time_left"});
            if (std::isnan(remain)) {
                const double minutes =
                    first_double(dryer, {"remaining_minutes"});
                if (!std::isnan(minutes)) remain = minutes * 60.0;
            }
            if (!std::isnan(remain)) view.dryer_remaining_s[unit] = remain;
        }
        if (!view.dryer_known[unit]) {
            for (const char* key :
                 {"dryer_active", "drying", "dryer_running", "is_drying"}) {
                if (row.contains(key)) {
                    view.dryer_known[unit] = true;
                    view.dryer_active[unit] = truthy(row[key]);
                    break;
                }
            }
            const double temp =
                first_double(row, {"dryer_temp", "dryer_temperature"});
            const double target =
                first_double(row, {"dryer_target", "dryer_target_temp"});
            if (!std::isnan(temp)) {
                view.dryer_known[unit] = true;
                view.dryer_temp_c[unit] = temp;
            }
            if (!std::isnan(target)) {
                view.dryer_known[unit] = true;
                view.dryer_target_c[unit] = target;
            }
        }
    }

    // Loaded source per toolhead (same field family as U1 Home):
    // toolheads[] rows with ace/slot source, or feeder/manual flag.
    std::map<int, int> head_lane; // head -> lane index
    auto lane_index = [&](const Lane& lane) {
        for (size_t i = 0; i < view.parsed.lanes.size(); ++i) {
            const Lane& l = view.parsed.lanes[i];
            if (l.kind == lane.kind && l.unit == lane.unit &&
                l.slot == lane.slot && l.head == lane.head)
                return static_cast<int>(i);
        }
        return -1;
    };
    for (const Json& row : rows(state.value("toolheads", Json()))) {
        auto head = as_int(row.value("idx", row.value("head", Json())));
        if (!head || *head < 0 || *head >= kHeads) continue;
        const bool loaded = truthy(row.value("loaded", Json())) ||
                            lower(as_str(row.value("state", Json()))) ==
                                "loaded";
        auto ace = as_int(row.value("ace", row.value("ace_idx", Json())));
        auto slot = as_int(row.value("slot", row.value("slot_idx", Json())));
        Lane probe;
        if (ace && slot && *ace >= 0 && *ace < kMaxAce && *slot >= 0 &&
            *slot < kSlotsPerAce) {
            probe.kind = LaneKind::Ace;
            probe.unit = *ace;
            probe.slot = *slot;
            // Multi lanes carry head == slot; Head lanes carry the
            // wired head. Match on unit/slot first, head as tiebreak.
            int found = -1;
            for (size_t i = 0; i < view.parsed.lanes.size(); ++i) {
                const Lane& l = view.parsed.lanes[i];
                if (l.kind == LaneKind::Ace && l.unit == *ace &&
                    l.slot == *slot) {
                    found = static_cast<int>(i);
                    if (l.head == *head) break;
                }
            }
            if (found >= 0 && loaded) head_lane[*head] = found;
        } else if (loaded) {
            probe.kind = LaneKind::External;
            probe.head = *head;
            const int found = lane_index(probe);
            if (found >= 0) head_lane[*head] = found;
        }
    }
    view.loaded_head.assign(view.parsed.lanes.size(), -1);
    for (const auto& [head, lane] : head_lane)
        if (lane >= 0 &&
            lane < static_cast<int>(view.loaded_head.size()))
            view.loaded_head[lane] = head;
    for (const auto& [head, lane] : head_lane) {
        (void)head;
        if (std::find(view.loaded_lanes.begin(), view.loaded_lanes.end(),
                      lane) == view.loaded_lanes.end())
            view.loaded_lanes.push_back(lane);
    }
    // Active head: only while printing, only when the state names it.
    if (view.printing) {
        std::optional<int> active_head;
        for (const char* key : {"active_head", "current_head",
                                "current_toolhead", "active_toolhead",
                                "toolhead"}) {
            active_head = as_int(state.value(key, Json()));
            if (active_head) break;
        }
        if (active_head && *active_head >= 0 && *active_head < kHeads) {
            auto it = head_lane.find(*active_head);
            if (it != head_lane.end()) view.active_lane = it->second;
        }
    }
    return view;
}

// Candidate heads for loading an ACE spool (U1 Home contract):
// Multi = the slot's own head; Head = heads wired to that unit
// (lane.head of its lanes); unknown wiring = no candidate, the GUI
// refuses instead of proposing an impossible load.
inline std::vector<int> candidate_heads(const ParsedState& parsed,
                                        int unit, int slot) {
    std::vector<int> heads;
    if (unit < 0 || unit >= kMaxAce || slot < 0 || slot >= kSlotsPerAce)
        return heads;
    if (parsed.mode == Mode::Multi) {
        heads.push_back(slot);
        return heads;
    }
    if (parsed.mode == Mode::Head) {
        for (const Lane& lane : parsed.lanes)
            if (lane.kind == LaneKind::Ace && lane.unit == unit &&
                lane.head >= 0 && lane.head < kHeads &&
                std::find(heads.begin(), heads.end(), lane.head) ==
                    heads.end())
                heads.push_back(lane.head);
    }
    return heads;
}

// ------------------------------------------------------------------
// Stock multiACE user commands (validated ranges, 0-based indices).
// Throw std::invalid_argument on impossible input; the GUI shows the
// message and sends nothing.
// ------------------------------------------------------------------
inline void check_index(const char* what, int value, int max_inclusive) {
    if (value < 0 || value > max_inclusive)
        throw std::invalid_argument(std::string(what) + " hors limites");
}

inline std::string load_command(int head, int unit, int slot) {
    check_index("tête", head, kHeads - 1);
    check_index("ACE", unit, kMaxAce - 1);
    check_index("emplacement", slot, kSlotsPerAce - 1);
    return "ACE_LOAD_HEAD HEAD=" + std::to_string(head) +
           " ACE=" + std::to_string(unit) +
           " SLOT=" + std::to_string(slot);
}

inline std::string unload_command(int head) {
    check_index("tête", head, kHeads - 1);
    return "ACE_UNLOAD_HEAD HEAD=" + std::to_string(head);
}

inline std::string dry_start_command(int unit, int temp_c, int minutes) {
    check_index("ACE", unit, kMaxAce - 1);
    if (temp_c < 30 || temp_c > 70)
        throw std::invalid_argument("température de séchage hors limites");
    if (minutes < 30 || minutes > 720)
        throw std::invalid_argument("durée de séchage hors limites");
    return "ACE_DRY ACE=" + std::to_string(unit) +
           " TEMP=" + std::to_string(temp_c) +
           " DURATION=" + std::to_string(minutes);
}

inline std::string dry_stop_command(int unit) {
    check_index("ACE", unit, kMaxAce - 1);
    return "ACE_STOP_DRYING ACE=" + std::to_string(unit);
}

// Rev16: dryer dialog choices as pure data (Android temps/durations).
// The GUI dialog only returns menu indices; mapping and validation
// live here so an out-of-range index can never become a command.
inline constexpr int kDryTempsC[3] = {45, 50, 55};
inline constexpr int kDryDurationsMin[3] = {120, 240, 360};

inline std::optional<int> dry_temp_for_index(int index) {
    if (index < 0 || index > 2) return std::nullopt;
    return kDryTempsC[index];
}
inline std::optional<int> dry_minutes_for_index(int index) {
    if (index < 0 || index > 2) return std::nullopt;
    return kDryDurationsMin[index];
}
inline std::optional<std::string> dry_start_command_for_indices(
    int unit, int temp_index, int duration_index) {
    const auto temp = dry_temp_for_index(temp_index);
    const auto minutes = dry_minutes_for_index(duration_index);
    if (!temp || !minutes || unit < 0 || unit >= kMaxAce)
        return std::nullopt;
    return dry_start_command(unit, *temp, *minutes);
}

// Rev20: dryer diagnostic journal line (from rev18) (pure formatting). The GUI
// appends one flushed line per dryer stage to multiace-device.log
// in the user data folder, so if the slicer ever closes during
// drying again, the last line names the exact stage reached.
// Stage/detail are flattened to one bounded line; the GUI only
// ever passes stage names, ACE indices, the ACE_DRY script and an
// ok flag -- never a host, address or credential.
inline std::string dry_journal_line(const std::string& stage,
                                    const std::string& detail) {
    auto clean = [](const std::string& s, size_t max_len) {
        std::string out;
        for (char c : s) {
            if (out.size() >= max_len) break;
            out += (c == '\n' || c == '\r' || c == '\t') ? ' ' : c;
        }
        return out;
    };
    std::string line = clean(stage, 48);
    const std::string cleaned = clean(detail, 160);
    if (!cleaned.empty()) line += " " + cleaned;
    return line;
}

inline constexpr const char* kRefreshOverridesCommand =
    "MULTIACE_REFRESH_OVERRIDES";
inline constexpr const char* kSlotOverridePath = "/multiace/api/slot-override";
inline constexpr const char* kGcodeScriptPath = "/printer/gcode/script";

inline std::string spool_weight_command(const std::string& spool_id,
                                        int grams) {
    const bool numeric =
        !spool_id.empty() &&
        std::all_of(spool_id.begin(), spool_id.end(), [](char c) {
            return std::isdigit(static_cast<unsigned char>(c));
        });
    if (!numeric || std::stoll(spool_id) < 1)
        throw std::invalid_argument("aucune bobine liée à cet emplacement");
    if (grams < 0 || grams > 10000)
        throw std::invalid_argument("quantité hors limites : 0 à 10000 g");
    return "ACE_SPOOL_SET ID=" + std::to_string(std::stoll(spool_id)) +
           " WEIGHT=" + std::to_string(grams);
}

// Slot label override body. The server REPLACES the whole override:
// every field is always sent, brand/subtype preserved by the caller,
// so editing the color never erases the material identity.
inline std::string slot_override_json(int unit, int slot,
                                      const std::string& material,
                                      const std::string& brand,
                                      const std::string& subtype,
                                      const std::string& color_hex) {
    check_index("ACE", unit, kMaxAce - 1);
    check_index("emplacement", slot, kSlotsPerAce - 1);
    std::string color;
    if (auto norm = detail::norm_color(Json(color_hex))) {
        color = *norm;
        for (char& c : color)
            c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    }
    Json body;
    body["ace"] = unit;
    body["slot"] = slot;
    body["material"] = material;
    body["brand"] = brand;
    body["subtype"] = subtype;
    body["color"] = color;
    return body.dump();
}

// URL-encode a G-code script for POST /printer/gcode/script?script=…
inline std::string gcode_script_query(const std::string& script) {
    std::string out;
    for (unsigned char c : script) {
        if (std::isalnum(c) || c == '-' || c == '_' || c == '.' || c == '~')
            out += static_cast<char>(c);
        else {
            const char* hex = "0123456789ABCDEF";
            out += '%';
            out += hex[c >> 4];
            out += hex[c & 15];
        }
    }
    return out;
}

// Rev20: exact wire contract for one stock command, identical to
// U1 Home Android postGcode(): POST /printer/gcode/script?script=...
// with an EMPTY body (Content-Length: 0). The GUI must send this
// body as an explicit zero-length POST body, never as an unset
// body: libcurl then switches to chunked upload and calls the
// read callback, which Http::priv casts to its form_file type --
// with no READDATA set that pointer is stdin, i.e. undefined
// behaviour that closed the whole slicer on ACE_DRY (rev15-rev19,
// drying never started). Http::priv now honours an explicit
// empty body; this contract locks the empty body in tests.
struct GcodeScriptRequest {
    std::string path;        // path + encoded ?script= query
    std::string body;        // always empty (Content-Length: 0)
    const char* content_type;
};
inline GcodeScriptRequest gcode_script_request(const std::string& script) {
    return {std::string(kGcodeScriptPath) + "?script=" +
                gcode_script_query(script),
            std::string(), "application/x-www-form-urlencoded"};
}

} // namespace multiace

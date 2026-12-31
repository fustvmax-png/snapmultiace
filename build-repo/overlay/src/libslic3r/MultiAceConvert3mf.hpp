#pragma once
// Rev25 (Fabrice 2026-12-31): open a 3MF project from ANY other
// printer / slicer (Bambu Studio, OrcaSlicer, PrusaSlicer,
// Creality Print, Anycubic, Elegoo, QIDI, Flashforge, Sovol,
// Snapmaker non-U1, ...) and convert it automatically to the
// Snapmaker U1, inside the slicer and in memory only. Public
// principles of the existing any2orca-style converters, no code
// copied: geometry, plates, paint, every filament with its name,
// color, type, order and settings, and the creator's print
// settings are kept exactly as they are ("tels quels"); only the
// printer identity / machine keys come from the user's Snapmaker
// U1 profile. Rev25 is stricter than rev17: NO MultiACE Sync is
// proposed after conversion and NO filament is changed, matched,
// reordered or dropped, however many there are. Only what cannot
// exist on the U1 is removed and reported: foreign multi-material
// routing (AMS/MMU/CFS mapping), foreign-only filament / plate
// G-code macros, post-process scripts, host credentials, sliced
// G-code made for the other printer, and a bed type the U1 does
// not have (mapped, reported). The original file is never
// written (conversion in memory, project renamed "<name> - U1").
// A file already for the U1, or with no printer identity at all
// (plain geometry 3MF), is left completely untouched.
// Rev29 (Fabrice 2026-12-31, some files crash / error on load,
// e.g. a big Santa model, while a Sonic file is fine): audit of
// everything a foreign file can carry that the U1 slicer cannot
// take as-is, normalized to U1-compatible values and reported,
// filaments themselves still exactly as they are:
//  - process accelerations / speeds / jerks above the U1 machine
//    limits of the user's own U1 preset (read at runtime, never
//    invented here) are clamped to that max; percent forms are
//    clamped to 100 % of their (already clamped) base;
//  - any other numeric process value outside the range the U1
//    slicer itself accepts (its option definition min/max) is
//    clamped into range, in the project, the embedded presets,
//    the plates AND the per-object / per-volume overrides (the
//    overrides were the hole: a creator can put a huge
//    acceleration on one object only);
//  - an enum value this slicer does not know is dropped so the
//    U1 default applies, instead of an invalid red value;
//  - filament vectors of unequal length, a flush matrix that is
//    not n x n and wipe-tower positions that do not match the
//    plate count are made coherent preserving every existing
//    entry; invalid filament colors are reported and replaced
//    only when unreadable;
//  - very large triangle counts are counted (no mesh copy, no
//    decimation: paint is kept) and warned about, so a long
//    load is explained instead of looking like a crash.
// Filament keys (filament_*) are never clamped: names, order,
// colors, types, temperatures, flow stay tels quels.
// Rev32 (Fabrice 2026-12-31): the converter modifies ONLY what
// is incompatible with the U1, nothing else. In particular the
// layer height (and first-layer height) is kept exactly as the
// creator set it -- 0.08, 0.12, 0.28, 0.32, percent form --
// unless it is invalid (<= 0 / non-finite), and it never falls
// through to the generic range clamp. A numeric value below the
// accepted minimum is an auto sentinel or invalid: the key is
// dropped so the U1 default applies, never clamped to 0 / the
// minimum, which is a different real setting (0 walls, 0 %
// infill...). A percent entry of a float-or-percent key (line
// width 120 %...) is kept as-is: the definition maximum is in
// millimetres and must never rewrite it to a few percent. And
// every creator process / filament key present in the project
// is marked different from the system preset by the GUI layer,
// so the preset selection after conversion cannot overwrite a
// creator setting (layer height first) with the U1 preset's.
// Rev26: newer Bambu/Orca files carry "auto / default" sentinel
// values the Snapmaker U1 slicer (2.4.3) rejects as invalid:
// prime_tower_brim_width -1, solid/sparse/wall filament 0 and
// tree_support_wall_count -1. Those five values only are
// normalized to U1-compatible ones (see
// convert_normalize_invalid_value) and reported; the filament
// list, order, colors and every other setting stay as they are.
// Pure logic, no GUI / network / file access: the GUI layer reads
// the archive with the stock importer, asks here for a plan, then
// applies it before anything is selected. PrusaSlicer projects
// carry their settings in Metadata/Slic3r_PE.config, which the
// stock importer does not load into the project config: the pure
// parser/mapper below turns the known keys into Orca keys so the
// GUI can inject exactly those values, filaments included.
#include <algorithm>
#include <cctype>
#include <cmath>
#include <map>
#include <string>
#include <utility>
#include <vector>

namespace multiace {

inline std::string convert_lower(std::string s) {
    for (char& c : s) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return s;
}
inline std::string convert_trim(const std::string& s) {
    const size_t b = s.find_first_not_of(" \t\r\n");
    if (b == std::string::npos) return std::string();
    return s.substr(b, s.find_last_not_of(" \t\r\n") - b + 1);
}

inline bool convert_contains_ci(const std::string& hay, const std::string& needle) {
    return convert_lower(hay).find(convert_lower(needle)) != std::string::npos;
}

// Already a Snapmaker U1 project: never converted, never renamed.
inline bool convert_is_u1_printer(const std::string& printer_model,
                                  const std::string& printer_settings_id) {
    auto is_u1 = [](const std::string& s) {
        return convert_contains_ci(s, "snapmaker") && convert_contains_ci(s, "u1");
    };
    return is_u1(printer_model) || is_u1(printer_settings_id);
}

// MakerWorld files are Bambu Lab projects: the printer model, the
// printer preset name ("Bambu Lab X1 Carbon 0.4 nozzle") or the
// "@BBL" suffix of process / filament presets give them away. Any
// other foreign printer is NOT converted: the user may open it on
// purpose, and this slicer must not rewrite it behind their back.
// In particular a Creality / Prusa project that merely uses a
// "Bambu PLA" filament preset or an "@BBL" process preset keeps
// its own printer: the "@BBL" clues only count when the file
// carries no foreign printer identity at all.
inline bool convert_is_bambu_project(const std::string& printer_model,
                                     const std::string& printer_settings_id,
                                     const std::string& print_settings_id,
                                     const std::vector<std::string>& filament_settings_ids) {
    if (convert_is_u1_printer(printer_model, printer_settings_id)) return false;
    if (convert_contains_ci(printer_model, "bambu")) return true;
    if (convert_contains_ci(printer_settings_id, "bambu") ||
        convert_contains_ci(printer_settings_id, "@bbl")) return true;
    if (!printer_model.empty() || !printer_settings_id.empty()) return false;
    if (convert_contains_ci(print_settings_id, "@bbl")) return true;
    for (const std::string& id : filament_settings_ids)
        if (convert_contains_ci(id, "@bbl") || convert_contains_ci(id, "bambu"))
            return true;
    return false;
}

// Rev25: any project made for another printer converts to the
// U1, whatever the brand or slicer. A printer identity (model or
// printer preset) that is not the Snapmaker U1 is enough; with no
// identity at all, the Bambu clues above still catch MakerWorld
// files. No identity and no clue = plain geometry, untouched.
inline bool convert_is_foreign_project(
        const std::string& printer_model,
        const std::string& printer_settings_id,
        const std::string& print_settings_id,
        const std::vector<std::string>& filament_settings_ids) {
    if (convert_is_u1_printer(printer_model, printer_settings_id))
        return false;
    if (!printer_model.empty() || !printer_settings_id.empty())
        return true;
    return convert_is_bambu_project(printer_model, printer_settings_id,
                                    print_settings_id,
                                    filament_settings_ids);
}

// Coarse source family, for honest summary wording only. It never
// changes what is kept: filaments and settings stay as they are
// for every family.
inline std::string convert_source_kind(
        const std::string& printer_model,
        const std::string& printer_settings_id,
        const std::string& print_settings_id,
        const std::vector<std::string>& filament_settings_ids) {
    // Printer identity wins over filament/process clues: a
    // Creality project using a "Bambu PLA" preset stays Creality.
    std::string all = printer_model + " " + printer_settings_id;
    if (convert_trim(all).empty()) {
        all = print_settings_id;
        for (const std::string& id : filament_settings_ids) all += " " + id;
    }
    if (convert_contains_ci(all, "bambu") || convert_contains_ci(all, "@bbl"))
        return "Bambu Lab";
    if (convert_contains_ci(all, "prusa")) return "Prusa";
    if (convert_contains_ci(all, "creality")) return "Creality";
    if (convert_contains_ci(all, "anycubic")) return "Anycubic";
    if (convert_contains_ci(all, "elegoo")) return "Elegoo";
    if (convert_contains_ci(all, "qidi")) return "QIDI";
    if (convert_contains_ci(all, "flashforge") ||
        convert_contains_ci(all, "flash studio"))
        return "Flashforge";
    if (convert_contains_ci(all, "sovol")) return "Sovol";
    if (convert_contains_ci(all, "snapmaker")) return "Snapmaker";
    if (convert_contains_ci(all, "voron")) return "Voron";
    if (convert_contains_ci(all, "ratrig") ||
        convert_contains_ci(all, "rat rig"))
        return "Rat Rig";
    return "Autre imprimante";
}

// Known bed sizes, used only when the file carries no usable
// printable_area / bed_shape. Unknown model = 0: positions are
// then kept as-is and the user is warned, rather than guessing a
// translation. Only well-known stock beds are listed.
inline void convert_known_bed(const std::string& printer_model,
                                    double& width, double& depth, double& height) {
    width = depth = height = 0;
    if (convert_contains_ci(printer_model, "a1 mini")) {
        width = depth = height = 180;
    } else if (convert_contains_ci(printer_model, "h2d")) {
        width = 350; depth = 320; height = 325;
    } else if (convert_contains_ci(printer_model, "h2s")) {
        width = 340; depth = 320; height = 340;
    } else if (convert_contains_ci(printer_model, "h2c") ||
               convert_contains_ci(printer_model, "h2")) {
        width = 330; depth = 320; height = 325;
    } else if (convert_contains_ci(printer_model, "x1") ||
               convert_contains_ci(printer_model, "x2") ||
               convert_contains_ci(printer_model, "p1") ||
               convert_contains_ci(printer_model, "p2") ||
               convert_contains_ci(printer_model, "a1")) {
        width = depth = height = 256;
    } else if (convert_contains_ci(printer_model, "prusa") &&
               convert_contains_ci(printer_model, "mini")) {
        width = depth = height = 180;
    } else if (convert_contains_ci(printer_model, "prusa xl") ||
               convert_contains_ci(printer_model, "prusa core one")) {
        if (convert_contains_ci(printer_model, "xl")) {
            width = depth = height = 360;
        } else {
            width = 250; depth = 220; height = 270;
        }
    } else if (convert_contains_ci(printer_model, "prusa mk") ||
               convert_contains_ci(printer_model, "prusa i3")) {
        width = 250; depth = 210; height = 220;
    } else if (convert_contains_ci(printer_model, "k1 max") ||
               convert_contains_ci(printer_model, "k2 plus")) {
        width = depth = height = 300;
    } else if (convert_contains_ci(printer_model, "creality k1") ||
               convert_contains_ci(printer_model, "ender-3 v3 ke") ||
               convert_contains_ci(printer_model, "ender 3 v3 ke")) {
        width = depth = height = 220;
    } else if (convert_contains_ci(printer_model, "kobra 3")) {
        width = depth = height = 250;
    } else if (convert_contains_ci(printer_model, "neptune 4")) {
        width = depth = 225; height = 265;
    } else if (convert_contains_ci(printer_model, "x-max 3") ||
               convert_contains_ci(printer_model, "x-max3")) {
        width = depth = 325; height = 315;
    } else if (convert_contains_ci(printer_model, "adventurer 5m")) {
        width = depth = height = 220;
    } else if (convert_contains_ci(printer_model, "sv08")) {
        width = depth = height = 350;
    }
}

// Rev17 name kept as a wrapper.
inline void convert_known_bambu_bed(const std::string& printer_model,
                                    double& width, double& depth,
                                    double& height) {
    convert_known_bed(printer_model, width, depth, height);
}

// Plate grid columns, same rule as the stock PartPlateList
// (compute_colum_count): ceil(sqrt(count)) with the stock rounding.
inline int convert_plate_cols(int plate_count) {
    if (plate_count <= 1) return 1;
    const double value = std::sqrt(static_cast<double>(plate_count));
    const double rounded = std::round(value);
    return static_cast<int>(value > rounded ? rounded + 1 : rounded);
}

// Translation that moves one plate's objects from the source bed to
// the target bed, keeping their position relative to the plate
// centre. Plate pitch is bed size * 1.2 (stock LOGICAL_PART_PLATE_GAP
// = 1/5), rows go towards -Y. Same bed = no shift.
inline std::pair<double, double> convert_plate_shift(int plate_index, int plate_count,
                                                     double src_w, double src_d,
                                                     double tgt_w, double tgt_d) {
    if (src_w <= 0 || src_d <= 0 || tgt_w <= 0 || tgt_d <= 0)
        return {0.0, 0.0};
    const int cols = convert_plate_cols(plate_count);
    const int col = cols > 0 ? plate_index % cols : 0;
    const int row = cols > 0 ? plate_index / cols : 0;
    const double dx = col * 1.2 * (tgt_w - src_w) + (tgt_w - src_w) / 2.0;
    const double dy = -row * 1.2 * (tgt_d - src_d) + (tgt_d - src_d) / 2.0;
    return {dx, dy};
}

// Which source plate an instance centre belongs to. The stock
// importer does not hand back a usable object->plate map (plate
// assignment in the slicer itself is geometric, by intersection),
// so conversion uses the same geometry: nearest plate centre on
// the source grid (pitch = bed * 1.2, rows towards -Y). Returns
// -1 when the centre is outside the grid (unprintable area):
// such an instance is left exactly where it is.
inline int convert_plate_index_for_center(double cx, double cy, int plate_count,
                                          double src_w, double src_d) {
    if (plate_count <= 1) return 0;
    if (src_w <= 0 || src_d <= 0) return -1;
    const int cols = convert_plate_cols(plate_count);
    const int rows = (plate_count + cols - 1) / cols;
    const long col = std::lround((cx - src_w / 2.0) / (1.2 * src_w));
    const long row = std::lround((src_d / 2.0 - cy) / (1.2 * src_d));
    if (col < 0 || col >= cols || row < 0 || row >= rows) return -1;
    const long index = row * cols + col;
    return index < plate_count ? static_cast<int>(index) : -1;
}

// U1 bed types are Textured PEI / High Temp (Smooth PEI) / Graphic
// Effect. A foreign plate type outside that set is mapped to the
// closest U1 plate and reported; filament bed temperatures for the
// mapped plate then apply, which is exactly why it is reported.
inline std::pair<std::string, bool> convert_map_bed_type(const std::string& bed_type) {
    if (bed_type.empty() || bed_type == "Textured PEI Plate" ||
        bed_type == "High Temp Plate" || bed_type == "Graphic Effect Plate")
        return {bed_type, false};
    if (convert_contains_ci(bed_type, "textured"))
        return {"Textured PEI Plate", true};
    return {"High Temp Plate", true};
}

// Foreign-only G-code macros: Bambu AMS (M62x, claim/scan
// M1002/M97x, sounds M1006, chamber fan M142, virtual tools
// T1000/T1100/T255) and Prusa MMU / printer checks (M403, M701,
// M702, M704, M705, M707, M708, M709, M862). Such code must never
// reach the U1: filament / custom G-code carrying it is dropped
// and reported. Generic G-code (M600, M104, M900, ...) is kept
// exactly as written, like every other filament setting.
inline bool convert_gcode_is_foreign_only(const std::string& gcode) {
    static const char* tokens[] = {
        "M620", "M621", "M622", "M623", "M628", "M629",
        "M1002", "M1006", "M970", "M971", "M972", "M973", "M974",
        "M975", "M976", "M977", "M991", "M142",
        "T1000", "T1100", "T255",
        "M403", "M701", "M702", "M704", "M705", "M707", "M708",
        "M709", "M862",
    };
    for (const char* token : tokens) {
        size_t pos = 0;
        while ((pos = gcode.find(token, pos)) != std::string::npos) {
            const bool left_ok = pos == 0 ||
                !(std::isalnum(static_cast<unsigned char>(gcode[pos - 1])));
            const size_t after = pos + std::string(token).size();
            const bool right_ok = after >= gcode.size() ||
                !(std::isdigit(static_cast<unsigned char>(gcode[after])));
            if (left_ok && right_ok) return true;
            ++pos;
        }
    }
    // The words AMS (AMS2 included), MMU and CFS, not substrings:
    // "params" or "grams" in a comment must not condemn generic
    // G-code.
    const std::string lower = convert_lower(gcode);
    for (const char* word : {"ams", "mmu", "cfs"}) {
        size_t pos = 0;
        while ((pos = lower.find(word, pos)) != std::string::npos) {
            const bool left_ok = pos == 0 ||
                !(std::isalnum(static_cast<unsigned char>(lower[pos - 1])));
            const size_t after = pos + 3;
            const bool right_ok = after >= lower.size() ||
                !(std::isalpha(static_cast<unsigned char>(lower[after])));
            if (left_ok && right_ok) return true;
            ++pos;
        }
    }
    return false;
}

// Rev17 name kept as a wrapper.
inline bool convert_gcode_is_bambu_only(const std::string& gcode) {
    return convert_gcode_is_foreign_only(gcode);
}

struct Convert3mfInput {
    std::string printer_model;
    std::string printer_settings_id;
    std::string print_settings_id;
    std::vector<std::string> filament_settings_ids;
    std::vector<std::string> filament_colors; // paint palette, kept as-is
    std::vector<std::string> filament_types;
    // Source bed from the file (printable_area / printable_height),
    // 0 when absent: known-model fallback, else no translation.
    double source_bed_w = 0, source_bed_d = 0, source_bed_h = 0;
    double source_nozzle = 0; // first nozzle_diameter, 0 unknown
    // Target = the user's Snapmaker U1 preset actually selected.
    std::string target_printer_preset;
    double target_bed_w = 270, target_bed_d = 270, target_bed_h = 270;
    double target_nozzle = 0.4;
    int plate_count = 1;
    int object_count = 0;
    // Config keys present in the file + serialized scalar values for
    // the few keys whose value decides (bed type, post-process...).
    std::vector<std::string> present_keys;
    std::map<std::string, std::string> scalar_values;
    std::vector<std::string> filament_start_gcodes;
    std::vector<std::string> filament_end_gcodes;
    bool has_sliced_gcode = false;       // Bambu-sliced plate in file
    int foreign_custom_gcode_count = 0;  // plate custom G-code entries
    bool object_exceeds_target = false;  // bbox wider/taller than U1
    int source_config_skipped = 0; // Prusa keys with no equivalent
    // Rev29: U1 machine limits from the user's U1 preset (0 =
    // unknown, then nothing is clamped on a guess) and the
    // serialized acceleration / speed / jerk values of the file
    // (in scalar_values, same keys as below).
    double machine_max_acceleration = 0; // extruding/travel, mm/s2
    double machine_max_speed = 0;        // X/Y, mm/s
    double machine_max_jerk = 0;         // X/Y, mm/s
    // Rev29: geometry size, counted without copying any mesh.
    long long total_triangles = 0;
    long long largest_object_triangles = 0;
    // Rev29: coherence of the filament vectors as loaded.
    int filament_id_count = -1;    // -1 = not counted
    int filament_type_count = -1;
    long long flush_matrix_size = -1; // -1 = absent
    int wipe_tower_count = -1;        // entries in wipe_tower_x
};

// Rev26: sentinel values newer slicers write for "auto /
// default" that the U1 slicer flags invalid, normalized to the
// closest U1-compatible value. Exactly these keys, exactly when
// the value is out of the U1 range; a valid creator value is
// never touched, and an unreadable value is left for the stock
// validation to report rather than guessed. Filament roles
// above the current filament count are kept: a later MultiACE
// Sync may add the lanes they point at.
//   prime_tower_brim_width  -1 (auto)    -> 3 mm standard brim
//   tree_support_wall_count -1 (auto)    -> 0 (U1 auto/default)
//   solid_infill_filament    0 (default) -> 1 (first filament)
//   sparse_infill_filament   0 (default) -> 1
//   wall_filament            0 (default) -> 1
// The filament list itself is never changed: role 0 has no
// equivalent on the U1, so it becomes filament 1 and the
// summary tells the user to check walls/infill on a multicolor
// piece. Returns true and fills `normalized` when a change is
// needed; `value` is the serialized scalar from the file.
inline bool convert_normalize_invalid_value(const std::string& key,
                                            const std::string& value,
                                            std::string& normalized) {
    const std::string text = convert_trim(value);
    if (text.empty()) return false;
    double number = 0;
    try {
        size_t used = 0;
        number = std::stod(text, &used);
        if (used != text.size() || !std::isfinite(number))
            return false;
    } catch (...) {
        return false;
    }
    if (key == "prime_tower_brim_width" && number < 0) {
        normalized = "3";
        return true;
    }
    if (key == "tree_support_wall_count" && number < 0) {
        normalized = "0";
        return true;
    }
    if ((key == "solid_infill_filament" ||
         key == "sparse_infill_filament" ||
         key == "wall_filament") && number < 1) {
        normalized = "1";
        return true;
    }
    return false;
}

// Rev32: layer heights are the creator's choice, kept exactly
// as written unless invalid. Valid = a positive finite number
// (millimetres, or percent for the first layer): 0.08, 0.12,
// 0.2, 0.28, 0.32, 75 % all stay byte-identical, however far
// they are from the U1 preset's 0.2. Invalid = <= 0 (or a
// non-finite value the stock serializer should never produce):
// only then 0.2 mm (100 % in percent form). An unreadable
// value is left for stock validation, never guessed. These
// keys must never reach the generic range clamp either: the
// GUI layer continues right after this check.
inline bool convert_is_layer_height_key(const std::string& key) {
    return key == "layer_height" ||
           key == "initial_layer_print_height";
}
inline bool convert_normalize_layer_height(const std::string& key,
                                           const std::string& value,
                                           std::string& normalized) {
    if (!convert_is_layer_height_key(key)) return false;
    const std::string text = convert_trim(value);
    if (text.empty() || text == "nil") return false;
    const bool percent = text.back() == '%';
    const std::string number_text =
        percent ? convert_trim(text.substr(0, text.size() - 1)) : text;
    double number = 0;
    try {
        size_t used = 0;
        number = std::stod(number_text, &used);
        if (used != number_text.size()) return false;
    } catch (...) {
        return false; // unreadable: stock validation reports it
    }
    if (std::isfinite(number) && number > 0) return false; // kept
    normalized = percent ? "100%" : "0.2";
    return true;
}

// Rev32: is any entry of a serialized numeric value / list
// below the accepted minimum? Such a value is an auto
// sentinel from a newer slicer (-1) or simply invalid; the
// GUI layer drops the key so the U1 default applies instead
// of clamping to 0 / the minimum, which is a different real
// setting. Percent entries of a float-or-percent key are
// compared to 0 (their definition bound is in millimetres);
// percent entries of a pure percent key use the same bound.
// Unreadable entries and "nil" never condemn a value.
inline bool convert_value_below_range(const std::string& value,
                                      double lo,
                                      bool percent_uses_lo) {
    size_t pos = 0;
    while (pos <= value.size()) {
        const size_t sep = value.find(',', pos);
        const std::string text = convert_trim(value.substr(
            pos, sep == std::string::npos ? std::string::npos
                                          : sep - pos));
        pos = sep == std::string::npos ? value.size() + 1 : sep + 1;
        if (text.empty() || text == "nil") continue;
        const bool percent = text.back() == '%';
        const std::string number_text =
            percent ? convert_trim(text.substr(0, text.size() - 1))
                    : text;
        double number = 0;
        try {
            size_t used = 0;
            number = std::stod(number_text, &used);
            if (used != number_text.size() || !std::isfinite(number))
                continue;
        } catch (...) {
            continue;
        }
        const double bound = percent && !percent_uses_lo ? 0.0 : lo;
        if (number < bound) return true;
    }
    return false;
}


// --- Rev29: accelerations / speeds / jerks above the U1 max ---
// Process keys whose absolute value must not exceed the machine
// limit of the U1 preset. Percent forms (bridge / infill
// acceleration, small-perimeter speed, ...) are ratios of a base
// key that is itself clamped, so they are clamped to 100 %.
inline const std::vector<std::string>& convert_acceleration_keys() {
    static const std::vector<std::string> keys = {
        "default_acceleration", "outer_wall_acceleration",
        "inner_wall_acceleration", "top_surface_acceleration",
        "initial_layer_acceleration", "travel_acceleration",
        "travel_short_distance_acceleration", "bridge_acceleration",
        "sparse_infill_acceleration",
        "internal_solid_infill_acceleration",
        "first_layer_travel_acceleration",
    };
    return keys;
}
inline const std::vector<std::string>& convert_speed_keys() {
    static const std::vector<std::string> keys = {
        "outer_wall_speed", "inner_wall_speed", "sparse_infill_speed",
        "internal_solid_infill_speed", "top_surface_speed",
        "gap_infill_speed", "bridge_speed", "internal_bridge_speed",
        "support_speed", "support_interface_speed",
        "travel_speed", "initial_layer_speed",
        "initial_layer_infill_speed", "initial_layer_travel_speed",
        "small_perimeter_speed", "overhang_totally_speed",
        "skirt_speed",
    };
    return keys;
}
inline const std::vector<std::string>& convert_jerk_keys() {
    static const std::vector<std::string> keys = {
        "default_jerk", "outer_wall_jerk", "inner_wall_jerk",
        "top_surface_jerk", "infill_jerk", "initial_layer_jerk",
        "travel_jerk", "first_layer_travel_jerk",
    };
    return keys;
}

// Clamp one serialized numeric value or comma list ("10000",
// "10000,8000", "50%", "50%,100%") into [lo, hi]; a percent entry
// is clamped into [0, percent_hi] instead (100 = the clamped
// base). Entries that do not parse, and "nil", are kept exactly
// as written: unreadable is reported by stock validation, never
// guessed here. Returns true and fills `normalized` only when
// something actually changed; formatting of untouched entries
// is preserved byte for byte.
inline bool convert_clamp_numeric_list(const std::string& value,
                                       double lo, double hi,
                                       double percent_hi,
                                       std::string& normalized) {
    if (hi <= 0 && percent_hi <= 0) return false;
    std::vector<std::string> entries;
    size_t pos = 0;
    while (pos <= value.size()) {
        const size_t sep = value.find(',', pos);
        entries.push_back(value.substr(
            pos, sep == std::string::npos ? std::string::npos
                                          : sep - pos));
        if (sep == std::string::npos) break;
        pos = sep + 1;
    }
    bool changed = false;
    for (std::string& entry : entries) {
        const std::string text = convert_trim(entry);
        if (text.empty() || text == "nil") continue;
        const bool percent = text.back() == '%';
        const std::string number_text =
            percent ? convert_trim(text.substr(0, text.size() - 1))
                    : text;
        double number = 0;
        try {
            size_t used = 0;
            number = std::stod(number_text, &used);
            if (used != number_text.size() || !std::isfinite(number))
                continue;
        } catch (...) {
            continue;
        }
        const double entry_lo = lo;
        const double entry_hi = percent ? percent_hi : hi;
        if (entry_hi <= 0) continue;
        const double clamped =
            std::min(std::max(number, entry_lo), entry_hi);
        if (clamped == number) continue;
        // Whole numbers stay whole ("20000", not "20000.000000").
        std::string formatted;
        if (clamped == std::floor(clamped) &&
            std::abs(clamped) < 1e15) {
            formatted = std::to_string(
                static_cast<long long>(clamped));
        } else {
            formatted = std::to_string(clamped);
            while (!formatted.empty() && formatted.back() == '0')
                formatted.pop_back();
            if (!formatted.empty() && formatted.back() == '.')
                formatted.pop_back();
        }
        entry = formatted + (percent ? "%" : "");
        changed = true;
    }
    if (!changed) return false;
    normalized.clear();
    for (size_t i = 0; i < entries.size(); ++i) {
        if (i) normalized += ",";
        normalized += entries[i];
    }
    return true;
}

// Keys the generic range clamp must never touch: filaments tels
// quels (temperatures, flow, fan, retraction...), machine keys
// (replaced by the U1 preset), geometry of the bed / nozzle and
// the wipe tower (coherence handled separately).
inline bool convert_key_never_clamped(const std::string& key) {
    static const char* prefixes[] = {
        "filament_", "machine_", "nozzle_", "printable_",
        "retract", "deretract", "wipe_tower", "extruder",
        "printer_", "bed_", "chamber_", "host", "printhost_",
    };
    for (const char* prefix : prefixes)
        if (key.rfind(prefix, 0) == 0) return true;
    return key == "curr_bed_type" || key == "post_process";
}

// A filament color the GUI can read: #RGB / #RRGGBB / #RRGGBBAA
// hex. Anything else is unreadable and reported (only then
// replaced, by a neutral grey, in the GUI layer).
inline bool convert_is_valid_color(const std::string& color) {
    const std::string text = convert_trim(color);
    if (text.size() != 4 && text.size() != 7 && text.size() != 9)
        return false;
    if (text[0] != '#') return false;
    for (size_t i = 1; i < text.size(); ++i)
        if (!std::isxdigit(static_cast<unsigned char>(text[i])))
            return false;
    return true;
}

// Flush matrix made n x n preserving every existing entry
// (row-major, old size deduced as its square root like stock);
// new pairs get `prime` (0 on the diagonal). Already coherent
// = returned unchanged.
inline std::vector<double> convert_fix_flush_matrix(
        const std::vector<double>& matrix, size_t filaments,
        double prime) {
    if (filaments == 0 || matrix.size() == filaments * filaments)
        return matrix;
    const size_t old_n = static_cast<size_t>(
        std::sqrt(static_cast<double>(matrix.size())));
    std::vector<double> fixed;
    fixed.reserve(filaments * filaments);
    for (size_t i = 0; i < filaments; ++i)
        for (size_t j = 0; j < filaments; ++j) {
            if (i < old_n && j < old_n &&
                i * old_n + j < matrix.size())
                fixed.push_back(matrix[i * old_n + j]);
            else
                fixed.push_back(i == j ? 0.0 : prime);
        }
    return fixed;
}

// Triangle-count warning level: 0 = normal, 1 = large (load /
// slice will take a while), 2 = very large. Nothing is ever
// decimated: paint and detail are kept exactly as they are.
inline int convert_triangle_level(long long total,
                                  long long largest_object) {
    if (total >= 4000000LL || largest_object >= 3000000LL)
        return 2;
    if (total >= 1500000LL || largest_object >= 1000000LL)
        return 1;
    return 0;
}

struct Convert3mfPlan {
    bool convert = false;
    std::string reason; // why not, when convert == false
    std::string source_label;
    std::string source_kind; // Bambu Lab / Prusa / Creality / ...
    std::vector<std::pair<double, double>> plate_shifts; // per plate
    // Rev26: key -> U1-compatible value for the invalid sentinel
    // values above (deserialize-ready). Nothing else is rewritten.
    std::vector<std::pair<std::string, std::string>> normalized_values;
    // Wipe/prime tower positions are plate-relative in Orca (the
    // plate origin is added when slicing), so they only take the
    // recentering delta, never the plate-grid pitch delta.
    std::pair<double, double> wipe_tower_shift{0.0, 0.0};
    // Config keys to erase so U1 / default values take over.
    std::vector<std::string> reset_keys;
    std::string mapped_bed_type; // empty = keep the file's bed type
    // Only foreign-only filament G-code entries are cleared;
    // generic entries and every filament setting are kept.
    bool clear_filament_gcode = false;
    bool filament_gcode_kept_generic = false;
    bool drop_sliced_gcode = false;
    std::vector<std::string> warnings_fr;
    std::vector<std::string> kept_fr;
};

inline bool convert_key_present(const Convert3mfInput& in, const std::string& key) {
    return std::find(in.present_keys.begin(), in.present_keys.end(), key) !=
           in.present_keys.end();
}
inline std::string convert_scalar(const Convert3mfInput& in, const std::string& key) {
    auto it = in.scalar_values.find(key);
    return it == in.scalar_values.end() ? std::string() : it->second;
}

inline Convert3mfPlan plan_convert_3mf(const Convert3mfInput& in) {
    Convert3mfPlan plan;
    if (convert_is_u1_printer(in.printer_model, in.printer_settings_id)) {
        plan.reason = "already_u1";
        return plan;
    }
    if (!convert_is_foreign_project(in.printer_model, in.printer_settings_id,
                                    in.print_settings_id,
                                    in.filament_settings_ids)) {
        plan.reason = "not_foreign";
        return plan;
    }
    plan.convert = true;
    plan.source_kind = convert_source_kind(in.printer_model,
                                           in.printer_settings_id,
                                           in.print_settings_id,
                                           in.filament_settings_ids);
    plan.source_label = !in.printer_model.empty() ? in.printer_model
                        : !in.printer_settings_id.empty() ? in.printer_settings_id
                                                          : plan.source_kind;

    // --- Plates: recenter every plate on the U1 bed, layout kept.
    double src_w = in.source_bed_w, src_d = in.source_bed_d;
    if (src_w <= 0 || src_d <= 0) {
        double h = 0;
        convert_known_bed(in.printer_model, src_w, src_d, h);
    }
    const int plates = std::max(in.plate_count, 1);
    for (int i = 0; i < plates; ++i)
        plan.plate_shifts.push_back(convert_plate_shift(
            i, plates, src_w, src_d, in.target_bed_w, in.target_bed_d));
    if (src_w > 0 && src_d > 0)
        plan.wipe_tower_shift = {(in.target_bed_w - src_w) / 2.0,
                                 (in.target_bed_d - src_d) / 2.0};
    if (src_w <= 0 || src_d <= 0)
        plan.warnings_fr.push_back(
            "Taille du plateau d'origine inconnue : positions gardées "
            "telles quelles, vérifie chaque plateau.");
    if (src_w > in.target_bed_w || src_d > in.target_bed_d)
        plan.warnings_fr.push_back(
            "Plateau d'origine plus grand que celui de la U1 : objets "
            "recentrés, vérifie qu'aucun ne dépasse du plateau.");

    // --- Incompatible settings: reset, never silently kept.
    auto reset_if = [&](const char* key, bool condition, const std::string& warning) {
        if (condition && convert_key_present(in, key)) {
            plan.reset_keys.emplace_back(key);
            if (!warning.empty()) plan.warnings_fr.push_back(warning);
        }
    };
    // Foreign post-process scripts must never run from a downloaded file.
    reset_if("post_process", !convert_scalar(in, "post_process").empty(),
             "Script de post-traitement du fichier retiré (jamais exécuté).");
    // Foreign multi-material routing (AMS/MMU/CFS filament map)
    // points at hardware the U1 does not have: removed, reported.
    // Purge settings (flush volumes, prime volume) are creator
    // print settings: kept exactly as they are, like the rest.
    bool routing_reset = false;
    for (const char* key : {"filament_map", "filament_map_mode"}) {
        if (convert_key_present(in, key)) {
            plan.reset_keys.emplace_back(key);
            routing_reset = true;
        }
    }
    if (routing_reset)
        plan.warnings_fr.push_back(
            "Mapping multi-matériau d'origine retiré (AMS/MMU/CFS, "
            "matériel absent sur la U1) : filaments, couleurs et "
            "volumes de purge gardés tels quels.");
    reset_if("physical_printer_settings_id", true, "");
    reset_if("print_compatible_printers", true, "");
    // Foreign compatibility lists / defaults would hide the kept
    // process and filament presets on the U1 or point at Bambu
    // filament profiles that do not exist here.
    reset_if("compatible_printers", true, "");
    reset_if("compatible_process_expression_group", true, "");
    reset_if("default_filament_profile", true, "");

    // Filament start/end G-code: only the foreign-only entries
    // (AMS/MMU/CFS macros) are cleared; generic entries and every
    // filament temperature / flow / fan setting are kept as-is.
    int filament_gcode_count = 0;
    for (const std::string& g : in.filament_start_gcodes) {
        if (g.empty()) continue;
        if (convert_gcode_is_foreign_only(g)) ++filament_gcode_count;
        else plan.filament_gcode_kept_generic = true;
    }
    for (const std::string& g : in.filament_end_gcodes) {
        if (g.empty()) continue;
        if (convert_gcode_is_foreign_only(g)) ++filament_gcode_count;
        else plan.filament_gcode_kept_generic = true;
    }
    if (filament_gcode_count > 0) {
        plan.clear_filament_gcode = true;
        plan.warnings_fr.push_back(
            "G-code filament d'origine retiré (" +
            std::to_string(filament_gcode_count) +
            " entrée(s)) : températures et débit des filaments gardés" +
            (plan.filament_gcode_kept_generic
                 ? ", G-code filament générique gardé."
                 : "."));
    }
    if (convert_key_present(in, "machine_start_gcode") ||
        convert_key_present(in, "machine_end_gcode") ||
        convert_key_present(in, "change_filament_gcode"))
        plan.warnings_fr.push_back(
            "G-code machine d'origine remplacé par celui du profil "
            "Snapmaker U1.");

    // Bed type outside the U1 set.
    const std::string bed_type = convert_scalar(in, "curr_bed_type");
    auto mapped = convert_map_bed_type(bed_type);
    if (mapped.second) {
        plan.mapped_bed_type = mapped.first;
        plan.warnings_fr.push_back(
            "Plateau « " + bed_type + " » remplacé par « " + mapped.first +
            " » (plateaux U1) : vérifie la température du plateau.");
    }

    // Rev26: invalid sentinel values (auto/default in newer
    // slicers) normalized to U1-compatible ones, reported one by
    // one. Filaments themselves are never changed.
    {
        static const char* invalid_keys[] = {
            "prime_tower_brim_width", "solid_infill_filament",
            "sparse_infill_filament", "wall_filament",
            "tree_support_wall_count",
        };
        std::string detail;
        bool role_normalized = false;
        for (const char* key : invalid_keys) {
            const std::string value = convert_scalar(in, key);
            std::string normalized;
            if (!convert_normalize_invalid_value(key, value, normalized))
                continue;
            plan.normalized_values.emplace_back(key, normalized);
            if (!detail.empty()) detail += ", ";
            detail += std::string(key) + " " + convert_trim(value) +
                      " -> " + normalized;
            role_normalized = role_normalized ||
                std::string(key).find("_filament") != std::string::npos;
        }
        if (!plan.normalized_values.empty())
            plan.warnings_fr.push_back(
                "Valeurs invalides pour la U1 normalisées (" + detail +
                ") : liste, ordre et couleurs des filaments "
                "inchangés" +
                (role_normalized
                     ? ", vérifie murs et remplissage si la pièce est "
                       "multicolore (le filament « par défaut » 0 "
                       "n'existe pas sur la U1, remplacé par le "
                       "filament 1)."
                     : "."));
    }

    // Rev32: layer height kept exactly as the creator set it;
    // only an invalid one (<= 0) is normalized, and said.
    {
        std::string detail;
        for (const char* key :
             {"layer_height", "initial_layer_print_height"}) {
            const std::string value = convert_scalar(in, key);
            std::string normalized;
            if (!convert_normalize_layer_height(key, value,
                                                normalized))
                continue;
            plan.normalized_values.emplace_back(key, normalized);
            if (!detail.empty()) detail += ", ";
            detail += std::string(key) + " " + convert_trim(value) +
                      " -> " + normalized;
        }
        if (!detail.empty())
            plan.warnings_fr.push_back(
                "Hauteur de couche invalide normalisée (" + detail +
                ") : une hauteur valide du créateur est toujours "
                "gardée telle quelle.");
    }

    // Rev29: accelerations / speeds / jerks above the U1 machine
    // max (from the user's U1 preset) clamped to that max, and
    // negative values to 0. Percent forms clamped to 100 % of
    // their clamped base. A limit of 0 (unknown) clamps nothing:
    // no invented max. Filaments are never in these keys.
    {
        struct Limit {
            const std::vector<std::string>* keys;
            double max;
            const char* label;
        };
        const Limit limits[] = {
            {&convert_acceleration_keys(),
             in.machine_max_acceleration, "accélérations"},
            {&convert_speed_keys(), in.machine_max_speed,
             "vitesses"},
            {&convert_jerk_keys(), in.machine_max_jerk, "jerks"},
        };
        for (const Limit& limit : limits) {
            if (limit.max <= 0) continue;
            std::string detail;
            for (const std::string& key : *limit.keys) {
                const std::string value = convert_scalar(in, key);
                if (value.empty()) continue;
                std::string normalized;
                if (!convert_clamp_numeric_list(
                        value, 0.0, limit.max, 100.0, normalized))
                    continue;
                plan.normalized_values.emplace_back(key, normalized);
                if (!detail.empty()) detail += ", ";
                detail += key + " " + convert_trim(value) + " -> " +
                          normalized;
            }
            if (!detail.empty())
                plan.warnings_fr.push_back(
                    std::string("Rev29 : ") + limit.label +
                    " au-dessus du maximum de la U1 ramenées au "
                    "maximum de ton profil U1 (" +
                    std::to_string(
                        static_cast<long long>(limit.max)) +
                    ") : " + detail +
                    ". Filaments inchangés.");
        }
    }

    // Rev29: very large geometry is kept whole (paint included),
    // but said plainly so a long load is not read as a crash.
    {
        const int level = convert_triangle_level(
            in.total_triangles, in.largest_object_triangles);
        if (level > 0)
            plan.warnings_fr.push_back(
                std::string(level == 2
                                ? "Très gros modèle : "
                                : "Gros modèle : ") +
                std::to_string(in.total_triangles) +
                " triangles au total (plus gros objet " +
                std::to_string(in.largest_object_triangles) +
                "). Aucun triangle retiré, peinture gardée : "
                "chargement et découpage peuvent être longs, "
                "laisse le slicer travailler sans le fermer.");
    }

    // Rev29: filament-vector coherence. Counts that disagree,
    // a flush matrix that is not n x n or wipe-tower positions
    // that do not match the plate count are made coherent in
    // the GUI preserving every existing entry; filaments, order
    // and colors themselves are never dropped or reordered.
    {
        const long long colors =
            static_cast<long long>(in.filament_colors.size());
        const bool counts_differ =
            (in.filament_id_count >= 0 && colors > 0 &&
             in.filament_id_count != colors) ||
            (in.filament_type_count >= 0 && colors > 0 &&
             in.filament_type_count != colors);
        const bool flush_bad =
            in.flush_matrix_size >= 0 && colors > 0 &&
            in.flush_matrix_size != colors * colors;
        const bool tower_bad =
            in.wipe_tower_count >= 0 &&
            in.wipe_tower_count != plates;
        if (counts_differ || flush_bad || tower_bad)
            plan.warnings_fr.push_back(
                "Listes de filaments / purges / tour de purge "
                "rendues cohérentes pour la U1 (entrées "
                "existantes gardées, aucune couleur retirée ni "
                "réordonnée).");
    }

    // G-code sliced for the other printer can never print on the U1.
    if (in.has_sliced_gcode) {
        plan.drop_sliced_gcode = true;
        plan.warnings_fr.push_back(
            "Découpage pour l'autre imprimante contenu dans le "
            "fichier retiré : re-découpe sur la U1 avant d'imprimer.");
    }
    if (in.foreign_custom_gcode_count > 0)
        plan.warnings_fr.push_back(
            std::to_string(in.foreign_custom_gcode_count) +
            " G-code personnalisé(s) d'origine retiré(s) des "
            "plateaux (pauses et changements de couleur gardés).");

    // Nozzle mismatch: process settings were tuned for another nozzle.
    if (in.source_nozzle > 0 && in.target_nozzle > 0 &&
        std::abs(in.source_nozzle - in.target_nozzle) > 0.01)
        plan.warnings_fr.push_back(
            "Projet prévu pour une buse de " +
            std::to_string(in.source_nozzle).substr(0, 4) +
            " mm, profil U1 en " +
            std::to_string(in.target_nozzle).substr(0, 4) +
            " mm : vérifie hauteurs de couche et largeurs de ligne.");

    // However many filaments/colors the project has, all of them
    // are kept in order, exactly as they are (rev25).
    if (in.object_exceeds_target)
        plan.warnings_fr.push_back(
            "Un objet dépasse le plateau U1 (270 x 270 x 270) : "
            "position gardée, à réduire ou réorienter avant découpage.");

    // Chamber heating does not exist on the U1: kept value, warned.
    const std::string chamber = convert_scalar(in, "chamber_temperature");
    if (!chamber.empty() && chamber != "0")
        plan.warnings_fr.push_back(
            "Température de chambre d'origine ignorée sur la U1 "
            "(pas de chambre chauffée).");
    const std::string timelapse = convert_scalar(in, "timelapse_type");
    if (!timelapse.empty() && timelapse != "0" &&
        convert_lower(timelapse) != "none")
        plan.warnings_fr.push_back(
            "Timelapse d'origine gardé dans les réglages : vérifie "
            "le résultat sur la U1, ou désactive-le.");

    if (in.source_config_skipped > 0)
        plan.warnings_fr.push_back(
            std::to_string(in.source_config_skipped) +
            " réglage(s) d'origine sans équivalent direct sur la "
            "U1 non repris : filaments, couleurs et autres "
            "réglages gardés tels quels.");

    // --- What is kept, said plainly in the summary.
    plan.kept_fr.push_back(
        std::to_string(in.object_count) + " objet(s) sur " +
        std::to_string(plates) + " plateau(x), positions recentrées "
        "sur le plateau U1.");
    if (!in.filament_colors.empty() || !in.filament_settings_ids.empty())
        plan.kept_fr.push_back(
            std::to_string(std::max(in.filament_colors.size(),
                                    in.filament_settings_ids.size())) +
            " filament(s) gardé(s) tels quels : noms, ordre, "
            "couleurs, peinture, types et réglages inchangés, "
            "aucun filament ajouté, retiré ou remplacé.");
    plan.kept_fr.push_back(
        "Réglages du projet gardés tels quels (hauteur de couche "
        "gardée sauf valeur invalide, murs, remplissage, "
        "supports, vitesses, purges) : seuls les réglages "
        "incompatibles avec la U1 sont modifiés et dits "
        "ci-dessus ; vérifie vitesses et températures pour la "
        "U1 avant de découper.");
    plan.kept_fr.push_back(
        "Profil imprimante : " +
        (in.target_printer_preset.empty() ? std::string("Snapmaker U1")
                                          : in.target_printer_preset) + ".");
    return plan;
}

// ---------------------------------------------------------------------------
// PrusaSlicer projects (rev25): settings live in
// Metadata/Slic3r_PE.config ("key = value" lines, ";" lists),
// which the stock importer does not load into the project config.
// This pure parser/mapper turns the known keys into Orca keys
// with deserialize-ready values, so the GUI can inject exactly the
// creator's filaments, colors and settings, unchanged. A key with
// no direct Orca equivalent, or an enum value Orca does not know,
// is skipped and counted, never guessed. Machine keys (bed shape,
// start/end G-code, limits) are not injected: the U1 profile
// replaces them, as for every other source.
// ---------------------------------------------------------------------------

inline std::map<std::string, std::string> parse_slic3r_pe_config(
        const std::string& text) {
    std::map<std::string, std::string> values;
    size_t pos = 0;
    while (pos <= text.size()) {
        const size_t eol = text.find('\n', pos);
        const std::string line = convert_trim(text.substr(
            pos, eol == std::string::npos ? std::string::npos : eol - pos));
        pos = eol == std::string::npos ? text.size() + 1 : eol + 1;
        if (line.empty() || line[0] == '#' || line[0] == '[') continue;
        const size_t eq = line.find('=');
        if (eq == std::string::npos) continue;
        const std::string key = convert_trim(line.substr(0, eq));
        if (!key.empty()) values[key] = convert_trim(line.substr(eq + 1));
    }
    return values;
}

// C-style string list as Prusa/Orca store preset names:
// "Name A";"Name B" with \" and \\ escapes. Unquoted single
// values come back as one entry.
inline std::vector<std::string> convert_parse_string_list(
        const std::string& value) {
    std::vector<std::string> out;
    std::string current;
    bool in_quotes = false, escaped = false, any = false;
    for (char c : value) {
        if (escaped) {
            current += c == 'n' ? '\n' : c;
            escaped = false;
            any = true;
        } else if (c == '\\' && in_quotes) {
            escaped = true;
        } else if (c == '"') {
            in_quotes = !in_quotes;
            any = true;
        } else if (c == ';' && !in_quotes) {
            out.push_back(convert_trim(current));
            current.clear();
            any = false;
        } else {
            current += c;
            any = true;
        }
    }
    if (any || !current.empty()) out.push_back(convert_trim(current));
    return out;
}

inline std::vector<std::string> convert_split_semicolon(
        const std::string& value) {
    std::vector<std::string> out;
    size_t pos = 0;
    while (pos <= value.size()) {
        const size_t sep = value.find(';', pos);
        out.push_back(convert_trim(value.substr(
            pos, sep == std::string::npos ? std::string::npos : sep - pos)));
        if (sep == std::string::npos) break;
        pos = sep + 1;
    }
    while (!out.empty() && out.back().empty()) out.pop_back();
    return out;
}

struct PrusaMappedConfig {
    std::string printer_model;
    std::string printer_settings_id;
    std::vector<std::string> filament_colors;
    std::vector<std::string> filament_names;
    double bed_w = 0, bed_d = 0, bed_h = 0, nozzle = 0;
    // Orca key -> deserialize-ready value, creator values unchanged.
    std::vector<std::pair<std::string, std::string>> entries;
    int skipped_keys = 0; // known source keys with no safe equivalent
};

inline PrusaMappedConfig map_prusa_config(
        const std::map<std::string, std::string>& src) {
    PrusaMappedConfig out;
    auto get = [&src](const char* key) -> std::string {
        const auto it = src.find(key);
        return it == src.end() ? std::string() : it->second;
    };
    out.printer_model = get("printer_model");
    if (!out.printer_model.empty() &&
        !convert_contains_ci(out.printer_model, "prusa") &&
        !convert_is_u1_printer(out.printer_model, ""))
        out.printer_model = "Prusa " + out.printer_model;
    out.printer_settings_id = get("printer_settings_id");
    if (out.printer_settings_id.empty())
        out.printer_settings_id = get("printer_preset");
    out.filament_colors = convert_split_semicolon(get("filament_colour"));
    if (out.filament_colors.empty())
        out.filament_colors = convert_split_semicolon(get("extruder_colour"));
    out.filament_names = convert_parse_string_list(get("filament_settings_id"));
    // bed_shape = 0x0,250x0,250x210,0x210
    {
        double min_x = 1e9, min_y = 1e9, max_x = -1e9, max_y = -1e9;
        const std::string shape = get("bed_shape");
        size_t pos = 0;
        while (pos < shape.size()) {
            const size_t comma = shape.find(',', pos);
            const std::string point = shape.substr(
                pos, comma == std::string::npos ? std::string::npos
                                                : comma - pos);
            const size_t x = point.find('x');
            if (x != std::string::npos) {
                try {
                    const double px = std::stod(point.substr(0, x));
                    const double py = std::stod(point.substr(x + 1));
                    min_x = std::min(min_x, px); max_x = std::max(max_x, px);
                    min_y = std::min(min_y, py); max_y = std::max(max_y, py);
                } catch (...) {}
            }
            if (comma == std::string::npos) break;
            pos = comma + 1;
        }
        if (max_x > min_x) out.bed_w = max_x - min_x;
        if (max_y > min_y) out.bed_d = max_y - min_y;
    }
    try {
        if (!get("max_print_height").empty())
            out.bed_h = std::stod(get("max_print_height"));
        const auto nozzles = convert_split_semicolon(get("nozzle_diameter"));
        if (!nozzles.empty()) out.nozzle = std::stod(nozzles.front());
    } catch (...) {}

    enum class Kind { Scalar, NumList, StrList, Bool, Enum };
    struct Mapping { const char* from; const char* to; Kind kind; };
    static const Mapping mappings[] = {
        // Filaments: names, colors, types and every setting kept.
        {"filament_settings_id", "filament_settings_id", Kind::StrList},
        {"filament_colour", "filament_colour", Kind::StrList},
        {"extruder_colour", "filament_colour", Kind::StrList},
        {"filament_type", "filament_type", Kind::StrList},
        {"temperature", "nozzle_temperature", Kind::NumList},
        {"first_layer_temperature", "nozzle_temperature_initial_layer",
         Kind::NumList},
        {"bed_temperature", "hot_plate_temp", Kind::NumList},
        {"first_layer_bed_temperature", "hot_plate_temp_initial_layer",
         Kind::NumList},
        {"extrusion_multiplier", "filament_flow_ratio", Kind::NumList},
        {"filament_max_volumetric_speed", "filament_max_volumetric_speed",
         Kind::NumList},
        {"filament_density", "filament_density", Kind::NumList},
        {"filament_diameter", "filament_diameter", Kind::NumList},
        {"fan_min_speed", "fan_min_speed", Kind::NumList},
        {"fan_max_speed", "fan_max_speed", Kind::NumList},
        {"bridge_fan_speed", "bridge_fan_speed", Kind::NumList},
        {"slowdown_below_layer_time", "slowdown_below_layer_time",
         Kind::NumList},
        {"min_print_speed", "min_print_speed", Kind::NumList},
        {"disable_fan_first_layers", "close_fan_the_first_x_layers",
         Kind::NumList},
        // Process settings, creator values unchanged.
        {"print_settings_id", "print_settings_id", Kind::Scalar},
        {"layer_height", "layer_height", Kind::Scalar},
        {"first_layer_height", "initial_layer_print_height", Kind::Scalar},
        {"perimeters", "wall_loops", Kind::Scalar},
        {"top_solid_layers", "top_shell_layers", Kind::Scalar},
        {"bottom_solid_layers", "bottom_shell_layers", Kind::Scalar},
        {"fill_density", "sparse_infill_density", Kind::Scalar},
        {"fill_pattern", "sparse_infill_pattern", Kind::Enum},
        {"support_material", "enable_support", Kind::Bool},
        {"support_threshold_angle", "support_threshold_angle", Kind::Scalar},
        {"brim_width", "brim_width", Kind::Scalar},
        {"skirt_loops", "skirt_loops", Kind::Scalar},
        {"seam_position", "seam_position", Kind::Enum},
        {"external_perimeter_speed", "outer_wall_speed", Kind::Scalar},
        {"perimeter_speed", "inner_wall_speed", Kind::Scalar},
        {"infill_speed", "sparse_infill_speed", Kind::Scalar},
        {"top_solid_infill_speed", "top_surface_speed", Kind::Scalar},
        {"travel_speed", "travel_speed", Kind::Scalar},
        {"first_layer_speed", "initial_layer_speed", Kind::Scalar},
        {"bridge_speed", "bridge_speed", Kind::Scalar},
        {"gap_fill_speed", "gap_infill_speed", Kind::Scalar},
        {"support_material_speed", "support_speed", Kind::Scalar},
        {"default_acceleration", "default_acceleration", Kind::Scalar},
        {"external_perimeter_acceleration", "outer_wall_acceleration",
         Kind::Scalar},
        {"perimeter_acceleration", "inner_wall_acceleration", Kind::Scalar},
        {"travel_acceleration", "travel_acceleration", Kind::Scalar},
        {"first_layer_acceleration", "initial_layer_acceleration",
         Kind::Scalar},
        {"wipe_tower_width", "wipe_tower_width", Kind::Scalar},
        {"wipe_tower_x", "wipe_tower_x", Kind::NumList},
        {"wipe_tower_y", "wipe_tower_y", Kind::NumList},
    };
    static const char* enum_values[] = {
        "gyroid", "grid", "concentric", "rectilinear", "honeycomb",
        "lightning", "nearest", "aligned", "random", "back",
    };
    std::vector<std::string> done;
    for (const Mapping& m : mappings) {
        const std::string value = get(m.from);
        if (value.empty()) continue;
        if (std::find(done.begin(), done.end(), m.to) != done.end())
            continue; // filament_colour wins over extruder_colour
        std::string ready = value;
        if (m.kind == Kind::NumList) {
            // Orca numeric vectors deserialize comma-separated;
            // Prusa writes ";" lists. Values themselves unchanged.
            std::replace(ready.begin(), ready.end(), ';', ',');
        } else if (m.kind == Kind::Bool) {
            if (ready != "0" && ready != "1") { ++out.skipped_keys; continue; }
        } else if (m.kind == Kind::Enum) {
            bool known = false;
            for (const char* v : enum_values) known = known || ready == v;
            if (!known) { ++out.skipped_keys; continue; }
        }
        done.emplace_back(m.to);
        out.entries.emplace_back(m.to, ready);
    }
    // Filament G-code: only a quoted C-style list can be split
    // safely per filament; an unquoted value mixes ";" comments
    // with separators, so it is skipped and counted rather than
    // mangled. Foreign-only entries are then cleared by the plan.
    for (const auto& pair : {std::pair<const char*, const char*>{
             "start_filament_gcode", "filament_start_gcode"},
         {"end_filament_gcode", "filament_end_gcode"}}) {
        const std::string value = get(pair.first);
        if (value.empty()) continue;
        if (value.find('"') == std::string::npos &&
            convert_split_semicolon(value).size() > 1 &&
            out.filament_colors.size() > 1) {
            ++out.skipped_keys;
            continue;
        }
        out.entries.emplace_back(pair.second, value);
    }
    return out;
}

// Summary shown once after the converted project is on the plate.
// The original file is untouched; saving writes "<name> - U1".
inline std::string convert_summary_fr(const Convert3mfPlan& plan,
                                      const std::string& file_name) {
    std::string out = "Fichier " + plan.source_kind +
                      " converti pour la Snapmaker U1 : « " +
                      file_name + " » (" + plan.source_label + ").\n\nGardé :\n";
    for (const std::string& line : plan.kept_fr) out += "• " + line + "\n";
    if (!plan.warnings_fr.empty()) {
        out += "\nÀ vérifier (réglages incompatibles retirés ou adaptés) :\n";
        for (const std::string& line : plan.warnings_fr) out += "• " + line + "\n";
    }
    out += "\nLe fichier d'origine n'est pas modifié : enregistrer "
           "écrira un nouveau fichier « - U1 ».\n"
           "Filaments, couleurs et réglages sont tels quels : "
           "aucun changement de filament, aucune synchronisation "
           "proposée.";
    return out;
}

} // namespace multiace

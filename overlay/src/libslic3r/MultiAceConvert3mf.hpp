#pragma once
// Rev17 (Fabrice 2026-12-30): open a MakerWorld / Bambu Lab 3MF and
// convert it automatically to the Snapmaker U1, like the existing
// Bambu -> U1 converters, but inside the slicer and in memory only.
// Pure logic, no GUI / network / file access: the GUI layer reads the
// archive with the stock importer, asks here for a plan, then applies
// it to the loaded config / plates before anything is selected.
// Rules (Fabrice): objects, plates, paint colors and compatible
// project settings are kept; the printer profile becomes the user's
// Snapmaker U1 profile; ACE filaments then come from the existing
// MultiACE Sync window (installation lanes, cancel = colors kept);
// incompatible settings are reset and reported, never silently kept
// when they could break the print; the original file is never
// written (conversion in memory, project renamed "<name> - U1" so a
// later Save writes a new file). A file already for the U1, or not
// Bambu at all, is left completely untouched.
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

// Known Bambu bed sizes, used only when the file carries no usable
// printable_area. Unknown model = 0: positions are then kept as-is
// and the user is warned, rather than guessing a translation.
inline void convert_known_bambu_bed(const std::string& printer_model,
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
    }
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
// Effect. A Bambu plate type outside that set is mapped to the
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

// Bambu-only G-code macros (AMS M62x, claim/scan M1002/M97x, sounds
// M1006, chamber fan M142, virtual tools T1000/T1100/T255). Such
// code must never reach the U1: filament / custom G-code carrying it
// is dropped and reported. Generic G-code is kept.
inline bool convert_gcode_is_bambu_only(const std::string& gcode) {
    static const char* tokens[] = {
        "M620", "M621", "M622", "M623", "M628", "M629",
        "M1002", "M1006", "M970", "M971", "M972", "M973", "M974",
        "M975", "M976", "M977", "M991", "M142",
        "T1000", "T1100", "T255",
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
    // The word AMS (AMS2 included), not a substring: "params" or
    // "grams" in a comment must not condemn generic G-code.
    const std::string lower = convert_lower(gcode);
    size_t pos = 0;
    while ((pos = lower.find("ams", pos)) != std::string::npos) {
        const bool left_ok = pos == 0 ||
            !(std::isalnum(static_cast<unsigned char>(lower[pos - 1])));
        const size_t after = pos + 3;
        const bool right_ok = after >= lower.size() ||
            !(std::isalpha(static_cast<unsigned char>(lower[after])));
        if (left_ok && right_ok) return true;
        ++pos;
    }
    return false;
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
};

struct Convert3mfPlan {
    bool convert = false;
    std::string reason; // why not, when convert == false
    std::string source_label;
    std::vector<std::pair<double, double>> plate_shifts; // per plate
    // Wipe/prime tower positions are plate-relative in Orca (the
    // plate origin is added when slicing), so they only take the
    // recentering delta, never the plate-grid pitch delta.
    std::pair<double, double> wipe_tower_shift{0.0, 0.0};
    // Config keys to erase so U1 / default values take over.
    std::vector<std::string> reset_keys;
    std::string mapped_bed_type; // empty = keep the file's bed type
    // Only Bambu-only filament G-code entries are cleared; generic
    // entries (pressure advance, temperatures...) are kept.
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
    if (!convert_is_bambu_project(in.printer_model, in.printer_settings_id,
                                  in.print_settings_id, in.filament_settings_ids)) {
        plan.reason = "not_bambu";
        return plan;
    }
    plan.convert = true;
    plan.source_label = !in.printer_model.empty() ? in.printer_model
                        : !in.printer_settings_id.empty() ? in.printer_settings_id
                                                          : std::string("Bambu Lab");

    // --- Plates: recenter every plate on the U1 bed, layout kept.
    double src_w = in.source_bed_w, src_d = in.source_bed_d;
    if (src_w <= 0 || src_d <= 0) {
        double h = 0;
        convert_known_bambu_bed(in.printer_model, src_w, src_d, h);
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
    // AMS filament mapping / purge volumes: meaningless on the U1,
    // MultiACE attribution replaces them.
    bool ams_reset = false;
    for (const char* key : {"filament_map", "filament_map_mode",
                            "flush_volumes_matrix", "flush_volumes_vector"}) {
        if (convert_key_present(in, key)) {
            plan.reset_keys.emplace_back(key);
            ams_reset = true;
        }
    }
    if (ams_reset)
        plan.warnings_fr.push_back(
            "Réglages AMS Bambu retirés (mapping et volumes de purge) : "
            "l'attribution MultiACE les remplace.");
    // AMS prime volume would purge like a Bambu on every change.
    reset_if("prime_volume", true,
             "Volume de purge Bambu retiré, valeur par défaut reprise : "
             "à vérifier avant découpage.");
    reset_if("physical_printer_settings_id", true, "");
    reset_if("print_compatible_printers", true, "");
    // Bambu compatibility lists / defaults would hide the kept
    // process and filament presets on the U1 or point at Bambu
    // filament profiles that do not exist here.
    reset_if("compatible_printers", true, "");
    reset_if("compatible_process_expression_group", true, "");
    reset_if("default_filament_profile", true, "");

    // Filament start/end G-code: only the Bambu-only entries (AMS
    // macros) are cleared; generic entries and the filament
    // temperatures / flow / fan are kept.
    int filament_gcode_count = 0;
    for (const std::string& g : in.filament_start_gcodes) {
        if (g.empty()) continue;
        if (convert_gcode_is_bambu_only(g)) ++filament_gcode_count;
        else plan.filament_gcode_kept_generic = true;
    }
    for (const std::string& g : in.filament_end_gcodes) {
        if (g.empty()) continue;
        if (convert_gcode_is_bambu_only(g)) ++filament_gcode_count;
        else plan.filament_gcode_kept_generic = true;
    }
    if (filament_gcode_count > 0) {
        plan.clear_filament_gcode = true;
        plan.warnings_fr.push_back(
            "G-code filament Bambu retiré (" +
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
            "G-code machine Bambu remplacé par celui du profil "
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

    // Bambu-sliced G-code inside the file can never print on the U1.
    if (in.has_sliced_gcode) {
        plan.drop_sliced_gcode = true;
        plan.warnings_fr.push_back(
            "Découpage Bambu contenu dans le fichier retiré : "
            "re-découpe sur la U1 avant d'imprimer.");
    }
    if (in.foreign_custom_gcode_count > 0)
        plan.warnings_fr.push_back(
            std::to_string(in.foreign_custom_gcode_count) +
            " G-code personnalisé(s) Bambu retiré(s) des plateaux "
            "(pauses et changements de couleur gardés).");

    // Nozzle mismatch: process settings were tuned for another nozzle.
    if (in.source_nozzle > 0 && in.target_nozzle > 0 &&
        std::abs(in.source_nozzle - in.target_nozzle) > 0.01)
        plan.warnings_fr.push_back(
            "Projet prévu pour une buse de " +
            std::to_string(in.source_nozzle).substr(0, 4) +
            " mm, profil U1 en " +
            std::to_string(in.target_nozzle).substr(0, 4) +
            " mm : vérifie hauteurs de couche et largeurs de ligne.");

    // More colors than any installation has lanes (16 max): kept,
    // same spool can serve several colors at print time (rev13).
    if (in.filament_colors.size() > 16)
        plan.warnings_fr.push_back(
            std::to_string(in.filament_colors.size()) +
            " couleurs dans le projet, plus que les 16 bobines maximum : "
            "couleurs gardées, une même bobine pourra servir pour "
            "plusieurs couleurs à l'impression.");
    if (in.object_exceeds_target)
        plan.warnings_fr.push_back(
            "Un objet dépasse le plateau U1 (270 x 270 x 270) : "
            "position gardée, à réduire ou réorienter avant découpage.");

    // Chamber heating does not exist on the U1: kept value, warned.
    const std::string chamber = convert_scalar(in, "chamber_temperature");
    if (!chamber.empty() && chamber != "0")
        plan.warnings_fr.push_back(
            "Température de chambre Bambu ignorée sur la U1 "
            "(pas de chambre chauffée).");
    const std::string timelapse = convert_scalar(in, "timelapse_type");
    if (!timelapse.empty() && timelapse != "0" &&
        convert_lower(timelapse) != "none")
        plan.warnings_fr.push_back(
            "Timelapse Bambu gardé dans les réglages : vérifie le "
            "résultat sur la U1, ou désactive-le.");

    // --- What is kept, said plainly in the summary.
    plan.kept_fr.push_back(
        std::to_string(in.object_count) + " objet(s) sur " +
        std::to_string(plates) + " plateau(x), positions recentrées "
        "sur le plateau U1.");
    if (!in.filament_colors.empty())
        plan.kept_fr.push_back(
            std::to_string(in.filament_colors.size()) +
            " couleur(s) du projet gardée(s), peinture comprise.");
    plan.kept_fr.push_back(
        "Réglages du projet compatibles gardés tels quels (couches, "
        "murs, remplissage, supports, vitesses) : vérifie vitesses "
        "et températures pour la U1 avant de découper.");
    plan.kept_fr.push_back(
        "Profil imprimante : " +
        (in.target_printer_preset.empty() ? std::string("Snapmaker U1")
                                          : in.target_printer_preset) + ".");
    return plan;
}

// Summary shown once after the converted project is on the plate.
// The original file is untouched; saving writes "<name> - U1".
inline std::string convert_summary_fr(const Convert3mfPlan& plan,
                                      const std::string& file_name) {
    std::string out = "Fichier Bambu converti pour la Snapmaker U1 : « " +
                      file_name + " » (" + plan.source_label + ").\n\nGardé :\n";
    for (const std::string& line : plan.kept_fr) out += "• " + line + "\n";
    if (!plan.warnings_fr.empty()) {
        out += "\nÀ vérifier (réglages incompatibles retirés ou adaptés) :\n";
        for (const std::string& line : plan.warnings_fr) out += "• " + line + "\n";
    }
    out += "\nLe fichier d'origine n'est pas modifié : enregistrer "
           "écrira un nouveau fichier « - U1 ».\n"
           "Bobines ACE : ouvre MultiACE Sync pour attribuer les "
           "couleurs aux bobines de ton installation (annuler garde "
           "les couleurs du projet).";
    return out;
}

} // namespace multiace

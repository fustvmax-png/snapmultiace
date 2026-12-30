// Offline tests rev17: MakerWorld / Bambu 3MF -> Snapmaker U1
// conversion plan, varied simulated files. Pure logic only: the GUI
// adapter applies the plan to the stock importer's config/model.
#include "../overlay/src/libslic3r/MultiAceConvert3mf.hpp"

#include <cassert>
#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

using namespace multiace;

static bool near(double a, double b) { return std::abs(a - b) < 1e-9; }
static bool has_warning(const Convert3mfPlan& plan, const std::string& needle) {
    for (const std::string& w : plan.warnings_fr)
        if (w.find(needle) != std::string::npos) return true;
    return false;
}
static bool resets(const Convert3mfPlan& plan, const std::string& key) {
    for (const std::string& k : plan.reset_keys)
        if (k == key) return true;
    return false;
}

static Convert3mfInput x1c() {
    Convert3mfInput in;
    in.printer_model = "Bambu Lab X1 Carbon";
    in.printer_settings_id = "Bambu Lab X1 Carbon 0.4 nozzle";
    in.print_settings_id = "0.20mm Standard @BBL X1C";
    in.filament_settings_ids = {"Bambu PLA Basic @BBL X1C", "Bambu PLA Basic @BBL X1C",
                                "Bambu PETG HF @BBL X1C", "Bambu PLA Basic @BBL X1C"};
    in.filament_colors = {"#FF0000", "#00FF00", "#0000FF", "#FFFF00"};
    in.filament_types = {"PLA", "PLA", "PETG", "PLA"};
    in.source_bed_w = in.source_bed_d = in.source_bed_h = 256;
    in.source_nozzle = 0.4;
    in.target_printer_preset = "Snapmaker U1 (0.4 nozzle)";
    in.plate_count = 1;
    in.object_count = 3;
    in.present_keys = {"printer_model", "machine_start_gcode", "machine_end_gcode",
                       "change_filament_gcode", "layer_height", "wall_loops",
                       "enable_support", "filament_colour", "curr_bed_type",
                       "filament_map", "filament_map_mode", "flush_volumes_matrix",
                       "flush_volumes_vector", "prime_volume", "wipe_tower_x"};
    in.scalar_values["curr_bed_type"] = "Textured PEI Plate";
    return in;
}

int main() {
    // Detection: Bambu by model / preset / @BBL suffix; U1 and other
    // printers never converted.
    assert(convert_is_bambu_project("Bambu Lab P1S", "", "", {}));
    assert(convert_is_bambu_project("", "Bambu Lab A1 mini 0.4 nozzle", "", {}));
    assert(convert_is_bambu_project("", "", "0.16mm Optimal @BBL X1C", {}));
    assert(convert_is_bambu_project("", "", "", {"Generic PLA @BBL A1"}));
    assert(!convert_is_bambu_project("Snapmaker U1", "Snapmaker U1 (0.4 nozzle)",
                                     "0.20mm Standard @BBL X1C", {}));
    assert(!convert_is_bambu_project("Creality K1", "Creality K1 0.4 nozzle",
                                     "0.20mm Standard", {"Generic PLA"}));
    assert(!convert_is_bambu_project("", "", "", {}));
    // Foreign printer merely using Bambu filament / @BBL process
    // presets: its own printer identity wins, never converted.
    assert(!convert_is_bambu_project("Creality K1", "Creality K1 0.4 nozzle",
                                     "0.20mm Standard @BBL X1C",
                                     {"Bambu PLA Basic @BBL X1C"}));
    assert(!convert_is_bambu_project("Prusa MK4", "",
                                     "0.20mm Quality @BBL X1C", {}));
    // No printer identity at all: @BBL clues still detect MakerWorld.
    assert(convert_is_bambu_project("", "", "0.20mm Standard @BBL P1S",
                                    {"Generic PLA"}));

    // X1C single plate: converted, recentered 256 -> 270 (+7,+7),
    // colors/paint kept (plan never touches them), AMS keys reset,
    // machine G-code replacement reported, bed type kept.
    {
        Convert3mfPlan plan = plan_convert_3mf(x1c());
        assert(plan.convert && plan.source_label == "Bambu Lab X1 Carbon");
        assert(plan.plate_shifts.size() == 1);
        assert(near(plan.plate_shifts[0].first, 7.0));
        assert(near(plan.plate_shifts[0].second, 7.0));
        assert(near(plan.wipe_tower_shift.first, 7.0));
        assert(near(plan.wipe_tower_shift.second, 7.0));
        assert(resets(plan, "filament_map") && resets(plan, "flush_volumes_matrix"));
        assert(resets(plan, "prime_volume"));
        assert(!resets(plan, "layer_height") && !resets(plan, "filament_colour"));
        assert(plan.mapped_bed_type.empty());
        assert(has_warning(plan, "G-code machine Bambu"));
        assert(has_warning(plan, "AMS"));
        assert(!plan.drop_sliced_gcode && !plan.clear_filament_gcode);
        const std::string summary = convert_summary_fr(plan, "loup.3mf");
        assert(summary.find("4 couleur(s)") != std::string::npos);
        assert(summary.find("fichier d'origine n'est pas modifié") != std::string::npos);
        assert(summary.find("MultiACE Sync") != std::string::npos);
    }

    // Multi-plate P1S, 4 plates (2x2 grid): each plate recenters on
    // its U1 plate; instance centres map back to their source plate.
    {
        Convert3mfInput in = x1c();
        in.printer_model = "Bambu Lab P1S";
        in.plate_count = 4;
        in.object_count = 9;
        Convert3mfPlan plan = plan_convert_3mf(in);
        assert(plan.convert && plan.plate_shifts.size() == 4);
        // plate 0: +7,+7 ; plate 1 (col 1): 1.2*14+7 ; plate 2 (row 1): +7, -(1.2*14)+7
        assert(near(plan.plate_shifts[1].first, 23.8));
        assert(near(plan.plate_shifts[1].second, 7.0));
        assert(near(plan.plate_shifts[2].first, 7.0));
        assert(near(plan.plate_shifts[2].second, -9.8));
        assert(near(plan.plate_shifts[3].first, 23.8));
        assert(near(plan.plate_shifts[3].second, -9.8));
        // Wipe tower is plate-relative: recentering delta only,
        // never the plate-grid pitch (else plate 2+ tower leaves
        // its plate / lands on the objects).
        assert(near(plan.wipe_tower_shift.first, 7.0));
        assert(near(plan.wipe_tower_shift.second, 7.0));
        // centres: plate pitch 307.2, rows towards -Y
        assert(convert_plate_index_for_center(128, 128, 4, 256, 256) == 0);
        assert(convert_plate_index_for_center(307.2 + 128, 128, 4, 256, 256) == 1);
        assert(convert_plate_index_for_center(128, -307.2 + 128, 4, 256, 256) == 2);
        assert(convert_plate_index_for_center(307.2 + 200, -307.2 + 40, 4, 256, 256) == 3);
        // unprintable area / far outside: left as-is
        assert(convert_plate_index_for_center(2000, 128, 4, 256, 256) == -1);
        assert(convert_plate_index_for_center(128, 2000, 4, 256, 256) == -1);
        assert(convert_plate_cols(1) == 1 && convert_plate_cols(2) == 2);
        assert(convert_plate_cols(4) == 2 && convert_plate_cols(5) == 3);
        assert(convert_plate_cols(9) == 3 && convert_plate_cols(10) == 4);
    }

    // A1 mini 180 -> 270: big recentering, known-bed fallback when
    // printable_area is missing, single color kept.
    {
        Convert3mfInput in = x1c();
        in.printer_model = "Bambu Lab A1 mini";
        in.printer_settings_id = "Bambu Lab A1 mini 0.4 nozzle";
        in.source_bed_w = in.source_bed_d = in.source_bed_h = 0;
        in.filament_colors = {"#123456"};
        in.filament_settings_ids = {"Bambu PLA Basic @BBL A1M"};
        Convert3mfPlan plan = plan_convert_3mf(in);
        assert(plan.convert);
        assert(near(plan.plate_shifts[0].first, 45.0));
        assert(near(plan.plate_shifts[0].second, 45.0));
        assert(!has_warning(plan, "inconnue"));
    }

    // Unknown Bambu model without printable_area: converted but
    // positions kept and warned, never guessed.
    {
        Convert3mfInput in = x1c();
        in.printer_model = "Bambu Lab Z9";
        in.printer_settings_id = "Bambu Lab Z9 0.4 nozzle";
        in.source_bed_w = in.source_bed_d = in.source_bed_h = 0;
        in.plate_count = 2;
        Convert3mfPlan plan = plan_convert_3mf(in);
        assert(plan.convert);
        assert(near(plan.plate_shifts[1].first, 0.0));
        assert(near(plan.wipe_tower_shift.first, 0.0));
        assert(has_warning(plan, "inconnue"));
    }

    // H2D bed bigger than the U1 (350x320 -> 270, known-bed
    // fallback): recentered towards the middle and warned about
    // possible overhang, wipe tower follows the same delta.
    {
        Convert3mfInput in = x1c();
        in.printer_model = "Bambu Lab H2D";
        in.printer_settings_id = "Bambu Lab H2D 0.4 nozzle";
        in.source_bed_w = in.source_bed_d = in.source_bed_h = 0;
        Convert3mfPlan plan = plan_convert_3mf(in);
        assert(plan.convert);
        assert(near(plan.plate_shifts[0].first, -40.0));
        assert(near(plan.plate_shifts[0].second, -25.0));
        assert(near(plan.wipe_tower_shift.first, -40.0));
        assert(has_warning(plan, "plus grand que celui de la U1"));
        assert(!has_warning(plan, "inconnue"));
    }

    // Incompatible extras: post-process script, filament G-code,
    // sliced G-code, foreign custom G-code, Cool Plate, chamber,
    // timelapse, 0.6 nozzle, object too big, >16 colors.
    {
        Convert3mfInput in = x1c();
        in.present_keys.push_back("post_process");
        in.scalar_values["post_process"] = "/tmp/evil.py";
        in.scalar_values["curr_bed_type"] = "Cool Plate";
        in.scalar_values["chamber_temperature"] = "45";
        in.scalar_values["timelapse_type"] = "1";
        in.present_keys.push_back("compatible_printers");
        in.present_keys.push_back("compatible_process_expression_group");
        in.present_keys.push_back("default_filament_profile");
        in.filament_start_gcodes = {"M620 S0A\n", "M900 K0.02 ; pressure advance\n", "", ""};
        in.filament_end_gcodes = {"", "M621 S1A", "", ""};
        in.has_sliced_gcode = true;
        in.foreign_custom_gcode_count = 2;
        in.source_nozzle = 0.6;
        in.object_exceeds_target = true;
        in.filament_colors.assign(20, "#ABCDEF");
        Convert3mfPlan plan = plan_convert_3mf(in);
        assert(plan.convert && resets(plan, "post_process"));
        assert(resets(plan, "compatible_printers"));
        assert(resets(plan, "compatible_process_expression_group"));
        assert(resets(plan, "default_filament_profile"));
        // Only the two AMS entries are cleared; the generic
        // pressure-advance entry is kept and said so.
        assert(plan.clear_filament_gcode && plan.filament_gcode_kept_generic);
        assert(has_warning(plan, "2 entrée(s)"));
        assert(has_warning(plan, "générique gardé"));
        assert(plan.drop_sliced_gcode);
        assert(plan.mapped_bed_type == "High Temp Plate");
        assert(has_warning(plan, "post-traitement"));
        assert(has_warning(plan, "G-code filament"));
        assert(has_warning(plan, "Découpage Bambu"));
        assert(has_warning(plan, "personnalisé"));
        assert(has_warning(plan, "Cool Plate"));
        assert(has_warning(plan, "chambre"));
        assert(has_warning(plan, "Timelapse"));
        assert(has_warning(plan, "buse"));
        assert(has_warning(plan, "dépasse le plateau U1"));
        assert(has_warning(plan, "20 couleurs"));
    }

    // Bed type mapping table.
    assert(convert_map_bed_type("Textured PEI Plate").second == false);
    assert(convert_map_bed_type("High Temp Plate").second == false);
    assert(convert_map_bed_type("Graphic Effect Plate").second == false);
    assert(convert_map_bed_type("Textured Cool Plate").first == "Textured PEI Plate");
    assert(convert_map_bed_type("Engineering Plate").first == "High Temp Plate");
    assert(convert_map_bed_type("Supertack Plate").first == "High Temp Plate");
    assert(convert_map_bed_type("").second == false);

    // Bambu-only G-code classifier: AMS macros yes, generic no,
    // no false positive on longer codes / words.
    assert(convert_gcode_is_bambu_only("M620 S[next_extruder]A"));
    assert(convert_gcode_is_bambu_only("M1002 gcode_claim_action : 2"));
    assert(convert_gcode_is_bambu_only("T1000\nG1 X10"));
    assert(convert_gcode_is_bambu_only("; switch AMS slot"));
    assert(convert_gcode_is_bambu_only("; AMS2 drying"));
    assert(!convert_gcode_is_bambu_only("M600\nG1 X10 Y10\nM104 S200"));
    assert(!convert_gcode_is_bambu_only("M6200 S1")); // different code
    assert(!convert_gcode_is_bambu_only(""));
    // "ams" as a substring of an ordinary word is not the AMS.
    assert(!convert_gcode_is_bambu_only("; params: 12 grams\nM900 K0.02"));
    assert(!convert_gcode_is_bambu_only("M104 S200 ; programs end"));

    // Already U1 / not Bambu / empty: untouched, reason given.
    {
        Convert3mfInput in = x1c();
        in.printer_model = "Snapmaker U1";
        in.printer_settings_id = "Snapmaker U1 (0.4 nozzle)";
        Convert3mfPlan plan = plan_convert_3mf(in);
        assert(!plan.convert && plan.reason == "already_u1");
        in.printer_model = "Prusa MK4";
        in.printer_settings_id = "Prusa MK4 0.4 nozzle";
        in.print_settings_id = "0.20mm Quality";
        in.filament_settings_ids = {"Generic PLA"};
        plan = plan_convert_3mf(in);
        assert(!plan.convert && plan.reason == "not_bambu");
        plan = plan_convert_3mf(Convert3mfInput{});
        assert(!plan.convert);
    }

    // Generic filament G-code only: kept entirely, no warning.
    {
        Convert3mfInput in = x1c();
        in.filament_start_gcodes = {"M900 K0.02\n", "", "", ""};
        in.filament_end_gcodes = {"", "", "", ""};
        Convert3mfPlan plan = plan_convert_3mf(in);
        assert(plan.convert && !plan.clear_filament_gcode);
        assert(plan.filament_gcode_kept_generic);
        assert(!has_warning(plan, "G-code filament"));
    }

    // Same-size bed (source already 270): zero shift, still converted.
    {
        Convert3mfInput in = x1c();
        in.source_bed_w = in.source_bed_d = 270;
        in.plate_count = 4;
        Convert3mfPlan plan = plan_convert_3mf(in);
        assert(plan.convert);
        for (const auto& shift : plan.plate_shifts)
            assert(near(shift.first, 0.0) && near(shift.second, 0.0));
    }

    std::printf("rev17 convert3mf tests OK\n");
    return 0;
}

// Offline tests rev25: any foreign 3MF (Bambu / Orca / Prusa /
// Creality / ...) -> Snapmaker U1 conversion plan, varied
// simulated files. Filaments, colors and settings kept exactly
// as they are, no MultiACE Sync proposed, no filament changed.
// Pure logic only: the GUI adapter applies the plan to the stock
// importer's config/model.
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
    // Detection: Bambu by model / preset / @BBL suffix; rev25
    // every other printer converts too; only the U1 itself and
    // identity-less geometry stay untouched.
    assert(convert_is_bambu_project("Bambu Lab P1S", "", "", {}));
    assert(convert_is_bambu_project("", "Bambu Lab A1 mini 0.4 nozzle", "", {}));
    assert(convert_is_bambu_project("", "", "0.16mm Optimal @BBL X1C", {}));
    assert(convert_is_bambu_project("", "", "", {"Generic PLA @BBL A1"}));
    assert(!convert_is_bambu_project("Snapmaker U1", "Snapmaker U1 (0.4 nozzle)",
                                     "0.20mm Standard @BBL X1C", {}));
    assert(!convert_is_bambu_project("Creality K1", "Creality K1 0.4 nozzle",
                                     "0.20mm Standard", {"Generic PLA"}));
    assert(!convert_is_bambu_project("", "", "", {}));
    // Rev25 foreign detection: any non-U1 printer identity
    // converts, Bambu filament or not.
    assert(convert_is_foreign_project("Creality K1",
                                      "Creality K1 0.4 nozzle",
                                      "0.20mm Standard", {"Generic PLA"}));
    assert(convert_is_foreign_project("Creality K1",
                                      "Creality K1 0.4 nozzle",
                                      "0.20mm Standard @BBL X1C",
                                      {"Bambu PLA Basic @BBL X1C"}));
    assert(convert_is_foreign_project("Prusa MK4", "",
                                      "0.20mm Quality", {}));
    assert(convert_is_foreign_project("Anycubic Kobra 3", "", "", {}));
    assert(convert_is_foreign_project("Elegoo Neptune 4", "", "", {}));
    assert(convert_is_foreign_project("QIDI X-Max 3", "", "", {}));
    assert(convert_is_foreign_project("Flashforge Adventurer 5M", "", "", {}));
    assert(convert_is_foreign_project("Sovol SV08", "", "", {}));
    assert(convert_is_foreign_project("Voron 2.4", "", "", {}));
    assert(convert_is_foreign_project("Snapmaker Artisan", "", "", {}));
    assert(convert_is_foreign_project("", "0.20mm Standard @BBL X1C",
                                      "", {})); // MakerWorld, no identity
    assert(!convert_is_foreign_project("Snapmaker U1",
                                       "Snapmaker U1 (0.4 nozzle)", "", {}));
    assert(!convert_is_foreign_project("", "", "", {}));
    assert(!convert_is_foreign_project("", "", "0.20mm Standard",
                                       {"Generic PLA"}));
    // Source family wording only.
    assert(convert_source_kind("Bambu Lab P1S", "", "", {}) == "Bambu Lab");
    assert(convert_source_kind("Prusa MK4", "", "", {}) == "Prusa");
    assert(convert_source_kind("Creality K1 Max", "", "", {}) == "Creality");
    assert(convert_source_kind("Snapmaker Artisan", "", "", {}) ==
           "Snapmaker");
    assert(convert_source_kind("Voron 2.4", "", "", {}) == "Voron");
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
        // Routing removed; purge settings and filaments kept
        // exactly as they are (rev25 tels quels).
        assert(resets(plan, "filament_map"));
        assert(!resets(plan, "flush_volumes_matrix"));
        assert(!resets(plan, "flush_volumes_vector"));
        assert(!resets(plan, "prime_volume"));
        assert(!resets(plan, "layer_height") && !resets(plan, "filament_colour"));
        assert(!resets(plan, "filament_settings_id"));
        assert(plan.mapped_bed_type.empty());
        assert(plan.source_kind == "Bambu Lab");
        assert(has_warning(plan, "G-code machine d'origine"));
        assert(has_warning(plan, "Mapping multi-matériau"));
        assert(!plan.drop_sliced_gcode && !plan.clear_filament_gcode);
        const std::string summary = convert_summary_fr(plan, "loup.3mf");
        assert(summary.find("4 filament(s) gardé(s) tels quels") !=
               std::string::npos);
        assert(summary.find("fichier d'origine n'est pas modifié") != std::string::npos);
        // Rev25: no Sync proposed, no filament change, said plainly.
        assert(summary.find("MultiACE Sync") == std::string::npos);
        assert(summary.find("aucun changement de filament") !=
               std::string::npos);
        assert(summary.find("aucune synchronisation proposée") !=
               std::string::npos);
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
        assert(has_warning(plan, "Découpage pour l'autre imprimante"));
        assert(has_warning(plan, "personnalisé"));
        assert(has_warning(plan, "Cool Plate"));
        assert(has_warning(plan, "chambre"));
        assert(has_warning(plan, "Timelapse"));
        assert(has_warning(plan, "buse"));
        assert(has_warning(plan, "dépasse le plateau U1"));
        // 20 filaments: all kept tels quels, no lane warning.
        assert(!has_warning(plan, "20 couleurs"));
        assert(!has_warning(plan, "bobines maximum"));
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
    // Rev25 foreign classifier: Prusa MMU / printer checks and
    // CFS word are foreign-only; generic change code is kept.
    assert(convert_gcode_is_foreign_only("M701 P0\nM702"));
    assert(convert_gcode_is_foreign_only("M862.3 P \"MK4\""));
    assert(convert_gcode_is_foreign_only("; load CFS slot 2"));
    assert(convert_gcode_is_foreign_only("; MMU2 unload"));
    assert(!convert_gcode_is_foreign_only("M600\nM104 S210\nM900 K0.04"));
    assert(!convert_gcode_is_foreign_only("M7010")); // different code

    // Already U1 / empty: untouched, reason given. Prusa and
    // Creality projects convert (rev25), filaments tels quels.
    {
        Convert3mfInput in = x1c();
        in.printer_model = "Snapmaker U1";
        in.printer_settings_id = "Snapmaker U1 (0.4 nozzle)";
        Convert3mfPlan plan = plan_convert_3mf(in);
        assert(!plan.convert && plan.reason == "already_u1");
        plan = plan_convert_3mf(Convert3mfInput{});
        assert(!plan.convert && plan.reason == "not_foreign");
    }
    {
        // Prusa MK4 250x210 -> 270: recentered (+10, +30), kind
        // Prusa, filaments/settings untouched by the plan.
        Convert3mfInput in = x1c();
        in.printer_model = "Prusa MK4";
        in.printer_settings_id = "Original Prusa MK4 0.4 nozzle";
        in.print_settings_id = "0.20mm Quality @MK4";
        in.filament_settings_ids = {"Prusament PLA", "Generic PETG"};
        in.filament_colors = {"#FF8000", "#0040FF"};
        in.filament_types = {"PLA", "PETG"};
        in.source_bed_w = 250; in.source_bed_d = 210;
        in.source_bed_h = 220;
        Convert3mfPlan plan = plan_convert_3mf(in);
        assert(plan.convert && plan.source_kind == "Prusa");
        assert(near(plan.plate_shifts[0].first, 10.0));
        assert(near(plan.plate_shifts[0].second, 30.0));
        assert(!resets(plan, "filament_colour"));
        const std::string summary = convert_summary_fr(plan, "mk4.3mf");
        assert(summary.find("Fichier Prusa converti") !=
               std::string::npos);
        assert(summary.find("MultiACE Sync") == std::string::npos);
    }
    {
        // Creality K1 Max 300 -> 270 and Orca generic Voron:
        // converted, bigger bed warned, known-bed fallback used.
        Convert3mfInput in = x1c();
        in.printer_model = "Creality K1 Max";
        in.printer_settings_id = "Creality K1 Max 0.4 nozzle";
        in.source_bed_w = in.source_bed_d = in.source_bed_h = 0;
        Convert3mfPlan plan = plan_convert_3mf(in);
        assert(plan.convert && plan.source_kind == "Creality");
        assert(near(plan.plate_shifts[0].first, -15.0));
        assert(has_warning(plan, "plus grand que celui de la U1"));
        in.printer_model = "Voron 2.4 350";
        in.printer_settings_id = "Voron 2.4 350 0.4 nozzle";
        in.source_bed_w = in.source_bed_d = 350;
        plan = plan_convert_3mf(in);
        assert(plan.convert && plan.source_kind == "Voron");
        assert(near(plan.plate_shifts[0].first, -40.0));
    }
    {
        // Known-bed fallback table (only without printable_area).
        double w = 0, d = 0, h = 0;
        convert_known_bed("Prusa MINI+", w, d, h);
        assert(w == 180 && d == 180);
        convert_known_bed("Original Prusa XL", w, d, h);
        assert(w == 360 && d == 360);
        convert_known_bed("Creality K1", w, d, h);
        assert(w == 220 && d == 220);
        convert_known_bed("Anycubic Kobra 3", w, d, h);
        assert(w == 250 && d == 250);
        convert_known_bed("Unknown Printer Z9", w, d, h);
        assert(w == 0 && d == 0); // never guessed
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

    // PrusaSlicer Slic3r_PE.config: parsed and mapped with the
    // creator values unchanged (filaments, colors, settings).
    {
        const std::string text =
            "# generated by PrusaSlicer 2.9\n"
            "printer_model = MK4\n"
            "printer_settings_id = Original Prusa MK4 0.4 nozzle\n"
            "print_settings_id = 0.20mm Quality @MK4\n"
            "filament_settings_id = \"Prusament PLA Orange\";\"Generic PETG\"\n"
            "filament_colour = #FF8000;#0040FF\n"
            "filament_type = PLA;PETG\n"
            "temperature = 215;240\n"
            "first_layer_temperature = 215;240\n"
            "bed_temperature = 60;80\n"
            "extrusion_multiplier = 1;0.95\n"
            "layer_height = 0.2\n"
            "first_layer_height = 0.2\n"
            "perimeters = 3\n"
            "fill_density = 15%\n"
            "fill_pattern = gyroid\n"
            "support_material = 1\n"
            "external_perimeter_speed = 45\n"
            "bed_shape = 0x0,250x0,250x210,0x210\n"
            "max_print_height = 220\n"
            "nozzle_diameter = 0.4\n"
            "start_gcode = M862.3 P \"MK4\"\n";
        const PrusaMappedConfig mapped =
            map_prusa_config(parse_slic3r_pe_config(text));
        assert(mapped.printer_model == "Prusa MK4");
        assert(mapped.filament_colors.size() == 2);
        assert(mapped.filament_colors[0] == "#FF8000");
        assert(mapped.filament_names.size() == 2);
        assert(mapped.filament_names[0] == "Prusament PLA Orange");
        assert(near(mapped.bed_w, 250) && near(mapped.bed_d, 210));
        assert(near(mapped.bed_h, 220) && near(mapped.nozzle, 0.4));
        auto entry = [&mapped](const std::string& key) {
            for (const auto& e : mapped.entries)
                if (e.first == key) return e.second;
            return std::string("<absent>");
        };
        // Values tels quels; only key names / list separator adapt.
        assert(entry("filament_colour") == "#FF8000;#0040FF");
        assert(entry("nozzle_temperature") == "215,240");
        assert(entry("hot_plate_temp") == "60,80");
        assert(entry("filament_flow_ratio") == "1,0.95");
        assert(entry("wall_loops") == "3");
        assert(entry("sparse_infill_density") == "15%");
        assert(entry("sparse_infill_pattern") == "gyroid");
        assert(entry("enable_support") == "1");
        assert(entry("outer_wall_speed") == "45");
        // Machine keys never injected: U1 profile replaces them.
        assert(entry("bed_shape") == "<absent>");
        assert(entry("start_gcode") == "<absent>");
        assert(entry("printer_model") == "<absent>");
    }
    {
        // Unknown enum value skipped and counted, never guessed;
        // extruder_colour fallback; quoted filament G-code kept.
        const std::string text =
            "printer_model = MINI\n"
            "extruder_colour = #00FF00\n"
            "fill_pattern = 3dhoneycomb\n"
            "start_filament_gcode = \"M104 S210\";\"M701 P1\"\n"
            "filament_colour = #00FF00;#0000FF\n";
        const PrusaMappedConfig mapped =
            map_prusa_config(parse_slic3r_pe_config(text));
        assert(mapped.printer_model == "Prusa MINI");
        assert(mapped.skipped_keys == 1);
        bool has_gcode = false;
        for (const auto& e : mapped.entries)
            has_gcode = has_gcode || e.first == "filament_start_gcode";
        assert(has_gcode);
    }

    // Rev26: invalid sentinel values from newer slicers
    // (auto/default) normalized to U1-compatible ones, exactly
    // those five, filaments themselves unchanged.
    {
        Convert3mfInput in = x1c();
        in.scalar_values["prime_tower_brim_width"] = "-1";
        in.scalar_values["solid_infill_filament"] = "0";
        in.scalar_values["sparse_infill_filament"] = "0";
        in.scalar_values["wall_filament"] = "0";
        in.scalar_values["tree_support_wall_count"] = "-1";
        const Convert3mfPlan plan = plan_convert_3mf(in);
        assert(plan.convert);
        assert(plan.normalized_values.size() == 5);
        auto normalized = [&plan](const std::string& key) {
            for (const auto& e : plan.normalized_values)
                if (e.first == key) return e.second;
            return std::string("<absent>");
        };
        assert(normalized("prime_tower_brim_width") == "3");
        assert(normalized("solid_infill_filament") == "1");
        assert(normalized("sparse_infill_filament") == "1");
        assert(normalized("wall_filament") == "1");
        assert(normalized("tree_support_wall_count") == "0");
        assert(has_warning(plan, "Valeurs invalides pour la U1"));
        assert(has_warning(plan, "prime_tower_brim_width -1 -> 3"));
        assert(has_warning(plan, "wall_filament 0 -> 1"));
        assert(has_warning(plan, "tree_support_wall_count -1 -> 0"));
        assert(has_warning(plan, "couleurs des filaments inchangés"));
        // Filament list/order/colors never reset or rewritten.
        assert(!resets(plan, "filament_colour"));
        assert(!resets(plan, "filament_settings_id"));
        assert(!resets(plan, "filament_type"));
        const std::string summary = convert_summary_fr(plan, "loup.3mf");
        assert(summary.find("4 filament(s) gardé(s) tels quels") !=
               std::string::npos);
        assert(summary.find("MultiACE Sync") == std::string::npos);
    }
    {
        // Valid creator values, absent keys and a role pointing
        // past the current count (future Sync lanes) untouched.
        Convert3mfInput in = x1c();
        in.scalar_values["prime_tower_brim_width"] = "5";
        in.scalar_values["solid_infill_filament"] = "2";
        in.scalar_values["sparse_infill_filament"] = "9";
        in.scalar_values["wall_filament"] = "4";
        in.scalar_values["tree_support_wall_count"] = "2";
        const Convert3mfPlan plan = plan_convert_3mf(in);
        assert(plan.convert && plan.normalized_values.empty());
        assert(!has_warning(plan, "Valeurs invalides"));
        const Convert3mfPlan absent = plan_convert_3mf(x1c());
        assert(absent.normalized_values.empty());
    }
    {
        // Pure helper: serialized forms and refusals.
        std::string out;
        assert(convert_normalize_invalid_value(
            "prime_tower_brim_width", "-1.000000", out) && out == "3");
        assert(convert_normalize_invalid_value(
            "tree_support_wall_count", " -1 ", out) && out == "0");
        assert(convert_normalize_invalid_value(
            "wall_filament", "-1", out) && out == "1");
        assert(!convert_normalize_invalid_value(
            "wall_filament", "1", out));
        assert(!convert_normalize_invalid_value(
            "prime_tower_brim_width", "0", out));
        assert(!convert_normalize_invalid_value(
            "tree_support_wall_count", "0", out));
        assert(!convert_normalize_invalid_value(
            "layer_height", "-1", out)); // other keys never touched
        assert(!convert_normalize_invalid_value(
            "wall_filament", "abc", out)); // unreadable: not guessed
        assert(!convert_normalize_invalid_value(
            "wall_filament", "", out));
    }


    // Rev29: accelerations/speeds/jerks above the U1 max,
    // generic values, triangles, coherence. Santa-like big
    // file vs Sonic-like small file.
    {
        std::string out;
        assert(convert_clamp_numeric_list("20000", 0, 10000, 100, out)
               && out == "10000");
        assert(convert_clamp_numeric_list("20000,8000", 0, 10000, 100, out)
               && out == "10000,8000");
        assert(convert_clamp_numeric_list("150%", 0, 10000, 100, out)
               && out == "100%");
        assert(convert_clamp_numeric_list("-500", 0, 10000, 100, out)
               && out == "0");
        assert(!convert_clamp_numeric_list("8000", 0, 10000, 100, out));
        assert(!convert_clamp_numeric_list("50%", 0, 10000, 100, out));
        assert(!convert_clamp_numeric_list("nil", 0, 100, 100, out));
        assert(!convert_clamp_numeric_list("abc", 0, 100, 100, out));
        assert(convert_clamp_numeric_list("120%", 0, 100, 100, out)
               && out == "100%");
        assert(convert_key_never_clamped("filament_temperature")
               || convert_key_never_clamped("nozzle_temperature"));
        assert(convert_key_never_clamped("filament_colour"));
        assert(!convert_key_never_clamped("default_acceleration"));
        assert(convert_is_valid_color("#FF0000"));
        assert(convert_is_valid_color("#F00"));
        assert(!convert_is_valid_color("red"));
        assert(!convert_is_valid_color("#GG0000"));
        assert(convert_triangle_level(500000, 400000) == 0);
        assert(convert_triangle_level(2000000, 500000) == 1);
        assert(convert_triangle_level(5000000, 100000) == 2);
        auto fixed = convert_fix_flush_matrix({0, 100, 100, 0}, 3, 140);
        assert(fixed.size() == 9);
        assert(fixed[0] == 0 && fixed[1] == 100 && fixed[8] == 0);
        assert(fixed[2] == 140 && fixed[6] == 140);
        assert(convert_fix_flush_matrix(fixed, 3, 140) == fixed);
    }
    {
        // Big Santa-like: accel 20000 > U1 max 10000, speed
        // 600 > 500, jerk 30 > 10, 5M triangles, incoherent
        // flush matrix: all normalized/warned, filaments kept.
        Convert3mfInput in = x1c();
        in.machine_max_acceleration = 10000;
        in.machine_max_speed = 500;
        in.machine_max_jerk = 10;
        in.scalar_values["default_acceleration"] = "20000";
        in.scalar_values["outer_wall_acceleration"] = "8000";
        in.scalar_values["bridge_acceleration"] = "150%";
        in.scalar_values["travel_speed"] = "600";
        in.scalar_values["outer_wall_speed"] = "200";
        in.scalar_values["default_jerk"] = "30";
        in.total_triangles = 5000000;
        in.largest_object_triangles = 2000000;
        in.filament_id_count = 4;
        in.filament_type_count = 4;
        in.flush_matrix_size = 9; // 4 filaments -> must be 16
        in.wipe_tower_count = 1;
        const Convert3mfPlan plan = plan_convert_3mf(in);
        assert(plan.convert);
        auto normalized = [&plan](const std::string& key) {
            for (const auto& e : plan.normalized_values)
                if (e.first == key) return e.second;
            return std::string("<absent>");
        };
        assert(normalized("default_acceleration") == "10000");
        assert(normalized("bridge_acceleration") == "100%");
        assert(normalized("travel_speed") == "500");
        assert(normalized("default_jerk") == "10");
        assert(normalized("outer_wall_acceleration") == "<absent>");
        assert(normalized("outer_wall_speed") == "<absent>");
        assert(has_warning(plan, "accélérations au-dessus du maximum"));
        assert(has_warning(plan, "Très gros modèle"));
        assert(has_warning(plan, "5000000 triangles"));
        assert(has_warning(plan, "rendues cohérentes"));
        assert(!resets(plan, "filament_colour"));
    }
    {
        // Sonic-like small file, values inside U1 limits:
        // nothing normalized, no triangle warning.
        Convert3mfInput in = x1c();
        in.machine_max_acceleration = 10000;
        in.machine_max_speed = 500;
        in.machine_max_jerk = 10;
        in.scalar_values["default_acceleration"] = "6000";
        in.scalar_values["travel_speed"] = "300";
        in.total_triangles = 300000;
        in.largest_object_triangles = 200000;
        in.flush_matrix_size = 16;
        in.wipe_tower_count = 1;
        const Convert3mfPlan plan = plan_convert_3mf(in);
        assert(plan.convert && plan.normalized_values.empty());
        assert(!has_warning(plan, "gros modèle"));
        // Unknown machine limit (0): no invented clamp.
        in.machine_max_acceleration = 0;
        in.scalar_values["default_acceleration"] = "99999";
        const Convert3mfPlan unknown = plan_convert_3mf(in);
        assert(unknown.normalized_values.empty());
    }

    // Rev32: only U1-incompatible settings change. Layer
    // height kept tels quels unless invalid; below-minimum
    // values are auto/invalid (GUI drops to the U1 default,
    // never clamps to 0); float-or-percent percent entries
    // kept (definition max is in millimetres).
    {
        std::string out;
        // Valid creator heights: never touched, any value.
        for (const char* v : {"0.08", "0.12", "0.16", "0.2",
                              "0.28", "0.32", "0.6"})
            assert(!convert_normalize_layer_height(
                "layer_height", v, out));
        assert(!convert_normalize_layer_height(
            "initial_layer_print_height", "0.24", out));
        assert(!convert_normalize_layer_height(
            "initial_layer_print_height", "75%", out));
        assert(!convert_normalize_layer_height(
            "initial_layer_print_height", "150%", out));
        // Invalid heights only: normalized and reported.
        assert(convert_normalize_layer_height(
                   "layer_height", "0", out) && out == "0.2");
        assert(convert_normalize_layer_height(
                   "layer_height", "-0.2", out) && out == "0.2");
        assert(convert_normalize_layer_height(
                   "initial_layer_print_height", "0", out) &&
               out == "0.2");
        assert(convert_normalize_layer_height(
                   "initial_layer_print_height", "0%", out) &&
               out == "100%");
        // Other keys / unreadable: never guessed here.
        assert(!convert_normalize_layer_height(
            "wall_loops", "0", out));
        assert(!convert_normalize_layer_height(
            "layer_height", "abc", out));
        assert(!convert_normalize_layer_height(
            "layer_height", "", out));
        assert(convert_is_layer_height_key("layer_height"));
        assert(convert_is_layer_height_key(
            "initial_layer_print_height"));
        assert(!convert_is_layer_height_key("wall_loops"));
        // Below-minimum detection (auto sentinel / invalid).
        assert(convert_value_below_range("-1", 0, false));
        assert(convert_value_below_range("2,-1", 0, false));
        assert(!convert_value_below_range("0", 0, false));
        assert(!convert_value_below_range("3", 0, false));
        assert(!convert_value_below_range("nil", 0, false));
        assert(!convert_value_below_range("abc", 0, false));
        // Float-or-percent: 120 % line width is valid and
        // kept; only a negative percent is below range.
        assert(!convert_value_below_range("120%", 0, false));
        assert(convert_value_below_range("-50%", 0, false));
        // Pure percent: bound applies to the percent itself.
        assert(convert_value_below_range("-5%", 0, true));
        assert(!convert_value_below_range("15%", 0, true));
        // Percent entry untouched when percent_hi is 0 (the
        // rev32 generic clamp for float-or-percent keys),
        // absolute entry still clamped to the accepted max.
        assert(!convert_clamp_numeric_list("120%", 0, 2, 0, out));
        assert(convert_clamp_numeric_list("5", 0, 2, 0, out) &&
               out == "2");
        // Pure percent still clamped to its own max.
        assert(convert_clamp_numeric_list("150%", 0, 100, 100,
                                          out) &&
               out == "100%");
    }
    {
        // Plan: valid layer height absent from normalized
        // values, kept wording says so; invalid one said.
        Convert3mfInput in = x1c();
        in.scalar_values["layer_height"] = "0.12";
        in.scalar_values["initial_layer_print_height"] = "75%";
        const Convert3mfPlan plan = plan_convert_3mf(in);
        assert(plan.convert && plan.normalized_values.empty());
        assert(!has_warning(plan, "Hauteur de couche invalide"));
        const std::string summary =
            convert_summary_fr(plan, "fin.3mf");
        assert(summary.find("hauteur de couche gardée sauf "
                            "valeur invalide") !=
               std::string::npos);
        assert(summary.find("seuls les réglages incompatibles "
                            "avec la U1 sont modifiés") !=
               std::string::npos);
        in.scalar_values["layer_height"] = "0";
        const Convert3mfPlan bad = plan_convert_3mf(in);
        assert(bad.normalized_values.size() == 1);
        assert(bad.normalized_values[0].first == "layer_height");
        assert(bad.normalized_values[0].second == "0.2");
        assert(has_warning(bad, "layer_height 0 -> 0.2"));
        // Settings inside U1 limits + valid height: the plan
        // changes nothing at all.
        Convert3mfInput ok = x1c();
        ok.machine_max_acceleration = 10000;
        ok.machine_max_speed = 500;
        ok.machine_max_jerk = 10;
        ok.scalar_values["layer_height"] = "0.28";
        ok.scalar_values["default_acceleration"] = "6000";
        ok.scalar_values["travel_speed"] = "300";
        const Convert3mfPlan kept = plan_convert_3mf(ok);
        assert(kept.convert && kept.normalized_values.empty());
        assert(kept.reset_keys.size() == 2); // filament_map x2
    }

    std::printf("rev32 convert3mf tests OK\n");
    return 0;
}

// Step 3 pure-core tests: direct launch without Preflight confirmation.
// Assignment formats for the printer code, launch guards, prepared-file
// checks, prefs mark. Offline only; real launch needs the tester's U1.
#include "../overlay/src/libslic3r/MultiAceDirect.hpp"
#include <cassert>
#include <iostream>
using namespace multiace;

static AceUnit ace(std::vector<std::string> colors) {
    AceUnit u; u.connected = true;
    for (size_t i = 0; i < colors.size() && i < 4; ++i) {
        u.slots[i].color = colors[i];
        u.slots[i].material = "PLA";
        u.slots[i].ready = true;
    }
    return u;
}

int main() {
    // Matrix counts stay the step 1/2 matrix, feeders included.
    assert(build_lanes(Mode::Normal, {}).size() == 4);
    assert(build_lanes(Mode::Multi, {ace({})}).size() == 4);
    assert(build_lanes(Mode::Multi, {ace({}), ace({})}).size() == 8);
    assert(build_lanes(Mode::Multi, {ace({}), ace({}), ace({})}).size() == 12);
    assert(build_lanes(Mode::Multi, {ace({}), ace({}), ace({}), ace({})}).size() == 16);
    auto head1 = build_lanes(Mode::Head, {ace({"#FF0000"})}, {3}, {0, 1, 2});
    assert(head1.size() == 7);
    assert(build_lanes(Mode::Head, {ace({}), ace({})}, {0, 1}, {2, 3}).size() == 10);
    assert(build_lanes(Mode::Head, {ace({}), ace({}), ace({})}, {0, 1, 2}, {3}).size() == 13);
    assert(build_lanes(Mode::Head, {ace({}), ace({}), ace({}), ace({})},
                       {0, 1, 2, 3}, {}).size() == 16);
    AceUnit dead; dead.connected = false;
    assert(build_lanes(Mode::Head, {dead}, {0}, {1, 2, 3}).size() == 3);

    // Multi remap_override: identity entries dropped, manual swap kept.
    auto lanes = build_lanes(Mode::Multi,
        {ace({"#FF0000", "#00FF00", "#0000FF", "#FFFFFF"}),
         ace({"#FF0000", "#FFFF00", "#FF00FF", "#000000"})});
    std::string err;
    auto remap = remap_override_json(lanes, {4, 1, 2}, &err);
    assert(remap && *remap == "{\"0\":4}");
    auto identity = remap_override_json(lanes, {0, 1, 2, 3}, &err);
    assert(identity && *identity == "{}");
    // Empty chosen lane refuses direct launch.
    auto lanes_empty = build_lanes(Mode::Multi, {ace({"#FF0000"})});
    assert(!remap_override_json(lanes_empty, {1}, &err));
    assert(err.find("vide") != std::string::npos);
    // Feeder lane in Multi refuses.
    assert(!remap_override_json(head1, {4}, &err));

    // Head assignment: ACE slot and feeder targets, manual feeder kept.
    auto ha = head_assignment_json(head1, {0, 4, 5}, &err);
    assert(ha && ha->find("\"0\":\"slot-0-0\"") != std::string::npos);
    assert(ha && ha->find("\"1\":\"feeder-0\"") != std::string::npos);
    assert(head_target_id(head1[6]) == "feeder-2");

    // Normal: identity only.
    auto normal = build_lanes(Mode::Normal, {});
    assert(normal_identity_assignment(normal, {0, 1, 2, 3}));
    assert(!normal_identity_assignment(normal, {1, 0, 2, 3}));

    // Printer code static check: caps detected, missing refused.
    const std::string pp = "def match_colors_to_slots():\n    pass\n";
    const std::string core =
        "def parse_meta(pp, line_iter):\n    pass\n"
        "def build_report(slicer_colors, slicer_types, num_aces, plan_proxy,"
        " live_slots, head_ctx, token, filename, size, meta):\n    pass\n"
        "def rewrite_pipeline(pp, src_path, tmp_a, tmp_b, slicer_colors,"
        " slicer_types, num_aces, live_slots, head_ctx, mode, meta,"
        " remap_override=None, head_plan=None, head_assignment=None):\n"
        "    pass\n"
        "def prepend_print_prefs(a, b, bed, cam, flow):\n    pass\n"
        "def used_ace_slots_file(p):\n    pass\n";
    auto check = check_printer_code(pp, core, "");
    assert(check.ok && check.remap && check.head && check.prefs && check.used);
    assert(!check_printer_code(pp, "def build_report():\n    pass\n", "").ok);
    assert(!check_printer_code("", core, "").ok);
    assert(!check_printer_code(pp, std::string(kMaxPrinterSourceBytes + 1, 'x'), "").ok);

    // Prepared-file classification.
    assert(classify_gcode_line("; multiACE processed: x") == AceNeed::Mark);
    assert(classify_gcode_line("ACE_SWAP_HEAD HEAD=0 ACE=0 SLOT=1") == AceNeed::Ace);
    assert(classify_gcode_line("ACE_LOAD_HEAD HEAD=1") == AceNeed::Ace);
    assert(classify_gcode_line("T7 ; virtual") == AceNeed::Ace);
    assert(classify_gcode_line("T2") == AceNeed::None);
    assert(classify_gcode_line("G1 X10 Y10 E1") == AceNeed::None);
    assert(has_multiace_mark("x\n; multiACE auto-load: begin\n"));

    // Prefs mark parsing.
    auto prefs = prefs_from_mark(
        "SET_PRINT_PREFERENCES BED_LEVEL=1 FLOW_CALIBRATE=0 "
        "TIME_LAPSE_CAMERA=1 FORCE=1\nG28\n");
    assert(prefs && prefs->bed_leveling && !prefs->dynamic_flow &&
           prefs->timelapse);
    assert(!prefs_from_mark("G28\n"));

    // Launch guard: double begin refused, stale signature, cancel
    // window, fallback only before upload.
    LaunchGuard g;
    assert(g.begin("nonce-1", "sig-a"));
    assert(!g.begin("nonce-2", "sig-a"));      // already running
    assert(g.signature_fresh("sig-a"));
    assert(!g.signature_fresh("sig-b"));       // spools changed
    assert(g.to_preparing());
    assert(g.can_fallback_to_confirmation());
    assert(g.to_uploading());
    assert(!g.cancel());                        // too late to cancel
    g.mark_uploaded();
    assert(!g.can_fallback_to_confirmation());  // never resend blindly
    g.finish(true);
    assert(!g.begin("nonce-1", "sig-a"));       // same nonce reused
    assert(g.begin("nonce-2", "sig-a"));
    assert(g.cancel());

    // Busy + upload choice.
    assert(printer_busy("printing", false));
    assert(printer_busy("paused", false));
    assert(printer_busy("idle", true));
    assert(!printer_busy("idle", false));
    assert(!ufp_wanted(1024));
    assert(ufp_wanted(kUfpMinBytes));

    std::cout << "multiace direct tests OK\n";
    return 0;
}

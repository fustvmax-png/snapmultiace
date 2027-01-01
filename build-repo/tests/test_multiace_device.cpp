// Rev8: compact single-block plans + Device panel pure logic.
#include "../overlay/src/libslic3r/MultiAceDevice.hpp"

#include <cassert>
#include <cmath>
#include <iostream>
#include <stdexcept>

using namespace multiace;

static Json multi_state() {
    Json state;
    state["mode"] = "multi";
    state["printer_state"] = "printing";
    state["active_head"] = 1;
    state["swap_in_progress"] = false;
    state["aces"] = Json::array();
    for (int unit = 0; unit < 2; ++unit) {
        Json ace;
        ace["idx"] = unit;
        ace["connected"] = true;
        ace["dryer"] = {{"active", unit == 0}};
        ace["slots"] = Json::array();
        for (int slot = 0; slot < 4; ++slot) {
            Json row;
            row["idx"] = slot;
            row["color"] = slot == 0 ? "#FF0000" : "#00FF00";
            row["material"] = "PLA";
            ace["slots"].push_back(row);
        }
        state["aces"].push_back(ace);
    }
    state["spool_binding"] = {{"0_1", "42"}};
    state["spools"] = {{"42", {{"weight_g", 640}}}};
    state["toolheads"] = Json::array(
        {{{"idx", 0}, {"loaded", true}, {"ace", 0}, {"slot", 0}},
         {{"idx", 1}, {"loaded", true}, {"ace", 0}, {"slot", 1}},
         {{"idx", 2}, {"loaded", false}},
         {{"idx", 3}, {"loaded", false}}});
    return state;
}

int main() {
    // --- Compact plans: Fabrice laptop cases, DIP after scaling ---
    // 1366x768 at 100% / 125% / 150%, 1920x1080 at 125%, minus the
    // 24 DIP window margin the GUI already applies.
    const int laptops[][2] = {{1342, 704}, {1069, 558}, {886, 461},
                              {1512, 840}};
    // Rev9: the GUI budgets the dialog title bar (36 DIP) on top of
    // the usable area, and the plans budget every real block with
    // the reduced color cards. 8 colors (Fabrice real photo) must
    // fit every laptop scaling with NO scrolling, readable swatches
    // and menus, thumbnail/options/Imprimer visible.
    for (auto& screen : laptops) {
        for (int colors : {1, 4, 8}) {
            auto sync = sync_compact_plan(screen[0], screen[1] - 36, colors);
            assert(sync.fits && sync.est_height <= screen[1] - 36);
            assert(sync.est_width <= screen[0]);
            assert(sync.swatch >= 20 && sync.choice_h >= 30);
            assert(sync.card_h == sync.swatch + 4 + sync.choice_h);
            auto print = print_compact_plan(screen[0], screen[1] - 36, colors);
            assert(print.fits && print.est_height <= screen[1] - 36);
            assert(print.est_width <= screen[0]);
            assert(print.swatch >= 20 && print.choice_h >= 30);
            assert(print.card_h == print.swatch + 4 + print.choice_h);
        }
    }
    // The exact rev9 case: 8 colors, smallest laptop scaling.
    assert(sync_compact_plan(886, 461 - 36, 8).thumb >= 110);
    assert(print_compact_plan(886, 461 - 36, 8).thumb >= 100);
    assert(print_compact_plan(886, 461 - 36, 8).columns == 4);
    // 16 colors: fits a normal laptop, scroll fallback only on the
    // smallest scaled screen (never a cut window).
    assert(sync_compact_plan(1069, 558 - 36, 16).fits);
    assert(print_compact_plan(1069, 558 - 36, 16).fits);
    auto tiny = print_compact_plan(700, 420 - 36, 16);
    assert(!tiny.fits && tiny.thumb == 84); // smallest tier, scrolls
    // Bigger screen = bigger thumbnail, never the reverse.
    assert(sync_compact_plan(1512, 840 - 36, 4).thumb >=
           sync_compact_plan(886, 461 - 36, 4).thumb);
    assert(print_compact_plan(1512, 840 - 36, 4).thumb >=
           print_compact_plan(886, 461 - 36, 4).thumb);
    // Columns follow width and color count.
    assert(print_compact_plan(1069, 558 - 36, 4).columns == 4);
    assert(print_compact_plan(1069, 558 - 36, 1).columns == 1);

    // --- Device view: loaded vs actually printing ---
    DeviceView view = parse_device_view(multi_state());
    assert(view.parsed.mode == Mode::Multi);
    assert(view.parsed.lanes.size() == 8);
    assert(view.printing && !view.swap_in_progress);
    assert(view.loaded_lanes.size() == 2);
    // Active head 1 feeds from ACE 1 slot 2 (lane index 1 in Multi
    // order unit-major): only that spool may rotate.
    assert(view.active_lane == 1);
    assert(view.parsed.lanes[1].spool_id == "42");
    assert(view.parsed.lanes[1].weight_g &&
           *view.parsed.lanes[1].weight_g == 640);
    assert(view.dryer_active[0] && !view.dryer_active[1]);
    // Idle: loaded stays, nothing is active.
    Json idle = multi_state();
    idle["printer_state"] = "idle";
    DeviceView idle_view = parse_device_view(idle);
    assert(idle_view.active_lane == -1);
    assert(idle_view.loaded_lanes.size() == 2);
    // Unknown active head while printing: no invented rotation.
    Json unknown = multi_state();
    unknown.erase("active_head");
    assert(parse_device_view(unknown).active_lane == -1);

    // --- Candidate heads ---
    assert(candidate_heads(view.parsed, 1, 2) == std::vector<int>{2});
    assert(candidate_heads(view.parsed, 9, 0).empty());

    // --- Commands: exact stock contracts, validated ranges ---
    assert(load_command(1, 0, 2) == "ACE_LOAD_HEAD HEAD=1 ACE=0 SLOT=2");
    assert(unload_command(3) == "ACE_UNLOAD_HEAD HEAD=3");
    assert(dry_start_command(1, 45, 240) == "ACE_DRY ACE=1 TEMP=45 DURATION=240");
    assert(dry_stop_command(1) == "ACE_STOP_DRYING ACE=1");
    assert(spool_weight_command("42", 640) == "ACE_SPOOL_SET ID=42 WEIGHT=640");
    for (auto bad : {0, 1, 2, 3, 4, 5}) {
        bool threw = false;
        try {
            if (bad == 0) load_command(4, 0, 0);
            if (bad == 1) dry_start_command(0, 90, 240);
            if (bad == 2) dry_start_command(0, 45, 10);
            if (bad == 3) spool_weight_command("", 100);
            if (bad == 4) spool_weight_command("42", 10001);
            if (bad == 5) slot_override_json(4, 0, "PLA", "", "", "#FF0000");
        } catch (const std::invalid_argument&) {
            threw = true;
        }
        assert(threw);
    }
    // Slot override always carries all six fields (server replaces).
    Json body = Json::parse(
        slot_override_json(0, 1, "PLA", "BrandX", "Matte", "#A0B0C0"));
    assert(body["ace"] == 0 && body["slot"] == 1);
    assert(body["material"] == "PLA" && body["brand"] == "BrandX");
    assert(body["subtype"] == "Matte" && body["color"] == "#a0b0c0");
    assert(gcode_script_query("ACE_LOAD_HEAD HEAD=1") ==
           "ACE_LOAD_HEAD%20HEAD%3D1");

    
    // --- Rev10: exact Android geometry + dryer per ACE ---
    assert(ace_slot_at(0.211, 0.30) == 0);
    assert(ace_slot_at(0.405, 0.30) == 1);
    assert(ace_slot_at(0.621, 0.55) == 2);
    assert(ace_slot_at(0.799, 0.30) == 3);
    assert(ace_slot_at(0.01, 0.30) == -1);
    assert(ace_slot_at(0.50, 0.90) == -1);
    assert(spool_in_action(1, true, 1));
    assert(!spool_in_action(0, true, 1));
    assert(!spool_in_action(1, false, 1));
    assert(std::string(dryer_button_label(true, true)) == "Arrêter");
    assert(std::string(dryer_button_label(true, false)) == "Sécher");
    assert(std::string(dryer_button_label(false, false)) == "Sécher");
    // Loaded head per lane for T badges (Multi fixture above).
    assert(view.loaded_head.size() == 8);
    assert(view.loaded_head[0] == 0 && view.loaded_head[1] == 1);
    assert(view.loaded_head[2] == -1);
    // Dryer detail + ACE temperature, Android field contract.
    Json dry = multi_state();
    dry["aces"][0]["temp"] = 22;
    dry["aces"][0]["humidity"] = 31;
    dry["aces"][0]["dryer"] = {{"active", true},
                               {"temperature", 44},
                               {"target", 45},
                               {"remaining_seconds", 5400}};
    dry["aces"][1]["temp"] = 21;
    dry["aces"][1]["dryer"] = {{"active", false}};
    DeviceView dry_view = parse_device_view(dry);
    assert(dry_view.dryer_known[0] && dry_view.dryer_active[0]);
    assert(dry_view.dryer_temp_c[0] == 44);
    assert(dry_view.dryer_target_c[0] == 45);
    assert(dry_view.dryer_remaining_s[0] == 5400);
    assert(dry_view.ace_temp_c[0] == 22 && dry_view.ace_temp_c[1] == 21);
    assert(dry_view.humidity_pct[0] == 31);
    assert(dry_view.dryer_known[1] && !dry_view.dryer_active[1]);
    // Unknown dryer stays unknown, nothing invented.
    Json nodry = multi_state();
    nodry["aces"][0].erase("dryer");
    nodry["aces"][1].erase("dryer");
    DeviceView nodry_view = parse_device_view(nodry);
    assert(!nodry_view.dryer_known[0] && !nodry_view.dryer_active[0]);
    assert(std::isnan(nodry_view.ace_temp_c[0]));
    // Separate stop/start per ACE, exact commands.
    assert(dry_stop_command(0) == "ACE_STOP_DRYING ACE=0");
    assert(dry_start_command(1, 50, 120) ==
           "ACE_DRY ACE=1 TEMP=50 DURATION=120");

    // --- Rev16: dryer dialog indices -> exact Android commands ---
    // Every menu combination maps to the proven ACE_DRY string;
    // any out-of-range index (cancelled dialog, stale menu) yields
    // no command at all, never a guessed temperature/duration.
    assert(dry_temp_for_index(0) == 45 && dry_temp_for_index(1) == 50 &&
           dry_temp_for_index(2) == 55);
    assert(dry_minutes_for_index(0) == 120 &&
           dry_minutes_for_index(1) == 240 &&
           dry_minutes_for_index(2) == 360);
    assert(!dry_temp_for_index(-1) && !dry_temp_for_index(3));
    assert(!dry_minutes_for_index(-1) && !dry_minutes_for_index(3));
    assert(dry_start_command_for_indices(0, 0, 0) ==
           "ACE_DRY ACE=0 TEMP=45 DURATION=120");
    assert(dry_start_command_for_indices(1, 1, 1) ==
           "ACE_DRY ACE=1 TEMP=50 DURATION=240");
    assert(dry_start_command_for_indices(1, 2, 2) ==
           "ACE_DRY ACE=1 TEMP=55 DURATION=360");
    assert(!dry_start_command_for_indices(0, -1, 0));
    assert(!dry_start_command_for_indices(0, 0, -1));
    assert(!dry_start_command_for_indices(4, 0, 0));
    assert(!dry_start_command_for_indices(-1, 0, 0));

    // --- Rev20: empty-body POST contract (root cause rev15-rev19) ---
    // Android postGcode sends Content-Length: 0. An unset body made
    // libcurl chunk the upload and call Http's form_file read
    // callback on stdin: slicer closed, ACE_DRY never executed.
    {
        const auto req = gcode_script_request(
            dry_start_command_for_indices(0, 0, 0).value());
        assert(req.path ==
               "/printer/gcode/script?script="
               "ACE_DRY%20ACE%3D0%20TEMP%3D45%20DURATION%3D120");
        assert(req.body.empty());
        assert(std::string(req.content_type) ==
               "application/x-www-form-urlencoded");
        const auto stop = gcode_script_request(dry_stop_command(1));
        assert(stop.path ==
               "/printer/gcode/script?script="
               "ACE_STOP_DRYING%20ACE%3D1");
        assert(stop.body.empty());
    }

    // --- Rev20: dryer journal line, one bounded safe line ---
    assert(dry_journal_line("dry_before_send",
                            "ACE_DRY ACE=0 TEMP=45 DURATION=120") ==
           "dry_before_send ACE_DRY ACE=0 TEMP=45 DURATION=120");
    assert(dry_journal_line("dry_after_send", "status=200 ok=1") ==
           "dry_after_send status=200 ok=1");
    assert(dry_journal_line("dry_click", "") == "dry_click");
    // Newlines/tabs in any detail can never forge extra stages.
    assert(dry_journal_line("dry_exception", "a\nb\rc\td") ==
           "dry_exception a b c d");
    assert(dry_journal_line(std::string(80, 's'),
                            std::string(300, 'd'))
               .size() == 48 + 1 + 160);

    // --- Rev42: Android origin panel + sprite geometry ---
    // Same numbers as MultiAceProLayoutLogic /
    // MultiAceProLiveView in U1 Home Android.
    assert(origin_panel_placement(1) &&
           (*origin_panel_placement(1))[2] == 408);
    assert(origin_panel_placement(2) &&
           (*origin_panel_placement(2))[2] == 180);
    assert(origin_panel_placement(3) &&
           (*origin_panel_placement(3))[3] == 537);
    assert(!origin_panel_placement(0));
    assert(!origin_panel_placement(4));
    const auto geo1 = origin_spool_geometry(1, 0, 3);
    assert(geo1 && geo1->h == 216 && geo1->w <= 104);
    const auto geo2 = origin_spool_geometry(2, 1, 2);
    assert(geo2 && geo2->w <= 76 && geo2->label_cy == 62 + 332);
    const auto geo3 = origin_spool_geometry(3, 0, 1);
    assert(geo3 && geo3->w == 104 && geo3->h == 360);
    assert(!origin_spool_geometry(2, 2, 2));
    assert(kHeadSpriteRect[1][0] == 330 &&
           kHeadSpriteRect[1][2] == 436);
    assert(kWhiteSpriteRect[0] == 408 && kWhiteSpriteRect[3] == 1018);
    assert(kWhiteHomeX == 329 && kHeadTopY == 16);
    assert(kHeadCenters[0] == 251 && kHeadCenters[3] == 452);


    // --- Rev43: exact Android animation choreography ---
    // Frame, attach/return durations, white home at idle.
    assert(kAnimFrameMs == 16);
    assert(kAttachSeconds == 1.45 && kReturnSeconds == 1.2);
    {
        const auto idle = head_anim_positions(-1, 10, false, false, false);
        assert(!idle.attached && idle.white_x == kWhiteHomeX);
        assert(idle.white_y == kWhiteRect[1]);
    }
    // Attach slide: starts at home, half-way lifted, ends on
    // the active head (T2 centre 316, white pick 316-46=270),
    // not attached until the slide completes.
    {
        const auto start = head_anim_positions(1, 0, false, false, false);
        assert(!start.attached && start.white_x == kWhiteHomeX);
        const auto mid =
            head_anim_positions(1, 0.725, false, false, false);
        assert(!mid.attached);
        assert(std::abs(mid.white_x - (329 + 270) / 2.0) < 1e-9);
        assert(std::abs(mid.white_y - (95 - 4)) < 1e-9);
        const auto picked =
            head_anim_positions(1, 1.45, false, false, false);
        assert(picked.attached && picked.white_x == 270);
        assert(picked.black_x == 316 - 30);
    }
    // Return to centre over 1.2 s, then oscillation: at
    // move_t with sin=1 the pair is +52 (print) / +54 (swap),
    // at sin=-1 it is -52; black rides 19 right of white.
    {
        const auto centre =
            head_anim_positions(1, 1.45 + 1.2, false, false, false);
        assert(centre.attached && centre.white_x == kWhiteHomeX);
        assert(centre.black_x == kWhiteHomeX + 19);
        const double t_right = 1.45 + 1.2 + 3.141592653589793 / 2 / 2.75;
        const auto right =
            head_anim_positions(1, t_right, false, false, false);
        assert(std::abs(right.white_x - (kWhiteHomeX + 52)) < 1e-6);
        assert(std::abs(right.black_x - right.white_x - 19) < 1e-9);
        const double t_left = 1.45 + 1.2 + 3 * 3.141592653589793 / 2 / 2.75;
        const auto left =
            head_anim_positions(1, t_left, false, false, false);
        assert(std::abs(left.white_x - (kWhiteHomeX - 52)) < 1e-6);
        const double t_swap = 1.45 + 1.2 + 3.141592653589793 / 2 / 2.55;
        const auto swap =
            head_anim_positions(1, t_swap, true, false, false);
        assert(std::abs(swap.white_x - (kWhiteHomeX + 54)) < 1e-6);
    }
    // Paused: attached at centre, immobile at any elapsed.
    {
        const auto a = head_anim_positions(3, 0, false, false, true);
        const auto b = head_anim_positions(3, 99, false, false, true);
        assert(a.attached && a.white_x == kWhiteHomeX);
        assert(a.white_x == b.white_x && a.white_y == b.white_y);
        Json paused_state = multi_state();
        paused_state["printer_state"] = "paused";
        const DeviceView paused_view = parse_device_view(paused_state);
        assert(paused_view.printing && paused_view.paused);
        assert(paused_view.active_lane == 1); // attached head kept
        assert(!view.paused);
    }
    // Spool direction: offsets grow with t (stripes travel
    // left-to-right), periods and speeds as Android; hub
    // angle grows (clockwise on screen), spokes quarter-turn.
    assert(ace_spool_stripe_offset(0, false) == 0);
    assert(ace_spool_stripe_offset(0.1, false) >
           ace_spool_stripe_offset(0.05, false));
    assert(std::abs(ace_spool_stripe_offset(0.1, true) - 6.24) < 1e-9);
    assert(ace_spool_stripe_offset(10, false) < 16);
    assert(ace_spool_hub_angle(0.2, false, 0) >
           ace_spool_hub_angle(0.1, false, 0));
    assert(std::abs(ace_spool_hub_angle(0, false, 1) -
                    3.141592653589793 / 2) < 1e-12);
    assert(origin_spool_stripe_offset(0.1, true) >
           origin_spool_stripe_offset(0.05, true));
    assert(origin_spool_stripe_offset(10, true) < 11);
    assert(origin_spool_stripe_offset(10, false) < 13);
    assert(filament_dot_fraction(0, 0) == 0);
    assert(filament_dot_fraction(1, 0) > filament_dot_fraction(0.5, 0));
    assert(std::abs(ace_frame_pulse(0) - 1) < 1e-12);
    assert(std::abs(origin_frame_pulse(0) - 1) < 1e-12);

    std::cout << "rev8+rev10+rev16+rev18+rev42+rev43 device/compact/animation tests OK\n";
    return 0;
}

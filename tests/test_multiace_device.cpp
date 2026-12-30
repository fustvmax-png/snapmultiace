// Rev8: compact single-block plans + Device panel pure logic.
#include "../overlay/src/libslic3r/MultiAceDevice.hpp"

#include <cassert>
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
    // --- Compact plans: the test laptop cases, DIP after scaling ---
    // 1366x768 at 100% / 125% / 150%, 1920x1080 at 125%, minus the
    // 24 DIP window margin the GUI already applies.
    const int laptops[][2] = {{1342, 704}, {1069, 558}, {886, 461},
                              {1512, 840}};
    // Rev9: the GUI budgets the dialog title bar (36 DIP) on top of
    // the usable area, and the plans budget every real block with
    // the reduced color cards. 8 colors (the real photo) must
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

    std::cout << "rev8 device/compact tests OK\n";
    return 0;
}

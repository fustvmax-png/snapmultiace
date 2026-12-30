// Rev12 pure-core tests: print-window reconnect (Fabrice
// 2026-12-30, Select Printer Snapmaker U1 Mode Head 7 voies) and
// the U1 image / status row fitting the compact plan. Offline
// only: link labels, last-known lanes for a disconnected opening,
// assignment kept by lane identity across a resync, mode change,
// insufficient lanes, LAN/Tailscale wording without the address.
#include "../overlay/src/libslic3r/MultiAceDevice.hpp"
#include "../overlay/src/libslic3r/MultiAcePrint.hpp"
#include "../overlay/src/libslic3r/MultiAceSync.hpp"
#include <cassert>
#include <iostream>
using namespace multiace;

static Lane ace_lane(int unit, int slot, const std::string& color,
                     const std::string& host = "192.168.1.50") {
    Lane lane;
    lane.kind = LaneKind::Ace;
    lane.unit = unit;
    lane.slot = slot;
    lane.head = slot;
    lane.color = color;
    lane.material = "PLA";
    lane.ready = true;
    lane.stable_id = host + "|ACE:" + std::to_string(unit) + ":" +
                     std::to_string(slot);
    return lane;
}
static Lane feeder_lane(int head, const std::string& color,
                        const std::string& host = "192.168.1.50") {
    Lane lane;
    lane.kind = LaneKind::External;
    lane.head = head;
    lane.color = color;
    lane.material = "PLA";
    lane.ready = true;
    lane.stable_id = host + "|EXTERNAL:" + std::to_string(head);
    return lane;
}
// Head 1 ACE (capture Fabrice): feeders T1-T3 + ACE on T4 = 7 lanes.
static std::vector<Lane> head7(const std::string& host = "192.168.1.50") {
    return {feeder_lane(0, "#FF0000", host), feeder_lane(1, "#00FF00", host),
            feeder_lane(2, "#0000FF", host), ace_lane(0, 0, "#FFFFFF", host),
            ace_lane(0, 1, "#000000", host), ace_lane(0, 2, "#FFFF00", host),
            ace_lane(0, 3, "#FF00FF", host)};
}

int main() {
    // Clear link state in Select Printer, mode + lanes, French.
    assert(printer_link_label(PrinterLink::Connected, Mode::Head, true, 7) ==
           "● Connectée · Mode Head · 7 voies");
    assert(printer_link_label(PrinterLink::Disconnected, Mode::Head, true, 7) ==
           "○ Déconnectée · Mode Head · 7 voies");
    assert(printer_link_label(PrinterLink::Reconnecting, Mode::Head, true, 7) ==
           "◌ Reconnexion…");
    assert(printer_link_label(PrinterLink::Insufficient, Mode::Multi, true, 3, 4)
               .find("3 voies, 4 couleurs") != std::string::npos);
    // Unknown mode is never invented (ACE-only last known sync).
    assert(printer_link_label(PrinterLink::Disconnected, Mode::Multi, false, 8) ==
           "○ Déconnectée · 8 voies");

    // Address kind wording, address itself never shown.
    assert(printer_host_kind_label("192.168.1.50") == "réseau local");
    assert(printer_host_kind_label("10.0.0.8:7125") == "réseau local");
    assert(printer_host_kind_label("100.101.102.103") == "Tailscale");
    assert(printer_host_kind_label("u1.tail1234.ts.net") == "Tailscale");
    assert(printer_host_kind_label("http://100.64.0.9/") == "Tailscale");
    assert(printer_host_kind_label("printer.local") == "réseau local");

    // Disconnected opening on the synced palette: Head 7 exactly,
    // feeders + ACE slots, synced colors kept, mode proven Head.
    {
        std::vector<std::string> colors = {"#FF0000", "#00FF00", "#0000FF",
                                           "#FFFFFF", "#000000", "#FFFF00",
                                           "#FF00FF"};
        std::vector<std::string> types(7, "PLA");
        std::vector<std::string> ids = {
            "192.168.1.50|EXTERNAL:0", "192.168.1.50|EXTERNAL:1",
            "192.168.1.50|EXTERNAL:2", "192.168.1.50|ACE:0:0",
            "192.168.1.50|ACE:0:1",    "192.168.1.50|ACE:0:2",
            "192.168.1.50|ACE:0:3"};
        auto known = last_known_lanes(colors, types, ids, 7);
        assert(known.from_sync && known.mode_known);
        assert(known.mode == Mode::Head && known.lanes.size() == 7);
        assert(known.lanes[0].kind == LaneKind::External);
        assert(known.lanes[6].kind == LaneKind::Ace &&
               known.lanes[6].slot == 3);
        assert(known.lanes[3].color && *known.lanes[3].color == "#FFFFFF");
    }
    // ACE-only sync: lanes known, mode not invented. Manual rows and
    // duplicates are not lanes. No sync at all: project placeholders.
    {
        auto known = last_known_lanes(
            {"#FF0000", "#00FF00", "#0000FF", "#FFFFFF", "#123456"},
            {"PLA", "PLA", "PLA", "PLA", "PLA"},
            {"h|ACE:0:0", "h|ACE:0:1", "h|ACE:0:2", "h|ACE:0:3", ""}, 5);
        assert(known.from_sync && !known.mode_known);
        assert(known.lanes.size() == 4);
        auto none = last_known_lanes({"#FF0000", "#00FF00"}, {"PLA", "PETG"},
                                     {"", ""}, 2);
        assert(!none.from_sync && none.lanes.size() == 2);
        assert(lane_label(none.lanes[0]).find("Bobine du projet") == 0);
        assert(last_known_lanes({}, {}, {}, 0).lanes.empty());
    }

    // Reconnect, same Head 7 installation, spool colors changed on
    // the printer meanwhile: user menu choices kept by identity
    // (even across a LAN -> Tailscale address change), menus then
    // show the fresh colors.
    {
        auto old_lanes = head7();
        std::vector<ProjectColor> project = {{{"#FF0000"}, {"PLA"}},
                                             {{"#FF00FF"}, {"PLA"}}};
        std::vector<int> old_assignment = {6, 0}; // manual swap in menus
        auto fresh = head7("100.101.102.103");
        fresh[6].color = "#00FFFF"; // spool changed in ACE slot 4
        fresh[0].color = "#FF8800";
        auto remap = remap_assignment_after_reconnect(
            project, old_lanes, old_assignment, fresh, {}, {0, 1});
        assert(remap.ok && remap.preserved == 2 && remap.reassigned == 0);
        assert(remap.assignment[0] == 6 && remap.assignment[1] == 0);
        assert(fresh[remap.assignment[0]].color &&
               *fresh[remap.assignment[0]].color == "#00FFFF");
    }
    // Mode changed while disconnected (Head 7 -> Multi 8): feeder
    // choice disappears, that color is reassigned to a real lane,
    // the ACE choice is preserved, no lane used twice.
    {
        auto old_lanes = head7();
        std::vector<Lane> fresh;
        for (int unit = 0; unit < 2; ++unit)
            for (int slot = 0; slot < 4; ++slot)
                fresh.push_back(ace_lane(unit, slot, "#FF0000"));
        fresh[1].color = "#00FF00";
        std::vector<ProjectColor> project = {{{"#FF0000"}, {"PLA"}},
                                             {{"#00FF00"}, {"PLA"}}};
        // Color 1 was on feeder T1, color 2 on ACE 1 slot 2.
        auto remap = remap_assignment_after_reconnect(
            project, old_lanes, {0, 4}, fresh, {}, {0, 1});
        assert(remap.ok && remap.preserved == 1 && remap.reassigned == 1);
        assert(remap.assignment[1] == 1); // ACE:0:1 kept
        assert(remap.assignment[0] != remap.assignment[1]);
        assert(check_assignment_used(2, fresh, remap.assignment, {0, 1}).ok);
    }
    // Unused filaments stay -1 and never collide after reconnect.
    {
        auto lanes = head7();
        std::vector<ProjectColor> project(4, {{"#FF0000"}, {"PLA"}});
        auto remap = remap_assignment_after_reconnect(
            project, lanes, {3, -1, -1, 0}, lanes, {}, {0, 3});
        assert(remap.ok);
        assert(remap.assignment[1] == -1 && remap.assignment[2] == -1);
        assert(remap.assignment[0] == 3 && remap.assignment[3] == 0);
    }
    // Rev13: fewer fresh lanes than colors used is fine -- the
    // extra color reuses its best spool (same bobine twice).
    // Empty fresh state still refuses cleanly.
    {
        std::vector<ProjectColor> project(4, {{"#FF0000"}, {"PLA"}});
        auto remap = remap_assignment_after_reconnect(
            project, head7(), {0, 1, 2, 3},
            {feeder_lane(0, "#FF0000"), feeder_lane(1, "#00FF00"),
             feeder_lane(2, "#0000FF")},
            {}, {0, 1, 2, 3});
        assert(remap.ok);
        assert(remap.assignment[0] == 0 && remap.assignment[1] == 1);
        assert(remap.assignment[2] == 2);
        assert(remap.assignment[3] == 0); // red reused for color 4
        assert(check_assignment_used(
                   4, {feeder_lane(0, "#FF0000"),
                       feeder_lane(1, "#00FF00"),
                       feeder_lane(2, "#0000FF")},
                   remap.assignment, {0, 1, 2, 3}).ok);
        assert(!remap_assignment_after_reconnect(
                    project, head7(), {0, 1, 2, 3}, {}, {}, {0})
                    .ok);
    }
    // Rev13: a spool chosen twice in the menus stays chosen
    // twice after reconnect, by identity.
    {
        auto lanes = head7();
        std::vector<ProjectColor> project = {{{"#FF0000"}, {"PLA"}},
                                             {{"#0000FF"}, {"PLA"}},
                                             {{"#00FF00"}, {"PLA"}}};
        auto remap = remap_assignment_after_reconnect(
            project, lanes, {3, 3, 0}, head7("100.101.102.103"), {},
            {0, 1, 2});
        assert(remap.ok && remap.preserved == 3);
        assert(remap.assignment[0] == 3 && remap.assignment[1] == 3);
        assert(remap.assignment[2] == 0);
    }
    // Palette identity fills in when the old menu choice is gone
    // (disconnected placeholder lanes) -- rev14: only when the
    // row still describes that spool. A project original color
    // sitting on a palette identity by position (rouge on
    // ACE:0:2 jaune) is preselected by nearest color instead,
    // never by position; a synced row (jaune on ACE:0:2) keeps
    // its identity.
    {
        auto placeholders = last_known_lanes(
            {"#FF0000", "#00FF00"}, {"PLA", "PLA"}, {"", ""}, 2);
        auto fresh = head7();
        std::vector<ProjectColor> project = {{{"#FF0000"}, {"PLA"}},
                                             {{"#00FF00"}, {"PLA"}}};
        auto remap = remap_assignment_after_reconnect(
            project, placeholders.lanes, {0, 1}, fresh,
            {"old|ACE:0:2", "old|EXTERNAL:1"}, {0, 1});
        assert(remap.ok && remap.preserved == 0);
        assert(remap.assignment[0] == 0); // rouge -> rouge feeder T1
        assert(remap.assignment[1] == 1); // vert exact feeder T2
        std::vector<ProjectColor> synced = {{{"#FFFF00"}, {"PLA"}},
                                            {{"#00FF00"}, {"PLA"}}};
        auto kept = remap_assignment_after_reconnect(
            synced, placeholders.lanes, {0, 1}, fresh,
            {"old|ACE:0:2", "old|EXTERNAL:1"}, {0, 1});
        assert(kept.ok && kept.preserved == 0);
        assert(kept.assignment[0] == 5); // ACE:0:2 synced identity
        assert(kept.assignment[1] == 1); // feeder T2 synced identity
    }

    // Compact plan with the status + Reconnecter row budgeted:
    // Fabrice laptop matrix still fits 1/4/8 colors with no
    // scrolling, and 16 colors on a normal laptop (rev9 rule).
    const int laptops[][2] = {{1342, 704}, {1069, 558}, {886, 461},
                              {1512, 840}};
    for (auto& screen : laptops)
        for (int colors : {1, 4, 8}) {
            auto print = print_compact_plan(screen[0], screen[1] - 36, colors);
            assert(print.fits && print.est_height <= screen[1] - 36);
            assert(print.swatch >= 20 && print.choice_h >= 30);
        }
    assert(print_compact_plan(886, 461 - 36, 8).thumb >= 100);
    assert(print_compact_plan(886, 461 - 36, 8).columns == 4);
    assert(print_compact_plan(1069, 558 - 36, 16).fits);

    std::cout << "multiace reconnect tests OK\n";
    return 0;
}

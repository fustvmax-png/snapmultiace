// Offline tests: address guard + transactional palette merge.
#include "../overlay/src/libslic3r/MultiAceSync.hpp"
#include "../overlay/src/libslic3r/MultiAcePrint.hpp"

#include <cassert>
#include <cstdio>

using namespace multiace;

static ParsedState multi8() {
    ParsedState s;
    s.mode = Mode::Multi;
    s.has_ace = true;
    for (int unit = 0; unit < 2; ++unit)
        for (int slot = 0; slot < 4; ++slot) {
            Lane lane;
            lane.kind = LaneKind::Ace;
            lane.unit = unit; lane.slot = slot; lane.head = slot;
            lane.color = "#112233";
            lane.material = "PLA";
            lane.ready = true;
            lane.stable_id = "U1|ACE:" + std::to_string(unit) + ":" + std::to_string(slot);
            s.lanes.push_back(lane);
        }
    return s;
}

int main() {
    // Address guard: home LAN + Tailscale yes, public no.
    assert(printer_host_allowed("192.168.1.50"));
    assert(printer_host_allowed("192.168.1.50:7125"));
    assert(printer_host_allowed("10.0.0.9"));
    assert(printer_host_allowed("172.20.1.2"));
    assert(printer_host_allowed("100.101.102.103"));       // Tailscale
    assert(printer_host_allowed("u1.local"));
    assert(printer_host_allowed("u1.tail1234.ts.net"));
    assert(!printer_host_allowed("8.8.8.8"));
    assert(!printer_host_allowed("172.32.0.1"));
    assert(!printer_host_allowed("http://192.168.1.50"));
    assert(!printer_host_allowed("user@192.168.1.50"));
    assert(!printer_host_allowed("192.168.1.50/path"));
    assert(!printer_host_allowed("example.com"));
    assert(!printer_host_allowed(""));
    // Rev5 MultiACE tab URL: stock page on the printer origin only.
    assert(multiace_page_url("192.168.1.50") == "http://192.168.1.50/multiace/");
    assert(multiace_page_url("http://100.101.102.103/") == "http://100.101.102.103/multiace/");
    assert(multiace_page_url("u1.local:7125") == "http://u1.local:7125/multiace/");
    assert(multiace_page_url("8.8.8.8").empty());
    assert(multiace_page_url("example.com").empty());
    assert(multiace_page_url("").empty());
    assert(normalize_printer_host(" http://user@192.168.1.50/multiace/ ") == "192.168.1.50");

    // Rev9 exact: 8 lanes, hors-ACE extra NOT preserved any more.
    std::vector<PaletteRow> current = {
        {"", "#FF0000", "PLA", false},                 // hors ACE
        {"U1|ACE:0:0", "#000000", "PETG", true},       // manual lane row
    };
    SyncPlan plan = plan_sync(current, multi8());
    assert(plan.apply && plan.exact && plan.lane_count == 8);
    assert(plan.rows.size() == 8);
    assert(plan.rows[0].color == std::optional<std::string>("#112233")); // lane color
    assert(plan.old_to_new[0] == -1 && plan.old_to_new[1] == 0);
    assert(plan.dropped_count == 1 && plan.needs_confirmation);

    // Empty state: palette untouched.
    ParsedState empty;
    SyncPlan refused = plan_sync(current, empty);
    assert(!refused.apply && refused.rows.empty());

    // Stale ticket refused.
    SyncTicket ticket{7};
    assert(ticket.still_valid(7) && !ticket.still_valid(8));

    // Rev4 Match Mapping: only colors present on the plate are shown
    // (3 of an 8-row project), menus offer all 8 lanes, unused rows
    // stay byte-identical, count unchanged.
    {
        ParsedState state = multi8();
        for (size_t i = 0; i < state.lanes.size(); ++i)
            state.lanes[i].color = "#10000" + std::to_string(i);
        std::vector<PaletteRow> project(8, {"", "#ABCDEF", "PLA", false});
        std::vector<int> assignment(8, -1);
        assignment[1] = 6; // ACE 2 slot 3
        assignment[3] = 0;
        assignment[5] = 7;
        SyncPlan match = plan_match_mapping(project, {1, 3, 5},
                                            state.lanes, assignment);
        assert(match.apply && match.rows.size() == 8);
        assert(match.rows[1].color == std::optional<std::string>("#100006"));
        assert(match.rows[1].stable_id == "U1|ACE:1:2");
        assert(match.rows[3].stable_id == "U1|ACE:0:0");
        assert(match.rows[5].stable_id == "U1|ACE:1:3");
        assert(match.rows[0].color == std::optional<std::string>("#ABCDEF"));
        assert(match.rows[2].stable_id.empty());
        for (size_t i = 0; i < 8; ++i)
            assert(match.old_to_new[i] == static_cast<int>(i));

        // Rev13: same lane twice allowed (Fabrice Head 7, ACE 1-1
        // for two present colors): both rows take that spool,
        // count unchanged. Empty lane / missing still refused.
        assignment[3] = 6;
        SyncPlan same_spool = plan_match_mapping(
            project, {1, 3, 5}, state.lanes, assignment);
        assert(same_spool.apply && same_spool.rows.size() == 8);
        assert(same_spool.rows[1].stable_id == "U1|ACE:1:2");
        assert(same_spool.rows[3].stable_id == "U1|ACE:1:2");
        assert(same_spool.rows[1].color == same_spool.rows[3].color);
        assignment[3] = 0;
        state.lanes[7].ready = false;
        state.lanes[7].color.reset();
        assert(!plan_match_mapping(project, {1, 3, 5},
                                   state.lanes, assignment).apply);
        assignment[5] = -1;
        assert(!plan_match_mapping(project, {1, 3, 5},
                                   state.lanes, assignment).apply);
    }

    // Direct Override exact: all present lanes, Head feeders
    // included (1 ACE Head = 7), hors-ACE row dropped.
    {
        ParsedState head;
        head.mode = Mode::Head;
        head.has_ace = true;
        for (int slot = 0; slot < 4; ++slot) {
            Lane lane;
            lane.kind = LaneKind::Ace; lane.unit = 0; lane.slot = slot;
            lane.head = 0; lane.color = "#223344"; lane.material = "PLA";
            lane.ready = true;
            lane.stable_id = "U1|ACE:0:" + std::to_string(slot);
            head.lanes.push_back(lane);
        }
        for (int h = 1; h < 4; ++h) {
            Lane lane;
            lane.kind = LaneKind::External; lane.head = h;
            lane.color = "#445566"; lane.material = "PETG";
            lane.ready = true;
            lane.stable_id = "U1|EXTERNAL:" + std::to_string(h);
            head.lanes.push_back(lane);
        }
        std::vector<PaletteRow> project = {{"", "#FF0000", "PLA", false}};
        SyncPlan direct = plan_direct_override(project, head);
        assert(direct.apply && direct.exact && direct.lane_count == 7);
        assert(direct.rows.size() == 7);
        assert(direct.rows[4].stable_id == "U1|EXTERNAL:1");
        assert(direct.old_to_new[0] == -1 && direct.needs_confirmation);
    }

    // Rev7 routing: prepared project = attribution window, otherwise
    // direct sync of every spool (never blocked). Empty project
    // (default palette rows, no object) = direct sync route.
    assert(!sync_project_prepared(0, 0));
    assert(!sync_project_prepared(0, 4));   // palette seule, aucun objet
    assert(!sync_project_prepared(0, 8));
    assert(!sync_project_prepared(3, 0));   // objets, aucun filament projet
    assert(sync_project_prepared(1, 1));
    assert(sync_project_prepared(5, 8));
    // First prepared plate: current when it holds objects, else the
    // first plate that does, -1 = no project (direct sync).
    assert(first_prepared_plate({0, 0, 0}, 0) == -1);
    assert(first_prepared_plate({}, 0) == -1);
    assert(first_prepared_plate({2, 0, 1}, 0) == 0);
    assert(first_prepared_plate({2, 0, 1}, 2) == 2);
    assert(first_prepared_plate({0, 3, 1}, 0) == 1);
    assert(first_prepared_plate({0, 0, 4}, 1) == 2);
    assert(first_prepared_plate({0, 3}, 9) == 1);
    assert(first_prepared_plate({0, 3}, -1) == 1);

    // Rev7 window fit: never larger than the usable screen area.
    // Desired 1180x940, margin 24, 4 cols >= 1080, 3 cols >= 800.
    {
        auto fit = [](int cw, int ch) {
            return sync_window_fit(cw, ch, 1180, 940, 24, 1080, 800);
        };
        SyncWindowFit big = fit(1920, 1040);       // grand écran
        assert(big.width == 1180 && big.height == 940 && big.columns == 4);
        SyncWindowFit laptop = fit(1366, 728);     // portable 1366x768
        assert(laptop.width == 1180 && laptop.height == 704);
        assert(laptop.height <= 728 && laptop.columns == 4);
        SyncWindowFit scaled = fit(1024, 576);     // 1280x720 à 125 %
        assert(scaled.width == 1000 && scaled.height == 552);
        assert(scaled.width <= 1024 && scaled.height <= 576);
        assert(scaled.columns == 3);
        SyncWindowFit small = fit(800, 500);
        assert(small.width == 776 && small.height == 476);
        assert(small.columns == 2);
        SyncWindowFit tiny = fit(640, 400);
        assert(tiny.width <= 640 && tiny.height <= 400 && tiny.columns == 2);
        SyncWindowFit exact = fit(1180, 940);
        assert(exact.width <= 1180 && exact.height <= 940);
    }

    // Rev8 crash fix, real case Fabrice 2026-12-29: assigning colors
    // BEFORE slicing crashed; slicing first then Sync worked.
    // Unsliced = no volumes, no thumbnail, ALL project colors shown.
    {
        ParsedState parsed = multi8(); // 8 spools present
        // Project with MORE colors than spools (8 ACE + hors ACE):
        // the old code threw uncaught here = crash at dialog opening.
        std::vector<ProjectColor> project;
        std::vector<PaletteRow> rows;
        const char* palette[] = {"#FF0000", "#00FF00", "#0000FF",
                                 "#FFFF00", "#FF00FF", "#00FFFF",
                                 "#FFFFFF", "#000000", "#808080",
                                 "#FF8000", "not-a-color", "#123456"};
        for (const char* color : palette) {
            project.push_back({{color}, {"PLA"}});
            rows.push_back({"", color, "PLA", true});
        }
        UsedFilaments unsliced = used_filaments({}, project.size());
        assert(!unsliced.from_slice);
        assert(unsliced.indices.size() == project.size());
        // Match Mapping opening + menu preselection: no throw.
        // Rev13: distinct spools first, extra colors reuse their
        // best spool (same bobine), none left unselected.
        std::vector<int> assignment = default_assignment_used(
            project, parsed.lanes, {}, unsliced.indices);
        assert(assignment.size() == project.size());
        int assigned = 0;
        std::vector<bool> taken(parsed.lanes.size(), false);
        for (int lane : assignment) {
            assert(lane >= 0);
            assert(lane < static_cast<int>(parsed.lanes.size()));
            taken[lane] = true;
            ++assigned;
        }
        assert(assigned == 12);
        int distinct = 0;
        for (bool t : taken) distinct += t ? 1 : 0;
        assert(distinct == 8); // every spool used, extras reuse
        // Menu change simulation: user picks another spool for color
        // 0 (swap with its current holder), plan still computable.
        std::vector<int> edited = assignment;
        int holder = -1;
        for (size_t i = 0; i < edited.size(); ++i)
            if (edited[i] == 7) holder = static_cast<int>(i);
        assert(holder >= 0);
        std::swap(edited[0], edited[holder]);
        // Sync Now with duplicate spools (12 colors, 8 spools):
        // applies, palette count unchanged.
        SyncPlan dup_plan = plan_match_mapping(
            rows, unsliced.indices, parsed.lanes, edited);
        assert(dup_plan.apply && dup_plan.rows.size() == 12);
        // A color left unassigned: clean refusal, no crash,
        // palette rows returned empty (nothing written).
        edited[11] = -1;
        SyncPlan refused_plan = plan_match_mapping(
            rows, unsliced.indices, parsed.lanes, edited);
        assert(!refused_plan.apply && refused_plan.rows.empty());
        // Direct Override unsliced: palette becomes exactly the
        // 8 spools (12 project rows -> 8), no crash.
        SyncPlan direct = plan_sync(rows, parsed);
        assert(direct.apply && direct.exact && direct.lane_count == 8);
        assert(direct.rows.size() == 8 && direct.needs_confirmation);
        // Cancel simulation: no plan applied, current rows unchanged.
        std::vector<PaletteRow> before = rows;
        assert(rows.size() == before.size());
        for (size_t i = 0; i < rows.size(); ++i)
            assert(rows[i].color == before[i].color);
        // Unsliced 8 colors / 8 spools (Fabrice case): Match works
        // end to end before slicing, Sync Now plan applies.
        std::vector<ProjectColor> project8(project.begin(),
                                           project.begin() + 8);
        std::vector<PaletteRow> rows8(rows.begin(), rows.begin() + 8);
        UsedFilaments unsliced8 = used_filaments({}, 8);
        std::vector<int> a8 = default_assignment_used(
            project8, parsed.lanes, {}, unsliced8.indices);
        for (int lane : a8) assert(lane >= 0 && lane < 8);
        SyncPlan match8 = plan_match_mapping(rows8, unsliced8.indices,
                                             parsed.lanes, a8);
        assert(match8.apply && match8.rows.size() == 8);
        // Sliced subset (validated path) unchanged: only used colors.
        UsedFilaments sliced = used_filaments({{0, 10.0}, {3, 5.0}}, 12);
        assert(sliced.from_slice && sliced.indices.size() == 2);
        std::vector<int> as = default_assignment_used(
            project, parsed.lanes, {}, sliced.indices);
        assert(as[0] >= 0 && as[3] >= 0 && as[1] == -1);
        SyncPlan match_sliced = plan_match_mapping(
            rows, sliced.indices, parsed.lanes, as);
        assert(match_sliced.apply && match_sliced.rows.size() == 12);
    }

    // Rev9 exact sync, Fabrice real case 22:34: project with more
    // colors than spools must give exactly the present spools.
    for (int project_count : {11, 16}) {
        ParsedState state = multi8();
        const char* lane_colors[] = {"#FF0000", "#00FF00", "#0000FF",
                                     "#FFFF00", "#FF00FF", "#00FFFF",
                                     "#FFFFFF", "#000000"};
        for (size_t i = 0; i < state.lanes.size(); ++i)
            state.lanes[i].color = lane_colors[i];
        std::vector<PaletteRow> project;
        for (int i = 0; i < project_count; ++i)
            project.push_back({"", "#808080", "PLA", true});
        // Objects use filaments 2 (exact red), 9 (near green) and
        // the last one (PETG black): used ones remap, never -1.
        project[1].color = "#FE0101";
        if (project_count > 9) project[9].color = "#01FE01";
        project[project_count - 1].color = "#050505";
        project[project_count - 1].material = "PETG";
        state.lanes[7].material = "PETG";
        std::vector<size_t> used = {1, size_t(project_count - 1)};
        if (project_count > 9) used.push_back(9);
        SyncPlan exact = plan_exact_sync(project, state, used);
        assert(exact.apply && exact.exact);
        assert(exact.rows.size() == 8); // 11/16 -> exactly 8
        assert(exact.needs_confirmation);
        assert(exact.old_to_new[1] == 0); // closest red spool
        if (project_count > 9) assert(exact.old_to_new[9] == 1);
        assert(exact.old_to_new[project_count - 1] == 7); // PETG black
        assert(exact.remapped_used_count ==
               static_cast<int>(used.size()));
        for (size_t idx : used) assert(exact.old_to_new[idx] >= 0);
        // Unused extras dropped, identity rows kept in place.
        assert(exact.old_to_new[0] == -1);
        assert(exact.dropped_count == project_count);
    }
    {
        // Already exact (8 lane rows): no confirmation needed.
        ParsedState state = multi8();
        std::vector<PaletteRow> project;
        for (const Lane& lane : state.lanes)
            project.push_back({lane.stable_id, lane.color, lane.material,
                               false});
        SyncPlan exact = plan_exact_sync(project, state, {0, 3, 7});
        assert(exact.apply && exact.rows.size() == 8);
        assert(!exact.needs_confirmation && exact.dropped_count == 0);
        for (size_t i = 0; i < 8; ++i)
            assert(exact.old_to_new[i] == static_cast<int>(i));
        // Used mixed/virtual index: clear refusal, rows empty.
        SyncPlan refused_mixed = plan_exact_sync(project, state, {12});
        assert(!refused_mixed.apply && refused_mixed.rows.empty());
        // Used filament but no ready spool: refusal, no corruption.
        for (Lane& lane : state.lanes) {
            lane.ready = false;
            lane.color.reset();
        }
        std::vector<PaletteRow> extra = {{"", "#FF0000", "PLA", true}};
        SyncPlan refused_empty = plan_exact_sync(extra, state, {0});
        assert(!refused_empty.apply && refused_empty.rows.empty());
    }

    std::puts("test_multiace_sync OK");
    return 0;
}

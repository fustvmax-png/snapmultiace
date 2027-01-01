// Rev14 pure-core tests: project original colors preselect the
// nearest spool (same material first, exact color chosen), never
// by position. Fabrice photo 2026-12-30, Multi 8 lanes, Iron Man
// project Filament 1 rouge, 2 jaune/orange, 3 turquoise, print
// window assigning ACE 1-1 noir, ACE 1-2 violet, ACE 1-3 marron by
// position, thumbnail violet/noir. Covers Multi / Head / Normal,
// Sync Match Mapping + exact sync / Direct Override coherence with
// the print window, thumbnail recolor from the preselection,
// rev13 same-spool duplicates kept, reconnect. Offline only.
#include "../overlay/src/libslic3r/MultiAceDirect.hpp"
#include "../overlay/src/libslic3r/MultiAceSync.hpp"

#include <cassert>
#include <iostream>
#include <set>
using namespace multiace;

static Lane ace_lane(int unit, int slot, const std::string& color,
                     const std::string& material = "PLA") {
    Lane lane;
    lane.kind = LaneKind::Ace;
    lane.unit = unit;
    lane.slot = slot;
    lane.head = slot;
    lane.color = color;
    lane.material = material;
    lane.ready = true;
    lane.stable_id = "U1|ACE:" + std::to_string(unit) + ":" +
                     std::to_string(slot);
    return lane;
}
static Lane feeder_lane(int head, const std::string& color,
                        const std::string& material = "PLA") {
    Lane lane;
    lane.kind = LaneKind::External;
    lane.head = head;
    if (!color.empty()) lane.color = color;
    if (!material.empty()) lane.material = material;
    lane.ready = true;
    lane.stable_id = "U1|EXTERNAL:" + std::to_string(head);
    return lane;
}
// Fabrice Multi 8: ACE 1 = noir / violet / marron / blanc (the
// positional trio of the photo), ACE 2 = rouge foncé / jaune /
// turquoise foncé / vert, the spools close to the Iron Man colors.
static std::vector<Lane> multi8_ironman() {
    return {ace_lane(0, 0, "#000000"), ace_lane(0, 1, "#8000FF"),
            ace_lane(0, 2, "#8B4513"), ace_lane(0, 3, "#FFFFFF"),
            ace_lane(1, 0, "#C00000"), ace_lane(1, 1, "#FFC000"),
            ace_lane(1, 2, "#00B0B0"), ace_lane(1, 3, "#00A000")};
}
static std::vector<ProjectColor> ironman() {
    return {{{"#FF0000"}, {"PLA"}},
            {{"#FFA500"}, {"PLA"}},
            {{"#40E0D0"}, {"PLA"}}};
}

int main() {
    // --- The photo case: stale positional identities ACE 1-1/1-2/
    // 1-3 on rouge/jaune/turquoise must NOT preselect noir/violet/
    // marron; nearest spools over all 8 lanes win, distinct.
    {
        auto lanes = multi8_ironman();
        auto a = default_assignment_used(
            ironman(), lanes,
            {"h|ACE:0:0", "h|ACE:0:1", "h|ACE:0:2"}, {0, 1, 2});
        assert(a[0] == 4); // rouge -> ACE 2-1 rouge foncé
        assert(a[1] == 5); // jaune/orange -> ACE 2-2 jaune
        assert(a[2] == 6); // turquoise -> ACE 2-3 turquoise foncé
        assert(check_assignment_used(3, lanes, a, {0, 1, 2}).ok);
        // No identity at all (fresh project): same preselection.
        auto b = default_assignment_used(ironman(), lanes, {},
                                         {0, 1, 2});
        assert(a == b);
        // Thumbnail recolored from the preselection: rouge zone
        // takes the rouge foncé spool, turquoise zone the
        // turquoise spool, plate frame untouched -- no violet/noir
        // object like the photo.
        const int W = 6, H = 3;
        std::vector<uint8_t> img(size_t(W) * H * 4, 255);
        auto set_px = [&](int x, int y, int r, int g, int b) {
            const size_t i = (size_t(y) * W + x) * 4;
            img[i] = uint8_t(r); img[i + 1] = uint8_t(g);
            img[i + 2] = uint8_t(b); img[i + 3] = 255;
        };
        for (int x = 0; x < W; ++x) {
            set_px(x, 0, 200, 200, 200); // plate frame
            set_px(x, 2, 200, 200, 200);
        }
        set_px(1, 1, 255, 0, 0);    // rouge zone
        set_px(2, 1, 255, 165, 0);  // jaune/orange zone
        set_px(3, 1, 64, 224, 208); // turquoise zone
        std::vector<std::pair<std::string, std::string>> from_to;
        const char* src[] = {"#FF0000", "#FFA500", "#40E0D0"};
        for (size_t i = 0; i < 3; ++i)
            from_to.emplace_back(src[i], *lanes[a[i]].color);
        recolor_rgba(img, W, H, from_to);
        auto px = [&](int x, int y) {
            const size_t i = (size_t(y) * W + x) * 4;
            return std::array<int, 3>{img[i], img[i + 1], img[i + 2]};
        };
        assert(px(1, 1)[0] > 150 && px(1, 1)[1] < 60);  // rouge
        assert(px(2, 1)[0] > 200 && px(2, 1)[1] > 150); // jaune
        assert(px(3, 1)[1] > 120 && px(3, 1)[2] > 120); // turquoise
        assert(px(0, 0) == (std::array<int, 3>{200, 200, 200}));
    }

    // --- Exact color present is chosen, even at another position
    // and even when a close color also wants that spool.
    {
        auto lanes = multi8_ironman();
        lanes[6].color = "#40E0D0"; // exact turquoise on ACE 2-3
        lanes[4].color = "#ff0000"; // exact rouge, lowercase hex
        auto a = default_assignment_used(
            ironman(), lanes,
            {"h|ACE:0:0", "h|ACE:0:1", "h|ACE:0:2"}, {0, 1, 2});
        assert(a[0] == 4 && a[2] == 6);
        // Exact rouge + near rouge project colors, one rouge spool
        // and one far spool: the exact color keeps its spool, the
        // near color takes the distinct far spool (no duplicate
        // while a distinct spool remains, rev13).
        std::vector<Lane> two = {ace_lane(0, 0, "#FF0000"),
                                 ace_lane(0, 1, "#0000FF")};
        std::vector<ProjectColor> reds = {{{"#FF0000"}, {"PLA"}},
                                          {{"#F01010"}, {"PLA"}}};
        auto r = assign_colors(reds, two);
        assert(r[0] == 0 && r[1] == 1);
        // Two exact reds, two red spools: distinct exact spools.
        two[1].color = "#FF0000";
        r = assign_colors(reds, two);
        assert(r[0] != r[1]);
        // Two exact reds, ONE red spool + one dark red: distinct
        // first, no gratuitous same-spool duplicate.
        two[1].color = "#800000";
        std::vector<ProjectColor> red_red = {{{"#FF0000"}, {"PLA"}},
                                             {{"#FF0000"}, {"PLA"}}};
        r = assign_colors(red_red, two);
        assert(r[0] == 0 && r[1] == 1);
    }

    // --- Material first: exact color in the wrong material loses
    // to a near color in the right material; a synced identity
    // whose material no longer matches is not a choice either.
    {
        std::vector<Lane> lanes = {ace_lane(0, 0, "#FF0000", "PETG"),
                                   ace_lane(0, 1, "#D00000", "PLA")};
        std::vector<ProjectColor> want = {{{"#FF0000"}, {"PLA"}}};
        auto a = default_assignment(want, lanes, {"h|ACE:0:0"});
        assert(a[0] == 1); // PLA rouge foncé, not PETG rouge exact
        // Same material exact beats near: PETG project, PETG exact.
        want[0].material = "PETG";
        a = default_assignment(want, lanes, {"h|ACE:0:1"});
        assert(a[0] == 0);
    }

    // --- No close spool at all (only noir/violet/marron for
    // rouge/jaune/turquoise): nearest distinct spools, never the
    // positional trio as-is, menus stay modifiable by hand.
    {
        std::vector<Lane> far = {ace_lane(0, 0, "#000000"),
                                 ace_lane(0, 1, "#8000FF"),
                                 ace_lane(0, 2, "#8B4513")};
        auto a = default_assignment_used(
            ironman(), far, {"h|ACE:0:0", "h|ACE:0:1", "h|ACE:0:2"},
            {0, 1, 2});
        std::set<int> picked(a.begin(), a.end());
        assert(picked.size() == 3);          // distinct first
        assert(!(a[0] == 0 && a[1] == 1 && a[2] == 2)); // not positional
        assert(a[1] == 2); // jaune/orange -> marron, its nearest
        // Manual same-spool choice still allowed afterwards.
        assert(check_assignment_used(3, far, {2, 2, 1}, {0, 1, 2}).ok);
    }

    // --- Synced rows still win: row color/material copied from
    // the spool by sync/Match = real choice, duplicate included
    // (rev13), even if another spool has the same color.
    {
        auto lanes = multi8_ironman();
        lanes[4].color = "#000000"; // second noir spool on ACE 2-1
        std::vector<ProjectColor> synced = {{{"#000000"}, {"PLA"}},
                                            {{"#000000"}, {"PLA"}},
                                            {{"#40E0D0"}, {"PLA"}}};
        auto a = default_assignment_used(
            synced, lanes,
            {"h|ACE:0:0", "h|ACE:0:0", "h|ACE:0:2"}, {0, 1, 2});
        assert(a[0] == 0 && a[1] == 0); // ACE 1-1 twice, kept
        assert(a[2] == 6);              // turquoise -> nearest
        // Empty ACE lane identity never preselected.
        lanes[0].ready = false;
        lanes[0].color.reset();
        lanes[0].material.reset();
        std::vector<ProjectColor> one = {{{"#000000"}, {"PLA"}}};
        auto e = default_assignment(one, lanes, {"h|ACE:0:0"});
        assert(e[0] == 4); // the other noir spool, ready
    }

    // --- Head 7 (feeders + ACE): nearest over every lane,
    // feeder or ACE, positional identity ignored on mismatch.
    {
        std::vector<Lane> head7 = {
            feeder_lane(0, "#000000"), feeder_lane(1, "#8000FF"),
            feeder_lane(2, "#8B4513"), ace_lane(0, 0, "#C00000"),
            ace_lane(0, 1, "#FFC000"), ace_lane(0, 2, "#00B0B0"),
            ace_lane(0, 3, "#FFFFFF")};
        for (auto& lane : head7)
            if (lane.kind == LaneKind::Ace) lane.head = 3;
        auto a = default_assignment_used(
            ironman(), head7,
            {"h|EXTERNAL:0", "h|EXTERNAL:1", "h|EXTERNAL:2"},
            {0, 1, 2});
        assert(a[0] == 3 && a[1] == 4 && a[2] == 5); // ACE spools
        // Nearest can also be a feeder: turquoise feeder wins.
        head7[0].color = "#40E0D0";
        a = default_assignment_used(ironman(), head7, {}, {0, 1, 2});
        assert(a[2] == 0); // exact turquoise feeder T1
    }

    // --- Normal 4 feeders: known colors -> nearest feeder;
    // unknown feeder colors (printer gives none in Normal) ->
    // identity kept, nothing invented.
    {
        std::vector<Lane> normal = {feeder_lane(0, "#000000"),
                                    feeder_lane(1, "#8000FF"),
                                    feeder_lane(2, "#C00000"),
                                    feeder_lane(3, "#00B0B0")};
        std::vector<ProjectColor> want = {{{"#FF0000"}, {"PLA"}},
                                          {{"#40E0D0"}, {"PLA"}}};
        auto a = default_assignment(want, normal,
                                    {"h|EXTERNAL:0", "h|EXTERNAL:1"});
        assert(a[0] == 2 && a[1] == 3); // nearest feeders
        std::vector<Lane> unknown = {feeder_lane(0, "", ""),
                                     feeder_lane(1, "", ""),
                                     feeder_lane(2, "", ""),
                                     feeder_lane(3, "", "")};
        a = default_assignment(want, unknown,
                               {"h|EXTERNAL:0", "h|EXTERNAL:1"});
        assert(a[0] == 0 && a[1] == 1); // identity, no invented color
    }

    // --- Sync coherence: Match Mapping preselection = print
    // preselection (same default_assignment_used), Sync Now writes
    // the nearest spools; exact sync / Direct Override remaps the
    // used Iron Man rows to the same nearest spools, with the
    // clear confirmation, palette = exactly the 8 spools.
    {
        auto lanes = multi8_ironman();
        std::vector<PaletteRow> rows = {
            {"U1|ACE:0:0", "#FF0000", "PLA", false},
            {"U1|ACE:0:1", "#FFA500", "PLA", false},
            {"U1|ACE:0:2", "#40E0D0", "PLA", false}};
        auto a = default_assignment_used(
            ironman(), lanes,
            {"U1|ACE:0:0", "U1|ACE:0:1", "U1|ACE:0:2"}, {0, 1, 2});
        SyncPlan match = plan_match_mapping(rows, {0, 1, 2}, lanes, a);
        assert(match.apply && match.rows.size() == 3);
        assert(match.rows[0].stable_id == "U1|ACE:1:0");
        assert(match.rows[1].stable_id == "U1|ACE:1:1");
        assert(match.rows[2].stable_id == "U1|ACE:1:2");
        assert(match.rows[0].color ==
               std::optional<std::string>("#C00000"));
        ParsedState state;
        state.mode = Mode::Multi;
        state.lanes = lanes;
        SyncPlan exact = plan_exact_sync(rows, state, {0, 1, 2});
        assert(exact.apply && exact.rows.size() == 8);
        assert(exact.old_to_new[0] == 4); // rouge -> ACE 2-1 row
        assert(exact.old_to_new[1] == 5);
        assert(exact.old_to_new[2] == 6);
        assert(exact.remapped_used_count == 3);
        assert(exact.needs_confirmation); // clear confirmation kept
        // Already synced palette (rows describe their spools):
        // exact sync unchanged, no confirmation, identity kept.
        std::vector<PaletteRow> synced;
        for (const Lane& lane : lanes)
            synced.push_back(
                {lane.stable_id, lane.color, lane.material, false});
        SyncPlan again = plan_exact_sync(synced, state, {0, 1, 2});
        assert(again.apply && !again.needs_confirmation);
        for (size_t i = 0; i < 8; ++i)
            assert(again.old_to_new[i] == static_cast<int>(i));
    }

    // --- More colors than lanes: distinct first, then reuse of
    // the best spool (rev13), exact colors still chosen.
    {
        std::vector<Lane> two = {ace_lane(0, 0, "#FF0000"),
                                 ace_lane(0, 1, "#0000FF")};
        std::vector<ProjectColor> three = {{{"#FF0000"}, {"PLA"}},
                                           {{"#0000FF"}, {"PLA"}},
                                           {{"#F01010"}, {"PLA"}}};
        auto a = assign_colors(three, two);
        assert(a[0] == 0 && a[1] == 1 && a[2] == 0); // reuse rouge
    }

    // --- Reconnect: palette fallback does not reintroduce the
    // positional assignment; a real user choice is kept by
    // identity even if the spool color changed meanwhile.
    {
        auto lanes = multi8_ironman();
        // Old assignment gone (lane disappeared / untouched menu
        // after a disconnected opening, GUI passes -1): nearest.
        auto remap = remap_assignment_after_reconnect(
            ironman(), lanes, {-1, -1, -1}, lanes,
            {"h|ACE:0:0", "h|ACE:0:1", "h|ACE:0:2"}, {0, 1, 2});
        assert(remap.ok);
        assert(remap.assignment[0] == 4 && remap.assignment[1] == 5 &&
               remap.assignment[2] == 6);
        // User had chosen ACE 1-1 noir for rouge by hand: kept.
        auto kept = remap_assignment_after_reconnect(
            ironman(), lanes, {0, 5, 6}, lanes,
            {"h|ACE:0:0", "h|ACE:0:1", "h|ACE:0:2"}, {0, 1, 2});
        assert(kept.ok && kept.assignment[0] == 0);
        assert(kept.preserved == 3);
    }

    // --- Unreadable project color: no crash, identity kept.
    {
        auto lanes = multi8_ironman();
        std::vector<ProjectColor> bad = {{{"rouge"}, {"PLA"}}};
        auto a = default_assignment(bad, lanes, {"h|ACE:0:1"});
        assert(a[0] == 1);
    }

    std::puts("test_multiace_color_match OK");
    return 0;
}

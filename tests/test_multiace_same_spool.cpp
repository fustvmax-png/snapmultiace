// Rev13 pure-core tests: same spool for several present colors
// (Fabrice 2026-12-30, Head 7 photos: Sync 4 colors, ACE 1-1
// chosen twice, refused; then "au moment impression aussi, si on
// veut même bobine plusieurs couleurs"). Covers Sync Match
// Mapping, exact sync merging duplicate identities (Prepare
// palette never broken), print-page preselection / check /
// forced plan, automatic fill (distinct first, reuse only when
// colors outnumber lanes), reconnect, thumbnail recolor of two
// zones onto one spool color, and the direct formats, in Head,
// Multi and Normal. Offline only.
#include "../overlay/src/libslic3r/MultiAceDirect.hpp"
#include "../overlay/src/libslic3r/MultiAceSync.hpp"

#include <cassert>
#include <iostream>
#include <set>
using namespace multiace;

static Lane ace_lane(int unit, int slot, int head,
                     const std::string& color) {
    Lane lane;
    lane.kind = LaneKind::Ace;
    lane.unit = unit;
    lane.slot = slot;
    lane.head = head;
    lane.color = color;
    lane.material = "PLA";
    lane.ready = true;
    lane.stable_id = "U1|ACE:" + std::to_string(unit) + ":" +
                     std::to_string(slot);
    return lane;
}
static Lane feeder_lane(int head, const std::string& color) {
    Lane lane;
    lane.kind = LaneKind::External;
    lane.head = head;
    lane.color = color;
    lane.material = "PLA";
    lane.ready = true;
    lane.stable_id = "U1|EXTERNAL:" + std::to_string(head);
    return lane;
}
// Head 1 ACE on T1 (Fabrice capture family): ACE 4 slots feeding
// head 0, then feeders T2-T4 = 7 lanes. ACE 1-1 is lane 0.
static std::vector<Lane> head7() {
    return {ace_lane(0, 0, 0, "#FF0000"), ace_lane(0, 1, 0, "#00FF00"),
            ace_lane(0, 2, 0, "#0000FF"), ace_lane(0, 3, 0, "#FFFFFF"),
            feeder_lane(1, "#FFFF00"), feeder_lane(2, "#FF00FF"),
            feeder_lane(3, "#000000")};
}
static std::vector<Lane> multi8() {
    std::vector<Lane> lanes;
    const char* colors[] = {"#FF0000", "#00FF00", "#0000FF", "#FFFFFF",
                            "#FFFF00", "#FF00FF", "#00FFFF", "#000000"};
    for (int unit = 0; unit < 2; ++unit)
        for (int slot = 0; slot < 4; ++slot)
            lanes.push_back(
                ace_lane(unit, slot, slot, colors[unit * 4 + slot]));
    return lanes;
}
static std::vector<Lane> normal4() {
    return {feeder_lane(0, "#FF0000"), feeder_lane(1, "#00FF00"),
            feeder_lane(2, "#0000FF"), feeder_lane(3, "#FFFFFF")};
}

int main() {
    // --- Sync Match Mapping, Head 7, 4 present colors, ACE 1-1
    // chosen twice (the exact Fabrice photo case). Palette count
    // unchanged, both rows share the spool, unused row untouched.
    {
        auto lanes = head7();
        std::vector<PaletteRow> project = {
            {"", "#111111", "PLA", false}, {"", "#222222", "PLA", false},
            {"", "#333333", "PLA", false}, {"", "#444444", "PLA", false},
            {"", "#555555", "PETG", true}}; // not on this plate
        std::vector<int> assignment = {0, 0, 5, 1, -1}; // ACE1-1 twice
        SyncPlan plan = plan_match_mapping(
            project, {0, 1, 2, 3}, lanes, assignment);
        assert(plan.apply && plan.rows.size() == 5);
        assert(plan.rows[0].stable_id == "U1|ACE:0:0");
        assert(plan.rows[1].stable_id == "U1|ACE:0:0");
        assert(plan.rows[0].color == plan.rows[1].color);
        assert(plan.rows[0].color ==
               std::optional<std::string>("#FF0000"));
        assert(plan.rows[0].material == plan.rows[1].material);
        assert(plan.rows[2].stable_id == "U1|EXTERNAL:2");
        assert(plan.rows[4].stable_id.empty());
        assert(plan.rows[4].color ==
               std::optional<std::string>("#555555"));
        for (size_t i = 0; i < 5; ++i)
            assert(plan.old_to_new[i] == static_cast<int>(i));

        // Exact sync / Direct Override afterwards: duplicate
        // identity merges onto the single lane row, exact palette
        // holds each present spool once, nothing dropped/remapped
        // elsewhere (Prepare palette not broken).
        ParsedState state;
        state.mode = Mode::Head;
        state.lanes = lanes;
        std::vector<PaletteRow> synced(plan.rows.begin(),
                                       plan.rows.begin() + 4);
        SyncPlan exact = plan_exact_sync(synced, state, {0, 1, 2, 3});
        assert(exact.apply && exact.rows.size() == 7);
        assert(exact.old_to_new[0] == 0 && exact.old_to_new[1] == 0);
        assert(exact.old_to_new[2] == 5 && exact.old_to_new[3] == 1);
        assert(exact.dropped_count == 0);
        assert(exact.remapped_used_count == 0);
        std::set<std::string> ids;
        for (const PaletteRow& row : exact.rows)
            assert(ids.insert(row.stable_id).second); // no dup row
    }

    // --- Sync Match duplicate in Multi and Normal too.
    {
        auto lanes = multi8();
        std::vector<PaletteRow> project(3, {"", "#123456", "PLA", false});
        SyncPlan plan = plan_match_mapping(
            project, {0, 1, 2}, lanes, {4, 4, 0});
        assert(plan.apply);
        assert(plan.rows[0].stable_id == "U1|ACE:1:0");
        assert(plan.rows[1].stable_id == "U1|ACE:1:0");

        auto feeders = normal4();
        SyncPlan normal = plan_match_mapping(
            project, {0, 1, 2}, feeders, {0, 0, 2});
        assert(normal.apply);
        assert(normal.rows[0].stable_id == "U1|EXTERNAL:0");
        assert(normal.rows[1].stable_id == "U1|EXTERNAL:0");
        // Empty lane twice still refused (no invented color).
        feeders[0].ready = false;
        feeders[0].color.reset();
        assert(!plan_match_mapping(project, {0, 1, 2}, feeders,
                                   {0, 0, 2})
                    .apply);
    }

    // --- Print page: palette duplicate preselects the same spool
    // for both colors; check accepts it; empty/unknown refuse.
    {
        auto lanes = head7();
        std::vector<ProjectColor> project = {
            {{"#FF0000"}, {"PLA"}}, {{"#FF0000"}, {"PLA"}},
            {{"#FF00FF"}, {"PLA"}}};
        auto a = default_assignment_used(
            project, lanes,
            {"h|ACE:0:0", "h|ACE:0:0", "h|EXTERNAL:2"}, {0, 1, 2});
        assert(a[0] == 0 && a[1] == 0 && a[2] == 5);
        assert(check_assignment_used(3, lanes, a, {0, 1, 2}).ok);
        assert(check_assignment(3, lanes, a).ok);
        // Forced plan carries both filaments, same target.
        std::string forced = forced_plan_json(Mode::Head, lanes, a);
        assert(forced.find("\"0\":{\"kind\":\"ace\",\"ace\":0,"
                           "\"slot\":0,\"head\":0}") !=
               std::string::npos);
        assert(forced.find("\"1\":{\"kind\":\"ace\",\"ace\":0,"
                           "\"slot\":0,\"head\":0}") !=
               std::string::npos);
        // Direct formats: duplicate target values, runner collapses.
        auto head_json = head_assignment_json(lanes, a);
        assert(head_json && head_json->find("\"0\":\"slot-0-0\"") !=
                                std::string::npos);
        assert(head_json->find("\"1\":\"slot-0-0\"") !=
               std::string::npos);
        auto lanes8 = multi8();
        auto remap = remap_override_json(lanes8, {4, 4, 0});
        assert(remap && *remap == "{\"0\":4,\"1\":4,\"2\":0}");
        // Empty spool chosen twice: both flagged, launch refused
        // by the empty check exactly as before.
        lanes[0].ready = false;
        auto check = check_assignment_used(3, lanes, a, {0, 1, 2});
        assert(check.ok && check.empty_lanes.size() == 2);
        assert(!check_assignment_used(3, lanes, {0, 99, 5},
                                      {0, 1, 2})
                    .ok);
    }

    // --- Automatic fill: distinct spools preferred, reuse only
    // when colors outnumber free lanes; manual duplicate kept.
    {
        auto lanes = multi8();
        std::vector<ProjectColor> two_red = {{{"#FF0000"}, {"PLA"}},
                                             {{"#FF0000"}, {"PLA"}}};
        auto a = assign_colors(two_red, lanes);
        assert(a[0] != a[1]); // two red spools exist: distinct
        auto manual = assign_colors(two_red, lanes, {{0, 0}, {1, 0}});
        assert(manual[0] == 0 && manual[1] == 0); // chosen twice
        // Manual duplicate + one auto color: auto prefers distinct.
        std::vector<ProjectColor> three = two_red;
        three.push_back({{"#FF0000"}, {"PLA"}});
        auto mixed = assign_colors(three, lanes, {{0, 0}, {1, 0}});
        assert(mixed[0] == 0 && mixed[1] == 0 && mixed[2] != 0);
        // More colors than lanes (Head 8 colors / 7 lanes): every
        // color assigned, extras reuse their best spool.
        auto lanes7 = head7();
        std::vector<ProjectColor> eight;
        for (const Lane& lane : lanes7)
            eight.push_back({{lane.color}, {"PLA"}});
        eight.push_back({{"#FF0000"}, {"PLA"}}); // 8th: red again
        std::vector<size_t> used = {0, 1, 2, 3, 4, 5, 6, 7};
        auto all = default_assignment_used(eight, lanes7, {}, used);
        for (int lane : all) assert(lane >= 0 && lane < 7);
        assert(all[7] == 0); // best spool for red = ACE 1-1, reused
        assert(check_assignment_used(8, lanes7, all, used).ok);
        // No lane at all: still -1, no crash.
        auto none = assign_colors(two_red, {});
        assert(none[0] == -1 && none[1] == -1);
    }

    // --- Normal feeder guard: duplicate allowed, identity kept
    // distinct, ACE / unknown head refused.
    {
        auto lanes = normal4();
        assert(normal_identity_assignment(lanes, {0, 1, -1, 3}));
        assert(!normal_identity_assignment(lanes, {0, 0, 2, 3}));
        assert(normal_feeder_assignment(lanes, {0, 0, 2, 3}));
        assert(normal_feeder_assignment(lanes, {1, 1, -1, -1}));
        assert(!normal_feeder_assignment(lanes, {0, 99, 2, 3}));
        auto mixed = head7();
        assert(!normal_feeder_assignment(mixed, {0, 1, 2, 3}));
    }

    // --- Thumbnail recolor: two different source zones onto the
    // same spool color both move; plate frame untouched.
    {
        const int W = 8, H = 4;
        std::vector<uint8_t> img(size_t(W) * H * 4, 255);
        auto set_px = [&](int x, int y, int r, int g, int b) {
            const size_t i = (size_t(y) * W + x) * 4;
            img[i] = uint8_t(r); img[i + 1] = uint8_t(g);
            img[i + 2] = uint8_t(b); img[i + 3] = 255;
        };
        for (int x = 0; x < W; ++x)
            for (int y = 0; y < H; ++y)
                set_px(x, y, 198, 200, 202); // plate grey
        set_px(2, 1, 230, 30, 25);           // red zone
        set_px(3, 1, 180, 24, 20);           // red shadow
        set_px(5, 2, 30, 60, 220);           // blue zone
        set_px(6, 2, 24, 48, 176);           // blue shadow
        const std::vector<uint8_t> before = img;
        recolor_rgba(img, W, H,
                     {{"#E61E19", "#00C853"}, {"#1E3CDC", "#00C853"}});
        auto px = [&](int x, int y, int c) {
            return int(img[(size_t(y) * W + x) * 4 + c]);
        };
        // Both zones now green-family (the shared spool).
        assert(px(2, 1, 1) > 150 && px(2, 1, 1) > px(2, 1, 0) + 60);
        assert(px(5, 2, 1) > 150 && px(5, 2, 1) > px(5, 2, 2) + 60);
        assert(px(3, 1, 1) > px(3, 1, 0) + 30); // shadows too
        assert(px(6, 2, 1) > px(6, 2, 2) + 30);
        // Plate border byte-identical.
        for (int x = 0; x < W; ++x) {
            const size_t i = size_t(x) * 4;
            assert(img[i] == before[i] && img[i + 1] == before[i + 1]);
        }
    }

    // --- Disconnected opening: duplicate palette identity does
    // not duplicate the displayed lane list.
    {
        auto known = last_known_lanes(
            {"#FF0000", "#FF0000", "#00FF00"}, {"PLA", "PLA", "PLA"},
            {"h|ACE:0:0", "h|ACE:0:0", "h|EXTERNAL:1"}, 3);
        assert(known.from_sync && known.lanes.size() == 2);
    }

    std::cout << "multiace same-spool tests OK\n";
    return 0;
}

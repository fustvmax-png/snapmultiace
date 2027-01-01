// Rev40: mixed nozzle sizes on the U1, size only, T1..T4 chosen
// before slicing, the slicer then slices each filament at its
// head's size alone (ACE lanes included). Pure logic only: the
// four U1 sizes, one head changed at a time, lane heads recorded
// at Sync, per-filament expansion for Normal / Multi / Head, and
// refusal to guess a lane head when sizes are mixed.
#include "../overlay/src/libslic3r/MultiAceNozzles.hpp"
#include "../overlay/src/libslic3r/MultiAceSync.hpp"

#include <cassert>
#include <cstdio>
#include <stdexcept>
#include <vector>

using namespace multiace;

static bool throws_invalid(const std::array<double, 4>& sizes, int head,
                           double size)
{
    try {
        (void)set_head_nozzle_size(sizes, head, size);
    } catch (const std::invalid_argument&) {
        return true;
    }
    return false;
}

int main()
{
    // The four U1 sizes, snapped exactly, nothing else accepted.
    for (double size : kNozzleSizes)
        assert(snap_nozzle_size(size) == size);
    assert(snap_nozzle_size(0.40) == 0.4);
    assert(!snap_nozzle_size(0.5));
    assert(!snap_nozzle_size(0.0));
    assert(!snap_nozzle_size(-0.4));
    assert(!snap_nozzle_size(1.0));

    // Parsing as the stock combos / printer write it.
    assert(parse_nozzle_size("0.4") == 0.4);
    assert(parse_nozzle_size("0.4mm") == 0.4);
    assert(parse_nozzle_size(" 0.40 mm ") == 0.4);
    assert(parse_nozzle_size("0.2mm") == 0.2);
    assert(parse_nozzle_size("0.8") == 0.8);
    assert(!parse_nozzle_size("0.5mm"));
    assert(!parse_nozzle_size(""));
    assert(!parse_nozzle_size("mm"));
    assert(!parse_nozzle_size("0.4cm"));
    assert(!parse_nozzle_size("abc"));
    assert(format_nozzle_size(0.2) == "0.2");
    assert(format_nozzle_size(0.4) == "0.4");
    assert(format_nozzle_size(0.6) == "0.6");
    assert(format_nozzle_size(0.8) == "0.8");

    // Head sizes from a config vector: uniform stored once pads,
    // mixed kept per head, empty/unreadable falls back to 0.4,
    // a per-filament expansion past T4 is not head sizes.
    assert((head_nozzle_sizes({0.4}) ==
            std::array<double, 4>{{0.4, 0.4, 0.4, 0.4}}));
    assert((head_nozzle_sizes({0.6, 0.6, 0.6, 0.6}) ==
            std::array<double, 4>{{0.6, 0.6, 0.6, 0.6}}));
    assert((head_nozzle_sizes({0.2, 0.4, 0.6, 0.8}) ==
            std::array<double, 4>{{0.2, 0.4, 0.6, 0.8}}));
    assert((head_nozzle_sizes({}) ==
            std::array<double, 4>{{0.4, 0.4, 0.4, 0.4}}));
    assert((head_nozzle_sizes({0.4, 0.4, 0.6, 0.6, 0.4, 0.4, 0.6, 0.6}) ==
            std::array<double, 4>{{0.4, 0.4, 0.6, 0.6}}));
    assert(!mixed_nozzle_sizes(head_nozzle_sizes({0.4})));
    assert(mixed_nozzle_sizes(head_nozzle_sizes({0.4, 0.4, 0.6, 0.4})));

    // One head at a time: the other three never move (the stock
    // sync-all is exactly what rev40 removes on the U1).
    {
        auto sizes = head_nozzle_sizes({0.4});
        sizes = set_head_nozzle_size(sizes, 2, 0.6); // T3
        assert((sizes == std::array<double, 4>{{0.4, 0.4, 0.6, 0.4}}));
        sizes = set_head_nozzle_size(sizes, 0, 0.2); // T1
        assert((sizes == std::array<double, 4>{{0.2, 0.4, 0.6, 0.4}}));
        sizes = set_head_nozzle_size(sizes, 2, 0.4); // back to uniform-ish
        assert((sizes == std::array<double, 4>{{0.2, 0.4, 0.4, 0.4}}));
        assert(throws_invalid(sizes, 4, 0.4));
        assert(throws_invalid(sizes, -1, 0.4));
        assert(throws_invalid(sizes, 1, 0.5));
    }

    // Lane head from identity alone: feeder names its head, an
    // ACE lane does not (wiring decides, recorded at Sync).
    assert(lane_head_from_id("U1|EXTERNAL:0") == 0);
    assert(lane_head_from_id("U1|EXTERNAL:3") == 3);
    assert(lane_head_from_id("U1|ACE:0:2") == -1);
    assert(lane_head_from_id("") == -1);
    assert(lane_head_from_id("U1|EXTERNAL:4") == -1);
    assert(lane_head_from_id("U1|EXTERNAL:") == -1);

    // Effective heads: recorded head wins, feeder identity fills,
    // the rest stays unknown.
    {
        const auto heads = effective_lane_heads(
            {"U1|ACE:0:0", "U1|EXTERNAL:2", "U1|ACE:1:1", ""},
            {1, -1, -1, -1}, 4);
        assert((heads == std::vector<int>{1, 2, -1, -1}));
    }

    const std::array<double, 4> mixed{{0.2, 0.4, 0.6, 0.8}};

    // Normal / no sync yet: filaments 1..4 are T1..T4.
    {
        const auto d = filament_nozzle_diameters(mixed, {}, 4);
        assert(d && *d == std::vector<double>({0.2, 0.4, 0.6, 0.8}));
    }

    // Multi 2 ACE (8 lanes, slot = head): ACE2 lanes slice at
    // their slot head's size, not at T1 (stock get_at fallback).
    {
        const std::vector<int> lane_heads{0, 1, 2, 3, 0, 1, 2, 3};
        const auto d = filament_nozzle_diameters(mixed, lane_heads, 8);
        assert(d && *d == std::vector<double>(
                              {0.2, 0.4, 0.6, 0.8, 0.2, 0.4, 0.6, 0.8}));
    }

    // Head 1 ACE on T3 + feeders T1/T2/T4 (7 lanes): the four ACE
    // lanes all slice at T3's size, feeders at their own.
    {
        const std::vector<int> lane_heads{2, 2, 2, 2, 0, 1, 3};
        const auto d = filament_nozzle_diameters(mixed, lane_heads, 7);
        assert(d && *d == std::vector<double>(
                              {0.6, 0.6, 0.6, 0.6, 0.2, 0.4, 0.8}));
    }

    // Unknown lane head past T4 + mixed sizes: refuse, never
    // guess (project synced before rev40: re-run Sync).
    assert(!filament_nozzle_diameters(mixed, {}, 8));
    assert(!filament_nozzle_diameters(
        mixed, std::vector<int>{0, 1, 2, 3, -1, 1, 2, 3}, 8));

    // Uniform sizes expand trivially, known heads or not: the
    // stock behaviour for every existing project is preserved.
    {
        const std::array<double, 4> uniform{{0.4, 0.4, 0.4, 0.4}};
        const auto d = filament_nozzle_diameters(uniform, {}, 16);
        assert(d && d->size() == 16);
        for (double v : *d)
            assert(v == 0.4);
    }

    // Sync plans record each lane's head (exact + Match Mapping),
    // unshown rows keep theirs.
    {
        ParsedState state;
        state.mode = Mode::Head;
        state.has_ace = true;
        for (int slot = 0; slot < 4; ++slot) {
            Lane lane;
            lane.kind = LaneKind::Ace;
            lane.unit = 0;
            lane.slot = slot;
            lane.head = 2; // ACE wired to T3
            lane.color = "#112233";
            lane.material = "PLA";
            lane.ready = true;
            lane.stable_id = "U1|ACE:0:" + std::to_string(slot);
            state.lanes.push_back(lane);
        }
        for (int head : {0, 1, 3}) {
            Lane lane;
            lane.kind = LaneKind::External;
            lane.head = head;
            lane.ready = true;
            lane.stable_id = "U1|EXTERNAL:" + std::to_string(head);
            state.lanes.push_back(lane);
        }
        std::vector<PaletteRow> current(4);
        const SyncPlan exact = plan_exact_sync(current, state, {});
        assert(exact.apply && exact.rows.size() == 7);
        assert(exact.rows[0].head == 2 && exact.rows[3].head == 2);
        assert(exact.rows[4].head == 0 && exact.rows[5].head == 1 &&
               exact.rows[6].head == 3);

        std::vector<PaletteRow> project(4);
        project[3].stable_id = "U1|EXTERNAL:3";
        project[3].head = 3;
        const SyncPlan match = plan_match_mapping(
            project, std::vector<size_t>{0}, state.lanes,
            std::vector<int>{1, -1, -1, -1});
        assert(match.apply);
        assert(match.rows[0].head == 2); // chosen ACE lane -> T3
        assert(match.rows[3].head == 3); // unshown row untouched
    }


    // Rev44 Buses tab: size per head + visible colour assignment.
    assert(normalize_filament_color("#ff0000") == "#FF0000");
    assert(normalize_filament_color("#00FF00FF") == "#00FF00");
    assert(normalize_filament_color("red").empty());
    assert(normalize_filament_color("#GG0000").empty());
    assert(normalize_filament_color("").empty());
    assert(nozzle_tab_head_label(0, 0.2) == "T1 - 0.2 mm");
    assert(nozzle_tab_head_label(3, 0.8) == "T4 - 0.8 mm");

    // Multi 2 ACE: 8 colours grouped 2 per head, sizes on cards.
    {
        const std::vector<int> lane_heads{0, 1, 2, 3, 0, 1, 2, 3};
        const std::vector<std::string> colors{
            "#FF0000", "#00FF00", "#0000FF", "#FFFF00",
            "#FF00FF", "#00FFFF", "#111111", "#EEEEEE"};
        const auto view = nozzle_tab_view(mixed, lane_heads, 8, colors);
        assert(view.mixed && view.unknown.empty());
        for (int head = 0; head < 4; ++head) {
            assert(view.heads[size_t(head)].head == head);
            assert(view.heads[size_t(head)].size == mixed[size_t(head)]);
            assert(view.heads[size_t(head)].filaments.size() == 2);
            assert(view.heads[size_t(head)].filaments[0].index == head);
            assert(view.heads[size_t(head)].filaments[1].index == head + 4);
        }
        assert(view.heads[0].filaments[1].color == "#FF00FF");
    }

    // Head 1 ACE on T3: its 4 colours under T3, feeders own heads.
    {
        const std::vector<int> lane_heads{2, 2, 2, 2, 0, 1, 3};
        const auto view = nozzle_tab_view(
            mixed, lane_heads, 7,
            {"#100000", "#200000", "#300000", "#400000",
             "#500000", "#600000", "#700000"});
        assert(view.heads[2].filaments.size() == 4);
        assert(view.heads[0].filaments.size() == 1);
        assert(view.heads[0].filaments[0].index == 4);
        assert(view.unknown.empty());
    }

    // Unknown lane head past T4: visible as unknown, not guessed;
    // missing/unreadable colour stays empty, filament still shown.
    {
        const auto view = nozzle_tab_view(
            mixed, std::vector<int>{0, 1, 2, 3, -1}, 5,
            {"#FF0000", "", "#0000FF", "#FFFF00", "not-a-color"});
        assert(view.unknown.size() == 1);
        assert(view.unknown[0].index == 4);
        assert(view.unknown[0].color.empty());
        assert(view.heads[1].filaments[0].color.empty());
    }

    // Normal, no sync: filaments 1..4 under T1..T4, uniform flag.
    {
        const std::array<double, 4> uniform{{0.4, 0.4, 0.4, 0.4}};
        const auto view = nozzle_tab_view(uniform, {}, 4, {});
        assert(!view.mixed && view.unknown.empty());
        for (int head = 0; head < 4; ++head) {
            assert(view.heads[size_t(head)].filaments.size() == 1);
            assert(view.heads[size_t(head)].filaments[0].index == head);
        }
    }

    // Rev45 persistence: sizes survive slicing / preset
    // reload / restart, per head, like FOrca's stored choice.
    {
        // Serialize/parse round-trip, strict refusal otherwise.
        assert(serialize_nozzle_sizes(mixed) == "0.2,0.4,0.6,0.8");
        assert(parse_nozzle_sizes("0.2,0.4,0.6,0.8") == mixed);
        assert(parse_nozzle_sizes("0.2; 0.4;0.6 ; 0.8mm") == mixed);
        assert(!parse_nozzle_sizes(""));
        assert(!parse_nozzle_sizes("0.4"));
        assert(!parse_nozzle_sizes("0.4,0.4,0.4"));
        assert(!parse_nozzle_sizes("0.4,0.4,0.4,0.5"));
        assert(!parse_nozzle_sizes("0.4,0.4,0.4,0.4,0.4"));
        assert(!parse_nozzle_sizes("abc"));
        // Project store: exactly four U1 sizes, {0,0,0,0} unset.
        assert(persisted_nozzle_sizes({0.2, 0.4, 0.6, 0.8}) == mixed);
        assert(!persisted_nozzle_sizes({0, 0, 0, 0}));
        assert(!persisted_nozzle_sizes({0.4}));
        assert(!persisted_nozzle_sizes({}));

        // The bug: preset reloaded to stock 0.4 after slicing,
        // persisted mixed sizes win (project first).
        const auto after_slice = resolve_nozzle_sizes(
            {0.2, 0.4, 0.6, 0.8}, "", {0.4, 0.4, 0.4, 0.4});
        assert(after_slice.persisted &&
               after_slice.source == NozzleSizeSource::Project);
        assert(after_slice.sizes == mixed);
        // Restart / new project: app store wins over preset.
        const auto after_restart = resolve_nozzle_sizes(
            {0, 0, 0, 0}, "0.4,0.4,0.6,0.4", {0.4});
        assert(after_restart.persisted &&
               after_restart.source == NozzleSizeSource::App);
        assert((after_restart.sizes ==
                std::array<double, 4>{{0.4, 0.4, 0.6, 0.4}}));
        // Project beats app (saved project travels as saved).
        const auto project_wins = resolve_nozzle_sizes(
            {0.6, 0.6, 0.6, 0.6}, "0.2,0.2,0.2,0.2", {0.4});
        assert(project_wins.source == NozzleSizeSource::Project);
        assert((project_wins.sizes ==
                std::array<double, 4>{{0.6, 0.6, 0.6, 0.6}}));
        // Uniform persisted (all 0.6) also survives a 0.4 reload.
        const auto uniform = resolve_nozzle_sizes(
            {}, "0.6,0.6,0.6,0.6", {0.4, 0.4, 0.4, 0.4});
        assert(uniform.persisted && !mixed_nozzle_sizes(uniform.sizes));
        assert(uniform.sizes[0] == 0.6);
        // Nothing persisted yet: stock preset behaviour kept.
        const auto stock = resolve_nozzle_sizes({}, "", {0.4});
        assert(!stock.persisted &&
               stock.source == NozzleSizeSource::Preset);
        assert((stock.sizes ==
                std::array<double, 4>{{0.4, 0.4, 0.4, 0.4}}));
        const auto stock_mixed_preset =
            resolve_nozzle_sizes({0, 0, 0, 0}, "garbage",
                                 {0.2, 0.4, 0.6, 0.8});
        assert(!stock_mixed_preset.persisted);
        assert(stock_mixed_preset.sizes == mixed);
        // One head changed, persisted, reloaded: only it moved,
        // ACE lane expansion still slices each lane at its head.
        auto sizes = resolve_nozzle_sizes({}, "0.4,0.4,0.4,0.4",
                                          {0.4}).sizes;
        sizes = set_head_nozzle_size(sizes, 2, 0.6); // T3
        const auto reloaded = resolve_nozzle_sizes(
            {sizes[0], sizes[1], sizes[2], sizes[3]},
            serialize_nozzle_sizes(sizes), {0.4, 0.4, 0.4, 0.4});
        assert((reloaded.sizes ==
                std::array<double, 4>{{0.4, 0.4, 0.6, 0.4}}));
        const auto expanded = filament_nozzle_diameters(
            reloaded.sizes,
            std::vector<int>{0, 1, 2, 3, 0, 1, 2, 3}, 8);
        assert(expanded && *expanded == std::vector<double>(
            {0.4, 0.4, 0.6, 0.4, 0.4, 0.4, 0.6, 0.4}));
    }

    std::printf("test_multiace_nozzles: OK\n");
    return 0;
}

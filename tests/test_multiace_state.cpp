// Offline tests for native state parsing (sanitized fixtures, no
// personal address/identity). Build:
// g++ -std=c++17 -Wall -Wextra -I src -I <orca>/deps_src
//     tests/test_multiace_state.cpp -o /tmp/test_state
#include "../overlay/src/libslic3r/MultiAceState.hpp"

#include <cassert>
#include <iostream>

using multiace::Json;
using multiace::LaneKind;
using multiace::Mode;
using multiace::multiace_service_absent;
using multiace::multiace_state_body_unusable;
using multiace::multiace_palette_is_normal;
using multiace::parse_normal_print_task_config;
using multiace::parse_state;

static Json ace(int idx, const char* c0) {
    return {{"idx", idx}, {"connected", true},
            {"slots", {{{"idx", 0}, {"color", c0}, {"material", "PLA"}},
                       {{"idx", 1}, {"color", "#00FF00"}, {"material", "PLA"}},
                       {{"idx", 2}},
                       {{"idx", 3}, {"color", "0000FF"}, {"material", "PETG"}}}}};
}

int main() {
    // Fabrice: Multi 2 ACE = 8 lanes, empty slot no invented color.
    {
        Json s = {{"mode", "multi"}, {"aces", {ace(0, "#FF0000"), ace(1, "#FFFF00")}}};
        auto p = parse_state(s);
        assert(p.mode == Mode::Multi);
        assert(p.lanes.size() == 8);
        assert(p.lanes[0].color && *p.lanes[0].color == "#FF0000");
        assert(p.lanes[0].head == 0 && p.lanes[4].unit == 1);
        assert(!p.lanes[2].ready && !p.lanes[2].color);
        assert(p.lanes[3].color && *p.lanes[3].color == "#0000FF");
    }
    // Friend: Head 1 ACE on T4, head_ace identity defaults must not
    // eat the 3 feeders -> 7 lanes, feeder identity from livedata.
    {
        Json s = {{"aces", {ace(0, "#FF0000")}},
                  {"head_ctx", {{"mode", "head"},
                                {"ace_heads", {3}},
                                {"head_ace", {{"0", 0}, {"1", 1}, {"2", 2}, {"3", 0}}},
                                {"connected_aces", {0}},
                                {"feeders", {{{"head", 0}, {"color", "#123456"},
                                              {"material", "PLA"}}}}}}};
        auto p = parse_state(s);
        assert(p.mode == Mode::Head);
        assert(p.lanes.size() == 7);
        assert(p.lanes[0].kind == LaneKind::External && p.lanes[0].head == 0);
        assert(p.lanes[0].color && *p.lanes[0].color == "#123456");
        assert(p.lanes[3].kind == LaneKind::Ace && p.lanes[3].head == 3);
    }
    // Head disconnected ACE: dead head, no lane, feeders kept.
    {
        Json s = {{"aces", {ace(0, "#FF0000")}},
                  {"head_ctx", {{"ace_heads", {1}},
                                {"head_ace", {{"1", 0}}},
                                {"connected_aces", Json::array()}}}};
        auto p = parse_state(s);
        assert(p.dead_heads.count(1));
        assert(p.lanes.size() == 3);
        for (const auto& l : p.lanes) assert(l.head != 1);
    }
    // Head 2 ACE = 10, print_task_config feeder identity.
    {
        Json s = {{"mode", "head"}, {"aces", {ace(0, "#FF0000"), ace(1, "#00FFFF")}},
                  {"head_ctx", {{"ace_heads", {0, 1}},
                                {"head_ace", {{"0", 0}, {"1", 1}}},
                                {"connected_aces", {0, 1}}}},
                  {"print_task_config",
                   {{"filament_exist", {true, true, true, false}},
                    {"filament_color_rgba", {"#111111FF", "#222222FF", "#333333FF", ""}},
                    {"filament_type", {"PLA", "PLA", "ABS", ""}}}}};
        auto p = parse_state(s);
        assert(p.lanes.size() == 10);
        assert(p.lanes[8].kind == LaneKind::External && p.lanes[8].head == 2);
        assert(p.lanes[8].color && *p.lanes[8].color == "#333333");
        assert(p.lanes[8].material && *p.lanes[8].material == "ABS");
        assert(!p.lanes[9].ready); // filament_exist false: nothing invented
    }
    // Normal without ACE = 4 original heads.
    {
        Json s = {{"aces", Json::array()}};
        auto p = parse_state(s);
        assert(p.mode == Mode::Normal && p.lanes.size() == 4);
    }
    // Spool binding identity fallback.
    {
        Json a = ace(0, "");
        a["slots"][0] = {{"idx", 0}};
        Json s = {{"mode", "multi"}, {"aces", {a}},
                  {"spool_binding", {{"0_0", 42}}},
                  {"spools", {{"42", {{"color", "#ABCDEF"},
                                       {"material", "PLA"},
                                       {"brand", "Generic"},
                                       {"weight_g", 750}}}}}};
        auto p = parse_state(s);
        assert(p.lanes.size() == 4);
        assert(p.lanes[0].color && *p.lanes[0].color == "#ABCDEF");
        assert(p.lanes[0].weight_g && *p.lanes[0].weight_g == 750);
    }
    // Rev48 standard sans ACE: service absent = 404 only (a 502
    // or timeout is a service down, never a Normal fallback).
    assert(multiace_service_absent(404));
    assert(!multiace_service_absent(502));
    assert(!multiace_service_absent(503));
    assert(!multiace_service_absent(0));
    // Rev50 stock answers with no state body: redirect to the
    // stock page, refusal, empty 200 -- all absent. (Callers
    // only ask when no body came back.)
    assert(multiace_service_absent(200));
    assert(multiace_service_absent(204));
    assert(multiace_service_absent(301));
    assert(multiace_service_absent(302));
    assert(multiace_service_absent(403));
    assert(multiace_service_absent(405));
    assert(multiace_service_absent(410));
    assert(!multiace_service_absent(500));
    // Rev50 Sync Normal palette detection: all EXTERNAL ids =
    // Normal (print/sync bypass the state endpoint); any ACE
    // id, an empty id or no ids keep the ACE path exact.
    assert(multiace_palette_is_normal(
        {"h|EXTERNAL:0", "h|EXTERNAL:1", "h|EXTERNAL:2",
         "h|EXTERNAL:3"}));
    assert(!multiace_palette_is_normal(
        {"h|EXTERNAL:0", "h|ACE:0:1"}));
    assert(!multiace_palette_is_normal({"h|ACE:0:0"}));
    assert(!multiace_palette_is_normal({""}));
    assert(!multiace_palette_is_normal({}));
    // Rev49 stock sans ACE/paxx12: 200 unreadable page (photo
    // 2027-01-01) or JSON without aces = service absent, Sync
    // falls back to the 4 heads; a real state is usable.
    assert(multiace_state_body_unusable("<html>stock</html>"));
    assert(multiace_state_body_unusable("{\"error\":\"no\"}"));
    assert(multiace_state_body_unusable("[1,2]"));
    assert(multiace_state_body_unusable(""));
    assert(!multiace_state_body_unusable("{\"aces\":[]}"));
    // Rev48: Normal from stock print_task_config, 4 heads, real
    // colors/materials, empty head invents nothing.
    {
        Json ptc = {{"filament_exist", {true, true, false, true}},
                    {"filament_color_rgba",
                     {"FF0000FF", "#00FF00", "0000FFFF", ""}},
                    {"filament_type", {"PLA", "PETG", "ABS", ""}},
                    {"filament_vendor", {"Generic", "", "", ""}}};
        auto p = parse_normal_print_task_config(ptc, "192.168.1.50");
        assert(p.mode == Mode::Normal && !p.has_ace);
        assert(p.lanes.size() == 4);
        for (int h = 0; h < 4; ++h) {
            assert(p.lanes[h].kind == LaneKind::External);
            assert(p.lanes[h].head == h && p.lanes[h].ready);
        }
        assert(p.lanes[0].stable_id == "192.168.1.50|EXTERNAL:0");
        assert(p.lanes[0].color && *p.lanes[0].color == "#FF0000");
        assert(p.lanes[0].material && *p.lanes[0].material == "PLA");
        assert(p.lanes[1].color && *p.lanes[1].color == "#00FF00");
        assert(!p.lanes[2].color && !p.lanes[2].material);
        assert(!p.lanes[3].color && !p.lanes[3].material);
    }
    // Rev48: unreadable/absent print_task_config still gives the
    // 4 heads identity, no color invented.
    {
        auto p = parse_normal_print_task_config(Json::object());
        assert(p.mode == Mode::Normal && p.lanes.size() == 4);
        for (const auto& l : p.lanes) assert(!l.color && l.ready);
    }
    std::cout << "test_multiace_state: all OK\n";
    return 0;
}

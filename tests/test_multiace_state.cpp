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
using multiace::parse_state;

static Json ace(int idx, const char* c0) {
    return {{"idx", idx}, {"connected", true},
            {"slots", {{{"idx", 0}, {"color", c0}, {"material", "PLA"}},
                       {{"idx", 1}, {"color", "#00FF00"}, {"material", "PLA"}},
                       {{"idx", 2}},
                       {{"idx", 3}, {"color", "0000FF"}, {"material", "PETG"}}}}};
}

int main() {
    // the tester: Multi 2 ACE = 8 lanes, empty slot no invented color.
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
    std::cout << "test_multiace_state: all OK\n";
    return 0;
}

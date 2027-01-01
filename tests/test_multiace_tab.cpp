// Rev37: MultiACE tab auto-recovery (rev30 logic, moved to
// MultiAceTab.hpp when the MakerWorld page was removed from
// the slicer). Healthy loaded page: repaint only, state kept.
// Blanked / failed / marked / never-loaded page: automatic
// reload on activation. Pending load left alone, watchdog
// bounds it; auto-reload while shown is bounded, a hidden tab
// is never loaded in the background.
#include "../overlay/src/libslic3r/MultiAceTab.hpp"

#include <cassert>
#include <cstdio>
#include <string>

using namespace multiace;

int main()
{
    {
        MultiAceTabState s;
        s.page_loaded = true;
        s.expected_url = "http://192.168.1.50/multiace/";
        s.current_url = "http://192.168.1.50/multiace/";
        assert(multiace_tab_action(s) ==
               MultiAceTabAction::Repaint);
        // Sub-path / no-slash redirect of the stock site: healthy.
        s.current_url = "http://192.168.1.50/multiace";
        assert(multiace_tab_action(s) ==
               MultiAceTabAction::Repaint);
        s.current_url = "http://192.168.1.50/multiace/#/ace";
        assert(multiace_tab_action(s) ==
               MultiAceTabAction::Repaint);
        s.current_url = "http://192.168.1.50/multiace/?x=1";
        assert(multiace_tab_action(s) ==
               MultiAceTabAction::Repaint);
        // View blanked while hidden (rev29 symptom).
        s.current_url = "about:blank";
        assert(multiace_tab_action(s) ==
               MultiAceTabAction::Reload);
        s.current_url = "";
        assert(multiace_tab_action(s) ==
               MultiAceTabAction::Reload);
        s.current_url = "https://example.com/";
        assert(multiace_tab_action(s) ==
               MultiAceTabAction::Reload);
        // Look-alike prefix is not the stock page.
        s.current_url = "http://192.168.1.50/multiaceevil";
        assert(multiace_tab_action(s) ==
               MultiAceTabAction::Reload);
    }
    // Marked dirty / error / process failure / manual reload:
    // automatic reload on activation.
    {
        MultiAceTabState s;
        s.page_loaded = true;
        s.needs_reload = true;
        s.expected_url = "http://100.64.0.2/multiace/";
        s.current_url = s.expected_url;
        assert(multiace_tab_action(s) ==
               MultiAceTabAction::Reload);
        s.needs_reload = false;
        s.load_failed = true;
        assert(multiace_tab_action(s) ==
               MultiAceTabAction::Reload);
        s.load_failed = false;
        s.force_reload = true;
        assert(multiace_tab_action(s) ==
               MultiAceTabAction::Reload);
    }
    // Never loaded: load. Pending load: left alone, watchdog
    // bounds it instead.
    {
        MultiAceTabState s;
        s.expected_url = "http://192.168.1.50/multiace/";
        assert(multiace_tab_action(s) ==
               MultiAceTabAction::Reload);
        s.load_pending = true;
        s.current_url = "about:blank";
        assert(multiace_tab_action(s) ==
               MultiAceTabAction::Keep);
        assert(!multiace_tab_load_timed_out(true, 1000, 1000));
        assert(!multiace_tab_load_timed_out(
            true, 1000, 1000 + kMultiAceTabLoadTimeoutMs - 1));
        assert(multiace_tab_load_timed_out(
            true, 1000, 1000 + kMultiAceTabLoadTimeoutMs));
        assert(!multiace_tab_load_timed_out(false, 1000, 999999));
        assert(!multiace_tab_load_timed_out(true, 0, 999999));
    }
    // Bounded auto-reload while shown; hidden tab never loaded
    // in the background; unreachable printer ends manual.
    assert(multiace_tab_auto_reload_allowed(true, false, true, 0));
    assert(multiace_tab_auto_reload_allowed(
        true, false, true, kMultiAceTabMaxAutoReloads - 1));
    assert(!multiace_tab_auto_reload_allowed(
        true, false, true, kMultiAceTabMaxAutoReloads));
    assert(!multiace_tab_auto_reload_allowed(true, false, false, 0));
    assert(!multiace_tab_auto_reload_allowed(true, true, true, 0));
    assert(!multiace_tab_auto_reload_allowed(false, false, true, 0));

    std::printf("test_multiace_tab: OK\n");
    return 0;
}

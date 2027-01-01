#pragma once
// SnapMultiACE rev37: MultiACE tab auto-recovery, pure logic
// only (no GUI, no network). This is the rev30 web-view
// isolation logic, moved here unchanged when the MakerWorld
// page was removed from the slicer in rev37: the MultiACE tab
// must still recover by itself instead of staying white until
// the slicer is closed and reopened. A healthy loaded page is
// repainted (Show/Layout/Refresh) and kept as is -- its state
// is not thrown away on every tab switch. A page marked
// "to reload" (load error, WebView2 process failure, stuck
// load), a failed or never-loaded page, or a view sitting on
// about:blank / another URL reloads automatically on
// activation. A load already pending is left alone
// (restarting it on every switch would keep it white); the
// watchdog below bounds a stuck pending load instead.

#include <string>

namespace multiace {

inline constexpr long long kMultiAceTabLoadTimeoutMs = 15000;
inline constexpr int kMultiAceTabMaxAutoReloads = 2;

enum class MultiAceTabAction {
    Keep,    // a load is pending: touch nothing
    Repaint, // healthy page: Show/Layout/Refresh only, keep state
    Reload,  // load the stock MultiACE page again, automatically
};

struct MultiAceTabState {
    bool force_reload = false;   // manual Recharger / new address
    bool needs_reload = false;   // marked dirty, deferred reload
    bool page_loaded = false;    // LOADED seen for the stock page
    bool load_pending = false;   // a load is in flight
    bool load_failed = false;    // last load errored / timed out
    std::string expected_url;    // http://<printer>/multiace/
    std::string current_url;     // what the view really shows
};

// The view is really on the stock MultiACE page (its own
// sub-paths / query / fragment allowed, the no-trailing-slash
// redirect allowed), not on about:blank or somewhere else.
inline bool multiace_tab_current_url_healthy(
    const std::string& expected_url, const std::string& current_url)
{
    if (expected_url.empty() || current_url.empty() ||
        current_url == "about:blank")
        return false;
    if (current_url == expected_url ||
        current_url.rfind(expected_url, 0) == 0)
        return true;
    std::string bare = expected_url;
    if (!bare.empty() && bare.back() == '/')
        bare.pop_back();
    if (current_url == bare)
        return true;
    return current_url.size() > bare.size() &&
           current_url.rfind(bare, 0) == 0 &&
           (current_url[bare.size()] == '?' ||
            current_url[bare.size()] == '#');
}

inline MultiAceTabAction multiace_tab_action(
    const MultiAceTabState& state)
{
    if (state.force_reload || state.needs_reload ||
        state.load_failed)
        return MultiAceTabAction::Reload;
    if (state.load_pending)
        return MultiAceTabAction::Keep;
    if (!state.page_loaded ||
        !multiace_tab_current_url_healthy(state.expected_url,
                                          state.current_url))
        return MultiAceTabAction::Reload;
    // Healthy page: repaint only, state kept.
    return MultiAceTabAction::Repaint;
}

// A pending load that produced neither LOADED nor ERROR for
// this long is stuck (white page): mark it failed so the
// bounded auto-reload below, or the next activation, retries.
inline bool multiace_tab_load_timed_out(bool load_pending,
                                        long long started_ms,
                                        long long now_ms)
{
    return load_pending && started_ms > 0 &&
           now_ms - started_ms >= kMultiAceTabLoadTimeoutMs;
}

// Automatic reload while the tab is on screen (error / process
// failure / stuck load): bounded, so an unreachable printer
// ends on a clear message and the manual Recharger button,
// never on an endless reload loop. A hidden tab is never
// loaded in the background: activation reloads it.
inline bool multiace_tab_auto_reload_allowed(bool needs_reload,
                                             bool load_pending,
                                             bool tab_shown,
                                             int auto_reloads)
{
    return needs_reload && !load_pending && tab_shown &&
           auto_reloads < kMultiAceTabMaxAutoReloads;
}

} // namespace multiace

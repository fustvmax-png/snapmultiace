#!/usr/bin/env python3
"""Rev25 (base rev19 publiee, reprise propre) MakerWorld home page: static integration checks.

Home tab keeps its index and the stock Snapmaker Cloud page;
MakerWorld is a plain web view under it (no Snapmaker script
bridge), lazy-loaded, no account forced; a public download is
intercepted and opened through Plater::load_project (rev20 U1
conversion). Nothing here compiles or publishes the slicer.
"""
import pathlib
import sys

ROOT = pathlib.Path(__file__).resolve().parent.parent
patch = (ROOT / "multiace.patch").read_text()
header = (ROOT / "overlay/src/libslic3r/MultiAceMakerWorld.hpp").read_text()
update = (ROOT / "overlay/src/libslic3r/MultiAceUpdate.hpp").read_text()
added = [l[1:] for l in patch.splitlines() if l.startswith("+")]


def check(cond, msg):
    if not cond:
        print("FAIL:", msg)
        sys.exit(1)


# --- Identity / base rev20 kept ---
check("kCurrentRev = 32" in update, "kCurrentRev 32")
check("post_body_set" in patch, "rev20 dryer transport fix kept")
check((ROOT / "overlay/src/libslic3r/MultiAceConvert3mf.hpp").exists(),
      "rev20 converter kept")
check("MultiAceMakerWorld.hpp" in patch, "makerworld header registered")

# --- Home tab: same page slot, cloud page untouched ---
check('m_tabpanel->AddPage(m_home_page, "", "tab_home_active"' in patch,
      "home wrapper in the stock home slot")
check("m_webview = new WebViewPanel(m_home_page)" in patch,
      "stock cloud WebViewPanel kept")
check('"Snapmaker Cloud"' in patch and '"MakerWorld"' in patch,
      "switch bar labels")
# No tab index renumbering: enum untouched by the patch.
for needle in ["tpHome          = 1", "tp3DEditor      = 2",
               "tpMonitor       = 4"]:
    check(needle not in patch, f"tab index moved: {needle}")

# --- Real page, lazy, plain view (no script bridge) ---
check("makerworld_home_url" in patch, "real makerworld.com home")
check("m_makerworld_loaded" in patch, "lazy load once")
check("m_makerworld_view = wxWebView::New()" in patch,
      "plain web view for external page")
for line in added:
    if "m_makerworld_view = new PrinterWebView" in line:
        check(False, "MakerWorld must not use PrinterWebView bridge")
check("Reload()" in patch and "begin_back()" in patch
      and "begin_forward()" in patch,
      "back/forward/reload navigation")

# --- Navigation decisions + interception ---
for needle in ["makerworld_navigation", "InterceptDownload",
               "OpenExternal", "UpgradeHttps", "wxEVT_WEBVIEW_NAVIGATING",
               "wxEVT_WEBVIEW_NEWWINDOW"]:
    check(needle in patch, f"navigation handling missing {needle}")

# --- Public download: no cookies/account headers, TLS, bounded ---
for needle in ["suppress_extra_headers(true)", "ssl_verify(true)",
               "kMakerWorldMaxBytes", "makerworld_classify_download",
               "makerworld_unique_filename", ".part"]:
    check(needle in patch, f"download guard missing {needle}")
check("suppress_extra_headers" in patch and "ssl_verify" in patch,
      "Http options present")

# --- Opened through rev20 conversion path ---
check("load_project(from_path(target))" in patch,
      "3MF opened via load_project (rev20 conversion)")
check("can_load_project()" in patch, "current project protected")

# --- No account forced, clear errors, no unofficial API ---
check("aucun compte forcé" in patch.lower()
      or "Aucun compte n'est forcé" in header, "no forced account wording")
for forbidden in ["api.bambulab.com", "makerworld.com/api/v1/design",
                  "Authorization", "Bearer "]:
    check(forbidden not in header, f"unofficial API/credential: {forbidden}")
check("LoginRequired" in header, "login wall classified")
check("glisse le .3mf" in header, "manual fallback in message")


# --- Rev22: A400M blocked on a static message in rev21 ---
# Profile endpoint asked by the page itself (its session, cookies
# never read by us), signed file navigation intercepted after it.
for needle in ["makerworld_is_profile_endpoint", "RunScript",
               "makerworld_is_page_fetch_error",
               "m_makerworld_awaiting_file",
               "makerworld_parse_profile_answer"]:
    check(needle in patch, f"rev22 profile fetch missing {needle}")
# Rev26: the fetch script itself lives in the pure header.
check("credentials:'include'" in header
      and "snapmultiace_dl_error" in header
      and "kMakerWorldStallSeconds = 45" in header,
      "rev22 profile fetch missing credentials/sentinel")
for forbidden in ['header("Cookie"', "GetCookies", "document.cookie"]:
    check(forbidden not in patch, f"cookie handling forbidden: {forbidden}")
# Visible progress, cancel button, stall watchdog, long total
# timeout only while bytes keep arriving.
for needle in ["on_progress", "makerworld_progress(",
               "Annuler le téléchargement",
               "multiace_makerworld_cancel",
               "makerworld_download_timeout",
               "kMakerWorldTotalTimeoutSeconds",
               "m_makerworld_generation"]:
    check(needle in patch, f"rev22 progress/cancel missing {needle}")
check(".timeout_max(300)" not in patch.split("multiace_makerworld_download")[1].split("multiace_tab_activated")[0],
      "rev21 silent 300s timeout gone")
# Opened project is shown in Prepare, not left behind MakerWorld.
dl = patch.split("multiace_makerworld_download(const std::string& url)")[1]
check("load_project(from_path(target))" in dl
      and "select_tab(MainFrame::tp3DEditor)" in dl,
      "converted project shown in Prepare")
# Early too-large abort + cancelled/stalled/blocked messages.
for needle in ["BlockedBySite", "Cancelled", "Stalled"]:
    check(needle in header, f"rev22 download kind missing {needle}")
for needle in ["Cancelled", "Stalled"]:
    check(needle in patch, f"rev22 GUI kind missing {needle}")

# --- Rev23: Retour / Avancer / Recharger / Accueil, SPA history ---
# Buttons kept as members, enabled state from the pure core,
# native history first, our SPA history as fallback, light poll
# while shown (pushState fires no navigation event).
for needle in ["m_makerworld_back_button", "m_makerworld_forward_button",
               "m_makerworld_reload_button", "m_makerworld_home_button",
               "multiace_makerworld_refresh_nav",
               "multiace_makerworld_go_back",
               "multiace_makerworld_go_forward",
               "multiace_makerworld_reload",
               "multiace_makerworld_go_home",
               "makerworld_nav_buttons", "MakerWorldHistory",
               "m_makerworld_history.observe",
               "wxEVT_WEBVIEW_NAVIGATED", "wxEVT_WEBVIEW_LOADED",
               "wxEVT_WEBVIEW_TITLE_CHANGED",
               "nav_timer->Start(500)",
               "GetCurrentURL"]:
    check(needle in patch, f"rev23 navigation missing {needle}")
for needle in ["MakerWorldHistory", "makerworld_nav_buttons",
               "makerworld_is_home_url", "back_target",
               "forward_target"]:
    check(needle in header, f"rev23 pure core missing {needle}")
# Old always-enabled handlers and the loaded-flag home hack are gone.
check("m_makerworld_loaded = false;\n+                multiace_show_home_page(true)" not in patch,
      "rev22 home hack gone")
check("back_button->Disable()" not in patch
      and "forward_button->Disable()" not in patch,
      "rev27: buttons never start greyed out")
# Poll is local only: no network call in the refresh function.
refresh = patch.split("multiace_makerworld_refresh_nav()")[1].split(
    "multiace_makerworld_go_back()")[0]
for forbidden in ["LoadURL", "Http", "RunScript"]:
    check(forbidden not in refresh, f"refresh must stay local: {forbidden}")

# --- Rev26: page-fetch audit, timeouts, navigation fallback ---
for needle in ["makerworld_page_fetch_script",
               "makerworld_page_fetch_fallback",
               "makerworld_page_fetch_message",
               "multiace_makerworld_fallback_navigation",
               "m_makerworld_profile_url",
               "m_makerworld_fallback_tried",
               "m_makerworld_fallback_navigating",
               "kMakerWorldPageWatchdogSeconds",
               "makerworld_download_timeout",
               "NoAnswer",
               "timeout-navigation",
               "réponse attendue sous 20 s"]:
    check(needle in patch, f"rev26 makerworld missing {needle}")
for needle in ["makerworld_page_fetch_script",
               "AbortController",
               "makerworld_js_string_escape",
               "kMakerWorldPageFetchTimeoutSeconds = 20",
               "kMakerWorldFirstByteTimeoutSeconds = 20"]:
    check(needle in header, f"rev26 pure core missing {needle}")
# Old inline script + silent 45s page watchdog are gone.
check("std::string escaped" not in patch, "rev22 inline escaping gone")
check('"pas de réponse du site"' not in patch,
      "rev22 vague watchdog detail gone")
for forbidden in ['header("Cookie"', "GetCookies", "document.cookie"]:
    check(forbidden not in patch, f"cookie handling forbidden: {forbidden}")

# --- Rev27: buttons really functional, authoritative history ---
# Native GoBack/GoForward gone (blank/login/query-variant
# landings desynced the SPA history); explicit LoadURL to the
# stack target, index moved at click, pending-load protection,
# always-active buttons with a status message on every click,
# id-bound poll timer running once MakerWorld was opened.
for needle in ["begin_back()", "begin_forward()", "begin_home(",
               "begin_reload(", "observe_loaded",
               "cancel_pending()", "makerworld_nav_message",
               "MakerWorldNavAction::NoBack",
               "MakerWorldNavAction::NoForward",
               "m_makerworld_nav_status",
               "refresh_nav(true)",
               "nav_timer->GetId()",
               "m_makerworld_loaded)"]:
    check(needle in patch, f"rev27 navigation missing {needle}")
# Rev30 note: m_makerworld_page->IsShownOnScreen is back for
# process-failure recovery only (reload now vs on next
# opening), never to gate the SPA poll (rev27 rule kept: the
# poll still runs once MakerWorld was opened, shown or not).
for forbidden in ["->GoBack()", "->GoForward()", "CanGoBack()",
                  "CanGoForward()"]:
    check(forbidden not in patch,
          f"rev27 native-history path back: {forbidden}")
for needle in ["begin_back", "begin_forward", "begin_home",
               "begin_reload", "observe_loaded", "cancel_pending",
               "makerworld_nav_message", "MakerWorldNavAction"]:
    check(needle in header, f"rev27 pure core missing {needle}")
# Handlers observe the shown URL before deciding, and every
# handler writes the status line (no silent click).
for fn in ["multiace_makerworld_go_back()",
           "multiace_makerworld_go_forward()",
           "multiace_makerworld_go_home()",
           "multiace_makerworld_reload()"]:
    body = patch.split("void MainFrame::" + fn)[1].split(
        "\n+void MainFrame::")[0]
    check("multiace_makerworld_refresh_nav()" in body,
          f"rev27 handler observes first: {fn}")
    check("makerworld_nav_message" in body,
          f"rev27 handler status message: {fn}")
# Download rev26 kept: nav disabled at once when the page
# fetch starts, progress/cancel/watchdog untouched above.
check("m_makerworld_awaiting_file = true;\n+        "
      "multiace_makerworld_refresh_nav();" in patch,
      "rev27 nav disabled immediately during page fetch")

# --- Rev28: visible progress bar, % + Mo, conversion, Prepare ---
# Real wxGauge full width above the status label, shown from the
# click (Preparing pulse) through Downloading (%/Mo) and
# Converting (full bar, painted before the synchronous load),
# hidden on done/cancel/error; Cancel only while cancellable.
for needle in ["wxGauge", "m_makerworld_progress",
               "m_makerworld_progress_indeterminate",
               "multiace_makerworld_set_progress",
               "MakerWorldProgressPhase::Preparing",
               "MakerWorldProgressPhase::Downloading",
               "MakerWorldProgressPhase::Converting",
               "makerworld_progress_percent",
               "->Pulse()", "wxGA_HORIZONTAL | wxGA_SMOOTH",
               "conversion pour la U1 et ouverture sur le",
               "sur le plateau"]:
    check(needle in patch, f"rev28 progress missing {needle}")
for needle in ["MakerWorldProgressPhase", "makerworld_progress(",
               "makerworld_progress_percent", "cancellable",
               "indeterminate"]:
    check(needle in header, f"rev28 pure core missing {needle}")
# Bar is not hidden before save/conversion anymore: the old
# unconditional set_downloading(false) at completion is gone,
# conversion state is set before load_project, and Prepare is
# selected after it with the bar then hidden.
dl28 = patch.split("multiace_makerworld_download(const std::string& url)")[1]
check(dl28.index("MakerWorldProgressPhase::Converting")
      < dl28.index("load_project(from_path(target))")
      < dl28.index("select_tab(MainFrame::tp3DEditor)"),
      "rev28 order: converting -> load -> Prepare")
check("frame->m_makerworld_page->Update()" in dl28,
      "rev28 bar painted before blocking conversion")
check(dl28.count("set_downloading(false)") >= 5,
      "rev28 bar hidden on every end path")

# --- Rev29: native WebView2 download (other track) ---
# A download button can hand the file to the browser as blob /
# Content-Disposition with no navigation event: native
# DownloadStarting handler, model decision in pure core,
# WebView2 downloads to our folder, progress + cancel +
# converted opening; JSON-landed fallback follows its URL.
for needle in ["add_DownloadStarting",
               "ICoreWebView2DownloadStartingEventHandler",
               "add_BytesReceivedChanged", "add_StateChanged",
               "put_ResultFilePath", "put_Handled",
               "multiace_makerworld_install_native_download",
               "multiace_makerworld_native_finished",
               "makerworld_native_download",
               "makerworld_page_json_redirect_script",
               "MakerWorld native download"]:
    check(needle in patch, f"rev29 native download missing {needle}")
for needle in ["makerworld_native_download",
               "MakerWorldNativeDownload",
               "makerworld_page_json_redirect_script",
               "makerworld.com.cn"]:
    check(needle in header, f"rev29 pure core missing {needle}")
# Native finish: converting bar before load, Prepare after.
nat = patch.split("multiace_makerworld_native_finished(bool ok)")[1]
check(nat.index("MakerWorldProgressPhase::Converting")
      < nat.index("load_project(from_path(target))")
      < nat.index("select_tab(MainFrame::tp3DEditor)"),
      "rev29 native order: converting -> load -> Prepare")
# --- Rev30: web-view isolation, MultiACE tab auto-recovery ---
# Real rev29 report: MakerWorld download click -> MultiACE tab
# white until slicer restart. Root chain: tab remembered only
# its URL and activation returned at once when it matched; a
# load error kept the cached URL; native progress repainted
# unthrottled. Now: own load state per tab, deferred dirty
# mark at download end, automatic bounded reload, ProcessFailed
# recovery per view, sender checks, progress throttle.
for needle in ["multiace_tab_action", "MultiAceTabState",
               "m_multiace_needs_reload", "m_multiace_page_loaded",
               "m_multiace_load_pending", "m_multiace_load_failed",
               "multiace_mark_needs_reload",
               "multiace_install_recovery_handlers",
               "add_ProcessFailed",
               "ICoreWebView2ProcessFailedEventHandler",
               "m_multiace_health_timer", "health_timer->Start(1000)",
               "multiace_tab_load_timed_out",
               "multiace_tab_auto_reload_allowed",
               "makerworld_progress_should_show",
               "m_makerworld_needs_reload",
               "rechargé automatiquement",
               "another web view ignored"]:
    check(needle in patch, f"rev30 isolation missing {needle}")
for needle in ["multiace_tab_action", "MultiAceTabAction",
               "multiace_tab_current_url_healthy",
               "multiace_tab_load_timed_out",
               "multiace_tab_auto_reload_allowed",
               "makerworld_progress_should_show",
               "kMultiAceTabMaxAutoReloads",
               "kMakerWorldProgressMinIntervalMs"]:
    check(needle in header, f"rev30 pure core missing {needle}")
# The rev29 early return that kept the white page is gone.
check("already showing the stock page, keep its state" not in patch,
      "rev29 cached-URL early return gone")
# Isolation: MakerWorld download code never touches the
# MultiACE view/status directly; the only bridge is the
# deferred mark. Extract the download functions region.
dl30 = patch.split("void MainFrame::multiace_makerworld_set_downloading")[1]
# Up to the recovery helpers (the MultiACE tab's own
# ProcessFailed handler legitimately writes its own status).
dl30 = dl30.split("// Rev30: find the real wxWebView")[0]
# set_downloading itself is the bridge (mark only).
bridge = dl30.split("void MainFrame::multiace_makerworld_set_progress")[0]
check("multiace_mark_needs_reload" in bridge,
      "rev30 deferred mark at download end")
for forbidden in ["m_multiace_view->load_url",
                  "m_multiace_view->Show",
                  "m_multiace_status"]:
    check(forbidden not in dl30,
          f"rev30 download code touches MultiACE tab: {forbidden}")
# DownloadStarting sender is checked against the MakerWorld
# view's own backend before any state is touched.
nat30 = patch.split("add_DownloadStarting")[1]
check(nat30.index("GetNativeBackend") < nat30.index("get_DownloadOperation"),
      "rev30 sender check before download handling")
# MultiACE activation: decision first, reload only on Reload,
# repaint/keep otherwise; download flag passed, never written.
act30 = patch.split("void MainFrame::multiace_tab_activated")[1]
act30 = act30.split("\n+// SoftFever")[0]
check("multiace_tab_action(state)" in act30
      and "MultiAceTabAction::Reload" in act30
      and "state.makerworld_downloading = m_makerworld_downloading"
      in act30,
      "rev30 activation decision")
check("m_makerworld_downloading =" not in act30,
      "rev30 activation never writes download state")
# Bounded auto-reload: health timer increments the counter,
# manual Recharger resets it, LOADED resets it.
check("++m_multiace_auto_reloads" in patch
      and "m_multiace_auto_reloads = 0" in patch,
      "rev30 bounded auto-reload counter")
# --- Rev31: browser route + Downloads watcher + site health ---
for needle in ["Ouvrir dans mon navigateur",
               "Ouvrir le dernier téléchargé",
               "multiace_makerworld_open_external",
               "multiace_makerworld_import_latest",
               "multiace_makerworld_watch_poll",
               "multiace_makerworld_watch_arm",
               "multiace_makerworld_scan_downloads",
               "multiace_makerworld_open_folder_file",
               "multiace_makerworld_health_report",
               "makerworld_pick_new_download",
               "makerworld_pick_latest_download",
               "makerworld_download_stable",
               "makerworld_page_health_script",
               "makerworld_is_health_report",
               "makerworld_site_unreachable_message",
               "makerworld_browser_route_hint",
               "m_makerworld_handled_keys",
               "Dir_Downloads"]:
    check(needle in patch, f"rev31 route missing {needle}")
for needle in ["MakerWorldFolderFile",
               "makerworld_is_model_filename",
               "makerworld_folder_file_key",
               "kMakerWorldStablePolls",
               "MakerWorldSiteHealth",
               "makerworld_site_health",
               "makerworld_site_health_message",
               "hors service",
               "pas SnapMultiACE"]:
    check(needle in header, f"rev31 pure core missing {needle}")
# Watcher never deletes a file it did not create: the folder
# open path contains no remove() at all.
folder31 = patch.split(
    "void MainFrame::multiace_makerworld_open_folder_file")[1]
folder31 = folder31.split(
    "void MainFrame::multiace_makerworld_health_report")[0]
check("boost::filesystem::remove" not in folder31,
      "rev31 watcher must never delete the user's file")
check("load_project" in folder31 and "tp3DEditor" in folder31,
      "rev31 folder file opened converted in Prepare")
# Baseline is armed before the browser is launched, so a fast
# download is still seen as new.
ext31 = patch.split(
    "void MainFrame::multiace_makerworld_open_external")[1]
ext31 = ext31.split(
    "void MainFrame::multiace_makerworld_import_latest")[0]
check(ext31.index("multiace_makerworld_watch_arm()")
      < ext31.index("wxLaunchDefaultBrowser"),
      "rev31 baseline armed before browser launch")
# Health sentinel is vetoed in the navigate handler, before
# the rev22 refusal handling.
check(patch.index("makerworld_is_health_report")
      < patch.index("makerworld_is_page_fetch_error(\n"),
      "rev31 health sentinel handled first")
# Rev21-rev30 layers kept: native handler, page fetch,
# navigation interception, isolation.
for needle in ["add_DownloadStarting",
               "makerworld_page_fetch_script",
               "InterceptDownload",
               "multiace_tab_action"]:
    check(needle in patch, f"rev31 kept layer missing {needle}")
print("makerworld home rev31 static checks OK")

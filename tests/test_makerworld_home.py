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
check("kCurrentRev = 39" in update, "kCurrentRev 39")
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
check("begin_home(" in patch and "observe_loaded" in patch,
      "SPA history kept for recovery/retrieve URL")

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

# --- Rev33: top buttons removed, SPA history kept ---
# Retour / Avancer / Recharger / Accueil MakerWorld are gone
# (useless, navigation is the site's own); the history core
# and the light poll stay for recovery + the retrieve URL.
for gone in ["m_makerworld_back_button",
             "m_makerworld_forward_button",
             "m_makerworld_reload_button",
             "m_makerworld_home_button",
             "multiace_makerworld_go_back",
             "multiace_makerworld_go_forward",
             "multiace_makerworld_go_home",
             "multiace_makerworld_reload",
             '"Accueil MakerWorld"', '"Avancer"']:
    check(gone not in patch, f"rev33 top button back: {gone}")
for needle in ["multiace_makerworld_refresh_nav",
               "MakerWorldHistory",
               "m_makerworld_history.observe",
               "wxEVT_WEBVIEW_NAVIGATED", "wxEVT_WEBVIEW_LOADED",
               "wxEVT_WEBVIEW_TITLE_CHANGED",
               "nav_timer->Start(500)",
               "GetCurrentURL"]:
    check(needle in patch, f"rev33 history missing {needle}")
for needle in ["MakerWorldHistory", "makerworld_is_home_url"]:
    check(needle in header, f"rev33 pure core missing {needle}")
# Poll is local only: no network call in the refresh function.
refresh = patch.split("multiace_makerworld_refresh_nav()")[1].split(
    "multiace_makerworld_retrieve()")[0]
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

# --- Rev33: one native retrieve button ---
# "Récupérer ce modèle sur le plateau" asks the model page
# itself to start its own download (pure-core script clicks
# the site's download control, no cookie, no unofficial API);
# the rev29 native handler then retrieves the file and opens
# it converted, creator settings kept. Model page only, a
# watchdog says plainly when nothing starts.
for needle in ["Récupérer ce modèle sur le plateau",
               "m_makerworld_retrieve_button",
               "multiace_makerworld_retrieve",
               "makerworld_is_model_page",
               "makerworld_native_retrieve_script",
               "makerworld_retrieve_not_model_message",
               "makerworld_retrieve_no_start_message",
               "makerworld_retrieve_hint"]:
    check(needle in patch, f"rev33 retrieve missing {needle}")
for needle in ["makerworld_is_model_page",
               "makerworld_native_retrieve_script",
               "makerworld_retrieve_not_model_message",
               "makerworld_retrieve_no_start_message",
               "makerworld_retrieve_hint",
               "native-not-found",
               "réglages du créateur gardés"]:
    check(needle in header, f"rev33 pure core missing {needle}")
# Retrieve observes the shown URL first, refuses non-model
# pages, runs the script, and arms the no-start watchdog.
ret = patch.split("void MainFrame::multiace_makerworld_retrieve(")[1]
ret = ret.split("\n+// SnapMultiACE rev22")[0]
for needle in ["multiace_makerworld_refresh_nav()",
               "makerworld_is_model_page(current)",
               "makerworld_native_retrieve_script()",
               "kMakerWorldRetrieveWatchdogSeconds",
               "makerworld_retrieve_no_start_message"]:
    check(needle in ret, f"rev33 retrieve body missing {needle}")
check("m_makerworld_downloading = true" not in ret,
      "rev33 retrieve must not fake a download state")
# No native-history navigation path anywhere.
for forbidden in ["->GoBack()", "->GoForward()", "CanGoBack()",
                  "CanGoForward()"]:
    check(forbidden not in patch,
          f"native-history path back: {forbidden}")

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
# --- Rev33: browser route removed, site health kept ---
for gone in ["Ouvrir dans mon navigateur",
             "Ouvrir le dernier téléchargé",
             "multiace_makerworld_open_external",
             "multiace_makerworld_import_latest",
             "multiace_makerworld_watch_poll",
             "multiace_makerworld_watch_arm",
             "multiace_makerworld_scan_downloads",
             "multiace_makerworld_open_folder_file",
             "m_makerworld_browser_button",
             "m_makerworld_latest_button",
             "m_makerworld_handled_keys",
             "makerworld_browser_route_hint"]:
    check(gone not in patch, f"rev33 browser route back: {gone}")
    check(gone not in header, f"rev33 browser route in header: {gone}")
for gone in ["MakerWorldFolderFile",
             "makerworld_pick_new_download",
             "makerworld_pick_latest_download",
             "makerworld_download_stable"]:
    check(gone not in header, f"rev33 watcher core back: {gone}")
# Site health still said plainly, without the browser route.
for needle in ["multiace_makerworld_health_report",
               "makerworld_page_health_script",
               "makerworld_is_health_report",
               "makerworld_site_unreachable_message"]:
    check(needle in patch, f"rev33 health missing {needle}")
for needle in ["MakerWorldSiteHealth",
               "makerworld_site_health",
               "makerworld_site_health_message",
               "hors service",
               "pas SnapMultiACE"]:
    check(needle in header, f"rev33 health core missing {needle}")
check("Ouvrir dans mon navigateur" not in header,
      "rev33 health messages must not offer the browser route")
# Health sentinel is vetoed in the navigate handler, before
# the rev22 refusal handling.
check(patch.index("makerworld_is_health_report")
      < patch.index("makerworld_is_page_fetch_error(\n"),
      "health sentinel handled first")
# Rev21-rev32 layers kept: native handler, page fetch,
# navigation interception, isolation, converter settings.
for needle in ["add_DownloadStarting",
               "makerworld_page_fetch_script",
               "InterceptDownload",
               "multiace_tab_action",
               "load_project(from_path(target))"]:
    check(needle in patch, f"rev33 kept layer missing {needle}")
# --- Rev34: arrow menu of "Ouvrir dans Bambu Studio" ---
# The retrieve script opens the small arrow menu beside the
# green Bambu Studio button and clicks "Telecharger en 3MF"
# itself; the button itself and the STL item are never
# clicked; converter / Prepare path unchanged (rev32/rev33).
for needle in ["findBambu", "findToggle", "find3mf",
               "aria-haspopup", "elementFromPoint",
               "waitMenu(60", "bambu studio", "3mf",
               "Télécharger en 3MF"]:
    check(needle in header, f"rev34 menu click missing {needle}")
check("main.click" not in header,
      "rev34 must never click the Bambu Studio button itself")
check(header.index("var direct=find3mf()")
      < header.index("var main=findBambu()")
      < header.index("press(toggle);waitMenu(60,toggle)"),
      "rev34 order: direct 3MF, then menu, then fallback")
# --- Rev35: green button recovered, rescue touch kept ---
# The in-page guard diverts the click on "Ouvrir dans Bambu
# Studio" (sentinel vetoed, GUI runs the rev34 retrieve
# path -> converted on Prepare); the native button above
# the page stays as the rescue touch, same label/path.
for needle in ["makerworld_green_button_guard_script",
               "makerworld_is_green_button_report",
               "multiace_makerworld_install_green_guard",
               "m_makerworld_green_guard_url",
               "snapmultiace_green=1",
               "__snapmultiaceGreenGuard",
               "Touche secours",
               "bouton vert"]:
    check(needle in patch or needle in header,
          f"rev35 green button missing {needle}")
for needle in ["makerworld_green_button_guard_script",
               "makerworld_is_green_button_report",
               "snapmultiace_green=1",
               "stopImmediatePropagation"]:
    check(needle in header, f"rev35 pure core missing {needle}")
# Sentinel handled first, before health/error, and it runs
# the exact rescue/retrieve path (no second download path).
check(patch.index("makerworld_is_green_button_report")
      < patch.index("makerworld_is_health_report"),
      "rev35 green sentinel handled first")
green = patch.split("makerworld_is_green_button_report")[1]
green = green.split("makerworld_is_health_report")[0]
check("evt.Veto()" in green
      and "multiace_makerworld_retrieve()" in green,
      "rev35 green click vetoed into retrieve path")
# Guard installed on full load (forced) and by the SPA poll
# (new model URL only); refresh_nav itself stays local.
check("multiace_makerworld_install_green_guard(\n+                            true)" in patch
      or "install_green_guard(" in patch,
      "rev35 guard installed on load")
check(patch.count("multiace_makerworld_install_green_guard()") >= 1,
      "rev35 guard installed by SPA poll")
inst = patch.split(
    "void MainFrame::multiace_makerworld_install_green_guard")[1]
inst = inst.split("multiace_makerworld_refresh_nav")[0]
for needle in ["makerworld_is_model_page(current)",
               "m_makerworld_green_guard_url",
               "makerworld_green_button_guard_script()",
               "m_makerworld_downloading"]:
    check(needle in inst, f"rev35 install body missing {needle}")
# Rescue touch: same label, same retrieve body, tooltip
# says secours; converter/Prepare layers unchanged.
check("Récupérer ce modèle sur le plateau" in patch,
      "rev35 rescue touch label kept")
check("load_project(from_path(target))" in patch
      and "select_tab(MainFrame::tp3DEditor)" in patch,
      "rev35 converted on Prepare path kept")
# --- Rev36: sign-in popup, never a blank model page ---
# Rev35 loaded the popup address into the model page; a
# login window.open() starts on about:blank, so the page
# turned blank and no login form ever appeared. Now a
# trusted popup gets a real separate window (native
# WebView2 NewWindowRequested + put_NewWindow with
# deferral, same session/opener; plain dialog fallback),
# the model page is never navigated by a popup, and
# closing a login popup reloads it signed in. Green
# button -> converted on Prepare unchanged (rev35).
for needle in ["makerworld_new_window",
               "MakerWorldNewWindow::Popup",
               "multiace_makerworld_create_popup",
               "multiace_makerworld_open_popup_fallback",
               "multiace_makerworld_install_popup_handler",
               "multiace_makerworld_popup_poll",
               "add_NewWindowRequested",
               "ICoreWebView2NewWindowRequestedEventHandler",
               "put_NewWindow", "GetDeferral",
               "add_WindowCloseRequested",
               "Connexion MakerWorld",
               "ne voit pas ton mot de passe",
               "m_makerworld_popup_login_seen",
               "makerworld_popup_closed_message",
               "makerworld_popup_blank_message"]:
    check(needle in patch or needle in header,
          f"rev36 popup missing {needle}")
for needle in ["makerworld_new_window",
               "makerworld_is_login_url",
               "makerworld_popup_fallback_url",
               "makerworld_popup_message",
               "page blanche"]:
    check(needle in header, f"rev36 pure core missing {needle}")
# The rev35 blanking load is gone for good: a new-window
# request never LoadURLs the main MakerWorld view.
check("m_makerworld_view->LoadURL(evt.GetURL())" not in patch,
      "rev35 popup-into-main-view load back")
check("if (new_window && m_makerworld_view)" not in patch,
      "rev35 new-window main-view load back")
# New-window branch vetoes first, decides in pure core,
# native handler owns the popup when installed, fallback
# dialog otherwise; downloads/external keep decisions.
nw = patch.split("if (new_window) {")[1]
nw = nw.split("switch (multiace::makerworld_navigation(url))")[0]
for needle in ["evt.Veto()", "makerworld_new_window",
               "m_makerworld_popup_handler",
               "multiace_makerworld_open_popup_fallback",
               "InterceptDownload", "OpenExternal", "Refuse"]:
    check(needle in nw, f"rev36 new-window branch missing {needle}")
check("LoadURL" not in nw,
      "rev36 new-window branch must not load the main view")
# Native handler: sender checked, only Popup handled
# here, deferral held and completed in the poll, bounded
# wait, fallback load in the same popup dialog.
nat36 = patch.split(
    "void MainFrame::multiace_makerworld_install_popup_handler")[1]
nat36 = nat36.split(
    "void MainFrame::multiace_makerworld_popup_poll")[0]
for needle in ["GetNativeBackend", "makerworld_new_window(uri)",
               "MakerWorldNewWindow::Popup", "GetDeferral",
               "m_makerworld_popup_args",
               "multiace_makerworld_popup_poll()"]:
    check(needle in nat36, f"rev36 native popup missing {needle}")
poll36 = patch.split(
    "void MainFrame::multiace_makerworld_popup_poll")[1]
poll36 = poll36.split(
    "void MainFrame::multiace_makerworld_health_report")[0]
for needle in ["put_NewWindow(backend)", "put_Handled(TRUE)",
               "add_WindowCloseRequested", "10000",
               "makerworld_popup_fallback_url",
               "deferral->Complete()"]:
    check(needle in poll36, f"rev36 popup poll missing {needle}")
# Popup dialog: own plain view, login seen tracked,
# close reloads the model page (green guard reinstalled
# on load), main page never navigated from the popup.
pop36 = patch.split(
    "wxWebView* MainFrame::multiace_makerworld_create_popup")[1]
pop36 = pop36.split(
    "void MainFrame::multiace_makerworld_open_popup_fallback")[0]
for needle in ["wxDialog", "wxWebView::New()",
               "m_makerworld_popup_login_seen = true",
               "wxEVT_CLOSE_WINDOW",
               "m_makerworld_view->Reload()",
               "m_makerworld_green_guard_url.clear()",
               "makerworld_popup_closed_message"]:
    check(needle in pop36, f"rev36 popup dialog missing {needle}")
# Rev39: the only main-view load from the popup close is
# the remembered model page itself, never the popup/login
# address (rev36 blanking stays gone).
check(pop36.count("m_makerworld_view->LoadURL") == 1
      and "m_makerworld_pending_url" in pop36,
      "rev39 popup close loads only the remembered model")
# Poll timer installs the popup handler beside the
# native download handler; green button + converter +
# Prepare path unchanged.
check("multiace_makerworld_install_popup_handler();" in patch,
      "rev36 popup handler installed on poll")
check("makerworld_green_button_guard_script" in header
      and "multiace_makerworld_retrieve()" in patch
      and "load_project(from_path(target))" in patch
      and "select_tab(MainFrame::tp3DEditor)" in patch,
      "rev36 green button converted on Prepare kept")
for forbidden in ['header("Cookie"', "GetCookies",
                  "document.cookie"]:
    check(forbidden not in patch,
          f"rev36 cookie handling forbidden: {forbidden}")
# --- Rev36 fluid link: login -> green button by itself ---
# A green-button / rescue request answered by the sign-in
# window is remembered; closing that window reloads the
# model page signed in and the request relaunches alone,
# once, same model only, fresh only (pure-core decision).
# Plain browsing sign-in grabs nothing; a download that
# starts consumes the memory; the no-start watchdog stays
# silent while the login window is open.
for needle in ["makerworld_model_key",
               "makerworld_pending_retrieve_resume",
               "kMakerWorldPendingRetrieveSeconds",
               "makerworld_popup_pending_message",
               "makerworld_popup_closed_pending_message",
               "makerworld_resume_after_login_message",
               "repartira toute seule",
               "sans retoucher le bouton"]:
    check(needle in header,
          f"rev36 fluid pure core missing {needle}")
for needle in ["m_makerworld_pending_url",
               "m_makerworld_pending_at_ms",
               "m_makerworld_pending_resumed",
               "m_makerworld_resume_after_reload",
               "makerworld_resume_decision",
               "multiace_makerworld_retrieve(\n+                                                true)",
               "makerworld_popup_closed_pending_message",
               "resumed_after_login"]:
    check(needle in patch,
          f"rev36 fluid GUI missing {needle}")
# Retrieve remembers only a user request; the relaunched
# call never re-arms it (no sign-in loop).
ret36 = patch.split(
    "void MainFrame::multiace_makerworld_retrieve(")[1]
ret36 = ret36.split(
    "void MainFrame::multiace_makerworld_set_downloading")[0]
for needle in ["if (!resumed_after_login)",
               "m_makerworld_pending_url = current",
               "m_makerworld_pending_resumed = false",
               "m_makerworld_popup_dialog != nullptr"]:
    check(needle in ret36,
          f"rev36 fluid retrieve missing {needle}")
# Download start consumes the memory (no second grab).
dl36 = patch.split(
    "void MainFrame::multiace_makerworld_set_downloading")[1]
dl36 = dl36.split(
    "void MainFrame::multiace_makerworld_set_progress")[0]
check("m_makerworld_pending_url.clear()" in dl36,
      "rev36 fluid download start must clear pending")
# Popup close arms the one-shot resume; LOADED decides in
# pure core and relaunches through the same retrieve path
# (green menu -> 3MF -> converter -> Prepare unchanged).
check("m_makerworld_resume_after_reload =\n+                            pending" in patch
      or "m_makerworld_resume_after_reload" in pop36,
      "rev36 fluid popup close must arm resume")
check(patch.index("m_makerworld_resume_after_reload) {")
      < patch.index("makerworld_page_health_script"),
      "rev36 fluid resume decided on signed-in load")
check("load_project(from_path(target))" in patch
      and "select_tab(MainFrame::tp3DEditor)" in patch,
      "rev36 fluid converted on Prepare kept")
# --- Rev38: "Open in Bambu Studio" slicer links ---
# bambustudio://open?file=<https file> is unwrapped before
# every navigation decision (main page, new window, login
# popup navigation and nested popup), so it lands in the
# normal download path; a refused link names scheme+host
# only in the status line, never path or token.
for needle in ["makerworld_unwrap_slicer_link",
               "makerworld_refused_label", "bambustudio://open",
               "bambustudioopen://"]:
    check(needle in header, f"rev38 pure core missing {needle}")
check(patch.count("makerworld_unwrap_slicer_link(") == 3,
      "rev38 unwrap must cover main + popup handlers")
check(patch.count("makerworld_refused_label(url)") == 2,
      "rev38 refused label in both status messages")
check("Lien refusé (" in patch
      and "rien n'a été ouvert" in patch,
      "rev38 refused wording")
check("wxLaunchDefaultBrowser(evt.GetURL()" in patch,
      "rev38 external sites still go to the default browser")
# --- Rev39: sign-in / download, site does not answer ---
# Blank login popup recovered in its own window, resume not
# consumed by an intermediate load, exact model page loaded
# after sign-in, retrieve script waits + real press, native
# download handler also on the login popup, refused popup
# links said. Green button -> converted -> Prepare kept.
for needle in ["makerworld_popup_watch",
               "kMakerWorldPopupBlankSeconds",
               "makerworld_popup_stuck_message",
               "makerworld_popup_giveup_message",
               "makerworld_resume_decision",
               "MakerWorldResume::Wait",
               "makerworld_resume_wait_message",
               "kMakerWorldRetrieveWatchdogSeconds",
               "pointerdown", "waitControls(60)",
               "press(toggle)", "waitMenu(60"]:
    check(needle in header, f"rev39 pure core missing {needle}")
check("press(main" not in header and "main.click" not in header,
      "rev39 Bambu Studio button itself never pressed")
for needle in ["multiace_makerworld_popup_watchdog",
               "m_makerworld_popup_opened_ms",
               "m_makerworld_popup_fallback_tried",
               "m_makerworld_popup_native_handler",
               "makerworld_popup_watch",
               "makerworld_popup_stuck_message",
               "makerworld_popup_giveup_message",
               "makerworld_resume_decision",
               "makerworld_resume_wait_message",
               "kMakerWorldRetrieveWatchdogSeconds",
               "m_makerworld_popup_view);",
               "m_makerworld_pending_url));"]:
    check(needle in patch, f"rev39 GUI missing {needle}")
# Wait keeps the resume armed: the Wait branch must not
# clear the pending request or disarm the resume.
wait39 = patch.split("MakerWorldResume::Wait")[1].split(
    "makerworld_page_health_script")[0]
check("m_makerworld_pending_url.clear()" not in
      wait39.split("} else {")[0],
      "rev39 Wait must keep the remembered request")
# Popup watchdog never touches a real page / pending handoff.
watch39 = patch.split(
    "void MainFrame::multiace_makerworld_popup_watchdog()")[1]
watch39 = watch39.split(
    "void MainFrame::multiace_makerworld_health_report")[0]
for needle in ["m_makerworld_popup_args != nullptr",
               "makerworld_popup_fallback_url",
               "makerworld_home_url",
               "m_makerworld_popup_login_seen = true"]:
    check(needle in watch39, f"rev39 watchdog missing {needle}")
check("m_makerworld_pending_url.clear()" not in watch39,
      "rev39 watchdog must keep the remembered request")
# Native download handler accepts main page + login popup,
# other views still ignored (rev30 isolation kept).
check("frame->m_makerworld_popup_view" in patch
      and "const bool ours" in patch,
      "rev39 native download on login popup")
check("load_project(from_path(target))" in patch
      and "select_tab(MainFrame::tp3DEditor)" in patch,
      "rev39 green button converted on Prepare kept")
for forbidden in ['header("Cookie"', "GetCookies",
                  "document.cookie"]:
    check(forbidden not in patch,
          f"rev39 cookie handling forbidden: {forbidden}")
print("makerworld home rev39 static checks OK")

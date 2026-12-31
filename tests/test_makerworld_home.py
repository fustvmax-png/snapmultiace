#!/usr/bin/env python3
"""Rev21 MakerWorld home page: static integration checks.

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
check("kCurrentRev = 21" in update, "kCurrentRev 21")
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
check("CanGoBack" in patch and "CanGoForward" in patch
      and "Reload()" in patch, "back/forward/reload navigation")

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

print("makerworld home rev21 static checks OK")

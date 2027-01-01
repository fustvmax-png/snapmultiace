#!/usr/bin/env python3
"""Rev37: MakerWorld page removed from the slicer, rest kept.

Static integration checks only (nothing compiles or publishes
the slicer here): no MakerWorld page/button/download/popup
code left in the patch or the overlay, the Home tab is back
to the exact stock page (the patch no longer touches it),
and everything else is still there -- foreign-3MF converter
(a .3mf downloaded elsewhere, e.g. from MakerWorld in a
browser, still opens converted for the U1), MultiACE Sync,
direct print, Device drying (rev20 post_body_set fix),
MultiACE tab auto-recovery (rev30, now MultiAceTab.hpp) and
auto-update at rev37.
"""
import pathlib
import sys

ROOT = pathlib.Path(__file__).resolve().parent.parent
patch = (ROOT / "multiace.patch").read_text()
update = (ROOT / "overlay/src/libslic3r/MultiAceUpdate.hpp").read_text()


def check(cond, msg):
    if not cond:
        print("FAIL:", msg)
        sys.exit(1)


# --- Identity ---
check("kCurrentRev = 50" in update, "kCurrentRev 50")

# --- MakerWorld integration is gone ---
check(not (ROOT / "overlay/src/libslic3r/MultiAceMakerWorld.hpp").exists(),
      "MakerWorld header deleted")
for needle in ["makerworld.com", "m_makerworld", "multiace_makerworld",
               "MakerWorldHistory", "MakerWorldProgress",
               "makerworld_navigation", "makerworld_download",
               "green_button", "DownloadStarting",
               "NewWindowRequested", "m_home_page",
               "multiace_show_home_page", "m_home_cloud_button",
               "m_home_makerworld_button",
               "Récupérer ce modèle", "Connexion MakerWorld",
               "suppress_extra_headers", "ssl_verify"]:
    check(needle not in patch, f"MakerWorld leftover in patch: {needle}")
# The one remaining mention is a converter comment about files
# that come from MakerWorld/Bambu (kept, see below).
mentions = [l for l in patch.splitlines() if "makerworld" in l.lower()]
check(len(mentions) == 1 and "rev17 was Bambu/MakerWorld only" in mentions[0],
      f"unexpected MakerWorld mentions: {mentions}")

# --- Home tab back to stock: patch does not touch it at all ---
for needle in ["WebViewPanel(m_tabpanel)", "WebViewPanel(m_home_page)",
               "EVT_LOAD_URL", "tab_home_active", '"Snapmaker Cloud"']:
    check(needle not in patch, f"home tab still patched: {needle}")
# No tab index renumbering either.
for needle in ["tpHome          = 1", "tp3DEditor      = 2",
               "tpMonitor       = 4"]:
    check(needle not in patch, f"tab index moved: {needle}")

# --- Converter kept (foreign 3MF -> U1, settings as-is) ---
check((ROOT / "overlay/src/libslic3r/MultiAceConvert3mf.hpp").exists(),
      "converter header kept")
for needle in ["MultiAceConvert3mf.hpp", "multiace_convert_foreign_3mf",
               "convert_is_foreign_project", "plan_convert_3mf"]:
    check(needle in patch, f"converter missing from patch: {needle}")

# --- Rest kept: Sync, direct, Device drying, tab, update ---
for needle in ["MultiACE Sync", "Sync Normal",
               "sync_multiace_filaments(true)",
               "multiace_palette_is_normal",
               "multiace_tab_activated",
               "multiace_prompt_address", "MultiAceTab.hpp",
               "multiace_install_recovery_handlers",
               "multiace_mark_needs_reload",
               "multiace_check_update", "post_body_set",
               "follow_redirects"]:
    check(needle in patch, f"kept feature missing from patch: {needle}")
check((ROOT / "overlay/src/libslic3r/MultiAceTab.hpp").exists(),
      "tab recovery header present")
tab = (ROOT / "overlay/src/libslic3r/MultiAceTab.hpp").read_text()
for needle in ["multiace_tab_action", "MultiAceTabState",
               "kMultiAceTabMaxAutoReloads"]:
    check(needle in tab, f"tab logic missing: {needle}")
check("makerworld_downloading" not in tab,
      "tab state still carries the MakerWorld flag")
# Stock Http constructor restored (extra headers as upstream),
# rev20 empty-POST fix kept.
check("extra_headers_added" not in patch,
      "Http extra-header deferral leftover")

print("test_no_makerworld: OK")

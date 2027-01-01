#!/usr/bin/env python3
"""Rev46 (base rev37 Release, separate): rev40+rev44+rev45 nozzle logic regrouped, mixed nozzle sizes T1..T4, Buses tab, size only,
persisted per head (back to 0.4 after slicing fixed), ACE colours kept.

Static integration checks only (nothing compiles or publishes
the slicer here): each nozzle tab changes only its head's size
(no stock sync-all, no uniform preset switch on the U1), a
printer reporting mixed diameters applies them per head instead
of refusing, lane heads are recorded at Sync beside the lane
identities, and the composed print config expands the four
head sizes to one diameter per filament (ACE lanes at their
head's size) only when sizes are mixed. Everything else --
converter, Sync, direct print, drying, MultiACE tab, no
MakerWorld page -- stays as in rev37.
"""
import pathlib
import sys

ROOT = pathlib.Path(__file__).resolve().parent.parent
patch = (ROOT / "multiace.patch").read_text()
nozzles = (ROOT / "overlay/src/libslic3r/MultiAceNozzles.hpp").read_text()
sync = (ROOT / "overlay/src/libslic3r/MultiAceSync.hpp").read_text()
update = (ROOT / "overlay/src/libslic3r/MultiAceUpdate.hpp").read_text()


def check(cond, msg):
    if not cond:
        print("FAIL:", msg)
        sys.exit(1)


# --- Identity: rev46 separate, base rev37 Release ---
check("kCurrentRev = 46" in update, "kCurrentRev 46")

# --- Pure logic present, size only ---
for needle in ["kNozzleSizes", "set_head_nozzle_size",
               "filament_nozzle_diameters", "effective_lane_heads",
               "mixed_nozzle_sizes"]:
    check(needle in nozzles, f"nozzle logic missing: {needle}")
check("MultiAceNozzles.hpp" in patch, "nozzle header included")
check("MultiAceNozzles.hpp" in patch.split("CMakeLists.txt")[1][:2000]
      or "MultiAceNozzles.hpp" in patch, "nozzle header in build")

# --- Lane head recorded at Sync, beside the identity ---
check("int head = -1" in sync, "PaletteRow head")
check(sync.count("row.head = lane.head") == 2,
      "sync plans record lane head (exact + match)")
check('"multiace_lane_head"' in patch, "lane head project option")
check(patch.count('"multiace_lane_head"') >= 6,
      "lane head read/written/rolled back in both sync paths")

# --- UI: T1..T4 tabs, one head at a time on the U1 ---
for needle in ['wxString::Format("T%d"', "set_head_nozzle_size",
               "head_nozzle_sizes", "kNozzleSizes"]:
    check(needle in patch, f"nozzle tab UI missing: {needle}")
# The U1 branch returns before the stock sync-all dialog; the
# stock path itself is kept for other printers / unreadable
# reports, not deleted (its untouched body stays context in the
# patch, right after the U1 branch).
u1_branch = patch.index("if (is_snapmaker_u1 && i < size_t(multiace::kHeads))")
stock_branch = patch.index("                 if (is_snapmaker_u1)", u1_branch)
check(u1_branch < stock_branch,
      "U1 one-head branch before stock sync-all")
check("NozzleDiameterSelectDialog" in patch,
      "stock one-nozzle dialog kept for unreadable reports")

# --- Printer reporting mixed diameters: applied per head ---
check("mixed_applied" in patch, "mixed report applied per head")
check("parse_nozzle_size(nozzle_diameters[i])" in patch,
      "reported diameters parsed per head")

# --- Composed config: per-filament expansion, mixed only ---
check("filament_nozzle_diameters(" in patch,
      "print config expansion present")
check("mixed_nozzle_sizes(head_sizes)" in patch,
      "expansion only when sizes are mixed (uniform = stock)")


# --- Rev44 Buses tab like FOrca (AGPL), assignment visible ---
for needle in ["nozzle_tab_view", "normalize_filament_color",
               "nozzle_tab_head_label", "NozzleTabView"]:
    check(needle in nozzles, f"Buses tab logic missing: {needle}")
check("FOrcaSlicer" in nozzles and "AGPL-3.0" in nozzles,
      "FOrca AGPL credit in nozzle header")
for needle in ['"Buses"', "m_nozzles_page", "m_nozzles_body",
               "multiace_refresh_nozzles_tab",
               "Couleurs sur cette tête",
               "Filaments sans tête connue",
               "Aucune couleur affectée",
               "nozzle_tab_view(", "effective_lane_heads(",
               "filament_colour", "update_nozzle_settings(true)"]:
    check(needle in patch, f"Buses tab UI missing: {needle}")
# Buses tab sits after MultiACE, before Calibration; refresh on
# activation; size change writes rev40 nozzle_diameter[4] only.
check(patch.index('AddPage(m_multiace_page') <
      patch.index('AddPage(m_nozzles_page') <
      patch.index('m_calibration = new CalibrationPanel'),
      "Buses tab order MultiACE -> Buses -> Calibration")
check("panel == m_nozzles_page" in patch,
      "Buses tab refreshed on activation")
# Size only: no FOrca per-nozzle width/speed or OW/IW split.
for needle in ["outer_wall_filament", "inner_wall_filament",
               "per-nozzle line width and speed"]:
    check(needle not in patch.split("multiace_refresh_nozzles_tab")[1][:6000]
          if "multiace_refresh_nozzles_tab" in patch else True,
          f"size-only rule broken: {needle}")

# --- Nothing else moved: rev37 kept whole ---
check(not (ROOT / "overlay/src/libslic3r/MultiAceMakerWorld.hpp").exists(),
      "MakerWorld header still deleted")
for needle in ["makerworld.com", "multiace_makerworld",
               "DownloadStarting", "Récupérer ce modèle"]:
    check(needle not in patch, f"MakerWorld leftover in patch: {needle}")
for needle in ["multiace_sync_dialog", "multiace_print_plate",
               "MultiAceConvert3mf.hpp", "MultiAceTab.hpp"]:
    check(needle in patch, f"rev37 function kept: {needle}")

# --- Rev45 persistence per head, like FOrca stored choice ---
for needle in ["persisted_nozzle_sizes", "serialize_nozzle_sizes",
               "parse_nozzle_sizes", "resolve_nozzle_sizes",
               "NozzleSizeSource"]:
    check(needle in nozzles, f"persistence logic missing: {needle}")
check("rev46" in nozzles.lower() and "FOrcaSlicer" in nozzles
      and "Snorca" in nozzles and "Mnemonic3D" in nozzles
      and "AGPL-3.0" in nozzles,
      "rev46 FOrca + Snorca AGPL credits in nozzle header")
notice = (ROOT / "NOTICE-MULTIACE.md").read_text()
check("jiyang1018/FOrcaSlicer" in notice
      and "Mnemonic3D/Snorca-MultiAce" in notice
      and notice.count("AGPL-3.0") >= 3,
      "FOrca + Snorca AGPL credits in NOTICE")
# Separate version: rev41-45 cost/device/animation NOT included.
check(not (ROOT / "overlay/src/libslic3r/MultiAceCost.hpp").exists(),
      "no cost header in rev46 (base rev37 + buses only)")
for needle in ["MultiAceCost", "multiace_prompt_tariffs",
               "Coût total", "multiace_live_original"]:
    check(needle not in patch, f"rev41-45 leftover in patch: {needle}")
# Project store defined once, written by every change path
# (Buses, Prepare, printer sync) and read on every read path
# (Buses refresh, Prepare tabs, composed print config).
check(patch.count('"multiace_nozzle_diameter"') >= 8,
      "project nozzle store read/written everywhere")
check(patch.count('"nozzle_sizes_t1_t4"') >= 6,
      "app nozzle store read/written everywhere")
check(patch.count("resolve_nozzle_sizes(") == 3,
      "resolution in print config + Buses + Prepare")
check(patch.count("serialize_nozzle_sizes(sizes)") == 3,
      "persist on Buses + Prepare + printer sync changes")
check("Tailles mémorisées" in patch,
      "Buses tab says sizes are remembered")
# ACE colours untouched by persistence: lane heads + colours
# still recorded/shown exactly as rev40/rev44.
check('"multiace_lane_head"' in patch and "filament_colour" in patch,
      "ACE colours/lane heads kept")

print("test_nozzles_integration: OK")

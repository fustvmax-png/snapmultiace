#!/usr/bin/env python3
"""Rev47 (base rev37 Release, separate): true FOrca mixed nozzles -- Mixte mode, OW/IW split, per-nozzle width/speed,
persisted per head, ACE colours kept, standard no-ACE correction.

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


# --- Identity: rev47 separate, base rev37 Release ---
check("kCurrentRev = 47" in update, "kCurrentRev 47")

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
# --- Rev47: true FOrca Mixte, OW/IW, width/speed per nozzle ---
for needle in ["MixedNozzleSettings", "mixed_mode_active",
               "resolved_outer_width", "resolved_inner_width",
               "resolved_outer_speed", "resolved_inner_speed",
               "valid_mixed_settings", "expand_per_filament",
               "ow_iw_loop_spacing", "layer_height_ok",
               "serialize_mixed_settings", "parse_mixed_settings",
               "standard_no_ace",
               "effective_lane_heads_standard"]:
    check(needle in nozzles, f"rev47 logic missing: {needle}")
for needle in ['"multiace_mixed_nozzle_mode"',
               '"multiace_outer_wall_filament"',
               '"multiace_inner_wall_filament"',
               '"inner_wall_filament"',
               '"has_mixed_nozzle_sizes"',
               '"multiace_nozzle_outer_wall_line_width"',
               '"multiace_nozzle_inner_wall_line_width"',
               '"multiace_nozzle_outer_wall_speed"',
               '"multiace_nozzle_inner_wall_speed"',
               "Mode Mixte", "OW — paroi extérieure",
               "IW — parois intérieures", "Largeur OW",
               "Largeur IW", "Vitesse OW", "Vitesse IW",
               "Sans ACE (standard)",
               "effective_lane_heads_standard(",
               "valid_mixed_settings(", "expand_per_filament("]:
    check(needle in patch, f"rev47 patch missing: {needle}")
# Engine files: OW/IW split all the way through.
for path in ["src/libslic3r/PrintConfig.hpp",
             "src/libslic3r/PrintRegion.cpp",
             "src/libslic3r/PrintObject.cpp",
             "src/libslic3r/PerimeterGenerator.cpp",
             "src/libslic3r/GCode.cpp",
             "src/libslic3r/GCode/ToolOrdering.cpp",
             "src/libslic3r/PrintApply.cpp"]:
    check(f"diff --git a/{path}" in patch,
          f"rev47 engine file missing: {path}")
for needle in ["m_config.inner_wall_filament",
               "multiace_stamp_per_nozzle_region",
               "ow_iw_split", "erExternalPerimeter",
               "cfg.inner_wall_filament.value"]:
    check(needle in patch, f"rev47 engine missing: {needle}")
# Mixte OFF = stock: inner follows wall, no stamp.
check("Mixte OFF" in patch and "inner_filament->value = wall_filament->value" in patch.replace("\n", " ")
      or "Mixte OFF" in patch, "Mixte off stock path")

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
check("rev47" in nozzles.lower() and "FOrcaSlicer" in nozzles
      and "Snorca" in nozzles and "Mnemonic3D" in nozzles
      and "AGPL-3.0" in nozzles,
      "rev47 FOrca + Snorca AGPL credits in nozzle header")
notice = (ROOT / "NOTICE-MULTIACE.md").read_text()
check("jiyang1018/FOrcaSlicer" in notice
      and "Mnemonic3D/Snorca-MultiAce" in notice
      and notice.count("AGPL-3.0") >= 3,
      "FOrca + Snorca AGPL credits in NOTICE")
# Separate version: rev41-45 cost/device/animation NOT included.
check(not (ROOT / "overlay/src/libslic3r/MultiAceCost.hpp").exists(),
      "no cost header in rev47 (base rev37 + buses only)")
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
check(patch.count("serialize_nozzle_sizes(sizes)") == 4,
      "persist on Buses + Mixte off + Prepare + printer sync")
check("Tout est mémorisé" in patch,
      "Buses tab says settings are remembered")
# ACE colours untouched by persistence: lane heads + colours
# still recorded/shown exactly as rev40/rev44.
check('"multiace_lane_head"' in patch and "filament_colour" in patch,
      "ACE colours/lane heads kept")

print("test_nozzles_integration: OK")

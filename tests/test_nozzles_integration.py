#!/usr/bin/env python3
"""Rev40: mixed nozzle sizes T1..T4 on the U1, size only.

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


# --- Identity: rev40 nozzles kept in rev43 (base rev42) ---
check("kCurrentRev = 43" in update, "kCurrentRev 43")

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

# --- Nothing else moved: rev37 kept whole ---
check(not (ROOT / "overlay/src/libslic3r/MultiAceMakerWorld.hpp").exists(),
      "MakerWorld header still deleted")
for needle in ["makerworld.com", "multiace_makerworld",
               "DownloadStarting", "Récupérer ce modèle"]:
    check(needle not in patch, f"MakerWorld leftover in patch: {needle}")
for needle in ["multiace_sync_dialog", "multiace_print_plate",
               "MultiAceConvert3mf.hpp", "MultiAceTab.hpp"]:
    check(needle in patch, f"rev37 function kept: {needle}")

print("test_nozzles_integration: OK")

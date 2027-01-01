#!/usr/bin/env python3
"""Rev42: print cost line on Imprimer, tariffs menu elsewhere.

Static integration checks only (nothing compiles or publishes
the slicer here): base rev41 complete (print cost, mixed
nozzles T1-T4, converter, Sync, direct print, drying,
MultiACE tab, no MakerWorld page), with ONE move -- the
Prix bobine / Poids bobine fields leave the Imprimer page
(cost line only there) and live in a "Tarifs bobine" dialog
opened from the MultiACE tab bar and from the Help menu,
same remembered config keys as rev41. Display and local
settings only: assignment, options, direct launch and every
printer/multiACE setting stay untouched, electricity is not
part of this cost.
"""
import pathlib
import sys

ROOT = pathlib.Path(__file__).resolve().parent.parent
patch = (ROOT / "multiace.patch").read_text()
cost = (ROOT / "overlay/src/libslic3r/MultiAceCost.hpp").read_text()
device = (ROOT / "overlay/src/libslic3r/MultiAceDevice.hpp").read_text()
update = (ROOT / "overlay/src/libslic3r/MultiAceUpdate.hpp").read_text()


def check(cond, msg):
    if not cond:
        print("FAIL:", msg)
        sys.exit(1)


# --- Identity: rev42 on base rev41 ---
check("kCurrentRev = 42" in update, "kCurrentRev 42")

# --- Pure logic present, price/weight only ---
for needle in ["SpoolCostSettings", "print_cost_eur",
               "spool_cost_from_config", "clamp_spool_cost",
               "spool_price_per_kg"]:
    check(needle in cost, f"cost logic missing: {needle}")
check("MultiAceCost.hpp" in patch, "cost header included")

# --- Imprimer page: cost line only, no tariff fields ---
for needle in ["Matière estimée : %.1f g · Coût : %.2f €",
               "Coût estimé : -- €",
               "print_cost_eur(total_grams, cost_settings)"]:
    check(needle in patch, f"cost line missing: {needle}")
# The rev41 spin row is gone from the print page: no cost_row,
# no refresh_cost, no enabling of tariff fields while sending.
for gone in ["cost_row", "refresh_cost",
             "price_spin->Enable(enabled)",
             "weight_spin->Enable(enabled)"]:
    check(gone not in patch, f"rev41 tariff row still present: {gone}")
check('"spool_price_eur"' in patch and '"spool_weight_g"' in patch,
      "remembered tariff keys")

# --- Tariffs elsewhere: dialog + two doors, same keys ---
for needle in ["multiace_prompt_tariffs",
               "Tarifs bobine",
               "Tarifs bobine (coût d'impression)…",
               "Prix bobine (€)",
               "Poids bobine pleine (g)",
               "Soit %.2f € par kg de filament.",
               "multiace_tariffs->Bind",
               "multiace_prompt_tariffs();"]:
    check(needle in patch, f"tariffs elsewhere missing: {needle}")
check(patch.count('app_config->set("multiace", "spool_price_eur"') == 1,
      "tariffs saved once, in the dialog")
check("if (dlg.ShowModal() != wxID_OK)" in patch,
      "cancel keeps old tariffs")
help_at = patch.index("Tarifs bobine (coût d'impression)…")
check(patch.index("Check for Update") < help_at
      < patch.index("Check for Process Preset Updates"),
      "tariffs item placement in Help menu")

# --- Layout budget: no cost row anymore, laptop fits kept ---
check("std::max(t.thumb, 96) + 12" in device,
      "print plan back to rev40 model card height")
check("std::max(t.thumb, 96) + 38" not in device,
      "rev41 cost row budget removed")

# --- Base rev41 kept whole ---
for needle in ["MultiAceNozzles.hpp", "set_head_nozzle_size",
               "multiace_lane_head", "MultiAceConvert3mf.hpp",
               "multiace_print_plate", "ACE_DRY"]:
    check(needle in patch, f"rev41 base missing: {needle}")
check("makerworld.com" not in patch, "no MakerWorld page back")

print("cost integration tests OK (rev42 tariffs elsewhere)")

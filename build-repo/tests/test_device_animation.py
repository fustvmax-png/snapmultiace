#!/usr/bin/env python3
"""Rev43: exact Android Device animation, current page kept.

Static integration checks only (nothing compiles or publishes
the slicer here): base rev42 complete (Android images, origin
panel, tariffs elsewhere, total cost alone on Imprimer), with
the Device panel motion now the exact U1 Home Android
choreography -- 16 ms frame, white shuttle attach slide
1.45 s + return 1.2 s + oscillation on the printer below,
active head hidden once attached, only the spool really
feeding turns in the Android direction (stripes
left-to-right, ACE hub clockwise), tubes following the
white, paused = attached immobile. Stock Device page beside
the panel, Sync, direct print and drying stay untouched.
"""
import pathlib
import sys

ROOT = pathlib.Path(__file__).resolve().parent.parent
patch = (ROOT / "multiace.patch").read_text()
device = (ROOT / "overlay/src/libslic3r/MultiAceDevice.hpp").read_text()
update = (ROOT / "overlay/src/libslic3r/MultiAceUpdate.hpp").read_text()


def check(cond, msg):
    if not cond:
        print("FAIL:", msg)
        sys.exit(1)


# --- Identity: rev43 on base rev42 ---
check("kCurrentRev = 45" in update, "kCurrentRev 45")

# --- Pure Android choreography in the header ---
for needle in ["kAnimFrameMs = 16", "kAttachSeconds = 1.45",
               "kReturnSeconds = 1.2", "head_anim_positions",
               "ace_spool_stripe_offset", "ace_spool_hub_angle",
               "origin_spool_stripe_offset",
               "filament_dot_fraction", "ace_frame_pulse",
               "origin_frame_pulse", "bool paused = false",
               'view.paused = pstate == "paused"']:
    check(needle in device, f"animation logic missing: {needle}")
# Android numbers: smoothstep, lift, amplitudes/speeds.
for needle in ["p * p * (3.0 - 2.0 * p)",
               "4.0 * std::sin(3.141592653589793 * p)",
               "amp = 54; speed = 2.55; lift = 4",
               "amp = 48; speed = 2.3; lift = 3",
               "amp = 52; speed = 2.75; lift = 2.5",
               "std::pow(std::abs(wave), 0.72)",
               "speed * 26.0, 16.0", "speed * 3.4",
               "46.0, vertical ? 11.0 : 13.0", "0.30 + dot / 7.0"]:
    check(needle in device, f"Android animation number missing: {needle}")

# --- GUI wiring: 16 ms timer, anim clock, moving white ---
for needle in ["m_anim_timer.Start(multiace::kAnimFrameMs)",
               "!m_view.paused && IsShownOnScreen()",
               "multiace::head_anim_positions(",
               "m_anim_head == -999",
               "now_ms - m_idle_since_ms > 2000",
               "head_pos.attached && active_head >= 0",
               "head_pos.white_x * printer_scale",
               "head_pos.white_y * printer_scale",
               "white_x + 46 * printer_scale",
               "multiace::ace_spool_stripe_offset(",
               "multiace::ace_spool_hub_angle(",
               "multiace::origin_spool_stripe_offset(",
               "multiace::filament_dot_fraction(anim_t, k)",
               "(head_pos.white_x + 46)"]:
    check(needle in patch, f"animation wiring missing: {needle}")
# The old 120 ms angle tick is gone.
for gone in ["m_angle", "m_anim_timer.Start(120)",
             "White shuttle at home", "No attach slide"]:
    check(gone not in patch, f"rev42 static animation still present: {gone}")

# --- Current page kept: stock page beside, printer below ---
for needle in ["MultiAceDevicePanel", "ace_photo.jpg",
               "u1_printer.png", "multiace_live_original.jpg",
               "sprite_image", "ORIGINE", "ACE_DRY",
               "Coût total : %.2f €", "Tarifs bobine"]:
    check(needle in patch, f"rev42 page/base missing: {needle}")
check("makerworld.com" not in patch, "no MakerWorld page back")

print("device animation tests OK (rev43 exact Android, page kept)")

#!/usr/bin/env python3
"""Rev42: Device ACE like Android, same images.

Static checks only: the bundled Device images are the exact
U1 Home Android files (md5 locked below, verified against
the Android app resources when rev42 was prepared), the
head/white sprites are cropped from the same
multiace_live_original.jpg with the Android rectangles and
masks, the Head origin panel follows the Android geometry,
and the image cache is keyed by width AND height (rev41
keyed by width only). Stock Device page, Sync, direct
print and drying stay untouched.
"""
import hashlib
import pathlib
import sys

ROOT = pathlib.Path(__file__).resolve().parent.parent
patch = (ROOT / "multiace.patch").read_text()
device = (ROOT / "overlay/src/libslic3r/MultiAceDevice.hpp").read_text()
workflow = (ROOT / ".github/workflows/build-windows.yml").read_text()


def check(cond, msg):
    if not cond:
        print("FAIL:", msg)
        sys.exit(1)


def md5(path):
    return hashlib.md5(path.read_bytes()).hexdigest()


# --- Same image files as U1 Home Android, byte for byte ---
images = ROOT / "overlay/resources/multiace"
check(md5(images / "ace_photo.jpg")
      == "90f7974db45f60a0cbf57ab92f0b7558",
      "ace_photo.jpg is the Android file")
check(md5(images / "multiace_live_original.jpg")
      == "d38aaa9aed7a5025b7cc628743a53c6e",
      "multiace_live_original.jpg is the Android file")
# u1_printer.png is the PNG twin of Android u1_photo.webp
# (856x701, pixel-identical when rev42 was prepared).
check(md5(images / "u1_printer.png")
      == "a10e9962f4b8cb7d31a2710dcc0f376d",
      "u1_printer.png unchanged")
check("multiace_live_original.jpg" in workflow,
      "build fails if the sprite image is missing")

# --- Sprites cropped from that image, Android rects/masks ---
for needle in ["sprite_image", "multiace_live_original.jpg",
               "kHeadSpriteRect[1]", "kWhiteSpriteRect",
               "head_pos.white_x", "kHeadTopY"]:
    check(needle in patch, f"sprite drawing missing: {needle}")
for needle in ["kHeadSpriteRect", "{330, 788, 436, 928}",
               "kWhiteSpriteRect", "{408, 852, 518, 1018}",
               "origin_panel_placement", "origin_spool_geometry",
               "kWhiteHomeX"]:
    check(needle in device, f"Android geometry missing: {needle}")
# Idle label U1, printing label T<n> material, on the white.
check('std::string shuttle = "U1";' in patch, "idle shuttle label")
# The invented white card of rev10-rev41 is gone.
check("White head card in action" not in patch,
      "old white card replaced by the Android sprite")

# --- Origin panel (Head) like Android, Normal kept ---
for needle in ['"ORIGINE"', '"EN ACTION"',
               "origin_panel_placement(ace_count)",
               "origin_spool_geometry(",
               "Normal, no ACE: rev10 feeder spools"]:
    check(needle in patch, f"origin panel missing: {needle}")

# --- Image cache keyed by width AND height ---
check("cache_width == width &&" in patch
      and "cache_height == height" in patch,
      "scaled image cache key")
check("m_ace_bmp_h" in patch and "m_u1_bmp_h" in patch,
      "cache height members")

# --- Base kept: stock page beside panel, drying, no MakerWorld ---
for needle in ["MultiAceDevicePanel", "ACE_DRY", "ace_photo.jpg",
               "u1_printer.png", "dryer_button_label"]:
    check(needle in patch, f"device base missing: {needle}")
check("makerworld.com" not in patch, "no MakerWorld page back")

print("device android images tests OK (rev42 images, rev43 animation)")

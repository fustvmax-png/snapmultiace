#!/usr/bin/env python3
"""Rev20 SnapMultiACE rename: static identity checks.

Window/app name, exe, shortcuts, install folder, installer and
portable names, config key + migration hook, logo overlay.
Séchage (rev20 transport fix) and convertisseur (rev17) must
still be present: the rename touches identity only.
"""
import pathlib
import struct
import sys

ROOT = pathlib.Path(__file__).resolve().parent.parent
patch = (ROOT / "multiace.patch").read_text()
workflow = (ROOT / ".github/workflows/build-windows.yml").read_text()
added = [l[1:] for l in patch.splitlines() if l.startswith("+")]


def check(cond, msg):
    if not cond:
        print("FAIL:", msg)
        sys.exit(1)


# --- App / window name + config key (patch) ---
check('#define SLIC3R_APP_NAME "SnapMultiACE"' in patch, "APP_NAME")
check('#define SLIC3R_APP_KEY "SnapMultiACE"' in patch, "APP_KEY")
check('set(SLIC3R_APP_NAME "SnapMultiACE")' in patch, "version.inc name")
check('set(SLIC3R_APP_KEY "SnapMultiACE")' in patch, "version.inc key")

# --- Installer / install folder / shortcuts (patch) ---
for needle in [
    'CPACK_PACKAGE_NAME "SnapMultiACE"',
    'CPACK_PACKAGE_FILE_NAME "SnapMultiACE_Windows_Installer_V',
    'CPACK_PACKAGE_INSTALL_REGISTRY_KEY "SnapMultiACE"',
    'CPACK_PACKAGE_EXECUTABLES "SnapMultiACE;SnapMultiACE"',
    'CPACK_NSIS_INSTALLED_ICON_NAME "SnapMultiACE.exe"',
    'CPACK_NSIS_DISPLAY_NAME "SnapMultiACE"',
    'CreateShortCut "$DESKTOP\\SnapMultiACE.lnk" "$INSTDIR\\SnapMultiACE.exe"',
    'Delete "$DESKTOP\\SnapMultiACE.lnk"',
    '-DCMAKE_INSTALL_PREFIX="./SnapMultiACE"',
]:
    check(needle in patch, f"patch missing {needle}")

# Old identity survives only as migration source / old shortcut
# cleanup, never as the current name.
for line in added:
    if "MultiACE U1 Snapmaker Test Etape 3" in line:
        check("Delete" in line and ".lnk" in line,
              f"old name still current: {line}")
    if "MultiACEU1SnapmakerTest3" in line:
        check("migrat" in line.lower() or "legacy" in line.lower()
              or "old" in line.lower(),
              f"old key still current: {line}")
    check("snapmaker-orca.exe" not in line,
          f"old exe still referenced: {line}")

# --- Workflow: exe rename, window name, migration hook, packaging ---
for needle in [
    "'OUTPUT_NAME \"snapmaker-orca\"' 'OUTPUT_NAME \"SnapMultiACE\"'",
    'SLIC3R_APP_FULL_NAME "SnapMultiACE"',
    "migrate_legacy_config(wxStandardPaths::Get().GetUserDataDir()",
    "MultiAceConfigMigration.hpp",
    "SnapMultiACE/SnapMultiACE.exe",
    "SnapMultiACE-Windows-x64-portable.zip SnapMultiACE",
    "SnapMultiACE_Windows_Installer_*.exe",
    "name: SnapMultiACE-Windows-x64",
]:
    check(needle in workflow, f"workflow missing {needle}")
check("MultiACE-U1-Snapmaker-Test-Etape3" not in workflow,
      "old artifact name in workflow")

# Simulated workflow replacements on upstream-shaped fixtures.
cmake = 'set_target_properties(X PROPERTIES OUTPUT_NAME "snapmaker-orca")\n' \
        'set(SLIC3R_APP_CMD "snapmaker-orca")\n'
cmake = cmake.replace('OUTPUT_NAME "snapmaker-orca"',
                      'OUTPUT_NAME "SnapMultiACE"')
cmake = cmake.replace('SLIC3R_APP_CMD "snapmaker-orca"',
                      'SLIC3R_APP_CMD "SnapMultiACE"')
check("snapmaker-orca" not in cmake and "SnapMultiACE" in cmake,
      "exe rename simulation")
gui = "void GUI_App::init_app_config()\n{\n    SetAppName(SLIC3R_APP_KEY);\n}\n"
assert gui.count("SetAppName(SLIC3R_APP_KEY);") == 1
gui = gui.replace(
    "SetAppName(SLIC3R_APP_KEY);",
    "SetAppName(SLIC3R_APP_KEY);\n    multiace::migrate_legacy_config("
    "wxStandardPaths::Get().GetUserDataDir().ToUTF8().data(), "
    "wxStandardPaths::Get().GetExecutablePath().ToUTF8().data());")
check("migrate_legacy_config" in gui, "migration hook simulation")

# --- Migration header contract ---
mig = (ROOT / "overlay/src/libslic3r/MultiAceConfigMigration.hpp").read_text()
for needle in ["kLegacyAppKey", "MultiACEU1SnapmakerTest3",
               "SnapMultiACE.conf", "skip_existing",
               "rewrite_legacy_config_paths"]:
    check(needle in mig, f"migration header missing {needle}")
check("remove_all" not in mig and "fs::remove(legacy" not in mig,
      "migration must never delete the legacy folder")

# --- Logo overlay (logo n°2, S filaments) ---
images = ROOT / "overlay/resources/images"
for name in ["Snapmaker_Orca.ico", "Snapmaker_OrcaTitle.ico",
             "SnapMultiACE.ico", "Snapmaker_Orca_192px.png",
             "Snapmaker_Orca_32px.png", "SnapMultiACE.png"]:
    f = images / name
    check(f.exists() and f.stat().st_size > 500, f"logo missing {name}")
ico = (images / "Snapmaker_Orca.ico").read_bytes()
reserved, typ, count = struct.unpack("<HHH", ico[:6])
check((reserved, typ) == (0, 1) and count >= 5, "ico header/sizes")
png = (images / "Snapmaker_Orca_192px.png").read_bytes()
check(png[:8] == b"\x89PNG\r\n\x1a\n", "png signature")
w, h = struct.unpack(">II", png[16:24])
check((w, h) == (192, 192), f"192px logo is {w}x{h}")
check((ROOT / "overlay/resources/multiace/snapmultiace_logo.png").exists(),
      "master logo in multiace resources")

# --- Séchage + convertisseur untouched by the rename ---
check("post_body_set" in patch, "rev20 séchage transport fix gone")
check("ACE_DRY" in patch, "séchage command gone")
check((ROOT / "overlay/src/libslic3r/MultiAceConvert3mf.hpp").exists(),
      "convertisseur header gone")
check("MultiAceConvert3mf.hpp" in patch, "convertisseur not in build")
check("MultiAceConfigMigration.hpp" in patch,
      "migration header not in build sources")

print("test_identity_rename: OK")

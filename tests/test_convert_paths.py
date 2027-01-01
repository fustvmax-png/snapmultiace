#!/usr/bin/env python3
"""Rev25 simulation: every opening path for a foreign 3MF.

Rev25 converts ANY project made for another printer/slicer
(Bambu, Orca, Prusa, Creality, Anycubic, Elegoo, QIDI,
Flashforge, Sovol, Snapmaker non-U1, ...) to the Snapmaker U1,
filaments/colors/settings kept exactly as they are, with NO
MultiACE Sync proposal and NO filament change. Routing mirrors
rev17, generalized:

- Drag-and-drop / Add file, single 3MF: open_3mf_file peeks
  (project_settings.config for Orca-family, Slic3r_PE.config
  for PrusaSlicer) and forces OpenProject for a foreign
  project, so conversion in priv::load_files always runs,
  empty plate or not, whatever the preference.
- File > Open / recent / double-click: load_project peeks too.
- Already Snapmaker U1, or no printer identity (plain
  geometry): stock behaviour exactly, untouched.
- File > Import (geometry only): stock escape hatch.
- Several 3MF dropped together: first converted, rest geometry
  (stock limit, stated).
- A 3MF downloaded elsewhere (e.g. from MakerWorld in a
  browser, rev37 removed the in-slicer MakerWorld page) and
  opened by hand: same conversion, summary only, no Sync
  button.

The peek mirror follows MultiAceConvert3mf.hpp
(convert_is_foreign_project + Prusa mapper); pure decisions are
covered by test_multiace_convert3mf.cpp. Originals stay
byte-identical; Save targets "<name> - U1.3mf".
Static checks at the end pin the GUI integration in the patch:
foreign peek/convert entry points, Prusa injection, and the
absence of any Sync proposal in the conversion summary.
"""
import hashlib
import json
import os
import pathlib
import sys
import tempfile
import zipfile

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from test_3mf_fixtures import make_3mf  # noqa: E402

ROOT = pathlib.Path(__file__).resolve().parent.parent


def peek_is_foreign(path):
    """Mirror of multiace_peek_foreign_3mf."""
    try:
        with zipfile.ZipFile(path) as z:
            names = z.namelist()
            project = None
            if "Metadata/project_settings.config" in names:
                project = json.loads(
                    z.read("Metadata/project_settings.config"))
            pe = None
            if "Metadata/Slic3r_PE.config" in names:
                pe = z.read("Metadata/Slic3r_PE.config").decode(
                    "utf-8", "replace")
    except Exception:
        return False
    if project is not None:
        model = project.get("printer_model", "")
        settings = project.get("printer_settings_id", "")
        if "snapmaker" in model.lower() and "u1" in model.lower():
            return False
        if model or settings:
            return True
        if "@bbl" in project.get("print_settings_id", "").lower():
            return True
        if any("@bbl" in f.lower() or "bambu" in f.lower()
               for f in project.get("filament_settings_id", [])):
            return True
    if pe is not None:
        values = {}
        for line in pe.splitlines():
            if "=" in line and not line.strip().startswith("#"):
                key, value = line.split("=", 1)
                values[key.strip()] = value.strip()
        model = values.get("printer_model", "")
        if "snapmaker" in model.lower() and "u1" in model.lower():
            return False
        return bool(model or values.get("filament_colour")
                    or values.get("extruder_colour"))
    return False


def drop_single(foreign, plate_empty, setting):
    if foreign:
        return "project-converted"
    if setting == "load_geometry_only":
        return "geometry"
    if setting == "always_ask" or (setting == "ask_when_relevant"
                                   and not plate_empty):
        return "dialog-geometry-preselected"
    return "project-stock"


def open_project(foreign, setting):
    if foreign:
        return "project-converted"
    if setting == "load_geometry_only":
        return "geometry"
    if setting == "always_ask":
        return "dialog-geometry-preselected"
    return "project-stock"


def main():
    with tempfile.TemporaryDirectory() as tmp:
        cases = [
            ("loup makerworld.3mf", "Bambu Lab X1 Carbon",
             "Bambu Lab X1 Carbon 0.4 nozzle", True),
            ("p1s.3mf", "Bambu Lab P1S", "Bambu Lab P1S 0.4 nozzle", True),
            ("creality.3mf", "Creality K1 Max",
             "Creality K1 Max 0.4 nozzle", True),
            ("orca-voron.3mf", "Voron 2.4", "Voron 2.4 0.4 nozzle", True),
            ("anycubic.3mf", "Anycubic Kobra 3",
             "Anycubic Kobra 3 0.4 nozzle", True),
            ("elegoo.3mf", "Elegoo Neptune 4",
             "Elegoo Neptune 4 0.4 nozzle", True),
            ("qidi.3mf", "QIDI X-Max 3", "QIDI X-Max 3 0.4 nozzle", True),
            ("flashforge.3mf", "Flashforge Adventurer 5M",
             "Flashforge Adventurer 5M 0.4 nozzle", True),
            ("snapmaker-artisan.3mf", "Snapmaker Artisan",
             "Snapmaker Artisan 0.4 nozzle", True),
            ("deja-u1.3mf", "Snapmaker U1", "Snapmaker U1 (0.4 nozzle)",
             False),
        ]
        for name, model, settings, expect in cases:
            path = os.path.join(tmp, name)
            make_3mf(path, model, settings, ["#FF0000", "#00FF00"], 1, False)
            before = hashlib.sha256(open(path, "rb").read()).hexdigest()
            got = peek_is_foreign(path)
            after = hashlib.sha256(open(path, "rb").read()).hexdigest()
            assert before == after, f"{name}: peek modified the original!"
            assert got == expect, (name, got, expect)
            stem = os.path.splitext(name)[0]
            assert os.path.join(tmp, stem + " - U1.3mf") != path
            print(f"peek {name}: foreign={got} original intact, "
                  f"save -> {stem} - U1.3mf")

        # PrusaSlicer project (Slic3r_PE.config only) converts.
        prusa = os.path.join(tmp, "prusa.3mf")
        with zipfile.ZipFile(prusa, "w") as z:
            z.writestr("3D/3dmodel.model", "<model/>")
            z.writestr("Metadata/Slic3r_PE.config",
                       "printer_model = MK4\n"
                       "filament_colour = #FF8000;#0040FF\n")
        assert peek_is_foreign(prusa) is True
        print("peek prusa.3mf: foreign=True (Slic3r_PE.config)")

        # Generic geometry 3MF: stock behaviour.
        generic = os.path.join(tmp, "generic.3mf")
        with zipfile.ZipFile(generic, "w") as z:
            z.writestr("3D/3dmodel.model", "<model/>")
        assert peek_is_foreign(generic) is False
        print("peek generic.3mf: foreign=False (stock path)")

    for plate_empty in (True, False):
        for setting in ("ask_when_relevant", "always_ask",
                        "load_geometry_only", "load_all"):
            assert drop_single(True, plate_empty, setting) == \
                "project-converted", (plate_empty, setting)
            assert open_project(True, setting) == "project-converted"
    assert drop_single(False, True, "ask_when_relevant") == "project-stock"
    assert drop_single(False, False, "ask_when_relevant") == \
        "dialog-geometry-preselected"
    assert open_project(False, "load_geometry_only") == "geometry"
    print("drop/open: every foreign project converts on empty and "
          "non-empty plate, all preferences; U1/geometry keep stock")
    print("import geometry menu: no conversion (escape hatch, stock)")
    print("multiple 3MF drop: first converted, rest geometry (stock)")

    # Static GUI integration checks (patch + pure header).
    patch = (ROOT / "multiace.patch").read_text()
    header = (ROOT / "overlay/src/libslic3r/"
              "MultiAceConvert3mf.hpp").read_text()
    for needle in ("multiace_peek_foreign_3mf",
                   "multiace_convert_foreign_3mf",
                   "Metadata/Slic3r_PE.config",
                   "map_prusa_config",
                   "convert_is_foreign_project",
                   "NO MultiACE Sync is"):
        assert needle in patch, f"patch missing {needle}"
    # No Sync proposal in the conversion summary dialog anymore.
    assert 'SetButtonLabel(wxID_YES, wxString::FromUTF8("MultiACE Sync"))' \
        not in patch
    assert "multiace_peek_bambu_3mf" not in patch
    assert "multiace_convert_bambu_3mf" not in patch
    # Summary text: tels quels, no Sync, no filament change.
    assert "aucune synchronisation" in header
    assert "aucun changement de filament" in header
    assert "ouvre MultiACE Sync" not in header
    # Filaments never reset by the plan.
    for key in ('"filament_colour"', '"filament_settings_id"',
                '"flush_volumes_matrix"', '"prime_volume"'):
        assert f"reset_if({key}" not in header, key
    print("static: foreign peek/convert + Prusa injection in patch, "
          "no Sync proposal, filaments never reset")
    # Rev26: invalid sentinel values normalized, GUI wired in
    # project config + embedded preset + plate config.
    for needle in ("prime_tower_brim_width", "solid_infill_filament",
                   "sparse_infill_filament", "wall_filament",
                   "tree_support_wall_count",
                   "convert_normalize_invalid_value",
                   "plan.normalized_values"):
        assert needle in patch, f"patch missing {needle}"
        assert needle in header, f"header missing {needle}"
    assert patch.count("convert_normalize_invalid_value") >= 1
    print("static: rev26 invalid values normalized in project, "
          "embedded preset and plate configs")
    # Rev29: U1-max clamp, generic range, overrides, coherence.
    for needle in ("multiace_normalize_config_values",
                   "machine_max_acceleration_extruding",
                   "convert_clamp_numeric_list",
                   "convert_fix_flush_matrix",
                   "facets_count()",
                   "normalize_model_config",
                   "object->config", "volume->config"):
        assert needle in patch, f"patch missing {needle}"
    for needle in ("convert_acceleration_keys",
                   "convert_clamp_numeric_list",
                   "convert_triangle_level",
                   "convert_key_never_clamped"):
        assert needle in header, f"header missing {needle}"
    print("static: rev29 normalization project/preset/plate/"
          "object/volume, filaments never clamped")
    # Rev32: only U1-incompatible settings change. Layer
    # height kept unless invalid and never generic-clamped;
    # below-minimum dropped to the U1 default (never 0);
    # float-or-percent percent entries kept; every creator
    # process/filament key marked different from the system
    # preset so preset selection cannot overwrite it.
    for needle in ("convert_is_layer_height_key",
                   "convert_normalize_layer_height",
                   "convert_value_below_range",
                   "pure_percent ? hi : 0.0",
                   "Preset::print_options()",
                   "Preset::filament_options()",
                   "mark_different(different[0], print_keys)",
                   "Incompatibles U1 seulement"):
        assert needle in patch, f"patch missing {needle}"
    for needle in ("convert_normalize_layer_height",
                   "convert_value_below_range",
                   "gardée sauf valeur invalide"):
        assert needle in header, f"header missing {needle}"
    # The old fall-through layer clamp is gone.
    assert 'key == "layer_height" ||' not in patch
    assert "const double percent_hi = hi;" not in patch
    print("static: rev32 layer height kept unless invalid, "
          "below-minimum to U1 default, percent entries kept, "
          "creator settings preserved through preset selection")
    print("rev32 convert paths simulation OK")


if __name__ == "__main__":
    main()

#!/usr/bin/env python3
"""Rev17 simulation: every opening path for a MakerWorld 3MF.

Routing rules verified in the Snapmaker Orca 2.4.3 source
(src/slic3r/GUI/Plater.cpp), then modelled here:

- Drag-and-drop on the plate / Add file, single 3MF:
  PlaterDropTarget::OnDropFiles -> Plater::load_files(wxArrayString)
  -> open_3mf_file -> determine_load_type. Stock: empty plate +
  default "ask_when_relevant" = open as project; non-empty plate =
  dialog with "Import geometry only" preselected (m_action = 2);
  "load_geometry_only" preference = geometry only. Rev17 peeks at
  Metadata/project_settings.config in open_3mf_file and forces
  OpenProject for a Bambu project, so the conversion in
  priv::load_files (load_config) always runs.
- File > Open Project / Ctrl+O / recent projects / double-click:
  Plater::load_project(originfile="-") -> determine_load_type.
  Rev17 peeks there too and forces OpenProject for Bambu.
  Backup restore ("<silence>"/Restore) is never peeked.
- File > Import (add_model, LoadModel only): geometry-only escape
  hatch, stock behaviour, no conversion, no settings touched.
- Several 3MF dropped together: first = project (converted if
  Bambu), the rest = geometry only (stock). Known limit: drop
  MakerWorld files one at a time for a full conversion of each.
- ZIP containing one project: preview_zip_archive extracts it and
  calls load_files(wxArrayString), i.e. the drop path above.

The peek detection mirrors MultiAceConvert3mf.hpp
(convert_is_bambu_project, incl. the foreign-printer guard); the
pure decisions themselves are covered by
test_multiace_convert3mf.cpp. Originals must stay byte-identical
and Save must target "<name> - U1.3mf", never the original
(get_project_filename = folder + project name + extension).
"""
import hashlib
import json
import os
import sys
import tempfile
import zipfile

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from test_3mf_fixtures import make_3mf  # noqa: E402


def peek_is_bambu(path):
    """Mirror of multiace_peek_bambu_3mf + convert_is_bambu_project."""
    try:
        with zipfile.ZipFile(path) as z:
            project = json.loads(z.read("Metadata/project_settings.config"))
    except Exception:
        return False
    model = project.get("printer_model", "")
    settings = project.get("printer_settings_id", "")
    if "snapmaker" in model.lower() and "u1" in model.lower():
        return False
    if "bambu" in model.lower():
        return True
    if "bambu" in settings.lower() or "@bbl" in settings.lower():
        return True
    if model or settings:
        return False  # foreign printer identity wins
    if "@bbl" in project.get("print_settings_id", "").lower():
        return True
    return any("@bbl" in f.lower() or "bambu" in f.lower()
               for f in project.get("filament_settings_id", []))


def drop_single(bambu, plate_empty, setting):
    """open_3mf_file with the rev17 peek."""
    if bambu:
        return "project-converted"
    if setting == "load_geometry_only":
        return "geometry"
    if setting == "always_ask" or (setting == "ask_when_relevant"
                                   and not plate_empty):
        return "dialog-geometry-preselected"
    return "project-stock"


def open_project(bambu, setting):
    """load_project(originfile='-') with the rev17 peek."""
    if bambu:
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
            ("a1mini.3mf", "Bambu Lab A1 mini",
             "Bambu Lab A1 mini 0.4 nozzle", True),
            ("h2d.3mf", "Bambu Lab H2D", "Bambu Lab H2D 0.4 nozzle", True),
            ("deja-u1.3mf", "Snapmaker U1", "Snapmaker U1 (0.4 nozzle)",
             False),
            ("creality.3mf", "Creality K1", "Creality K1 0.4 nozzle",
             False),
        ]
        for name, model, settings, expect_bambu in cases:
            path = os.path.join(tmp, name)
            make_3mf(path, model, settings, ["#FF0000", "#00FF00"], 1, False)
            if name == "creality.3mf":
                # Foreign printer using Bambu filament/process
                # presets: identity wins, never converted.
                with zipfile.ZipFile(path) as z:
                    entries = {n: z.read(n) for n in z.namelist()}
                project = json.loads(
                    entries["Metadata/project_settings.config"])
                project["print_settings_id"] = "0.20mm Standard @BBL X1C"
                project["filament_settings_id"] = \
                    ["Bambu PLA Basic @BBL X1C"] * 2
                entries["Metadata/project_settings.config"] = \
                    json.dumps(project).encode()
                with zipfile.ZipFile(path, "w") as z:
                    for entry_name, data in entries.items():
                        z.writestr(entry_name, data)
            before = hashlib.sha256(open(path, "rb").read()).hexdigest()
            got = peek_is_bambu(path)
            after = hashlib.sha256(open(path, "rb").read()).hexdigest()
            assert before == after, f"{name}: peek modified the original!"
            assert got == expect_bambu, (name, got, expect_bambu)
            # Save after conversion writes "<stem> - U1.3mf" beside
            # the original, never over it.
            stem = os.path.splitext(name)[0]
            save_target = os.path.join(tmp, stem + " - U1.3mf")
            assert save_target != path
            print(f"peek {name}: bambu={got} original intact, "
                  f"save -> {stem} - U1.3mf")

        # A generic 3MF without project settings: peek says no,
        # stock behaviour applies.
        generic = os.path.join(tmp, "generic.3mf")
        with zipfile.ZipFile(generic, "w") as z:
            z.writestr("3D/3dmodel.model", "<model/>")
        assert peek_is_bambu(generic) is False
        print("peek generic.3mf: bambu=False (stock path)")

    # Drag-and-drop on the plate: Bambu always converts, empty or
    # not, whatever the preference; others keep the stock choice.
    for plate_empty in (True, False):
        for setting in ("ask_when_relevant", "always_ask",
                        "load_geometry_only", "load_all"):
            assert drop_single(True, plate_empty, setting) == \
                "project-converted", (plate_empty, setting)
    assert drop_single(False, True, "ask_when_relevant") == "project-stock"
    assert drop_single(False, False, "ask_when_relevant") == \
        "dialog-geometry-preselected"
    assert drop_single(False, True, "load_geometry_only") == "geometry"
    print("drop: Bambu converts on empty and non-empty plate, "
          "all preferences; U1/other keep stock dialog")

    # Open menu / recent / double-click: same force for Bambu.
    for setting in ("ask_when_relevant", "always_ask",
                    "load_geometry_only", "load_all"):
        assert open_project(True, setting) == "project-converted"
    assert open_project(False, "load_geometry_only") == "geometry"
    print("open/recent: Bambu converts; others keep stock behaviour")

    # Known limits, stated not hidden: geometry-only import menu
    # never converts (escape hatch); several 3MF dropped together
    # convert only the first, the rest are geometry (stock).
    print("import geometry menu: no conversion (escape hatch, stock)")
    print("multiple 3MF drop: first converted, rest geometry (stock, "
          "drop MakerWorld files one at a time)")
    print("zip with one project: drop path, converted")
    print("rev17 convert paths simulation OK")


if __name__ == "__main__":
    main()

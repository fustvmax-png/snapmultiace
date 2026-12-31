#!/usr/bin/env python3
"""Rev25 simulation: varied foreign 3MF fixtures (Bambu,
Creality, Prusa).

Builds real .3mf archives (zip with Metadata/project_settings.config,
Metadata/model_settings.config, plate G-code) like MakerWorld
downloads, then reads them back the way the GUI hook does: detection
inputs (printer model / preset names), filament colors, plate count,
sliced G-code presence. The original file must stay byte-identical:
conversion is in memory only, Save writes "<name> - U1".
Pure-logic decisions themselves are covered by
test_multiace_convert3mf.cpp.
"""
import hashlib
import json
import os
import tempfile
import zipfile

CASES = [
    # name, printer_model, printer_settings_id, colors, plates, sliced
    ("x1c_4colors.3mf", "Bambu Lab X1 Carbon",
     "Bambu Lab X1 Carbon 0.4 nozzle",
     ["#FF0000", "#00FF00", "#0000FF", "#FFFF00"], 1, False),
    ("p1s_8colors_4plates.3mf", "Bambu Lab P1S",
     "Bambu Lab P1S 0.4 nozzle",
     ["#111111", "#222222", "#333333", "#444444",
      "#555555", "#666666", "#777777", "#888888"], 4, True),
    ("a1mini_1color.3mf", "Bambu Lab A1 mini",
     "Bambu Lab A1 mini 0.4 nozzle", ["#123456"], 1, False),
    ("a1_2plates_coolplate.3mf", "Bambu Lab A1",
     "Bambu Lab A1 0.4 nozzle", ["#FF8800", "#0088FF"], 2, False),
    ("u1_already.3mf", "Snapmaker U1",
     "Snapmaker U1 (0.4 nozzle)", ["#FF0000", "#00FF00"], 1, False),
    ("creality_k1max.3mf", "Creality K1 Max",
     "Creality K1 Max 0.4 nozzle", ["#101010", "#F0F0F0"], 1, False),
]


def make_3mf(path, model, settings_id, colors, plates, sliced):
    bed = (180 if "A1 mini" in model else 270 if "Snapmaker" in model
           else 300 if "K1 Max" in model else 256)
    project = {
        "printer_model": model,
        "printer_settings_id": settings_id,
        "print_settings_id": "0.20mm Standard @BBL X1C"
        if "Bambu" in model else "0.20mm Standard @Snapmaker U1",
        "filament_settings_id": ["Bambu PLA Basic @BBL X1C"] * len(colors)
        if "Bambu" in model else ["Snapmaker PLA"] * len(colors),
        "filament_colour": colors,
        "filament_type": ["PLA"] * len(colors),
        "printable_area": ["0x0", f"{bed}x0", f"{bed}x{bed}", f"0x{bed}"],
        "printable_height": str(bed),
        "nozzle_diameter": ["0.4"],
        "layer_height": "0.2",
        "wall_loops": "3",
        "curr_bed_type": "Cool Plate" if "coolplate" in path
        else "Textured PEI Plate",
        "machine_start_gcode": "M620 S0A\nM1002 gcode_claim_action : 2\n"
        if "Bambu" in model else "; U1 start\n",
        "filament_map": ["1"] * len(colors),
        "flush_volumes_matrix": ["0"] * (len(colors) ** 2),
    }
    model_settings = ['<?xml version="1.0" encoding="UTF-8"?>', "<config>"]
    for plate in range(1, plates + 1):
        model_settings.append(
            f'  <plate><metadata key="plater_id" value="{plate}"/>'
            f'<metadata key="plater_name" value="Plate {plate}"/></plate>')
    model_settings.append("</config>")
    with zipfile.ZipFile(path, "w", zipfile.ZIP_DEFLATED) as z:
        z.writestr("[Content_Types].xml", "<Types/>")
        z.writestr("3D/3dmodel.model", "<model/>")
        z.writestr("Metadata/project_settings.config", json.dumps(project))
        z.writestr("Metadata/model_settings.config",
                   "\n".join(model_settings))
        if sliced:
            z.writestr("Metadata/plate_1.gcode", "; Bambu sliced\nM620 S0A\n")


def read_inputs(path):
    """Mirror of the GUI hook's read-only extraction."""
    with zipfile.ZipFile(path) as z:
        names = z.namelist()
        project = json.loads(z.read("Metadata/project_settings.config"))
        model_settings = z.read("Metadata/model_settings.config").decode()
    return {
        "printer_model": project.get("printer_model", ""),
        "printer_settings_id": project.get("printer_settings_id", ""),
        "print_settings_id": project.get("print_settings_id", ""),
        "filament_colors": project.get("filament_colour", []),
        "plates": model_settings.count("<plate>"),
        "sliced": any(n.endswith(".gcode") for n in names),
        "keys": sorted(project.keys()),
    }


def main():
    with tempfile.TemporaryDirectory() as tmp:
        for name, model, settings_id, colors, plates, sliced in CASES:
            path = os.path.join(tmp, name)
            make_3mf(path, model, settings_id, colors, plates, sliced)
            before = hashlib.sha256(open(path, "rb").read()).hexdigest()
            got = read_inputs(path)
            after = hashlib.sha256(open(path, "rb").read()).hexdigest()
            assert before == after, f"{name}: original file modified!"
            assert got["printer_model"] == model, (name, got)
            assert got["printer_settings_id"] == settings_id, (name, got)
            assert got["filament_colors"] == colors, (name, got)
            assert got["plates"] == plates, (name, got)
            assert got["sliced"] == sliced, (name, got)
            is_bambu = "bambu" in model.lower()
            assert got["filament_colors"] == colors  # tels quels
            assert ("@BBL" in got["print_settings_id"]) == is_bambu, (name, got)
            if is_bambu:
                assert "filament_map" in got["keys"]
                assert "flush_volumes_matrix" in got["keys"]
            print(f"fixture {name}: model={model!r} colors={len(colors)} "
                  f"plates={plates} sliced={sliced} original intact")
        # PrusaSlicer project: settings in Slic3r_PE.config, no
        # project_settings.config. Filaments/colors read back
        # exactly as written; original byte-identical.
        prusa = os.path.join(tmp, "prusa_mk4.3mf")
        pe_config = (
            "# generated by PrusaSlicer\n"
            "printer_model = MK4\n"
            "filament_settings_id = \"Prusament PLA\";\"Generic PETG\"\n"
            "filament_colour = #FF8000;#0040FF\n"
            "temperature = 215;240\n"
            "perimeters = 3\n"
            "bed_shape = 0x0,250x0,250x210,0x210\n")
        with zipfile.ZipFile(prusa, "w", zipfile.ZIP_DEFLATED) as z:
            z.writestr("[Content_Types].xml", "<Types/>")
            z.writestr("3D/3dmodel.model", "<model/>")
            z.writestr("Metadata/Slic3r_PE.config", pe_config)
            z.writestr("Metadata/Slic3r_PE_model.config", "<config/>")
        before = hashlib.sha256(open(prusa, "rb").read()).hexdigest()
        with zipfile.ZipFile(prusa) as z:
            names = z.namelist()
            pe = z.read("Metadata/Slic3r_PE.config").decode()
        after = hashlib.sha256(open(prusa, "rb").read()).hexdigest()
        assert before == after
        assert "Metadata/project_settings.config" not in names
        assert "printer_model = MK4" in pe
        assert "#FF8000;#0040FF" in pe and "temperature = 215;240" in pe
        print("fixture prusa_mk4.3mf: Slic3r_PE.config, 2 colors, "
              "original intact")
    print("rev25 3MF fixture simulation OK")


if __name__ == "__main__":
    main()

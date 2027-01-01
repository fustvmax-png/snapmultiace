#!/usr/bin/env python3
"""Rev37 Mac: workflow preparation checks (offline, nothing built
or published here). The Mac build reuses the exact rev37 code
(base rev36, MakerWorld page removed, foreign-3MF converter kept):
multiace.patch must stay byte-identical to the Windows one, the
Mac workflow only adds checked rewrites + packaging, uploads
artifacts only, and says clearly it is untested on a real Mac.
"""
import pathlib
import sys

ROOT = pathlib.Path(__file__).resolve().parent.parent
wf = (ROOT / ".github/workflows/build-macos.yml").read_text()
win = (ROOT / ".github/workflows/build-windows.yml").read_text()
patch = (ROOT / "multiace.patch").read_text()


def check(cond, msg):
    if not cond:
        print("FAIL:", msg)
        sys.exit(1)


# --- Nothing published: manual dispatch, read-only, artifacts only ---
check("workflow_dispatch:" in wf, "manual dispatch only")
check("push:" not in wf and "pull_request:" not in wf,
      "no automatic trigger")
check("permissions:\n  contents: read" in wf, "read-only permissions")
for needle in ["gh release", "action-gh-release", "contents: write",
               "git tag", "git push"]:
    check(needle not in wf, f"publishing step present: {needle}")
check("upload-artifact" in wf, "artifact upload present")
check("NOT tested on a real Mac" in wf, "untested-on-real-Mac stated")
check("right-click" in wf and "Gatekeeper" in wf,
      "Gatekeeper first-launch note")
check("ad-hoc" in wf.lower() and "notarization" in wf,
      "ad-hoc signature, no notarization stated")

# --- Same base as Windows rev37 ---
check("repository: Snapmaker/OrcaSlicer" in wf and "ref: v2.4.3" in wf,
      "Snapmaker Orca v2.4.3 base")
check("git -C snap-src apply --check ../overlay-repo/multiace.patch" in wf,
      "same patch applied with check")
check("kCurrentRev = 37" in
      (ROOT / "overlay/src/libslic3r/MultiAceUpdate.hpp").read_text(),
      "rev37 identity")

# --- MakerWorld gone, converter kept (also in the workflow audit) ---
check(not (ROOT / "overlay/src/libslic3r/MultiAceMakerWorld.hpp").exists(),
      "MakerWorld header deleted")
check((ROOT / "overlay/src/libslic3r/MultiAceConvert3mf.hpp").exists(),
      "converter header kept")
check("MultiAceConvert3mf.hpp" in patch and
      "multiace_convert_foreign_3mf" in patch, "converter in patch")
check("makerworld.com" not in patch, "no MakerWorld URL in patch")
check("makerworld" in wf.lower() and "MakerWorld leftover" in wf,
      "workflow audits MakerWorld absence in bundle")

# --- Mac build shape: both archs, separate DMGs, bundled python ---
check("runs-on: macos-15" in wf, "macos runner")
check("arch: [arm64, x86_64]" in wf, "arm64 + x86_64 matrix")
check("./build_release_macos.sh -dx" in wf, "deps build step")
check("./build_release_macos.sh -sx" in wf, "slicer build step")
check("SnapMultiACE-rev37_Mac_${{ matrix.arch }}.dmg" in wf,
      "per-arch rev37 DMG name")
check("hdiutil create" in wf and "codesign --force --deep --sign -" in wf,
      "DMG + ad-hoc sign")
check("python-build-standalone" in wf and "apple-darwin" in wf,
      "bundled per-arch Python")
check("/usr/bin/python3" in wf, "system python fallback wrapper")

# --- Checked Mac rewrites, Windows patch untouched ---
check('res_dir / "multiace" / "python" / "python.exe"' in patch,
      "patch still carries the Windows python path (unchanged)")
check('res_dir / "multiace" / "python" / "bin" / "python3"' in wf,
      "workflow rewrites python path for Mac")
check("wxEXEC_HIDE_CONSOLE" in wf and "hide-console" in wf,
      "workflow drops Windows console flag with count check")
check("anchor not found" in wf, "identity anchors fail loud")

# --- Windows workflow still present and unchanged in shape ---
check("runs-on: windows-2022" in win, "windows workflow kept")

print("test_mac_workflow: OK")

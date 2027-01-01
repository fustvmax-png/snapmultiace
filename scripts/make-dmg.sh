#!/bin/bash
# SnapMultiACE rev37 macOS DMG packaging. Usage: make-dmg.sh <app> <arch>
# Extracted from the build workflow so it can be tested in isolation
# (test-dmg-packaging.yml) before a full slicer rebuild.
set -euo pipefail
set -x
APP_IN="$1"
ARCH="$2"
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
test -d "$APP_IN"
rm -rf dmg-root SnapMultiACE.iconset
mkdir -p dmg-root
# ditto preserves the bundle structure/symlinks (cp -R may follow links).
ditto "$APP_IN" dmg-root/SnapMultiACE.app
app=dmg-root/SnapMultiACE.app
/usr/libexec/PlistBuddy -c 'Set :CFBundleName SnapMultiACE' "$app/Contents/Info.plist" || true
/usr/libexec/PlistBuddy -c 'Add :CFBundleDisplayName string SnapMultiACE' "$app/Contents/Info.plist" 2>/dev/null || /usr/libexec/PlistBuddy -c 'Set :CFBundleDisplayName SnapMultiACE' "$app/Contents/Info.plist"
iconset=SnapMultiACE.iconset
mkdir -p "$iconset"
src="$ROOT/overlay/resources/images/SnapMultiACE.png"
test -f "$src"
for size in 16 32 64 128 256; do
  sips -z $size $size "$src" --out "$iconset/icon_${size}x${size}.png" >/dev/null
done
cp "$iconset/icon_32x32.png" "$iconset/icon_16x16@2x.png"
cp "$iconset/icon_64x64.png" "$iconset/icon_32x32@2x.png"
cp "$iconset/icon_256x256.png" "$iconset/icon_128x128@2x.png"
iconutil -c icns "$iconset" -o "$app/Contents/Resources/SnapMultiACE.icns"
/usr/libexec/PlistBuddy -c 'Set :CFBundleIconFile SnapMultiACE.icns' "$app/Contents/Info.plist" || /usr/libexec/PlistBuddy -c 'Add :CFBundleIconFile string SnapMultiACE.icns' "$app/Contents/Info.plist"
# codesign rejects symlinks pointing outside the bundle (bundled
# Python): replace absolute/escaping links by copies (files AND
# directories), drop broken ones. Internal relative links stay.
python3 - "$app" <<'PY'
import os, shutil, sys
app = os.path.abspath(sys.argv[1])
for root, dirs, files in os.walk(app):
    for name in list(dirs) + files:
        path = os.path.join(root, name)
        if not os.path.islink(path):
            continue
        tgt = os.readlink(path)
        resolved = tgt if os.path.isabs(tgt) else os.path.normpath(os.path.join(root, tgt))
        if os.path.isabs(tgt) or not (resolved == app or resolved.startswith(app + os.sep)):
            print('fixing symlink', path, '->', tgt)
            os.unlink(path)
            if name in dirs:
                dirs.remove(name)
            if os.path.isdir(resolved):
                shutil.copytree(resolved, path, symlinks=False)
            elif os.path.isfile(resolved):
                shutil.copy2(resolved, path)
            else:
                print('dropping broken symlink', path)
PY
# Finder/resource-fork detritus makes codesign fail outright.
xattr -cr "$app" || true
df -hI /
du -sh "$app" dmg-root
# Ad-hoc signature only (no paid Apple Developer account, no
# notarization): Gatekeeper warns, right-click > Open.
codesign --force --deep --sign - "$app"
codesign --verify --deep --strict --verbose=2 "$app"
ln -sfn /Applications dmg-root/Applications
cp "$ROOT/README-MULTIACE.md" "$ROOT/NOTICE-MULTIACE.md" dmg-root/
cat > dmg-root/LISEZ-MOI-MAC.txt <<'EOF'
SnapMultiACE rev37 - version Mac de TEST, non officielle,
pas encore testee sur un vrai Mac. Base Snapmaker Orca 2.4.3,
memes modifications que Windows rev37, compatible avec ou
sans ACE, aucun systeme de buses ajoute.
Glissez SnapMultiACE.app dans Applications.
Premier lancement : clic droit sur l'application > Ouvrir
(pas de signature Apple payante, macOS avertit, c'est normal).
Configurez votre propre imprimante Snapmaker U1.
Mise a jour automatique : Windows seulement pour l'instant.

SnapMultiACE rev37 - Mac TEST build, unofficial, not yet
tested on a real Mac. Same changes as Windows rev37, works
with or without ACE, no nozzle system added. Drag
SnapMultiACE.app into Applications. First launch:
right-click the app > Open (no paid Apple signature,
macOS warns, this is expected). Configure your own
Snapmaker U1 printer. Automatic update: Windows only.
EOF
dmg="SnapMultiACE-rev37_Mac_${ARCH}.dmg"
for i in 1 2 3; do
  if hdiutil create -volname 'SnapMultiACE rev37' -srcfolder dmg-root -ov -format UDZO "$dmg"; then
    break
  fi
  echo "hdiutil retry $i"
  sleep 10
done
test -s "$dmg"
hdiutil verify "$dmg"
shasum -a 256 "$dmg" > "SHA256SUMS-${ARCH}.txt"
cat "SHA256SUMS-${ARCH}.txt"
ls -lh "$dmg"

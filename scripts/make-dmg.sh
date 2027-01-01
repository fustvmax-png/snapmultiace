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
import os, shutil, stat, sys
app = os.path.abspath(sys.argv[1])
# copy2/copystat also copies BSD file flags: copying a symlink target
# that lives in a SIP-protected system dir (e.g. /usr/bin/true) then
# dies with 'PermissionError: [Errno 1] Operation not permitted' in
# chflags. Copy data + permission bits only, never flags/xattrs.
def copy_file(src, dst):
    shutil.copyfile(src, dst)
    try:
        os.chmod(dst, stat.S_IMODE(os.stat(src).st_mode))
    except OSError:
        pass
def copy_tree(src, dst):
    os.makedirs(dst)
    for entry in os.scandir(src):
        target = os.path.join(dst, entry.name)
        try:
            if entry.is_dir(follow_symlinks=True):
                copy_tree(entry.path, target)
            elif entry.is_file(follow_symlinks=True):
                copy_file(entry.path, target)
        except OSError as exc:
            print('skipping unreadable entry', entry.path, exc)
    try:
        os.chmod(dst, stat.S_IMODE(os.stat(src).st_mode))
    except OSError:
        pass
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
                copy_tree(resolved, path)
            elif os.path.isfile(resolved):
                copy_file(resolved, path)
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
ln -s /Applications dmg-root/Applications
hdiutil create -volname "SnapMultiACE rev37" -srcfolder dmg-root -ov -format UDZO "SnapMultiACE-rev37_Mac_${ARCH}.dmg"
ls -lh "SnapMultiACE-rev37_Mac_${ARCH}.dmg"




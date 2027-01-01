#!/bin/sh
# bundle.sh OUT.app rogue3d rogue-core [libraylib.dylib]   put the pieces of the Mac app in place
set -e
app="$1"; here="$(cd "$(dirname "$0")/.." && pwd)"
case "$app" in *.app) ;; *) echo "usage: bundle.sh Name.app rogue3d rogue-core [dylib]" >&2; exit 2;; esac
ver=$(sed -n 's/^#define GAME_VERSION "\(.*\)"/\1/p' "$here/src/game.h")
mkdir -p "$app/Contents/MacOS" "$app/Contents/Resources/licenses"
cp "$2" "$app/Contents/MacOS/rogue3d"; cp "$3" "$app/Contents/MacOS/rogue-core"
if [ -n "$4" ]; then mkdir -p "$app/Contents/Frameworks"; cp "$4" "$app/Contents/Frameworks/libraylib.600.dylib"; fi
cp -R "$here/assets" "$app/Contents/Resources/"
cp "$here"/licenses/*.txt "$app/Contents/Resources/licenses/"
cp "$here/packaging/rogue.icns" "$app/Contents/Resources/rogue.icns"
sed "s/@VERSION@/$ver/g" "$here/packaging/Info.plist" > "$app/Contents/Info.plist"
printf 'APPL????' > "$app/Contents/PkgInfo"

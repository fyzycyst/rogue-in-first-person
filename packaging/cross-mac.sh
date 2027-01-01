#!/bin/bash
# cross-mac.sh OUTDIR libraylib.dylib rcodesign
# Builds the Apple Silicon app on a Linux machine with zig (pip install ziglang), a ready-made
# raylib 6.0 dylib (from the PyPI package raylib_dynamic) and rcodesign for the ad hoc signature.
# On a Mac none of this is needed: "make app" does everything with Apple's own tools.
set -e
out="$1"; lib="$2"; rcs="$3"; here="$(cd "$(dirname "$0")/.." && pwd)"; cd "$here"
test -n "$out" -a -f "$lib" -a -x "$rcs"
zcc="python3 -m ziglang cc -target aarch64-macos.11.0"; b="$out/obj"; mkdir -p "$b" "$out/lib"; cp "$lib" "$out/lib/libraylib.dylib"
make -s -f Makefile.core B="$b" EXTRA=-fno-sanitize=undefined CC="$zcc" "$b/rogue-core"
for f in src/*.c; do $zcc -std=gnu99 -O2 -w -fno-sanitize=undefined -Ithird_party/raylib/src -Isrc -c "$f" -o "$b/$(basename "$f" .c).o"; done
$zcc -o "$b/rogue3d" $(for f in src/*.c; do echo "$b/$(basename "$f" .c).o"; done) -L"$out/lib" -lraylib -Wl,-rpath,@executable_path/../Frameworks
app="$out/$(date +%Y%m%d%H%M%S)/Rogue in First Person.app"; mkdir -p "$(dirname "$app")"
sh packaging/bundle.sh "$app" "$b/rogue3d" "$b/rogue-core" "$lib"
"$rcs" sign "$app" >"$out/sign.log" 2>&1 || { cat "$out/sign.log"; exit 1; }
echo "$app"

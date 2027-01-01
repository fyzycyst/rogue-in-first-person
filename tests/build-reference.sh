#!/bin/sh
# Builds the unmodified terminal game against real ncurses, for the fidelity tests.
#   build-reference.sh UPSTREAM_SOURCE_DIR OUT_DIR
# UPSTREAM_SOURCE_DIR: https://github.com/BenjiWiebe/rogue at commit
# fbaf8978f59fe41db1d429ba1549313309cd32c4 (Rogue 5.4.5a from rogueforge.net, with Fedora's patches).
# The only additions are compiler flags: wrapping integer overflow, zeroed locals (the
# original reads an unset local in do_chase, so its behaviour there depends on the
# compiler), and a curses.h that lets main.c see inside WINDOW, as it did in the 1980s.
# A second build turns on Rogue's own wizard mode so the tests can reach the deep levels.
set -e
here=$(cd "$(dirname "$0")" && pwd); src=$1; out=$2
mkdir -p "$out/inc"
sed 's/^#define NCURSES_OPAQUE  .*/#define NCURSES_OPAQUE 0/' /usr/include/curses.h > "$out/inc/curses.h"
for v in plain wizard; do
  mkdir -p "$out/$v"; cp -r "$src"/. "$out/$v"/
  f="-g -O1 -fwrapv -ftrivial-auto-var-init=zero -w -std=gnu99 -I$out/inc"
  [ $v = wizard ] && f="$f -DMASTER '-DPASSWD=\"mTjiNWQtD8dbw\"'"
  (cd "$out/$v" && ./configure >/dev/null && make CFLAGS="$f" >/dev/null 2>&1)
  ls "$out/$v/rogue"
done
cc -shared -fPIC -w -o "$out/refshim.so" "$here/refshim.c"

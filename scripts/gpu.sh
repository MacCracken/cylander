#!/usr/bin/env bash
# gpu.sh — the window for the graphics card, src/gpu.cyr, without a card: its suite, linked with C's library and run through
# libwayland-client. Needs cc, wayland-scanner, libwayland-client and wayland-protocols; without them it says SKIP. Nothing
# of the user's own desktop is touched.
#
#   gpu.sh [build|run]      one half of it; both without a word
set -euo pipefail
cd "$(dirname "$0")/.."
B=build/gpu
if [ "${1:-}" = run ]; then
    [ -x $B/suite ] || { echo "SKIP: gpu (not built)"; exit 0; }
    exec timeout 60 $B/suite
fi
rm -f $B/suite
for need in cc wayland-scanner pkg-config objcopy; do
    command -v $need > /dev/null || { echo "SKIP: gpu (no $need)"; exit 0; }
done
pkg-config --exists wayland-client wayland-protocols || { echo "SKIP: gpu (no libwayland-client or wayland-protocols)"; exit 0; }
mkdir -p $B
P=$(pkg-config --variable=pkgdatadir wayland-protocols)
gen() { wayland-scanner client-header "$P/$1" "$B/$2.h"; wayland-scanner private-code "$P/$1" "$B/$2.c"; }
gen stable/xdg-shell/xdg-shell.xml xdg-shell
gen unstable/xdg-decoration/xdg-decoration-unstable-v1.xml xdg-decoration
gen staging/cursor-shape/cursor-shape-v1.xml cursor-shape
gen unstable/pointer-constraints/pointer-constraints-unstable-v1.xml pointer-constraints
gen unstable/relative-pointer/relative-pointer-unstable-v1.xml relative-pointer
# cursor-shape names an interface of the tablet protocol
if [ -e "$P/stable/tablet/tablet-v2.xml" ]; then gen stable/tablet/tablet-v2.xml tablet
else gen unstable/tablet/tablet-unstable-v2.xml tablet; fi

rm -f $B/suite.o
cyrius build tests/gpu.cyr $B/suite.o > $B/build.log 2>&1 || { cat $B/build.log; exit 1; }
if grep -E "^(warning|error)" $B/build.log; then exit 1; fi
# These have the names of functions in C's library.
objcopy -L memcpy -L memset -L memmove -L memchr -L strlen -L strchr -L strstr -L atoi -L getenv $B/suite.o
# libwayland-client is linked for start.c only: the suite has to find it by itself, as in a program of mabda's.
cc -std=gnu17 -O1 -w -DFACES -I$B -o $B/suite tests/libwayland/start.c $B/suite.o $B/*.c $(pkg-config --cflags --libs wayland-client)
[ "${1:-}" = build ] || timeout 60 $B/suite

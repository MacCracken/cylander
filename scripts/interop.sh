#!/usr/bin/env bash
# interop.sh — the demo against a desktop made of libwayland-server, which checks every request itself, and the same with the
# window for the graphics card: both have to say the same. Needs cc, wayland-scanner, libwayland and wayland-protocols;
# without them it says SKIP. Nothing of the user's own desktop is touched: the socket is in a directory of its own.
set -euo pipefail
cd "$(dirname "$0")/.."
for need in cc wayland-scanner pkg-config objcopy; do
    command -v $need > /dev/null || { echo "SKIP: interop (no $need)"; exit 0; }
done
pkg-config --exists wayland-server wayland-client wayland-protocols || { echo "SKIP: interop (no libwayland or wayland-protocols)"; exit 0; }
B=build/interop
mkdir -p $B
P=$(pkg-config --variable=pkgdatadir wayland-protocols)
gen() { wayland-scanner server-header "$P/$1" "$B/$2.h"; wayland-scanner private-code "$P/$1" "$B/$2.c"; }
gen stable/xdg-shell/xdg-shell.xml xdg-shell
gen unstable/xdg-decoration/xdg-decoration-unstable-v1.xml xdg-decoration
gen staging/cursor-shape/cursor-shape-v1.xml cursor-shape
gen unstable/pointer-constraints/pointer-constraints-unstable-v1.xml pointer-constraints
gen unstable/relative-pointer/relative-pointer-unstable-v1.xml relative-pointer
# cursor-shape names an interface of the tablet protocol
if [ -e "$P/stable/tablet/tablet-v2.xml" ]; then gen stable/tablet/tablet-v2.xml tablet
else gen unstable/tablet/tablet-unstable-v2.xml tablet; fi
cc -std=gnu17 -O1 -w -I$B -o $B/desk tests/libwayland/desk.c $B/*.c $(pkg-config --cflags --libs wayland-server)
cyrius build programs/demo.cyr build/demo > /dev/null 2>&1
rm -f $B/card.o
cyrius build tests/card.cyr $B/card.o > $B/card.log 2>&1 || { cat $B/card.log; exit 1; }
objcopy -L memcpy -L memset -L memmove -L memchr -L strlen -L strchr -L strstr -L atoi -L getenv $B/card.o
cc -std=gnu17 -O1 -w -o $B/card tests/libwayland/start.c $B/card.o $(pkg-config --cflags --libs wayland-client)

# seat, compositor, bare; then what the desktop has to say; then the program
RUN=$(mktemp -d)
chmod 700 "$RUN"
trap 'rm -rf "$RUN"' EXIT
try() {
    local name="$1-$2-$3-$(basename "$6")" socket="d$1$2$3$(basename "$6")"
    env -u WAYLAND_DISPLAY -u WAYLAND_SOCKET XDG_RUNTIME_DIR="$RUN" $B/desk "$socket" "$B/frame-$name.ppm" "$1" "$2" "$3" > "$B/desk-$name.txt" 2>&1 &
    local desk=$!
    for _ in $(seq 100); do [ -S "$RUN/$socket" ] && break; sleep 0.02; done
    env -u SETU_SOCKET -u WAYLAND_SOCKET XDG_RUNTIME_DIR="$RUN" WAYLAND_DISPLAY="$socket" timeout 12 "$6" 40 > "$B/demo-$name.txt" 2> "$B/err-$name.txt" || true
    wait $desk || true
    if ! grep -q "$4" "$B/desk-$name.txt" || ! grep -q "$5" "$B/desk-$name.txt" || ! grep -q "demo: .* frames of 640 by 360" "$B/demo-$name.txt" \
        || ! grep -q 'copied "200 135" as 3 types by serial 777, pasted 6 bytes' "$B/desk-$name.txt" \
        || ! grep -q "resize code 0 value 0 mods 0 at 800,450" "$B/demo-$name.txt" \
        || { [ "$3" = 0 ] && ! grep -q "relative code 0 value 0 mods 0 at 1280,-640" "$B/demo-$name.txt"; } \
        || ! grep -q "pasted 400 60" "$B/demo-$name.txt"; then
        echo "FAIL: interop, $(basename "$6"), seat $1, compositor $2, bare $3"; cat "$B/desk-$name.txt" "$B/demo-$name.txt" "$B/err-$name.txt"; return 1
    fi
}
both() {
    try "$@" build/demo & local one=$!
    try "$@" $B/card || { wait $one; return 1; }
    wait $one || return 1
    diff "$B/demo-$1-$2-$3-demo.txt" "$B/demo-$1-$2-$3-card.txt" || { echo "FAIL: interop, the two windows differ, seat $1, compositor $2, bare $3"; return 1; }
    echo "  interop, both windows alike, seat $1, compositor $2, bare $3: ok"
}
both 9 6 0 "resized 1 pongs 1 shapes 1 cursors 1" "held 1 left 0 full 1 back 1" & A=$!
both 5 4 1 "resized 1 pongs 1 shapes 0 cursors 1" "held 0 left 0 full 1 back 1" & C=$!
both 1 1 1 "resized 1 pongs 1 shapes 0 cursors 1" "held 0 left 0 full 1 back 1" & D=$!
both 5 4 0 "resized 1 pongs 1 shapes 1 cursors 1" "held 1 left 0 full 1 back 1" & E=$!
bad=0
for p in $A $C $D $E; do wait $p || bad=1; done
exit $bad

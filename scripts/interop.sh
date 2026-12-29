#!/usr/bin/env bash
# interop.sh — the demo against a desktop made of libwayland-server, which checks every request itself. Needs cc,
# wayland-scanner, libwayland-server and wayland-protocols; without them it says SKIP. Nothing of the user's own desktop
# is touched: the socket is in a directory of its own.
set -euo pipefail
cd "$(dirname "$0")/.."
for need in cc wayland-scanner pkg-config; do
    command -v $need > /dev/null || { echo "SKIP: interop (no $need)"; exit 0; }
done
pkg-config --exists wayland-server wayland-protocols || { echo "SKIP: interop (no libwayland-server or wayland-protocols)"; exit 0; }
B=build/interop
mkdir -p $B
P=$(pkg-config --variable=pkgdatadir wayland-protocols)
gen() { wayland-scanner server-header "$P/$1" "$B/$2.h"; wayland-scanner private-code "$P/$1" "$B/$2.c"; }
gen stable/xdg-shell/xdg-shell.xml xdg-shell
gen unstable/xdg-decoration/xdg-decoration-unstable-v1.xml xdg-decoration
gen staging/cursor-shape/cursor-shape-v1.xml cursor-shape
# cursor-shape names an interface of the tablet protocol
if [ -e "$P/stable/tablet/tablet-v2.xml" ]; then gen stable/tablet/tablet-v2.xml tablet
else gen unstable/tablet/tablet-unstable-v2.xml tablet; fi
cc -std=gnu17 -O1 -w -I$B -o $B/desk tests/libwayland/desk.c $B/*.c $(pkg-config --cflags --libs wayland-server)
cyrius build programs/demo.cyr build/demo > /dev/null 2>&1

# seat, compositor, bare; then what the desktop has to say
RUN=$(mktemp -d)
chmod 700 "$RUN"
trap 'rm -rf "$RUN"' EXIT
try() {
    env -u WAYLAND_DISPLAY -u WAYLAND_SOCKET XDG_RUNTIME_DIR="$RUN" $B/desk "d$1$2$3" "$B/frame-$1-$2-$3.ppm" "$1" "$2" "$3" > "$B/desk-$1-$2-$3.txt" 2>&1 &
    local desk=$!
    for _ in $(seq 100); do [ -S "$RUN/d$1$2$3" ] && break; sleep 0.02; done
    env -u SETU_SOCKET -u WAYLAND_SOCKET XDG_RUNTIME_DIR="$RUN" WAYLAND_DISPLAY="d$1$2$3" timeout 12 build/demo 40 > "$B/demo-$1-$2-$3.txt" 2>&1 || true
    wait $desk || true
    if ! grep -q "$4" "$B/desk-$1-$2-$3.txt" || ! grep -q "demo: .* frames of 640 by 360" "$B/demo-$1-$2-$3.txt" \
        || ! grep -q 'copied "200 135" as 3 types by serial 777, pasted 6 bytes' "$B/desk-$1-$2-$3.txt" \
        || ! grep -q "pasted 400 60" "$B/demo-$1-$2-$3.txt"; then
        echo "FAIL: interop, seat $1, compositor $2, bare $3"; cat "$B/desk-$1-$2-$3.txt" "$B/demo-$1-$2-$3.txt"; return 1
    fi
    echo "  interop, seat $1, compositor $2, bare $3: ok"
}
try 9 6 0 "resized 1 pongs 1 shapes 1 cursors 0" & A=$!
try 5 4 1 "resized 1 pongs 1 shapes 0 cursors 1" & C=$!
try 1 1 1 "resized 1 pongs 1 shapes 0 cursors 1" & D=$!
bad=0
for p in $A $C $D; do wait $p || bad=1; done
exit $bad

#!/usr/bin/env bash
# gpu-demo.sh — puts programs/gpu.cyr together, as every program that draws by mabda is: an object, linked with mabda's C
# starter and its graphics library, wgpu-native. Needs cc, objcopy and git, and mabda beside this folder, or where $MABDA
# says, with its library (mabda's deps/fetch-wgpu.sh). With --check the object is made and nothing linked, and the
# library is not needed.
#
#   scripts/gpu-demo.sh && build/gpu-demo [frames]
set -euo pipefail
cd "$(dirname "$0")/.."
TAG=4.5.4
MABDA=${MABDA:-../mabda}
B=build/mabda
mkdir -p $B
git -C "$MABDA" cat-file -e "$TAG^{commit}" 2> /dev/null || { echo "gpu-demo.sh: no mabda $TAG in $MABDA" >&2; exit 2; }
git -C "$MABDA" show "$TAG:dist/mabda.cyr" > $B/mabda.cyr
rm -f $B/demo.o
cyrius build programs/gpu.cyr $B/demo.o > $B/demo.log 2>&1 || { cat $B/demo.log >&2; exit 1; }
[ "${1:-}" != "--check" ] || exit 0
WGPU="$MABDA/deps/wgpu-native"
[ -f "$WGPU/lib/libwgpu_native.a" ] || { echo "gpu-demo.sh: no $WGPU/lib/libwgpu_native.a: mabda's deps/fetch-wgpu.sh gets it" >&2; exit 2; }
git -C "$MABDA" show "$TAG:deps/wgpu_main.c" > $B/wgpu_main.c
cc -O2 -I"$MABDA/deps" -I"$WGPU/include" -c $B/wgpu_main.c -o $B/starter.o
# These have the names of functions in C's library, which the graphics library calls.
objcopy -L memcpy -L memset -L memmove -L memchr -L strlen -L strchr -L strstr -L memeq -L atoi -L getenv -L print_num \
    -L println $B/demo.o
cc $B/starter.o $B/demo.o "$WGPU/lib/libwgpu_native.a" -lpthread -ldl -lm -o build/gpu-demo

#!/usr/bin/env bash
# gates.sh — every check of cylander: format, lint, vet, the bundles, the builds, the suites on x86_64 and aarch64, the
# window for the graphics card through libwayland, and both windows against libwayland's own desktop. A check whose program is
# missing on this machine is SKIPped by name.
set -u
cd "$(dirname "$0")/.." || exit 2
OUT=build/gates
rm -rf "$OUT"
mkdir -p "$OUT"
FAILED=0
fail() { echo "FAILED: $1"; FAILED=1; }
SUITES="keys wayland setu clipboard bundles"

cyrius deps --verify > "$OUT/deps.log" 2>&1 || fail "deps --verify"
cyrius fmt --check src/*.cyr programs/*.cyr tests/*.cyr tests/*.tcyr > "$OUT/fmt.log" 2>&1 || fail "fmt: $(tail -3 "$OUT/fmt.log")"
cyrius lint src/*.cyr programs/*.cyr tests/*.cyr tests/*.tcyr > "$OUT/lint.log" 2>&1
grep -q "warn line" "$OUT/lint.log" && fail "lint: $(grep -c 'warn line' "$OUT/lint.log") warnings"
cyrius vet programs/smoke.cyr > "$OUT/vet.log" 2>&1 || fail "vet"
cyrius distlib --all --check > "$OUT/dist.log" 2>&1 || fail "dist/ is not of these sources: cyrius distlib --all"

# One after another: they share lib/ and build/.
build() { # build <source> <output> [flag]
    rm -f "$2"
    cyrius build ${3:-} "$1" "$2" > "$OUT/build.log" 2>&1 || fail "build $2"
    grep -E "^(warning|error)" "$OUT/build.log" && fail "warnings in $2"
}
build programs/smoke.cyr build/smoke
build programs/demo.cyr build/demo
build programs/demo.cyr build/demo-agnos --agnos
# A program that does not ask for the other window has nothing of it: no library beside it, and not a word of libwayland.
grep -aq -e "wl_proxy" -e "libwayland" build/demo && fail "build/demo has something of libwayland"
readelf -d build/demo 2> /dev/null | grep -q NEEDED && fail "build/demo needs a library"
for s in $SUITES; do
    build "tests/$s.tcyr" "build/t-$s"
    build "tests/$s.tcyr" "build/ta-$s" --aarch64
done

bash scripts/gpu.sh build > "$OUT/gpu-build.log" 2>&1 || { fail "gpu, the build"; tail -5 "$OUT/gpu-build.log"; }

# The suites are at the mercy of the clock, so the two targets go one after the other. Those of one target at once.
run() { # run <prefix> <name> [runner]
    for s in $SUITES; do
        ( timeout 60 ${3:-} "build/$1-$s" > "$OUT/$1-$s.log" 2>&1; echo $? > "$OUT/$1-$s.rc" ) &
    done
    wait
    for s in $SUITES; do
        echo "$2 $s: $(grep passed "$OUT/$1-$s.log")"
        [ "$(cat "$OUT/$1-$s.rc")" = 0 ] || { fail "$2 $s"; grep FAIL "$OUT/$1-$s.log" | head -5; }
    done
}
# The one of the other window waits for most of its time, and so goes beside them.
( bash scripts/gpu.sh run > "$OUT/gpu.log" 2>&1; echo $? > "$OUT/gpu.rc" ) &
run t x86_64
if command -v qemu-aarch64 > /dev/null; then run ta aarch64 qemu-aarch64; else echo "SKIP: aarch64 (no qemu-aarch64)"; fi
bash scripts/interop.sh || fail "interop"
echo "x86_64 gpu, through libwayland: $(grep -a -e passed -e SKIP "$OUT/gpu.log")"
[ "$(cat "$OUT/gpu.rc")" = 0 ] || { fail "gpu"; grep -a FAIL "$OUT/gpu.log" | head -5; }
# The example is of mabda's, which is not a dependency: it is compiled where there is one beside this folder.
if git -C "${MABDA:-../mabda}" rev-parse > /dev/null 2>&1; then
    bash scripts/gpu-demo.sh --check > "$OUT/gpu-demo.log" 2>&1 || { fail "programs/gpu.cyr"; tail -5 "$OUT/gpu-demo.log"; }
    # Only now: what it includes was not there before.
    cyrius lint programs/gpu.cyr 2>&1 | grep "warn line" && fail "lint: programs/gpu.cyr"
else echo "not compiled: programs/gpu.cyr (no mabda beside this folder)"; fi

[ $FAILED = 0 ] && echo "all gates passed"
exit $FAILED

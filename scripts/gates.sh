#!/usr/bin/env bash
# gates.sh — every check of cylander: format, lint, vet, the bundle, the builds, the suites on x86_64 and aarch64, and the
# demo against libwayland. A check whose program is missing on this machine is SKIPped by name.
set -u
cd "$(dirname "$0")/.." || exit 2
OUT=build/gates
rm -rf "$OUT"
mkdir -p "$OUT"
FAILED=0
fail() { echo "FAILED: $1"; FAILED=1; }
SUITES="keys wayland setu clipboard"

cyrius deps --verify > "$OUT/deps.log" 2>&1 || fail "deps --verify"
cyrius fmt --check src/*.cyr programs/*.cyr tests/*.cyr tests/*.tcyr > "$OUT/fmt.log" 2>&1 || fail "fmt: $(tail -3 "$OUT/fmt.log")"
cyrius lint src/*.cyr programs/*.cyr tests/*.cyr tests/*.tcyr > "$OUT/lint.log" 2>&1
grep -q "warn line" "$OUT/lint.log" && fail "lint: $(grep -c 'warn line' "$OUT/lint.log") warnings"
cyrius vet programs/smoke.cyr > "$OUT/vet.log" 2>&1 || fail "vet"
cyrius distlib --check > "$OUT/dist.log" 2>&1 || fail "dist/cylander.cyr is not of these sources: cyrius distlib"

# One after another: they share lib/ and build/.
build() { # build <source> <output> [flag]
    rm -f "$2"
    cyrius build ${3:-} "$1" "$2" > "$OUT/build.log" 2>&1 || fail "build $2"
    grep -E "^(warning|error)" "$OUT/build.log" && fail "warnings in $2"
}
build programs/smoke.cyr build/smoke
build programs/demo.cyr build/demo
build programs/demo.cyr build/demo-agnos --agnos
for s in $SUITES; do
    build "tests/$s.tcyr" "build/t-$s"
    build "tests/$s.tcyr" "build/ta-$s" --aarch64
done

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
run t x86_64
if command -v qemu-aarch64 > /dev/null; then run ta aarch64 qemu-aarch64; else echo "SKIP: aarch64 (no qemu-aarch64)"; fi
bash scripts/interop.sh || fail "interop"

[ $FAILED = 0 ] && echo "all gates passed"
exit $FAILED

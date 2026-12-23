#!/usr/bin/env bash
# Builds the sanitized fuzz harnesses (+ -standalone reproducers) and the normal-flags oracle.
# Universal is header-only, so the "project" is compiled into each harness with $SANITIZER_FLAGS.
set -euo pipefail
[ -n "${SOURCE_DATE_EPOCH:-}" ] || unset SOURCE_DATE_EPOCH
: "${SANITIZER_FLAGS=-fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer}"
: "${DEBUG_FLAGS:=-g -gdwarf-3}"
: "${CC:=clang}" ; : "${CXX:=clang++}" ; : "${LIB_FUZZING_ENGINE:=-fsanitize=fuzzer}"
: "${MAYHEM_JOBS:=$(nproc)}"
: "${COVERAGE_FLAGS=}"
export SANITIZER_FLAGS DEBUG_FLAGS CC CXX LIB_FUZZING_ENGINE MAYHEM_JOBS COVERAGE_FLAGS
: "${SRC:=/mayhem}"
cd "$SRC"

OUT="$SRC"
INC="-I$SRC/include/sw -I$SRC/include/sw/universal -I$SRC -I$SRC/tools/ucalc"
# Fuzzed library code needs SanCov even when SANITIZER_FLAGS is empty.
CXXFLAGS="-std=c++20 -O1 $SANITIZER_FLAGS -fsanitize=fuzzer-no-link $DEBUG_FLAGS $INC"

$CXX $SANITIZER_FLAGS $DEBUG_FLAGS -c mayhem/lsan_off.cc -o /tmp/lsan_off.o
$CC $SANITIZER_FLAGS $DEBUG_FLAGS -c "$STANDALONE_FUZZ_MAIN" -o /tmp/standalone_main.o

build_one() {
	local t="$1" extra=""
	# zfp's inv_lift<int/long> overflows signed ints by design on corrupt bitstreams (upstream zfp
	# uses unsigned arithmetic there); relax only that UBSan check, for this harness only.
	[ "$t" = fuzz_zfp ] && extra="-fno-sanitize=signed-integer-overflow"
	$CXX $CXXFLAGS $extra -c "mayhem/$t.cpp" -o "/tmp/$t.o"
	$CXX $SANITIZER_FLAGS $DEBUG_FLAGS "/tmp/$t.o" /tmp/lsan_off.o $LIB_FUZZING_ENGINE -o "$OUT/$t"
	$CXX $SANITIZER_FLAGS $DEBUG_FLAGS "/tmp/$t.o" /tmp/lsan_off.o /tmp/standalone_main.o -o "$OUT/$t-standalone"
}
pids=()
for t in fuzz_integer fuzz_parse fuzz_mcp fuzz_ucalc fuzz_zfp fuzz_dataloader; do
	build_one "$t" &
	pids+=($!)
done
rc=0
for p in "${pids[@]}"; do wait "$p" || rc=1; done
[ "$rc" -eq 0 ] || exit 1

# Test oracle: NORMAL flags, no sanitizers.
$CXX -std=c++20 -O1 $INC $COVERAGE_FLAGS mayhem/oracle.cpp -o "$OUT/universal_oracle"

# Upstream's own ctest suite (CI_LITE set, the one .github/workflows/cmake.yml runs), NORMAL flags, no
# sanitizers, assertions ON (Debug, never Release/-DNDEBUG). Built here so test.sh only runs it.
# Out of tree in build_ctest/ (gitignored by upstream's build_*/ rule). CMake takes $CC/$CXX.
cmake -S "$SRC" -B "$SRC/build_ctest" -G Ninja \
	-DCMAKE_BUILD_TYPE=Debug -DCMAKE_CXX_SCAN_FOR_MODULES=OFF \
	-DCMAKE_CXX_FLAGS_DEBUG="-O1" -DCMAKE_CXX_FLAGS="$COVERAGE_FLAGS" \
	-DUNIVERSAL_BUILD_CI_LITE=ON
cmake --build "$SRC/build_ctest" --parallel "$MAYHEM_JOBS"

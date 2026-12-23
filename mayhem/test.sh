#!/usr/bin/env bash
# Runs upstream's ctest suite (built by build.sh) plus the known-answer oracle.
set -uo pipefail
: "${SRC:=/mayhem}"
cd "$SRC"
emit_ctrf() {
  local tool="$1" passed="$2" failed="$3"
  local tests=$(( passed + failed ))
  cat > "${CTRF_REPORT:-$SRC/ctrf-report.json}" <<JSON
{"results":{"tool":{"name":"$tool"},"summary":{"tests":$tests,"passed":$passed,"failed":$failed,"pending":0,"skipped":0,"other":0}}}
JSON
  printf 'CTRF {"results":{"tool":{"name":"%s"},"summary":{"tests":%d,"passed":%d,"failed":%d,"pending":0,"skipped":0,"other":0}}}\n' "$tool" "$tests" "$passed" "$failed"
  [ "$failed" -eq 0 ]
}
# 1) upstream's ctest suite (built by build.sh with assertions on; CI_LITE set, all of it, no exclusions)
[ -f "$SRC/build_ctest/CTestTestfile.cmake" ] || { echo "build_ctest missing: build.sh bug" >&2; emit_ctrf cmake-ctest 0 1; exit 1; }
ctest_log=$(cd "$SRC/build_ctest" && ctest -j "${MAYHEM_JOBS:-$(nproc)}" --output-on-failure 2>&1)
printf '%s\n' "$ctest_log" | grep -E 'Failed|\*\*\*|tests passed' >&2
total=$(printf '%s\n' "$ctest_log" | sed -n 's/.*tests failed out of \([0-9]*\).*/\1/p')
nfail=$(printf '%s\n' "$ctest_log" | sed -n 's/.* \([0-9]*\) tests failed out of.*/\1/p')
if [ -z "$total" ] || [ "$total" -eq 0 ]; then echo "ctest ran no tests" >&2; emit_ctrf cmake-ctest 0 1; exit 1; fi
passed=$(( total - nfail )); failed=$nfail

# 2) the known-answer oracle, kept as an addition
[ -x "$SRC/universal_oracle" ] || { echo "universal_oracle missing: build.sh bug" >&2; emit_ctrf cmake-ctest "$passed" $(( failed + 1 )); exit 1; }
actual=$("$SRC/universal_oracle" 2>&1)
n=0
while IFS= read -r want; do
  n=$((n+1))
  got=$(printf '%s\n' "$actual" | sed -n "${n}p")
  if [ "$got" = "$want" ]; then passed=$((passed+1)); else failed=$((failed+1)); echo "oracle line $n: want '$want' got '$got'" >&2; fi
done < "$SRC/mayhem/oracle.expected"
emit_ctrf cmake-ctest "$passed" "$failed"

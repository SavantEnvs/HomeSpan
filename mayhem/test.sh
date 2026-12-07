#!/usr/bin/env bash
# mayhem/test.sh — run the TLV8 and HAP-server known-answer tests built by mayhem/build.sh
# (upstream ships no test suite).
set -uo pipefail
[ -n "${SOURCE_DATE_EPOCH:-}" ] || unset SOURCE_DATE_EPOCH
: "${SRC:=/mayhem}"
cd "$SRC"
emit_ctrf() {
  local tool="$1" passed="$2" failed="$3" skipped="${4:-0}" pending="${5:-0}" other="${6:-0}"
  local tests=$(( passed + failed + skipped + pending + other ))
  cat > "${CTRF_REPORT:-$SRC/ctrf-report.json}" <<JSON
{
  "results": {
    "tool": { "name": "$tool" },
    "summary": {
      "tests": $tests,
      "passed": $passed,
      "failed": $failed,
      "pending": $pending,
      "skipped": $skipped,
      "other": $other
    }
  }
}
JSON
  printf 'CTRF {"results":{"tool":{"name":"%s"},"summary":{"tests":%d,"passed":%d,"failed":%d,"pending":%d,"skipped":%d,"other":%d}}}\n' \
    "$tool" "$tests" "$passed" "$failed" "$pending" "$skipped" "$other"
  [ "$failed" -eq 0 ]
}

# each runner prints "PASS <name>"/"FAIL <name>" per check and "RESULT 0 failed" on success
declare -A expected=([tlv8_test]=17 [hap_test]=18)
passed=0; failed=0
for t in tlv8_test hap_test; do
  runner="$SRC/mayhem/build-tests/$t"
  if [ ! -x "$runner" ]; then echo "test.sh: $runner missing (run mayhem/build.sh)" >&2; failed=$((failed + expected[$t])); continue; fi
  out=$("$runner" 2>&1); rc=$?
  echo "$out"
  p=$(grep -c '^PASS ' <<<"$out"); f=$(grep -c '^FAIL ' <<<"$out")
  missing=$(( expected[$t] - p - f )); [ "$missing" -lt 0 ] && missing=0
  f=$(( f + missing ))
  { [ "$rc" -ne 0 ] || ! grep -q '^RESULT 0 failed$' <<<"$out"; } && [ "$f" -eq 0 ] && f=1
  passed=$((passed + p)); failed=$((failed + f))
done
emit_ctrf homespan-kat "$passed" "$failed"

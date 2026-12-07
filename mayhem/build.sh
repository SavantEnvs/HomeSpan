#!/usr/bin/env bash
# mayhem/build.sh — build HomeSpan's fuzz targets and known-answer tests on Linux.
#
# HomeSpan is an Arduino-ESP32 library with no host build. mayhem/shim/ stands in for the
# Arduino core and the ESP-IDF APIs it calls (types, no-op hardware, an in-memory NVS, a TCP
# client fed from memory); libsodium and mbedtls are the real libraries from apt.
#
# src/HomeSpan.cpp compares bound member-function pointers (GCC's -Wpmf-conversions extension,
# used to detect overridden loop()/update()/button()), which clang rejects. So that clang can build
# it with SanCov like everything else, build.sh compiles a copy, $B/HomeSpan.cpp, in which each of
# those five comparisons is replaced by "the Service overrides it" (upstream stays untouched):
#  - Span::updateDatabase()'s Loops scan (line ~2001) then puts every Service in homeSpan.Loops; the
#    base SpanService::loop() is empty, so calling it on the others does nothing;
#  - the serial 'i' command's report (lines ~1194, ~1213-1215) prints YES / no warning.
# A '#line 1 "src/HomeSpan.cpp"' header keeps file names and line numbers in backtraces and DWARF
# pointing at upstream's file; the substitutions stay within their lines.
#
# Outputs: /mayhem/fuzz_<t> and /mayhem/fuzz_<t>-standalone for t in tlv8 hap_request hap_session ap_portal,
# and /mayhem/mayhem/build-tests/{tlv8_test,hap_test} (normal flags).
set -euo pipefail
[ -n "${SOURCE_DATE_EPOCH:-}" ] || unset SOURCE_DATE_EPOCH
: "${SANITIZER_FLAGS=-fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer}"
: "${DEBUG_FLAGS:=-g -gdwarf-3}"
: "${CC:=clang}" ; : "${CXX:=clang++}" ; : "${LIB_FUZZING_ENGINE:=-fsanitize=fuzzer}"
: "${MAYHEM_JOBS:=$(nproc)}"
: "${COVERAGE_FLAGS=}"
: "${SRC:=/mayhem}"
cd "$SRC"

B=mayhem/build-fuzz
T=mayhem/build-tests
mkdir -p "$B" "$T"
DEFS=(-DARDUINO_ARCH_ESP32 -DCONFIG_IDF_TARGET_ESP32)
INC=(-I"$SRC/mayhem/shim/esp" -I"$SRC/mayhem/shim" -I"$SRC/src")
CXXSTD=(-std=gnu++17 -w)
LIBS=(-lsodium -lmbedcrypto)
HS_SRCS=(src/HAP.cpp src/Network.cpp src/Utils.cpp src/SRP.cpp src/HKDF.cpp src/TLV8.cpp
         src/src/extras/Blinker.cpp mayhem/shim/hs_host.cpp mayhem/shim/serial.cpp)

obj() { local f="$1"; local o="$2/$(echo "$f" | tr '/' '_').o"; echo "$o"; }

# 1) the library (sanitized; SanCov on everything clang compiles)
FFLAGS=($SANITIZER_FLAGS $DEBUG_FLAGS -O1)
COVFLAGS=(-fsanitize=fuzzer-no-link)
# UBSan's null check is relaxed for src/HomeSpan.cpp only: Span::printfAttributes() takes
# &*homeSpan.currentClient while the iterator is still default-constructed (during the first
# poll's HAPClient::init()), which UBSan reports on every boot before any input is read.
# ASan still catches real null dereferences there.
HSFLAGS=()
if [ -n "$SANITIZER_FLAGS" ]; then HSFLAGS+=(-fno-sanitize=null); fi
# the clang-compatible copy of src/HomeSpan.cpp (see the header); fail if upstream's text moved
HSCPP="$B/HomeSpan.cpp"
{ echo '#line 1 "src/HomeSpan.cpp"'; perl -pe '
    s{\(void\(\*\)\([^()]*\)\)\(\(?(?:\(\*svc\)|s)->\*\(&SpanService::\w+\)\)?\)\s*!=\s*\(void\(\*\)\([^()]*\)\)\(&SpanService::\w+\)}{true}g;
    s{\(void\(\*\)\([^()]*\)\)\(\(?(?:\(\*svc\)|s)->\*\(&SpanService::\w+\)\)?\)\s*==\s*\(void\(\*\)\([^()]*\)\)\(&SpanService::\w+\)}{false}g;
  ' src/HomeSpan.cpp; } > "$HSCPP.tmp"
if grep -q -- '->\*(&SpanService::' "$HSCPP.tmp"; then
  echo "build.sh: a bound member-function comparison in src/HomeSpan.cpp was not rewritten" >&2; exit 1
fi
mv -f "$HSCPP.tmp" "$HSCPP"
LIBOBJS=()
for f in "${HS_SRCS[@]}"; do
  o=$(obj "$f" "$B")
  $CXX "${CXXSTD[@]}" "${DEFS[@]}" "${INC[@]}" "${FFLAGS[@]}" "${COVFLAGS[@]}" -c "$f" -o "$o"
  LIBOBJS+=("$o")
done
$CXX "${CXXSTD[@]}" "${DEFS[@]}" "${INC[@]}" "${FFLAGS[@]}" "${HSFLAGS[@]}" "${COVFLAGS[@]}" -c "$HSCPP" -o "$B/HomeSpan.o"
$CXX "${CXXSTD[@]}" "${FFLAGS[@]}" -c mayhem/lsan_off.cc -o "$B/lsan_off.o"
$CC $SANITIZER_FLAGS $DEBUG_FLAGS -c "$STANDALONE_FUZZ_MAIN" -o "$B/standalone_main.o"

# 2) harnesses: libFuzzer binary + standalone reproducer each
link_target() {
  local name="$1"; shift
  $CXX "${CXXSTD[@]}" "${DEFS[@]}" "${INC[@]}" "${FFLAGS[@]}" "${COVFLAGS[@]}" -c "mayhem/harnesses/fuzz_$name.cpp" -o "$B/fuzz_$name.o"
  $CXX "${FFLAGS[@]}" $LIB_FUZZING_ENGINE "$B/fuzz_$name.o" "$@" "$B/lsan_off.o" "${LIBS[@]}" -o "$SRC/fuzz_$name"
  $CXX "${FFLAGS[@]}" "${COVFLAGS[@]}" "$B/standalone_main.o" "$B/fuzz_$name.o" "$@" "$B/lsan_off.o" "${LIBS[@]}" -o "$SRC/fuzz_$name-standalone"
}
link_target tlv8 "$(obj src/TLV8.cpp "$B")" "$(obj mayhem/shim/serial.cpp "$B")"
link_target hap_request "${LIBOBJS[@]}" "$B/HomeSpan.o"
link_target hap_session "${LIBOBJS[@]}" "$B/HomeSpan.o"
link_target ap_portal "${LIBOBJS[@]}" "$B/HomeSpan.o"

# 3) known-answer tests, normal flags (no sanitizers)
TF=(-O1 $COVERAGE_FLAGS)
TOBJS=()
for f in "${HS_SRCS[@]}"; do
  o=$(obj "$f" "$T")
  $CXX "${CXXSTD[@]}" "${DEFS[@]}" "${INC[@]}" "${TF[@]}" -c "$f" -o "$o"
  TOBJS+=("$o")
done
$CXX "${CXXSTD[@]}" "${DEFS[@]}" "${INC[@]}" "${TF[@]}" -c "$HSCPP" -o "$T/HomeSpan.o"
$CXX "${CXXSTD[@]}" "${INC[@]}" "${TF[@]}" mayhem/tests/tlv8_test.cpp "$(obj src/TLV8.cpp "$T")" "$(obj mayhem/shim/serial.cpp "$T")" -o "$T/tlv8_test"
$CXX "${CXXSTD[@]}" "${DEFS[@]}" "${INC[@]}" "${TF[@]}" mayhem/tests/hap_test.cpp "${TOBJS[@]}" "$T/HomeSpan.o" "${LIBS[@]}" -o "$T/hap_test"
echo "build.sh: done"

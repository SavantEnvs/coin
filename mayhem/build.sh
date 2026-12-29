#!/usr/bin/env bash
# mayhem/build.sh — builds Coin (static) twice: sanitized for the fuzz harnesses, and with normal
# flags for the functional oracle (mayhem/oracle.cpp, run by test.sh). Re-runnable, no network.
set -euo pipefail
[ -n "${SOURCE_DATE_EPOCH:-}" ] || unset SOURCE_DATE_EPOCH

: "${SANITIZER_FLAGS=-fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer}"
: "${DEBUG_FLAGS:=-g -gdwarf-3}"
: "${CC:=clang}" ; : "${CXX:=clang++}" ; : "${LIB_FUZZING_ENGINE:=-fsanitize=fuzzer}"
: "${MAYHEM_JOBS:=$(nproc)}"
: "${COVERAGE_FLAGS=}"
# Relaxed UBSan check (everything else stays on and halting): `memcpy(dst, NULL, 0)`-style
# nonnull-attribute reports flood from Coin's empty-buffer paths (SoToVRML2Action, SbByteBuffer).
SANITIZER_FLAGS="$SANITIZER_FLAGS -fno-sanitize=nonnull-attribute"
export SANITIZER_FLAGS DEBUG_FLAGS CC CXX LIB_FUZZING_ENGINE MAYHEM_JOBS COVERAGE_FLAGS

cd "$SRC"

# Options shared by both builds: static libCoin, no GL context / sound / tests; the loaders that
# need optional libraries are linked at run time (upstream default) and are not required.
COMMON_OPTS=(-G Ninja -DCOIN_BUILD_SHARED_LIBS=OFF -DCOIN_BUILD_TESTS=OFF -DCOIN_BUILD_EXAMPLES=OFF
  -DCOIN_BUILD_DOCUMENTATION=OFF -DCOIN_BUILD_GLX=OFF -DCOIN_BUILD_EGL=OFF -DHAVE_SOUND=OFF)

# 1) Sanitized library (the fuzzed code), DWARF 3.
# Debug config on purpose: Coin only defines COIN_DEBUG=1 for it, and with asserts left on
# (no NDEBUG) Release-less builds do not compile (SoDB.cpp's asserts name COIN_DEBUG-only variables).
# CMAKE_*_FLAGS_DEBUG is blanked so the only -g is our DWARF-3 one.
cmake -B build-fuzz "${COMMON_OPTS[@]}" -DCMAKE_BUILD_TYPE=Debug \
  -DCMAKE_C_FLAGS_DEBUG="" -DCMAKE_CXX_FLAGS_DEBUG="" \
  -DCMAKE_C_FLAGS="-O1 $SANITIZER_FLAGS $DEBUG_FLAGS" \
  -DCMAKE_CXX_FLAGS="-O1 $SANITIZER_FLAGS $DEBUG_FLAGS"
cmake --build build-fuzz -j"$MAYHEM_JOBS"
FUZZLIB=$(find build-fuzz -name 'libCoin*.a' | head -n1)
[ -n "$FUZZLIB" ] || { echo "libCoin.a not found" >&2; exit 1; }
INCS=(-I"$SRC/include" -I"$SRC/build-fuzz/include")
LIBS=("$SRC/$FUZZLIB" -lGL -ldl -lpthread -lm)

# 2) Harnesses: fuzzer + standalone reproducer. LeakSanitizer is switched off at build time.
$CXX $SANITIZER_FLAGS $DEBUG_FLAGS -c mayhem/lsan_off.cc -o build-fuzz/lsan_off.o
$CC $SANITIZER_FLAGS $DEBUG_FLAGS -c "$STANDALONE_FUZZ_MAIN" -o build-fuzz/standalone_main.o
build_harness() { # <name> <source>
  $CXX -std=c++17 -O1 $SANITIZER_FLAGS $DEBUG_FLAGS "${INCS[@]}" -Imayhem "$2" build-fuzz/lsan_off.o \
    $LIB_FUZZING_ENGINE "${LIBS[@]}" -o "/mayhem/$1"
  $CXX -std=c++17 -O1 $SANITIZER_FLAGS $DEBUG_FLAGS "${INCS[@]}" -Imayhem "$2" build-fuzz/lsan_off.o \
    build-fuzz/standalone_main.o "${LIBS[@]}" -o "/mayhem/$1-standalone"
}
for t in readall vrml convert scxml stl 3ds; do build_harness "fuzz_$t" "mayhem/fuzz_$t.cpp"; done
build_harness fuzz_xml_dom testsuite/fuzz/xml-dom-fuzzer.cpp

# 3) Oracle build with the project's NORMAL flags (no sanitizers), run by mayhem/test.sh.
cmake -B build-test "${COMMON_OPTS[@]}" -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_C_FLAGS="$COVERAGE_FLAGS" -DCMAKE_CXX_FLAGS="$COVERAGE_FLAGS"
cmake --build build-test -j"$MAYHEM_JOBS"
TESTLIB=$(find build-test -name 'libCoin*.a' | head -n1)
$CXX -std=c++17 -O1 $COVERAGE_FLAGS -I"$SRC/include" -I"$SRC/build-test/include" mayhem/oracle.cpp \
  "$TESTLIB" -lGL -ldl -lpthread -lm -o build-test/oracle

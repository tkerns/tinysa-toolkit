#!/usr/bin/env bash
# fw-make.sh - build the tinySA Ultra (F303) firmware with the pinned toolchain.
#
# Run from Git Bash:
#   scripts/fw-make.sh                      build this checkout
#   scripts/fw-make.sh ../tinysa-baseline   build another checkout (e.g. the baseline worktree)
#   scripts/fw-make.sh --compare FILE.bin   also byte-compare the result with FILE.bin
#   scripts/fw-make.sh --build-time "2026-12-13 15:55:57"
#                                           set the "Build Time" string shown on the device
#
# This script only builds. It never flashes or talks to the device.

set -euo pipefail

# --- Pinned tools (override with environment variables if they live elsewhere) ---
TOOLCHAIN="${TINYSA_TOOLCHAIN:-/c/Tools/arm-gnu-toolchain-11.3.rel1-mingw-w64-i686-arm-none-eabi}"
MAKE="${TINYSA_MAKE:-/c/Tools/xpack-windows-build-tools-4.4.1-3/bin/make.exe}"
# Upstream: "Use exactly this version". Other GCC versions give noise / failed self tests.
REQUIRED_GCC="arm-none-eabi-gcc.exe (Arm GNU Toolchain 11.3.Rel1) 11.3.1 20220712"

usage() { sed -n '2,12p' "$0" | sed 's/^# \{0,1\}//'; exit 1; }

SRC=""
COMPARE=""
BUILD_TIME=""
while [ $# -gt 0 ]; do
  case "$1" in
    --compare)    COMPARE="$(realpath "$2")"; shift 2 ;;
    --build-time) BUILD_TIME="$2"; shift 2 ;;
    -h|--help)    usage ;;
    -*)           echo "Unknown option $1"; usage ;;
    *)            SRC="$1"; shift ;;
  esac
done
SRC="${SRC:-$(dirname "$0")/..}"
cd "$SRC"
SRC="$(pwd)"

# --- Check the toolchain: refuse to build with anything but the pinned version ---
GCC="$TOOLCHAIN/bin/arm-none-eabi-gcc.exe"
[ -x "$GCC" ]  || { echo "ERROR: compiler not found: $GCC"; exit 1; }
[ -x "$MAKE" ] || { echo "ERROR: make not found: $MAKE"; exit 1; }
GCC_VERSION="$("$GCC" --version | head -1 | tr -d '\r')"
if [ "$GCC_VERSION" != "$REQUIRED_GCC" ]; then
  echo "ERROR: wrong compiler version"
  echo "  found:    $GCC_VERSION"
  echo "  required: $REQUIRED_GCC"
  exit 1
fi
export PATH="$TOOLCHAIN/bin:$PATH"

# --- Check the source tree ---
[ -f Makefile ] && [ -f ChibiOS/os/rt/rt.mk ] || {
  echo "ERROR: $SRC is not a tinySA checkout with the ChibiOS submodule (git submodule update --init)"; exit 1; }
if [ -n "$(git status --porcelain --untracked-files=no)" ]; then
  echo "WARNING: uncommitted changes, the build will be marked -dirty: do not flash it"
fi

# The "Build Time" string comes from __DATE__/__TIME__. GCC takes them from
# SOURCE_DATE_EPOCH (shown in UTC) when it is set, which makes builds reproducible.
if [ -n "$BUILD_TIME" ]; then
  export SOURCE_DATE_EPOCH="$(date -u -d "$BUILD_TIME" +%s)"
else
  unset SOURCE_DATE_EPOCH
fi

echo "Source:   $SRC"
echo "Compiler: $GCC_VERSION"
echo "Make:     $("$MAKE" --version | head -1)"
[ -n "$BUILD_TIME" ] && echo "Build time string: $BUILD_TIME (SOURCE_DATE_EPOCH=$SOURCE_DATE_EPOCH)"
echo

# --- Clean build, so every result comes from the current sources only ---
"$MAKE" TARGET=F303 clean > /dev/null 2>&1
LOG="build/fw-make.log"
mkdir -p build
if ! "$MAKE" TARGET=F303 -j"$(nproc)" > "$LOG" 2>&1; then
  tail -30 "$LOG"
  echo "BUILD FAILED, full log: $SRC/$LOG"
  exit 1
fi

# --- Report ---
# version.txt is written by the Makefile: upstream version, and on our branch also the
# toolkit version and commit (see docs/versioning.md)
echo "Version:  $(cat version.txt)"
echo
echo "Memory use:"
grep -E '^ +(flash0|flash7|ram0|ram4):' "$LOG"
"$TOOLCHAIN/bin/arm-none-eabi-size.exe" -A build/tinySA4.elf |
  awk '$1 ~ /^\.(data|bss|heap|mstack|pstack|ram4_init|ram4)$/ { printf "  %-11s %6d B\n", $1, $2 }'
echo
# Upstream's Makefile always produces two 'clean' recipe warnings; count the compiler ones only.
WARN="$(grep 'warning:' "$LOG" | grep -v "recipe for target 'clean'" || true)"
echo "Compiler warnings: $(printf '%s' "$WARN" | grep -c . || true)"
[ -n "$WARN" ] && printf '%s\n' "$WARN" | sed 's/^/  /'
echo
echo "Output (build/):"
for f in build/tinySA4.bin build/tinySA4.hex build/tinySA4.elf; do
  printf '  %-20s %8d B  sha256 %s\n' "$f" "$(stat -c %s "$f")" "$(sha256sum "$f" | cut -d' ' -f1)"
done

if [ -n "$COMPARE" ]; then
  echo
  if cmp -s build/tinySA4.bin "$COMPARE"; then
    echo "IDENTICAL to $COMPARE"
  else
    echo "DIFFERENT from $COMPARE ($(cmp -l build/tinySA4.bin "$COMPARE" 2>/dev/null | wc -l) bytes differ)"
    exit 2
  fi
fi

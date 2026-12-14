#!/bin/sh
# Does the engine compute the same on ARM as on this computer? Without a phone.
#
# Builds android/test/arm_check.c three times: for this computer with the desktop
# driver library, and as a Linux program for 64-bit ARM and for 32-bit ARM with the
# flags of android/build_apk.sh. Runs the two ARM programs on an emulated processor
# (android/test/armrun.py) and compares every line with this computer's: for each
# language and several settings, the number of samples and a checksum of them.
#
#   ZIG=/path/to/zig sh android/test/arm_check.sh
#
# ZIG     the Zig compiler (ziglang.org), used as a C compiler for ARM Linux; any
#         recent version. Like the Android NDK's compiler it is clang.
# PYTHON  a Python 3 with the "unicorn" package (pip install unicorn); default python
# CC      a C compiler for this computer (default gcc)
# OUT     default build/armcheck
# DESKTOP_LIB_PATH  the driver as a static library for this computer, if it is not
#         where app.conf says
#
# This is not a phone: it tests the engine and the driver, compiled as for Android,
# on the two kinds of ARM processor. It does not test the app or Android itself.
# The same file is in both engines' repositories; edit it in infovox-230-reborn.
set -e
cd "$(dirname "$0")/../.."
. android/app.conf
ZIG=${ZIG:-zig}
PYTHON=${PYTHON:-python}
CC=${CC:-gcc}
OUT=${OUT:-build/armcheck}
DESKTOP_LIB=${DESKTOP_LIB_PATH:-$DESKTOP_LIB}
eval "$(grep '^NATIVE_COMMON=' android/build_apk.sh)"
: "${NATIVE_COMMON:?NATIVE_COMMON not found in android/build_apk.sh}"
mkdir -p "$OUT"

if [ ! -f "$DESKTOP_LIB" ]; then
    echo "making $DESKTOP_LIB"
    $DESKTOP_MAKE
fi
echo "this computer"
"$CC" -O2 -D"$ENGINE_DEFINE" $DESKTOP_CFLAGS android/test/arm_check.c "$DESKTOP_LIB" -o "$OUT/check_pc" -lm
"$OUT/check_pc" $ARMCHECK_ARGS | tr -d '\r' >"$OUT/pc.txt"
lines=$(wc -l <"$OUT/pc.txt")
bad=$(grep -vc "result 0, " "$OUT/pc.txt" || true)
echo "  $lines utterances, $bad with an error"
[ "$lines" -gt 0 ] && [ "$bad" -eq 0 ] || { echo "FAILED on this computer"; exit 1; }

failed=0
for arch in arm64 arm32; do
    case $arch in
    arm64) target="-target aarch64-linux-musl" ;;
    arm32) target="-target arm-linux-musleabihf -mcpu=cortex_a9 -mthumb" ;;
    esac
    echo "$arch: compiling"
    "$ZIG" cc $target -static $NATIVE_COMMON $NATIVE_CFLAGS -D"$ENGINE_DEFINE" \
        android/test/arm_check.c $NATIVE_SOURCES -o "$OUT/check_$arch" -lm
    echo "$arch: running on the emulated processor (this takes some minutes)"
    status=0
    "$PYTHON" android/test/armrun.py "$OUT/check_$arch" $ARMCHECK_ARGS >"$OUT/$arch.raw" || status=$?
    tr -d '\r' <"$OUT/$arch.raw" >"$OUT/$arch.txt"
    differ=$(diff "$OUT/pc.txt" "$OUT/$arch.txt" | grep -c '^<' || true)
    if [ "$status" -ne 0 ] || [ "$differ" -ne 0 ] || [ "$(wc -l <"$OUT/$arch.txt")" -ne "$lines" ]; then
        echo "$arch: FAILED: exit status $status, $(wc -l <"$OUT/$arch.txt") of $lines lines, $differ differ from this computer"
        diff "$OUT/pc.txt" "$OUT/$arch.txt" | head -6
        failed=1
    else
        echo "$arch: all $lines utterances are the same as on this computer, to the sample"
    fi
done
[ "$failed" -eq 0 ] && echo "arm_check: passed" || { echo "arm_check: FAILED"; exit 1; }

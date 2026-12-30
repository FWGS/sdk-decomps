#!/bin/sh
# Run one release build inside the toolchain image. Env: SCRIPT, ARG,
# EXPECT, KNOWN, NAME, GITHUB_WORKSPACE, VC_TOOLCHAINS.
set -eu
mkdir -p "$GITHUB_WORKSPACE/work/build"
OUT="$GITHUB_WORKSPACE/work/build/$NAME"
SRC="$GITHUB_WORKSPACE/work/src/$NAME"
LOG="$GITHUB_WORKSPACE/work/build/$NAME.log"
set +e
if [ -n "$ARG" ]; then
    VC_TOOLCHAINS="$VC_TOOLCHAINS" "$GITHUB_WORKSPACE/tools/release/$SCRIPT" $ARG "$SRC" "$OUT" > "$LOG" 2>&1
else
    VC_TOOLCHAINS="$VC_TOOLCHAINS" "$GITHUB_WORKSPACE/tools/release/$SCRIPT" "$SRC" "$OUT" > "$LOG" 2>&1
fi
RC=$?
set -e
cat "$LOG"
if [ "$EXPECT" = identical ]; then
    [ "$RC" -eq 0 ] || { echo "expected exit 0, got $RC"; exit 1; }
else
    [ "$RC" -eq 1 ] || { echo "expected exit 1, got $RC"; exit 1; }
    grep -qF "$KNOWN" "$LOG" || { echo "known $KNOWN not in log"; exit 1; }
fi
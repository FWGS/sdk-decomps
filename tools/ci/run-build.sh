#!/bin/bash
# Run one release build inside the toolchain image. Env: SCRIPT, ARG,
# EXPECT, KNOWN, NAME, GITHUB_WORKSPACE, VC_TOOLCHAINS.
export GIT_CONFIG_COUNT=1 GIT_CONFIG_KEY_0=safe.directory GIT_CONFIG_VALUE_0='*'
set -uo
mkdir -p "$GITHUB_WORKSPACE/work/build"
OUT="$GITHUB_WORKSPACE/work/build/$NAME"
SRC="$GITHUB_WORKSPACE/work/src/$NAME"
TMP=$(mktemp)
trap 'rm -f "$TMP"' EXIT
set +e
if [ -n "$ARG" ]; then
    VC_TOOLCHAINS="$VC_TOOLCHAINS" "$GITHUB_WORKSPACE/tools/release/$SCRIPT" $ARG "$SRC" "$OUT" 2>&1 | tee "$TMP"
else
    VC_TOOLCHAINS="$VC_TOOLCHAINS" "$GITHUB_WORKSPACE/tools/release/$SCRIPT" "$SRC" "$OUT" 2>&1 | tee "$TMP"
fi
RC=${PIPESTATUS[0]}
set -e
if [ "$EXPECT" = identical ]; then
    [ "$RC" -eq 0 ] || { echo "expected exit 0, got $RC"; exit 1; }
else
    [ "$RC" -eq 1 ] || { echo "expected exit 1, got $RC"; exit 1; }
    grep -qF "$KNOWN" "$TMP" || { echo "known $KNOWN not in build output"; exit 1; }
fi
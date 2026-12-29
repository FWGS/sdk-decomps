#!/bin/sh
# Stage a build as a zip (dlls/ + cl_dlls/ + SHA256SUMS); in CI,
# publish it as a GitHub Release. Outside CI, only stages the zip.
#
#   publish.sh NAME TAG SRC OUT ZIP
# TAG: existing cstrike-* tag (release replaced) or new tag at SRC HEAD.
set -eu

NAME=$1 TAG=$2 SRC=$3 OUT=$4 ZIP=$5
STAGE=$(dirname "$ZIP")/$NAME
rm -rf "$STAGE"
mkdir -p "$STAGE/dlls" "$STAGE/cl_dlls"

# server: <path in OUT> <name in the zip> ; client: <path in OUT> (or none)
case "$NAME" in
point-of-view)      SERVER="$OUT/root/Editors/Levels/POVSourceCode/dlls/Releasehl/hl.dll" SN=hl.dll
                    CLIENT="$OUT/client/client.dll" ;;
t2def)              SERVER="$OUT/wineprefix/drive_c/hledit todesangst2/code/dlls/Releasehl/t2def.dll" SN=t2def.dll
                    CLIENT="$OUT/client/client.dll" ;;
wanted)             SERVER="$OUT/root/Wantedhl/Source Code/New Code/Code/dlls/Releasehl/hl.dll" SN=wanted.dll
                    CLIENT="$OUT/client/client.dll" ;;
gunman-chronicles)  SERVER="$OUT/wineprefix/drive_c/Gunman/Source/dlls/Releasehl/gunman.dll" SN=gunman.dll
                    CLIENT="$OUT/client/client.dll" ;;
they-hunger)        SERVER="$OUT/wineprefix/drive_c/hlsrc11/dlls/Releasehl/hl.dll" SN=einar.dll
                    CLIENT="$OUT/client/client.dll" ;;
scientist-slaughterhouse)
                    SERVER="$OUT/wineprefix/drive_c/Microsoft Visual Studio/MyProjects/Source Code/dlls/Profilehl/hl.dll" SN=hl.dll
                    CLIENT="$OUT/wineprefix/drive_c/Microsoft Visual Studio/MyProjects/Source Code/cl_dll/Debug/client.dll" ;;
sic-1)              SERVER="$OUT/root/SicEngineCodes/DLLS/Releasehl/spirit.dll" SN=sic.dll
                    CLIENT="$OUT/root/SicEngineCodes/cl_dll/Release/client.dll" ;;
sic-2)              SERVER="$OUT/wineprefix/drive_c/bloody/bloodyEnginecodes/DLLS/Releasehl/bloodbath.dll" SN=bloodbath.dll
                    CLIENT="$OUT/wineprefix/drive_c/bloody/bloodyEnginecodes/cl_dll/Release/client.dll" ;;
sweet-half-life)    SERVER="$OUT/root/Projects/SHL/dlls/Releasehl/hl.dll" SN=hl.dll
                    CLIENT="" ;;
cstrike-*)          SERVER="$OUT/server/mp.dll" SN=mp.dll
                    if [ -f "$OUT/client/client.packed.dll" ]; then
                        CLIENT="$OUT/client/client.packed.dll"  # 1.4 and 1.5: the engine's packed form
                    else
                        CLIENT="$OUT/client/client.dll"
                    fi ;;
*) echo "publish.sh: unknown NAME $NAME" >&2; exit 2 ;;
esac

cp "$SERVER" "$STAGE/dlls/$SN"
if [ -n "$CLIENT" ]; then
    cp "$CLIENT" "$STAGE/cl_dlls/client.dll"
    (cd "$STAGE" && sha256sum dlls/* cl_dlls/* > SHA256SUMS)
else
    rmdir "$STAGE/cl_dlls"
    (cd "$STAGE" && sha256sum dlls/* > SHA256SUMS)
fi
mkdir -p "$(dirname "$ZIP")"
rm -f "$ZIP"
if [ -n "$CLIENT" ]; then
    (cd "$STAGE" && 7z a -tzip "$ZIP" -r dlls cl_dlls SHA256SUMS >/dev/null)
else
    (cd "$STAGE" && 7z a -tzip "$ZIP" -r dlls SHA256SUMS >/dev/null)
fi
echo "staged: $ZIP"
sha256sum "$ZIP"

if [ -z "${GH_TOKEN:-}" ] || [ -z "${GITHUB_REPOSITORY:-}" ]; then
    echo "not in CI: no release published"
    exit 0
fi

SHA=$(git -C "$SRC" rev-parse HEAD)
NOTES="Built by GitHub Actions from commit $SHA (the commit this game was rebuilt from). The zip holds the built DLLs in the retail layout, dlls/ and cl_dlls/, with SHA-256 sums in SHA256SUMS. Identical to retail unless the build job says otherwise; see the build log."
if [ "${EXPECT:-}" = known ]; then
    NOTES="$NOTES Known: not identical to retail (see the mod's page in docs/)."
fi

if git -C "$GITHUB_WORKSPACE" rev-parse --verify -q "refs/tags/$TAG" >/dev/null; then
    # Existing tag (Counter-Strike): keep it, replace only the release.
    gh release delete "$TAG" --yes || true
    sleep 3s
    gh release create "$TAG" --title "$TAG" --notes "$NOTES" "$ZIP"
else
    gh release create "$TAG" --target "$SHA" --title "$TAG" --notes "$NOTES" "$ZIP"
fi

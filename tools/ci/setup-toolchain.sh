#!/bin/sh
# Build the toolchain folder (docs/rebuild/README.md steps 3-7) from
# archive.org downloads (SHA-256 checked) + a Wine prefix. Local use
# and the toolchains-v1 image.
#
#   DL=... VC_TOOLCHAINS=... MODS=... tools/ci/setup-toolchain.sh
# MODS: a checkout of main. WORK defaults to $HOME/hl-rebuild.
set -eu

: "${DL:?set DL to the downloads folder}"
: "${VC_TOOLCHAINS:?set VC_TOOLCHAINS to the toolchain folder}"
: "${MODS:?set MODS to a checkout of branch main}"
WORK=${WORK:-$HOME/hl-rebuild}
mkdir -p "$WORK" "$DL" "$VC_TOOLCHAINS"

# fetch: skip if present; hash-checked below (redownload on failure).
fetch() {
	if [ -f "$2" ]; then
		echo "fetch: $2 already there"
	else
		curl -L --retry 5 --retry-delay 5 -C - -o "$2" "$1"
	fi
}

cd "$DL"
fetch https://archive.org/download/X04-58170/1999-02_X04-58170_X04-58170_VCP600ENU1.7z 1999-02_X04-58170_X04-58170_VCP600ENU1.7z
fetch https://archive.org/download/X04-58202/1999-02_X04-58202_X04-58202_VCL600ENU1.7z 1999-02_X04-58202_X04-58202_VCL600ENU1.7z
fetch https://archive.org/download/X05-86594/2000-08_X05-86594_X05-86829_vs6sp4.7z 2000-08_X05-86594_X05-86829_vs6sp4.7z
fetch https://archive.org/download/vs6sp5/vs6sp5.exe vs6sp5.exe
fetch https://archive.org/download/vcpp5/vcpp5.exe vcpp5.exe
fetch 'https://archive.org/download/microsoft-visual-studio-97-professional-edition-disc-3/Microsoft%20Visual%20Studio%2097%20Professional%20Edition%20-%20Disc%203.iso' vs97-pro-disc3.iso
fetch https://archive.org/download/msvc4x/MSVC40.iso MSVC40.iso

# Hash failure: drop and redownload once.
if ! sha256sum -c "$MODS/tools/ci/SHA256SUMS"; then
	echo "hash check failed; dropping the downloads and fetching again"
	rm -f 1999-02_X04-58170_X04-58170_VCP600ENU1.7z 1999-02_X04-58202_X04-58202_VCL600ENU1.7z \
		2000-08_X05-86594_X05-86829_vs6sp4.7z vs6sp5.exe vcpp5.exe vs97-pro-disc3.iso MSVC40.iso
	fetch https://archive.org/download/X04-58170/1999-02_X04-58170_X04-58170_VCP600ENU1.7z 1999-02_X04-58170_X04-58170_VCP600ENU1.7z
	fetch https://archive.org/download/X04-58202/1999-02_X04-58202_X04-58202_VCL600ENU1.7z 1999-02_X04-58202_X04-58202_VCL600ENU1.7z
	fetch https://archive.org/download/X05-86594/2000-08_X05-86594_X05-86829_vs6sp4.7z 2000-08_X05-86594_X05-86829_vs6sp4.7z
	fetch https://archive.org/download/vs6sp5/vs6sp5.exe vs6sp5.exe
	fetch https://archive.org/download/vcpp5/vcpp5.exe vcpp5.exe
	fetch 'https://archive.org/download/microsoft-visual-studio-97-professional-edition-disc-3/Microsoft%20Visual%20Studio%2097%20Professional%20Edition%20-%20Disc%203.iso' vs97-pro-disc3.iso
	fetch https://archive.org/download/msvc4x/MSVC40.iso MSVC40.iso
	sha256sum -c "$MODS/tools/ci/SHA256SUMS"
fi

mkdir -p "$WORK/unpack" && cd "$WORK/unpack"

# 4.1 vc6 (all mods): Visual C++ 6.0 Professional as on the CD.
A=1999-02_X04-58170_X04-58170_VCP600ENU1
7z x -so "$DL/$A.7z" "$A/image/VCP600ENU1.mdf" | python3 "$MODS/tools/mdf2iso.py" - vcp600.iso
7z x -ovcp600 vcp600.iso VC98/BIN VC98/INCLUDE VC98/LIB OS/SYSTEM/MSVCRT.DLL \
    COMMON/MSDEV98/BIN/MSPDB60.DLL COMMON/MSDEV98/BIN/MSOBJ10.DLL COMMON/MSDEV98/BIN/MSDIS110.DLL -r-
rm vcp600.iso
mkdir -p "$VC_TOOLCHAINS/vc6"
cp -r vcp600/VC98 "$VC_TOOLCHAINS/vc6/"
cp vcp600/COMMON/MSDEV98/BIN/*.DLL "$VC_TOOLCHAINS/vc6/VC98/BIN/"

# 4.2 vc6std (T2DEF, Sweet Half-Life): the Learning Edition's back end.
A=1999-02_X04-58202_X04-58202_VCL600ENU1
7z x -so "$DL/$A.7z" "$A/image/VCL600ENU1.mdf" | python3 "$MODS/tools/mdf2iso.py" - vcl600.iso
7z x -ovcl600 vcl600.iso VC98/BIN/C2.DLL VC98/BIN/CL.EXE -r-
rm vcl600.iso
mkdir -p "$VC_TOOLCHAINS/vc6std"
cp -r "$VC_TOOLCHAINS/vc6/VC98" "$VC_TOOLCHAINS/vc6std/"
cp vcl600/VC98/BIN/C2.DLL vcl600/VC98/BIN/CL.EXE "$VC_TOOLCHAINS/vc6std/VC98/BIN/"

# 4.3 vc6sp4std and vc6sp4 (T2DEF; Counter-Strike): Service Pack 4.
A=2000-08_X05-86594_X05-86829_vs6sp4
7z x -so "$DL/$A.7z" "$A/image/vs6sp4.mdf" | python3 "$MODS/tools/mdf2iso.py" - vs6sp4.iso
7z x -ovs6sp4 vs6sp4.iso enu/vc98/bin enu/vc98/include enu/vc98/lib enu/common/msdev98/bin/msdis110.dll \
    enu/os/system/msse.dll enu/os/system/msvcep.dll enu/os/system/msvcrt.dll -r-
rm vs6sp4.iso
S=vs6sp4/enu
for t in vc6sp4std vc6sp4; do
    mkdir -p "$VC_TOOLCHAINS/$t"
    cp -r "$VC_TOOLCHAINS/vc6/VC98" "$VC_TOOLCHAINS/$t/"
    for f in $S/vc98/bin/* $S/common/msdev98/bin/msdis110.dll; do
        cp "$f" "$VC_TOOLCHAINS/$t/VC98/BIN/$(basename "$f" | tr a-z A-Z)"
    done
    for f in $S/vc98/include/*; do
        cp "$f" "$VC_TOOLCHAINS/$t/VC98/INCLUDE/$(basename "$f" | tr a-z A-Z)"
    done
    for f in $S/vc98/lib/*.[lL]ib; do
        cp "$f" "$VC_TOOLCHAINS/$t/VC98/LIB/$(basename "$f" | tr a-z A-Z)"
    done
done
cp $S/os/system/msse.dll "$VC_TOOLCHAINS/vc6sp4std/VC98/BIN/C2.DLL"
cp $S/os/system/msvcep.dll "$VC_TOOLCHAINS/vc6sp4/VC98/BIN/C2.DLL"

# 4.4 vc6sp5 (Counter-Strike): Service Pack 5.
cabextract -q -d vs6sp5 -F 'VS6sp5*.cab' "$DL/vs6sp5.exe"
cabextract -q -d vs6sp5 -F 'vc98/bin/*' -F 'vc98/include/*' -F 'vc98/lib/*' \
    -F VB98/msdis110.dll -F os/system/msvcep.dll -F os/system/msvcrt.dll vs6sp5/VS6sp51.cab
rm vs6sp5/*.cab
mkdir -p "$VC_TOOLCHAINS/vc6sp5"
cp -r "$VC_TOOLCHAINS/vc6/VC98" "$VC_TOOLCHAINS/vc6sp5/"
for d in BIN INCLUDE LIB; do
    for f in vs6sp5/vc98/$(echo $d | tr A-Z a-z)/*; do
        cp "$f" "$VC_TOOLCHAINS/vc6sp5/VC98/$d/$(basename "$f" | tr a-z A-Z)"
    done
done
cp vs6sp5/os/system/msvcep.dll "$VC_TOOLCHAINS/vc6sp5/VC98/BIN/C2.DLL"
cp vs6sp5/VB98/msdis110.dll "$VC_TOOLCHAINS/vc6sp5/VC98/BIN/MSDIS110.DLL"

# 4.5 vc6sp5pp (Counter-Strike): Service Pack 5 with the Processor Pack.
cabextract -q -d vcpp5 "$DL/vcpp5.exe"
mkdir -p "$VC_TOOLCHAINS/vc6sp5pp"
cp -r "$VC_TOOLCHAINS/vc6sp5/VC98" "$VC_TOOLCHAINS/vc6sp5pp/"
for f in c2.dll ml.exe ml.err h2inc.exe h2inc.err; do
    cp "vcpp5/$f" "$VC_TOOLCHAINS/vc6sp5pp/VC98/BIN/$(echo $f | tr a-z A-Z)"
done
for f in dvec.h fpieee.h fvec.h ivec.h malloc.h mm3dnow.h mmintrin.h; do
    cp "vcpp5/$f" "$VC_TOOLCHAINS/vc6sp5pp/VC98/INCLUDE/$(echo $f | tr a-z A-Z)"
done
cp vcpp5/emmint_1.h "$VC_TOOLCHAINS/vc6sp5pp/VC98/INCLUDE/EMMINTRIN.H"
cp vcpp5/xmmint_1.h "$VC_TOOLCHAINS/vc6sp5pp/VC98/INCLUDE/XMMINTRIN.H"

# 4.6 vc5/rtm (Counter-Strike): Visual C++ 5.0 as on the CD.
7z x -ovs97 "$DL/vs97-pro-disc3.iso" DEVSTUDIO/VC/BIN DEVSTUDIO/VC/INCLUDE DEVSTUDIO/VC/LIB \
    DEVSTUDIO/VC/REDIST/MSVCP50.DLL DEVSTUDIO/VC/REDIST/MSVCRT.DLL \
    DEVSTUDIO/SHAREDIDE/BIN/MSPDB50.DLL DEVSTUDIO/SHAREDIDE/BIN/MSDIS100.DLL \
    DEVSTUDIO/SHAREDIDE/BIN/RC.EXE DEVSTUDIO/SHAREDIDE/BIN/RCDLL.DLL -r-
rm -r vs97/DEVSTUDIO/VC/BIN/WIN95 vs97/DEVSTUDIO/VC/BIN/WINNT
mkdir -p "$VC_TOOLCHAINS/vc5/rtm"
cp -r vs97/DEVSTUDIO/VC/BIN vs97/DEVSTUDIO/VC/INCLUDE vs97/DEVSTUDIO/VC/LIB "$VC_TOOLCHAINS/vc5/rtm/"
cp vs97/DEVSTUDIO/SHAREDIDE/BIN/*.* vs97/DEVSTUDIO/VC/REDIST/MSVCP50.DLL "$VC_TOOLCHAINS/vc5/rtm/BIN/"

# 4.7 vc4/40 (Sweet Half-Life): Visual C++ 4.0 as on the CD.
7z x -ovc40 "$DL/MSVC40.iso" MSDEV/INCLUDE MSDEV/LIB 'MSDEV/BIN/*.*' -r-
mkdir -p "$VC_TOOLCHAINS/vc4/40"
cp -r vc40/MSDEV/BIN vc40/MSDEV/INCLUDE vc40/MSDEV/LIB "$VC_TOOLCHAINS/vc4/40/"

# 5. Let the linkers run on their own C runtime (nativecrt copies).
"$MODS/tools/make_vc6_nativecrt.sh" vcp600/OS/SYSTEM/MSVCRT.DLL
"$MODS/tools/make_vc6_nativecrt.sh" -std vcp600/OS/SYSTEM/MSVCRT.DLL
"$MODS/tools/make_vc6_nativecrt.sh" -sp4std vs6sp4/enu/os/system/msvcrt.dll
"$MODS/tools/make_vc6_nativecrt.sh" -sp4 vs6sp4/enu/os/system/msvcrt.dll
"$MODS/tools/make_vc6_nativecrt.sh" -sp5 vs6sp5/os/system/msvcrt.dll
"$MODS/tools/make_vc6_nativecrt.sh" -sp5pp vs6sp5/os/system/msvcrt.dll
"$MODS/tools/make_vc5_nativecrt.sh" -rtm vs97/DEVSTUDIO/VC/REDIST/MSVCRT.DLL

# 6. The Wine prefix (64-bit, no display, debugger off).
(
unset DISPLAY WAYLAND_DISPLAY
export WINEPREFIX="$VC_TOOLCHAINS/wineprefix" WINEARCH=win64 WINEDEBUG=-all
export WINEDLLOVERRIDES='mscoree=;mshtml=;winemenubuilder.exe=d;winedbg.exe=d'
timeout 300 wineboot --init
timeout 60 wine reg add 'HKCU\Software\Wine\DllOverrides' /v winedbg.exe /t REG_SZ /d '' /f
timeout 60 wine reg add 'HKCU\Software\Wine\WineDbg' /v ShowCrashDialog /t REG_DWORD /d 0 /f
timeout 120 wineserver -w
)

cd "$WORK"
rm -rf "$WORK/unpack"
"$MODS/tools/check_toolchains.sh"

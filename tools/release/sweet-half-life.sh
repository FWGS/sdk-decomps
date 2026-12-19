#!/bin/sh
# Build Sweet Half-Life 1.0's server as the retail file.
#
#   VC_TOOLCHAINS=/path/to/toolchains tools/release/sweet-half-life.sh SRC OUT [server]
#
# SRC: a checkout of branch sweet-half-life. OUT: a build folder.
# The mod has no client.dll (it runs on Half-Life's own client), so the
# script builds only the server, hl.dll.
#
# Compilers: Visual C++ 4.0 (tree vc4/40) for 96 sources and VC6 RTM with
# the Standard edition's back end (tree vc6std) for 15, linked by VC6's LINK
# (tree vc6) on the CD's MSVCRT.DLL (vc6.sh's default). The build
# reproduces the build environment, not just the code:
#  - the source tree at retail's PDB path, F:\Projects\SHL (the CodeView
#    record names ...\dlls\Releasehl\hl.pdb): a symlink tree in OUT/root,
#    which is drive F: of a copy of the Wine prefix in OUT/wineprefix;
#  - a full build into dlls\Releasehl, deleted first, then the PDB's 46
#    links and the last link's running clock (sweet-half-life_server.py has
#    the details).
# The result differs from retail in one byte: LINK leaves the 4 bytes of
# padding after the debug directory unwritten, and the last of them held
# 0x8b on the original machine, 0 under Wine.
set -eu
TOOLS=$(cd "$(dirname "$0")/.." && pwd)
. "$TOOLS/release/common.sh"
[ $# -ge 2 ] && [ $# -le 3 ] || release_usage
case "${3:-server}" in
server) ;;
client|both) release_die "Sweet Half-Life has no client.dll; build the server" ;;
*) release_usage ;;
esac
release_init "$1" "$2"
release_need vc6 vc6std
[ -d "$VC_TOOLCHAINS/vc4/40/BIN" ] || release_die "no $VC_TOOLCHAINS/vc4/40/BIN (docs/setup.md)"

release_prefix
mkdir -p "$OUT/root"
ln -sfn "$OUT/root" "$OUT/wineprefix/dosdevices/f:"
T=$OUT/root/Projects/SHL
# as release_tree, with the project's other source folder, pm_shared, a real
# folder too (the layout of Sweet Half-Life's reconstruction builds)
rm -rf "$T"
mkdir -p "$T"
for e in "$SRC"/* "$SRC"/.[!.]*; do
	[ -e "$e" ] || continue
	n=$(basename "$e")
	case "$n" in
	.git) ;;
	dlls|pm_shared)
		mkdir -p "$T/$n"
		for f in "$e"/* "$e"/.[!.]*; do
			[ -e "$f" ] && ln -s "$f" "$T/$n/$(basename "$f")"
		done ;;
	*) ln -s "$e" "$T/$n" ;;
	esac
done
if ! env VC_WINEPREFIX="$OUT/wineprefix" \
	python3 "$TOOLS/release/sweet-half-life_server.py" "$T/dlls/hl.dsp" "$T/dlls/Releasehl" "$OUT/root"; then
	echo "$0: server build failed; every command is in $T/dlls/Releasehl/build.log and session.log" >&2
	exit 1
fi
release_report server "$T/dlls/Releasehl/hl.dll" \
	9d17a88e79ddfdc5dbf77f05276c2e9f422a843c43787a4f9f5f39cde3315805 dlls/hl.dll
exit $RC

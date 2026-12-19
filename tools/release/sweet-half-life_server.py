#!/usr/bin/env python3
"""sweet-half-life_server.py PROJECT.dsp OUTDIR DRIVE_F: build Sweet Half-Life's
server as the retail file's build was made, for sweet-half-life.sh.

PROJECT.dsp is dlls\\hl.dsp in the source tree that sweet-half-life.sh lays
out at retail's PDB path, F:\\Projects\\SHL; DRIVE_F is the folder that the
Wine prefix copy (VC_WINEPREFIX) maps as drive F:; OUTDIR is dlls\\Releasehl,
deleted first. The steps:

- a full build of hl.dsp with retail's two compilers: Visual C++ 4.0
  (10.00.5270, tree vc4/40) for every source but the 15 below, which VC6 RTM
  compiled with the Standard edition's back end (tree vc6std; their Rich
  header entries are C++ Standard 0x16, build 8168), and VC6's LINK (tree
  vc6);
- the PDB's history. Retail's CodeView record names a PDB created 2001-08-10
  22:28:12 UTC (its signature, 0x3b745ffc) and written by 46 links (its age).
  The full build's link runs with the clock frozen at the creation time and
  creates hl.pdb; links 2 to 45 relink into it (their time stands in for the
  PDB's unknown history and doesn't reach the image);
- the last link. Retail's export directory says 2001-08-23 12:12:34 UTC and
  its COFF header and debug directory 12:12:35: LINK writes hl.exp, with the
  first, a moment before the image. So the last link runs with the clock
  running from 12:12:34 plus a fraction of a second (libfaketime) until both
  stamps are retail's; before each try hl.pdb is put back as links 2 to 45
  left it, so the age stays 46.

Uses build_dsp.py (from the folder above this one); VC_TOOLCHAINS and
VC_WINEPREFIX come from the environment. SHL_LINK_OFFSETS (seconds, space
separated) overrides the offsets the last link tries.
"""
import datetime
import os
import re
import shutil
import struct
import subprocess
import sys
import tempfile

TOOLS = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), ".."))
sys.dont_write_bytecode = True  # no __pycache__ in the checkout
sys.path.insert(0, TOOLS)
import build_dsp  # noqa: E402

PDB_CREATED = "2001-08-10 22:28:12"  # the CodeView signature, 0x3b745ffc
PDB_LINKS = 46                       # the CodeView age
RELINK_TIME = "2001-08-23 12:00:00"  # links 2 to 45: a stand-in
LAST_LINK = "2001-08-23 12:12:34"    # the export directory's time stamp
STAMPS = (0x3b84f333, 0x3b84f332)    # retail's COFF header and export directory time stamps
OFFSETS = "0.8 0.5 0.9 0.2 0.0"      # seconds after LAST_LINK the last link's clock starts at
CONFIG = "hl - Win32 Release"
# The sources VC6 compiled; Visual C++ 4.0 compiled the rest.
VC6_SOURCES = ["akatiyama.cpp", "client.cpp", "game.cpp", "gamerules.cpp", "ggrenade.cpp", "hevsci.cpp",
               "hl_wpn_glock.cpp", "kingpin.cpp", "m16.cpp", "plasma.cpp", "plasmaball.cpp", "probe.cpp",
               "probeboss.cpp", "race.cpp", "vulcan.cpp"]


def stamps(dll):
    """The image's COFF header and export directory time stamps."""
    data = open(dll, "rb").read()
    pe = struct.unpack_from("<I", data, 0x3c)[0]
    nsect, = struct.unpack_from("<H", data, pe + 6)
    coff, = struct.unpack_from("<I", data, pe + 8)
    optsize, = struct.unpack_from("<H", data, pe + 20)
    opt = pe + 24
    export_rva, = struct.unpack_from("<I", data, opt + 96)
    for i in range(nsect):
        s = opt + optsize + 40 * i
        vsize, va, rawsize, raw = struct.unpack_from("<IIII", data, s + 8)
        if va <= export_rva < va + max(vsize, rawsize):
            return coff, struct.unpack_from("<I", data, export_rva - va + raw + 4)[0]
    sys.exit(f"{dll}: no export directory")


def main():
    if len(sys.argv) != 4:
        sys.exit(__doc__.split("\n\n")[0])
    dsp, out, drive_f = (os.path.abspath(p) for p in sys.argv[1:])
    if not os.environ.get("VC_WINEPREFIX"):
        sys.exit("sweet-half-life_server.py: set VC_WINEPREFIX to the prefix copy that maps drive F:")
    shutil.rmtree(out, ignore_errors=True)
    print(f"server: full build (Visual C++ 4.0, 15 sources VC6), link 1 of {PDB_LINKS} at {PDB_CREATED} UTC "
          "(creates hl.pdb)", flush=True)
    # output through a file, not a pipe (Wine's background services could keep a pipe open)
    with tempfile.TemporaryFile() as tmp:
        r = subprocess.run([sys.executable, os.path.join(TOOLS, "build_dsp.py"), dsp, CONFIG, out, "--name", "hl",
                            "--compiler", "vc40", "--compiler-file", ",".join(s + "=vc6std" for s in VC6_SOURCES),
                            "--linker", "vc6", "--drive", f"F:={drive_f}", "--link-time", PDB_CREATED, "--full"],
                           stdin=subprocess.DEVNULL, stdout=tmp, stderr=subprocess.STDOUT)
        tmp.seek(0)
        text = tmp.read().decode("latin-1")
    if r.returncode:
        sys.exit(f"full build failed ({r.returncode}):\n{text}")
    print("".join("  " + line + "\n" for line in text.splitlines() if line.startswith("compiled ")), end="", flush=True)

    # relink exactly as build_dsp.py did
    build_dsp.DRIVES.append((drive_f, "F:"))
    _, link, sources = build_dsp.parse_dsp(dsp, CONFIG)
    w = build_dsp.winpath
    objs = [os.path.join(out, os.path.splitext(os.path.basename(s["path"].replace("\\", "/")))[0] + ".obj")
            for s in sources if not s["exclude"]]
    link = [f for f in link if not re.match(r"^/(out|map|pdb|implib):", f, re.I) and f.lower() != "/map"]
    link += [f"/out:{w(os.path.join(out, 'hl.dll'))}", f"/map:{w(os.path.join(out, 'hl.map'))}",
             f"/pdb:{w(os.path.join(out, 'hl.pdb'))}", f"/implib:{w(os.path.join(out, 'hl.lib'))}"]
    args = ["LINK"] + link + [w(o) for o in objs]
    logged = [line for line in open(os.path.join(out, "build.log"), encoding="latin-1") if line.startswith("$ LINK ")]
    if not logged or logged[-1].rstrip("\n") != "$ " + " ".join(args):
        sys.exit("the relink's LINK command differs from the full build's (build.log)")
    dspdir = os.path.dirname(dsp)
    log = open(os.path.join(out, "session.log"), "w")

    def link_at(spec, what):
        build_dsp.LINK_TIME = spec
        rc, text = build_dsp.run(args, dspdir, log, "vc6")
        if rc:
            log.close()
            sys.exit(f"{what} failed:\n{text}")

    print(f"server: links 2 to {PDB_LINKS - 1} at {RELINK_TIME} UTC", flush=True)
    for k in range(2, PDB_LINKS):
        link_at(RELINK_TIME, f"link {k}")
    pdb = os.path.join(out, "hl.pdb")
    shutil.copyfile(pdb, pdb + ".before-last")
    start = datetime.datetime.strptime(LAST_LINK, "%Y-%m-%d %H:%M:%S")
    for off in os.environ.get("SHL_LINK_OFFSETS", OFFSETS).split():
        shutil.copyfile(pdb + ".before-last", pdb)
        t = start + datetime.timedelta(seconds=float(off))
        link_at("@" + t.strftime("%Y-%m-%d %H:%M:%S.%f"), f"link {PDB_LINKS}")
        got = stamps(os.path.join(out, "hl.dll"))
        ok = got == STAMPS
        print(f"server: link {PDB_LINKS} of {PDB_LINKS}, clock running from {LAST_LINK} + {off} s UTC: "
              f"image {got[0]:#x}, export {got[1]:#x}" + (" (retail's)" if ok else ", again"), flush=True)
        if ok:
            break
    else:
        log.close()
        sys.exit("no offset gave retail's time stamps; try others with SHL_LINK_OFFSETS")
    os.remove(pdb + ".before-last")
    log.close()


if __name__ == "__main__":
    main()

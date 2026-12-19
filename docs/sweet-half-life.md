# Sweet Half-Life 1.0

Sweet Half-Life is a single-player side story to Half-Life: the player is
Gordon McGinley, a warehouse manager at Black Mesa. Concept by Marc Ellis,
maps by Koumei Satou, code and models by Gareth Lough. Version 1.0 was
released on 23 August 2001 for Half-Life 1.0.1.6 (`hlversion "1016"`). Its
campaign splits into two routes, through Xen or through the alien ship,
with an ending for each, and it has two training maps. It ships one game
DLL:

- `dlls/hl.dll`, the server: the game logic, monsters and weapons.

There is no `client.dll` and no `cldll` line in `liblist.gam`: the mod
runs on Half-Life's own client.

The branch [`sweet-half-life`](../../../tree/sweet-half-life) holds C++
source that compiles back into that file, byte for byte but one (see
[Status](#status)). It is Valve's Half-Life SDK history up to the tag
`v2.0` (`7e9f0c8`, 2000-06-05), plus 62 commits without merges. The first
of them adds the single-player game code from SDK 2.2b, which 2.0 lacks.
Each commit message says what the change matched and why. This page
describes commit `153ac68`, the head of the branch.

## Status

The server rebuilds identical to retail in every byte but one: a padding
byte that the linker doesn't write.

| | Server `hl.dll` |
|---|---|
| File in the mod folder | `dlls/hl.dll` |
| Size | 1,364,022 bytes |
| SHA-256, retail | `9d17a88e79ddfdc5dbf77f05276c2e9f422a843c43787a4f9f5f39cde3315805` |
| SHA-256, release build | `25f001b71959430ec894022f9817e9f3f29f3471153ec0d1bc16e0728fc95ca5` |
| Bytes that differ | 1: file offset 0xf015f (address 0x100f015f), 0x8b in retail, 0 in the build |
| Link time (UTC) | 2001-08-23 12:12:35; export directory 12:12:34 |
| Project | `dlls/hl.dsp`, "hl - Win32 Release" |
| Source as it is since | `153ac68` (2026-10-28); one byte from retail since 2026-10-29, with the `vc6std` tree |

Verified on 2026-12-20: release builds from a fresh clone of `153ac68`
give the SHA-256 above, and `cmp` finds only that byte.

**The byte left.** 0x100f015f is the last of four padding bytes between
the debug directory (28 bytes at 0x100f0140) and the first constant of
`.rdata`. LINK doesn't write that padding: it keeps whatever the buffer
held, 0x8b on the original machine in 2001. Under Wine the buffer is zeroed,
with either C runtime. The byte is no fact about the source or the build;
only planting it would reproduce it, and the release script doesn't.

**What "identical" means for the rest.** Every function is retail's, at
retail's address, and every other byte of the file is retail's: headers,
time stamps, debug record, Rich header. It doesn't mean that every line of
the source is the mod's own text. A compiled DLL doesn't record names,
comments, or text that compiled to no code, and for a few bytes the cause in
retail's source left no other trace. In those places the branch has a
marked stand-in:

- 124 unused `extern` declarations in 13 files and two unused static
  members in a 14th, where SHL's files had declarations that are unknown
  but that the compiler counted (see [Placeholders](#placeholders));
- one unused global in `race.cpp`, for a gap in `.bss`;
- in the build: 44 of the PDB's 46 links.

## What the code is

Sweet Half-Life was built from SDK 2.0's shared files (`mp.dsp`'s) plus
Valve's single-player files of the same era, in the SDK's `hl.dsp`
"Release" configuration, without `CLIENT_WEAPONS`. Gunman Chronicles was
built on the same base. The engine interface is SDK 2.0's:
`GiveFnptrsToDll` copies 140 engine functions, `GetEntityAPI` checks
interface version 140.

The DLL's code comes from **two compilers, both without optimisation**:

- **Visual C++ 4.0** (10.00.5270) compiled 96 objects, 95 of them with
  code: 94 SDK files and SHL's `hassault.cpp`. Its code saves `ebx`, `esi`
  and `edi` in every function, uses near jumps only, puts switch tables
  inside the function, guards every `fdiv` with the Pentium FDIV check, and
  has C++ exception frames (`/GX`). Its objects carry no `@comp.id`, so the
  Rich header counts them as unmarked.
- **Visual C++ 6.0** (RTM, build 8168) with the Standard edition's back
  end compiled 15 objects: `client.cpp`, `game.cpp`, `gamerules.cpp`,
  `ggrenade.cpp`, `hl_wpn_glock.cpp` and ten of SHL's own files. The
  Standard edition ignores `/O2`, so this is VC6's `/Od` code. No `/GX`,
  no FDIV checks. The Rich header counts these as C++ Standard (product ID
  0x16).
- VC6's LINK linked the DLL, with VC6's static C runtime (`/MT`, LIBCMT).

[compilers.md](compilers.md#sweet-half-life) says how each compiler was
identified.

SHL adds 28 entity classes, most of them in 11 new source files: the kingpin (the Xen route's
final boss, with its orbiters, spires, rocks and teleport markers), the
flying probe and the probe boss with its boss nodes, the race (an alien
soldier with a plasma gun), the HEV scientist, the human assault (a
minigun soldier), the akatiyama rocket, and three weapons, the M16, the
vulcan minigun and the plasma gun, with their ammunition. It also changes
SDK files: a 15th monster class and a second relationship table for when
the grunts are allied (`trigger_playerally`), more squad slots, green blood
decals, a Xen health kit, a screen shake that also reaches players in the
air, deathmatch damage and impulse 101 for the new weapons, and three
variables past the end of the engine's `globalvars_t`. The class
`CXenHealth` (`item_xenhealthkit`) is in `healthkit.cpp`, `trigger_playerally`
in `triggers.cpp`.

## The retail files

The retail DLL is not in this repository. It comes from the mod's release
archive:

- Page: ModDB, "Sweet Half-Life 1.0" (download 8464),
  <https://www.moddb.com/mods/sweet-half-life/downloads/sweet-half-life-10>,
  added 2007-09-07 by HLMODCHECKER.
- File: `shl_release_10.zip`, 25,318,887 bytes.
  - MD5 `687087540344e2b2d2d4b01a3dbdbaef` (the value ModDB lists);
  - SHA-256 `fbaffb6eb59bcf17131329272724a3b3e5b48bdc04f7539615c60f3c6d3b78d3`.

The zip holds the mod folder `SHL/` (16 entries, August 2001), with the
DLL at `SHL/dlls/hl.dll` (`liblist.gam` says `gamedll "dlls\hl.dll"`).
That `SHL/` folder is what the release script's `RETAIL` variable expects.

## Rebuilding

### What you need

- The toolchain folder from [setup.md](setup.md) with three trees: `vc4/40`
  (Visual C++ 4.0), `vc6std` (VC6 with the Learning Edition's back end) and
  `vc6` (for LINK and the libraries), and `wineprefix/`.
- Wine (we used 11.0 with a win64 prefix), libfaketime's `faketime` (we
  used 0.9.12), Python 3 (standard library only), `sha256sum` and `cmp`.
- A checkout of the `sweet-half-life` branch.

The branch stores its sources with CRLF line ends and has no
`.gitattributes`. Leave `core.autocrlf` off (the default on Linux).

### Commands

From a checkout of `main`:

```sh
git worktree add ../shl sweet-half-life
RETAIL=/path/to/Half-Life/SHL VC_TOOLCHAINS=/path/to/toolchains \
    tools/release/sweet-half-life.sh ../shl ../shl-build
```

`RETAIL` is optional. The script prints the built file, its SHA-256,
retail's, and with `RETAIL` the `cmp` count: `1 of 1364022 bytes differ`.
It exits with 1, since the file is not identical. A run took 40 seconds on
our machine. [rebuild/sweet-half-life.md](rebuild/sweet-half-life.md) has
the same steps as exact commands.

### What the script does

Retail's debug record names `F:\Projects\SHL\dlls\Releasehl\hl.pdb`, so
SHL's tree was at `F:\Projects\SHL`.

1. It copies the toolchain's Wine prefix into the build folder once and
   maps the copy's drive `F:` to a folder inside the build folder.
2. It lays out `F:\Projects\SHL` as symlinks into the checkout. `dlls` and
   `pm_shared`, the folders with the project's sources, are real folders of
   per-file symlinks.
3. It deletes `dlls\Releasehl` and builds `hl - Win32 Release` of
   `dlls\hl.dsp` in full with `tools/build_dsp.py`: `--compiler vc40` for
   every source and `--compiler-file` naming the 15 VC6 sources `vc6std`,
   `--linker vc6`. The `.dsp` itself says which flags each compiler gets
   (`# SUBTRACT CPP /GX /QIfdiv` for the VC6 files). LINK runs with the
   clock frozen at 2001-08-10 22:28:12 UTC and creates `hl.pdb`.
4. It links 44 more times into the same `hl.pdb`, at 2001-08-23 12:00:00
   UTC. Retail's CodeView record has age 46; these links stand in for the
   unknown history in between and change nothing but the age.
5. The 46th link runs with the clock *running* from 2001-08-23 12:12:34
   UTC plus a fraction of a second. Retail's export directory says 12:12:34
   and its COFF header and debug directory 12:12:35: LINK writes `hl.exp`,
   which holds the export directory, a moment before the image. The script
   tries the offsets 0.8, 0.5, 0.9, 0.2 and 0.0 seconds and keeps the first
   that gives both stamps, putting `hl.pdb` back before each try so that the
   age stays 46. On our machine 0.8 does it (0.5 and 0.2 gave 12:12:34 for
   both); `SHL_LINK_OFFSETS` overrides the list.

The flags, from `hl.dsp`:

| | |
|---|---|
| Compile | `/G5 /MT /W3 /GX /Zi /Od /QIfdiv /YX`, defines `NDEBUG WIN32 _WINDOWS QUIVER VOXEL QUAKE2 VALVE_DLL`; the 15 VC6 files without `/GX /QIfdiv` |
| Link | `/subsystem:windows /dll /map /debug /machine:I386 /def:.\hl.def`, `/incremental:no` |
| Sources | 108 `.cpp`, 3 `.c` |

`build_dsp.py` leaves out the IDE-only `/Fr` and `/FD`.

**Full builds only.** VC 4.0's code depends on how many symbols the front
end has numbered before each function (see [Placeholders](#placeholders)),
and a precompiled header that `build_dsp.py` rebuilds for an incremental
compile holds a different count than the one a full build leaves. An
incremental build flips operand orders in some functions.

### Toolchain files

| File | Version | SHA-256 |
|---|---|---|
| `vc4/40/BIN/CL.EXE` | 10.00.5270 | `f097e736bb04d38391c8b524945d58809ec4c42e97c056eca6f40bba2de910c3` |
| `vc4/40/BIN/C1.EXE` | 10.00.5270 | `7a7c14aff9631b9460a5666a8c344a5a177fce125ba3c4e9c2a4d57c7f402bb2` |
| `vc4/40/BIN/C1XX.EXE` | 10.00.5270 | `3376b1dfaff0bdb1018b13fbb22cf407858044f327d4bbc3e4d9335640aea7f0` |
| `vc4/40/BIN/C2.EXE` | 10.00.5270 | `820ed4e4930db97bcba646afb88fdb7d1f329631ca8e5b84096c0d6daa82e9a9` |
| `vc6std/VC98/BIN/CL.EXE` (the Learning Edition's) | 12.00.8168 | `bdc8b313c2b594536c825cf02c6692d6263cc65c08b0f9048e54d07fb04acf44` |
| `vc6std/VC98/BIN/C1XX.DLL` | 12.00.8168 | `4095e9e8de5ac4b13dbfe310abb8de711475b1a92c5f94375919947937f3237e` |
| `vc6std/VC98/BIN/C2.DLL` (the Learning Edition's) | 11.99.8168 | `f849b976db7a4377c361ab9ab4eebe3903bd21cb24db6b265542593fc8e1ee62` |
| `vc6/VC98/BIN/LINK.EXE` (as on the CD) | 6.00.8168 | `08d3a4c9701c8f6c871b2c48bd74d07422aa1f86e5d9a4ddb2c9bd6a88b857e7` |
| `vc6/nativecrt/LINK.EXE` (MSVCRT import renamed) | 6.00.8168 | `a48e47ff5c7410276e1fc78c5e7d7107d5202386439b0b60543147d719997336` |
| `vc6/nativecrt/MSVCRX.DLL` (the CD's `MSVCRT.DLL`) | 6.00.8168 | `fb6260b07c05bdbcb6928156da514be5b6b69f095b335692ba46c561d85bd5f8` |
| `vc6/VC98/LIB/LIBCMT.LIB` | | `1ef9c27b4f76031e40fcbdf7d518adc4969f90d6a00dd1ea88697907268c1b2b` |
| `vc6/VC98/LIB/OLDNAMES.LIB` | | `348a220e94f90bd9f530514ae59ff9b044b76e2056f52b45df406c12d2156afb` |
| `vc6/VC98/LIB/KERNEL32.LIB` | | `cd4a546f71481319aeee455aa0fb51698a094f9d3e6d8339acf445489a263c68` |

VC 4.0's objects don't depend on Wine: with the CD's own `MSVCRT40.DLL` in
place of Wine's they come out identical, and so they do with a larger
environment or longer source file names.

### If your build differs

| Symptom | Cause |
|---|---|
| The Rich header's 15 C++ entries say product 0x0b (Professional), not 0x16 | the VC6 files were compiled with `vc6`, not `vc6std` |
| Hundreds of functions differ in code shape | the VC 4.0 files were compiled by VC6, or by VC 4.1 or 4.2 |
| Operands of compares and multiplies swapped in some VC 4.0 functions | an incremental build, or a source edit that adds or removes declarations or string literals before them |
| PDB age other than 46, or a new signature | `dlls\Releasehl` wasn't empty, or links were added or left out |
| The export directory's time stamp equals the COFF header's | the last link's clock started too late or too early; try other `SHL_LINK_OFFSETS` |
| The PDB path and the debug record's size differ | the tree wasn't at `F:\Projects\SHL` |

## What the image holds besides code

[reproducing.md](reproducing.md) explains each part in general. For SHL's
`hl.dll`:

| Item | Retail | How the build gets it |
|---|---|---|
| PDB record (CodeView NB10) | `F:\Projects\SHL\dlls\Releasehl\hl.pdb`, signature 0x3b745ffc (2001-08-10 22:28:12 UTC), age 46 | The tree at that path on drive `F:`; the first link at the signature's time, 45 more into the same PDB. |
| Time stamps | COFF header and debug directory 0x3b84f333 (2001-08-23 12:12:35 UTC); export directory 0x3b84f332 (12:12:34) | The last link with a running clock (step 5 above). |
| Rich header | Utc12 C 8168 ×124, Utc12 C++ 8168 ×8, Utc12 C++ Standard 8168 ×15, Masm 6.13 7299 ×40, Lib 8034 ×3, AliasObj 7291 ×3, Linker 6.00 8168 ×1, Import0 ×77, and 96 unmarked objects | The two compilers per file; `vc6std`'s `C2.DLL` stamps the Standard edition's product ID. The 8 Professional C++ objects are LIBCMT's exception support, linked because of the VC 4.0 files' `/GX`. The 96 unmarked ones include `tempmonster.obj`, which has no code. |
| PE header position (`e_lfanew`) | 0xe8 | Follows from the object count. |
| Imports | KERNEL32, 77 functions | The static C runtime and LINK on the CD's `MSVCRT.DLL`. |
| Exports | 551: 273 entity factories, 275 decorated Think/Touch/Use/Blocked members, `GetEntityAPI`, `GetEntityAPI2`, `GiveFnptrsToDll` | `hl.def` and the `EXPORT` macro. |
| Identical-code folding | none: `/debug` turns it off | |
| Padding | zero, except the one byte above | Wine hands LINK zeroed memory. |

## What in the source is not known from retail

Every function of the DLL comes out of the branch byte for byte, at its
retail address. The source text is one spelling that does so. This
section lists the lines that exist for another reason. A few source
comments point to `PLAN.md`: that was the reconstruction's working notes
and is not in this repository; this page carries what they said.

### Placeholders

**VC 4.0's tie order.** For a compare, add or multiply with two equally
cheap operands (`m_flNextAttack <= gpGlobals->time`, `i < count`, `a * b`),
VC 4.0 picks which operand to load first from how many symbols its front
end has numbered before the function, not from the source. The choice
flips every 17 symbols or so (17.1 on average). An `extern`, a typedef or a
global counts one, a prototype one plus one per parameter, an enum one per
enumerator, and every string literal in a function body one; comments,
`#define`s, names and command-line options don't count. So a file's
declarations before a function, even unused ones, decide some of its
instructions.

Where SHL's files had more declarations than the SDK's, the branch first
uses real ones: the prototype of `UTIL_ScreenShakeAir` in `util.h`,
`CLightning`'s class declaration moved into `effects.h`, and the 1999 form
of `animation.cpp` without its `BOOL` typedef. Where nothing real fits, a
block of unused declarations stands in, named `__shl_unknown_*` or
`__*_unknown*`, each marked as a placeholder in a comment:

| Where | Count | Placed before |
|---|---|---|
| [`dlls/effects.h:254-266`](../../../blob/sweet-half-life/dlls/effects.h#L254-L266) | 5 | the end of the header (seen by 17 files) |
| [`dlls/combat.cpp:39-45`](../../../blob/sweet-half-life/dlls/combat.cpp#L39-L45) | 1 | `SpawnRandomGibs` and `FireBullets` |
| [`dlls/agrunt.cpp:28`](../../../blob/sweet-half-life/dlls/agrunt.cpp#L28) | 1 | the file's code |
| [`dlls/barney.cpp:30`](../../../blob/sweet-half-life/dlls/barney.cpp#L30) | 1 | the file's code |
| [`dlls/hassault.cpp:28`](../../../blob/sweet-half-life/dlls/hassault.cpp#L28) | 1 | the file's code |
| [`dlls/nihilanth.cpp:24-26`](../../../blob/sweet-half-life/dlls/nihilanth.cpp#L24-L26) | 3 | the file's code |
| [`dlls/squeakgrenade.cpp:26-30`](../../../blob/sweet-half-life/dlls/squeakgrenade.cpp#L26-L30) | 5 | the file's code |
| [`dlls/xen.cpp:92-100`](../../../blob/sweet-half-life/dlls/xen.cpp#L92-L100) | 9 | `CXenPLight::Spawn` |
| [`dlls/ichthyosaur.cpp:631-635`](../../../blob/sweet-half-life/dlls/ichthyosaur.cpp#L631-L635) | 5 | `CIchthyosaur::RunTask` |
| [`dlls/bigmomma.cpp:313-314`](../../../blob/sweet-half-life/dlls/bigmomma.cpp#L313-L314) | 2 static members | the end of `CBigMomma` |
| [`dlls/controller.cpp:589-591`](../../../blob/sweet-half-life/dlls/controller.cpp#L589-L591), [`1118-1130`](../../../blob/sweet-half-life/dlls/controller.cpp#L1118-L1130) | 3, 13 | `LookupFloat`, `MoveExecute` |
| [`dlls/monsters.cpp:1798-1808`](../../../blob/sweet-half-life/dlls/monsters.cpp#L1798-L1808), [`2272-2274`](../../../blob/sweet-half-life/dlls/monsters.cpp#L2272-L2274), [`2572-2581`](../../../blob/sweet-half-life/dlls/monsters.cpp#L2572-L2581) | 11, 3, 10 | `Move`, `FindCover`, `ChangeYaw` |
| [`dlls/player.cpp:1611`](../../../blob/sweet-half-life/dlls/player.cpp#L1611), [`1807-1815`](../../../blob/sweet-half-life/dlls/player.cpp#L1807-L1815), [`2411-2417`](../../../blob/sweet-half-life/dlls/player.cpp#L2411-L2417) | 1, 9, 7 | `AddPointsToTeam`, `UpdateStepSound`, `CheckSuitUpdate` |
| [`dlls/util.cpp:377-385`](../../../blob/sweet-half-life/dlls/util.cpp#L377-L385), [`421-429`](../../../blob/sweet-half-life/dlls/util.cpp#L421-L429), [`667`](../../../blob/sweet-half-life/dlls/util.cpp#L667), [`1090-1105`](../../../blob/sweet-half-life/dlls/util.cpp#L1090-L1105), [`2473`](../../../blob/sweet-half-life/dlls/util.cpp#L2473) | 9, 9, 1, 16, 1 | `UTIL_AngleDiff`, `UTIL_EntitiesInBox`, `FixedUnsigned16`, `UTIL_Approach`, `CRestore::ReadFields` |

How they were placed: `effects.h`'s five (`6a38007`) took the VC 4.0
functions that didn't match in a standalone compile from 61 to 41, across
nine files that include it. `combat.cpp`'s one (`7679b2f`) fits anywhere
from the includes to `SpawnRandomGibs`. The rest (`1e9ba74`) fix 23
functions in 12 files; each block's size and position was chosen by
compiling the file alone with VC 4.0 and comparing every function of the
object with retail. The evidence gives each block's count only up to
multiples of about 17 and its position only within a window: the committed
block is one choice that matches, and the real declarations could have been
anything that counts the same.

**`.bss`.** [`dlls/race.cpp:60`](../../../blob/sweet-half-life/dlls/race.cpp#L60)
declares `int __shl_unknown_race_1;` before `iRaceMuzzleFlash` (`153ac68`).
Retail's `.bss` has 4 more bytes right before `iRaceMuzzleFlash`, after
the last variable of `pm_shared.obj` that code refers to: an unreferenced
global, in `race.cpp` or at the end of an object before it. Nothing names
it. Without it `CRace::HandleAnimEvent` reads `iRaceMuzzleFlash` 4 bytes
off.

### Other choices and guesses

- **File names of SHL's own sources.** The binary has no file names. The
  new objects' positions in the link, which follows `hl.dsp`'s alphabetical
  list, bound each name: `akatiyama` between `airtank` and `animating`,
  `hassault` between `hassassin` and `headcrab`, `hevsci` between
  `healthkit` and `hgrunt`, `kingpin` between `items` and `leech`, `m16`
  between `lights` and `maprules`, `plasma` between `plane` and `plats`,
  `probe` between `pm_shared` and `python`, `race` between `python` and
  `rat`, `vulcan` between `util` and `weapons`. Where the inline functions
  sit shows where an object ends: `probe.obj` and `probeboss.obj` are two
  objects, and so are `plasma.obj` and `plasmaball.obj`; those two second
  names are ours. `akatiyama.h` and `plasmaball.h` are ours too.
- **Class, member and entity names.** Entity names come from the exported
  factories, class and method names from the decorated exports of Think,
  Touch, Use and Blocked functions, member names from the save tables,
  which store them. Names nothing records are ours: among them
  `CKingpinOrbiter`, `CPlasmaGun`, `C768mmAmmoBox`, `CPlasmaCell`,
  `CTriggerPlayerAlly`, `UTIL_ScreenShakeAir`, the weapon IDs, unsaved
  members and every local variable.
- **Local variable names in VC6 code.** VC6 `/Od` lays out a function's
  locals by a hash of their names, so the names decide the stack offsets.
  Every local name in the VC6 files was chosen to give retail's frame.

### `// sic` lines that keep retail's behaviour

Where retail has a bug or an oddity, the source keeps it, marked `// sic`
or `(sic)`:

- `CAkatiyama::m_pTarget` is a pointer, saved as an `EHANDLE`
  (`akatiyama.h`);
- the kingpin's pain sound compares its health with the nihilanth's skill
  value; its teleport schedule is named like its strafe schedule
  (`"KingpinStrafe"`); its lightning passes a position as the damage
  direction; its explosion switches on its own movetype, not the victim's;
  `kingpin_teleport_destination` is a plain `CBaseEntity` (`kingpin.cpp`);
- the plasma balls send their final spray from a trace that is filled only
  when they hit the world, and one of them has an unused `iPitch`
  (`plasmaball.cpp`);
- `iRaceMuzzleFlash` is never set (`race.cpp`).

### Preprocessor directives

Every conditional comes from Valve's SDK text the file is based on; none
was added. The project defines are `hl.dsp`'s own, without
`CLIENT_WEAPONS`: `GetWeaponData`, `UpdateClientData` and
`CBasePlayer::ItemPostFrame` match only without it. The new headers have
ordinary include guards.

### Build stand-ins

- Links 2 to 45 of the PDB, at a made-up time (2001-08-23 12:00:00 UTC):
  only the count (the age) and the first and last links' times are known.
- One full build in project order stands in for SHL's own build history.

## How identity was reached

| Step | Bytes that differ |
|---|---|
| `0fe007c`: every function retail's but 23, and one data reference; the release environment (`F:` tree, PDB history, time stamps); the VC6 files compiled by VC6 Professional | 346 |
| `1e9ba74`: the placeholders for VC 4.0's tie order (23 functions in 12 files) | 99 |
| `153ac68`: the `.bss` placeholder in `race.cpp` | 97 |
| The 15 VC6 files compiled by `vc6std`, so that the Rich header says Standard edition | 1 |

The first row's 346 bytes were 239 in `.text` (the 23 functions and
`CRace::HandleAnimEvent`'s 2 bytes), 10 in `.reloc` (the same functions'
relocations at other offsets), 96 in the Rich header and the padding byte.

## Check it yourself

```sh
git worktree add ../shl sweet-half-life
RETAIL=/path/to/Half-Life/SHL VC_TOOLCHAINS=/path/to/toolchains \
    tools/release/sweet-half-life.sh ../shl ../shl-build
cmp -l /path/to/Half-Life/SHL/dlls/hl.dll ../shl-build/root/Projects/SHL/dlls/Releasehl/hl.dll
```

`cmp -l` prints one line, ` 983392 213   0`: offset 0xf015f counted from 1,
0x8b (octal 213) in retail, 0 in the build.

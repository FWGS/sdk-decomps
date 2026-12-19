# Rebuilding Sweet Half-Life 1.0

The mod has one DLL, the server. It rebuilds identical to retail but for
one byte, which LINK never writes (padding that kept leftover memory on the
original machine). Needs the [shared steps](README.md) with the trees
`vc6`, `vc6std` and `vc4/40`. Background:
[sweet-half-life.md](../sweet-half-life.md).

1. Get the retail files (optional, for `cmp`): `shl_release_10.zip` from
   <https://www.moddb.com/mods/sweet-half-life/downloads/sweet-half-life-10>
   into `$DL`, then:

   ```sh
   7z x -o"$WORK/retail/sweet-half-life" "$DL/shl_release_10.zip"
   sha256sum "$WORK/retail/sweet-half-life/SHL/dlls/hl.dll"
   ```

   ```
   9d17a88e79ddfdc5dbf77f05276c2e9f422a843c43787a4f9f5f39cde3315805  .../dlls/hl.dll
   ```

2. Check out the branch:

   ```sh
   git -C "$MODS" worktree add "$WORK/src/sweet-half-life" sweet-half-life
   ```

3. Build and compare (about a minute):

   ```sh
   cd "$MODS"
   RETAIL=$WORK/retail/sweet-half-life/SHL tools/release/sweet-half-life.sh "$WORK/src/sweet-half-life" "$WORK/build/sweet-half-life"
   ```

   The sources sit at `F:\Projects\SHL`, retail's path: drive `F:` of the
   prefix copy in the build folder.

4. Expected: `differs from retail` with SHA-256
   `25f001b71959430ec894022f9817e9f3f29f3471153ec0d1bc16e0728fc95ca5`
   and `1 of 1364022 bytes differ`; exit code 1. The byte:

   ```sh
   cmp -l "$WORK/retail/sweet-half-life/SHL/dlls/hl.dll" \
       "$WORK/build/sweet-half-life/root/Projects/SHL/dlls/Releasehl/hl.dll"
   ```

   ```
    983392 213   0
   ```

   That is file offset 0xf015f (`cmp` counts from 1 and prints the bytes in
   octal): 0x8b in retail, 0 in the build.

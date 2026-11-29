# dk_bake — off-console bake + byte-compare for `dk_shaders.pak`

The console builds its deko shader pack itself on first start
(`src/nv2a_dk/dk_compile.c`): every shader in the game's XBE, plus the keys
earlier runs recorded in `dk_keys.bin`, each compiled by the same generators
(`src/nv2a_dk/dk_gen.c` + `dk_shadergen.c`) through uam. This host tool runs
that same pipeline off the console, so a release can ship a full pack and a
fresh install skips the first-start compile hitch (`dk_compile_wait`).

## Build

```sh
tools/dk_bake/build-host.sh   # cmake + make, host toolchain; leaves build/dk_bake
```

The stamp is computed by the same recipe as the console build
(`src/nv2a_dk/CMakeLists.txt`), so a baked pack carries the stamp the NRO
expects. A pack with another stamp is rebuilt anew on first start.

## Bake

```sh
tools/dk_bake/build/dk_bake bake --xbe default.xbe [--keys dk_keys.bin] --out dk_shaders.pak
```

Keys come from the game's XBE (`dk_xbe_scan.c`: every vertex program and
pixel-shader definition it ships) and, when given, a console-made
`dk_keys.bin` (the runtime-met combiner setups no file holds). Each combiner
setup is built twice — with the alpha test, and with it compiled out — as on
the console. Entries are sorted by kind then key, so the same inputs always
produce the same bytes. A bake from the XBE alone covers every shader the
first start waits on; the console appends the rest as draws meet them.

## Verify

```sh
tools/dk_bake/build/dk_bake verify --pack dk_shaders.pak [--xbe default.xbe] [--keys dk_keys.bin]
```

Rebuilds the same keys on the host and compares each DKSH module
byte-for-byte with the pack's, reporting `identical / different / missing /
extra` counts. Exit 0 only when nothing differs and nothing is missing.
A pack whose stamp is not this build's is reported, not failed: it was made
by other generators, so differing modules are expected for the generators
that changed, and the console would rebuild that pack anew.

## Determinism — the precondition

The byte-identical check only means something when DKSH output is
deterministic: same key, same bytes, host vs console and run vs run. Test it
before promising the check:

```sh
tools/dk_bake/build/dk_bake bake --xbe default.xbe --out /tmp/pack-a.pak
tools/dk_bake/build/dk_bake bake --xbe default.xbe --out /tmp/pack-b.pak
cmp /tmp/pack-a.pak /tmp/pack-b.pak   # must be silent
```

If the two packs differ, the check is not deliverable and the verify half
degrades to "loads and the shader count matches" — report that honestly
rather than promising a check that cannot be kept.

## Release

`tools/switch/build.sh` with `RELEASE=1` bakes the pack from the game's XBE
and ships it in the release zip (`switch/jsrf-unleashed/dk_shaders.pak`).
`DK_BAKE_PACK=<path>` ships a pre-baked pack instead. A failed bake only
warns: the release still ships, and the console builds the pack itself on
first start.

## Provenance

The pipeline shape (bake the cache off-console, compare a console-made cache
byte-for-byte, ship the baked cache in the release) follows the description
of Shadow-nx's `tools/bake_shaders.sh`; the code here is fresh, written
against JSRF's own pack format and generators. JSRF's generators emit GLSL
directly, so there is no SPIR-V stage. Shadow-nx is GPL-3.0; nothing of it
is copied here. JSRF is MIT.

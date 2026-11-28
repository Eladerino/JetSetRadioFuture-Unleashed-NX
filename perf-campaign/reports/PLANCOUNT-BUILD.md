# PLANCOUNT build record - JSRF Route B (additive counters)

Lab-only build. Desk/build only: no console contact, no session marker,
no GitHub writes, no PC launches, no P1/P2 build.

## Base (verified 2026-11-20 ~22:14 NST, LOQ probe)

- segtime2 tree `~/jsrf-nx-segtime2` HEAD `7247c59d306d489ae26eb570b2b7e6a94b026384` - matches runbook.
- Staged segtime2 NRO sha256 `bc2cd91fb528a211d0d75a833010e5f3e723e159e0baf99f3a9001f77f9087ed`, 47,044,805 B - matches runbook.
- Combine HEAD `e6c5cabf0c5e5fc94eafbb0825c4b6398d3d9691` (reference only).
- build slot at probe time: `state=free` (released 2026-11-21T01:39:39Z after r100 build DONE).
- segtime2 build route (L2L3-DESIGN.md "Build and gates" + `~/segtime2-build.sh`):
  unprofiled twin, pass A -> chains 1-3 -> pass B1 (FP), driver `~/segtime2-build.sh`,
  work dir `~/jsrf-switch-build-segtime2` (deleted after build), input
  `~/jsrf-nx-combine/game_extracted`.

## Expected chain gates (segtime2, from `~/segtime2.status`)

- recomp: 9333/9342 functions (0 failed)
- chain1: 9333 entries, 0 back edges
- chain2: 9222 of 9333, 42852 wrapped, 1459 x87; fingerprints d5e56da6 -> 465aaa33
- chain3: 963 functions, 8189 sites, 209 left
- RECOMP_PREEMPT markers: 17566
- FP: 763
- Product: 47,044,805 B, sha256 bc2cd91f..., stamp 0.5.5-switch-1-g7247c59, 0.gcda strings

(Host-only patch: recomp/chain/FP gates should reproduce exactly; NRO size/sha/stamp will differ.)

## Patch

`~/workspace/jsrf-next-hunts/plancount.patch` (4 hunks, 2 files; dry-run
verified against the segtime2-tree copies, applied output byte-identical
to the edited files). Additive counters only, zero behaviour change.

- `src/kernel/nv2a_pb_exec_dk.c`:
  - New section after `nv2a_pb_exec_rest_top` (exec ~2275): latch
    `plancount_on` via `nv2a_perf_switch("RECOMP_PB_PLANCOUNT")`
    (house pattern, **default ON** - lab-only build; flight options set
    it explicitly to 1), exported `nv2a_plancount_on`; class table
    `s_pc_class[0x2000/4]` built once by `plancount_class_init`;
    counters `s_pc` (exec_calls, words[5], same[5], key_writes, draws,
    bust_draws) + `s_pc_key_moved` flag; `plancount_note` (one
    exec_method call), `plancount_draw` (one describe_state call),
    accessor `nv2a_pb_exec_plancount(uint64_t out[14])`.
  - `nv2a_pb_exec_method` top: `plancount_note(subch, method, param);`
    - counts every call from both paths (remainder loop + word-by-word);
    classification only for subch 0, method < 0x2000.
  - `describe_state` top: `plancount_draw;` - one draw per
    describe_state call; bust_draws counts draws whose key moved.
- `src/nv2a_dk/nv2a_dk.c`: new scope in `nv2a_dk_perf` after the
  segtime2 block, before the rest-top block: prints one
  `[plan-count]` line per [perf] block (2 s) when the latch is on,
  deltas per frame like the segtime2 lines:
  `exec N/f; rs N/f same P%; surf_store N/f same P%; surf_clip N/f
  same P%; tex0 N/f same P%; tex13 N/f; W N/f proj N us/f; key N/f
  draws N/f busts/draw X.XX bust_draws P%`.
- Whitelist (DESIGN §2.1, verified by script against the patch):
  RS 18 methods (capture_render_state set minus 0x0214 zeta, which is
  excluded as not pure - dma_resolve reads the arena high-water);
  SURF_STORE 3 (0x020C pitch, 0x0210 colour offset, 0x1D90 clear
  value); SURF_CLIP 3 (0x0200/0x0204/0x0208); TEX0 5 stage-0
  (0x1B00/0x1B04/0x1B08/0x1B10/0x1B1C); TEX13 15 (same five at
  stages 1-3, informational only, never admitted); word classes
  mutually disjoint. P2 key (DESIGN §2.2) 14 methods: surface
  0x0200/0x0204/0x0208/0x020C/0x0210/0x0214 + texture offset
  0x1B00+0x40*s and palette 0x1B20+0x40*s, s=0..3. Clear value is a
  P1 surface store but NOT a key input (describe_state never reads
  it). KEY-only methods (zeta + 4 palettes) count key_writes only,
  never a word class (fixed during desk review - first draft would
  have misfiled them as TEX13).
- Same-value test reads `s_reg[(method & 0x1FFC)/4]` at exec_method
  entry, before that call's shadow_write - exactly the comparison
  shadow_write itself makes, so param == shadow is exactly the
  elision shadow_write would take.
- No store, call, or branch outcome changes: the note/draw functions
  only read the class table + shadow and increment file-local
  counters; the print only formats into the 4096 B [perf] buffer
  (guarded `at + 450 < n`). Same cross-thread read pattern as the
  existing s_ws/segtime2 counters (dk_perf reads while the executor
  writes).
- Existing RECOMP_SEGTIME2 buckets and rest-top lines untouched.

## Build

- build slot: held since **2026-11-21T01:53:14Z** (read back
  verified); note "plancount Route B twin build (segtime2 7247c59 +
  additive counters)". Prior state free (released 01:39:39Z after r100).
- Scratch clone `~/jsrf-nx-plancount` cloned from `~/jsrf-nx-segtime2`
  (HEAD 7247c59d..., describe v0.5.5-switch-1-g7247c59, clean).
  No PLANCOUNT/plancount/s_pc_class collisions in tree before patch.
- Patch applied clean (`git apply --check` OK): 2 files, +209/−0.
  Committed locally (never pushed): **9cf0adb39f2c0216397e4391bf59404909a75583**,
  short **9cf0adb**, describe **v0.5.5-switch-2-g9cf0adb** → expected
  stamp **0.5.5-switch-2-g9cf0adb**. Spot checks: plancount_note at
  exec:2555, plancount_draw at exec:1419, `[plan-count]` at dk:5937,
  RECOMP_PB_PLANCOUNT ×3 in exec.
- **RUN 1 FAILED - pass A, exit 2, 01:57:32Z (~4 min in, 82%):**
  compile error in `src/kernel/nv2a_pb_exec_dk.c`, a real patch bug
  (not a flake): `plancount_draw` is called by `describe_state`
  (exec:1419) but defined in the counters section after `rest_top`
  (exec:2412), so the compiler reported `implicit declaration of
  function 'plancount_draw'` and `static declaration follows
  non-static declaration`; gmake stopped on
  `xbox_kernel.dir/nv2a_pb_exec_dk.o` (Error 1 → Error 2). Failing
  step: pass A C compile of the kernel TU. No NRO produced; chain
  gates never reached. Log: `~/plancount-passA.log` (kept as
  `plancount-passA.run1.log`, 71,037 B; status kept as
  `plancount.status.run1`). Fix (diagnosed, not blind): forward
  declare `plancount_draw` before `describe_state`; retry as run 2
  from a clean work dir.
- **RUN 2 DONE - 02:19:50Z (pass A 01:59:24→02:09:58Z, chains
  02:10:00→02:10:14Z, pass B1 02:10:14→02:19:46Z).** All chain gates
  EXACT vs segtime2:
  - recomp: **9333/9342 functions (0 failed)**, 1,152,709 lines of C ✓
  - chain1: **9333 entries, 0 back edges** ✓
  - chain2: **9222 of 9333, 42852 wrapped, 1459 x87**; fingerprints
    **d5e56da6 → 465aaa33** ✓ (left-alone breakdown matches too)
  - chain3: **963 functions, 8189 sites, 209 left** ✓
  - RECOMP_PREEMPT markers: **17566** ✓
  - FP: **763** ✓
  - Product: **jsrf-unleashed-plancount-a988d10.nro, 47,044,805 B**
    (same size as segtime2), sha256
    **33017a0f50aea2f660bffa855ae418459e7c2d25b0001a48f4300ba57880bbd7**,
    **0.gcda strings**, stamp **0.5.5-switch-3-ga988d10** (exact
    count 1).
  - Instrument strings in NRO: SEGTIME2=2, SEGTIME2_DIV=1,
    **PLANCOUNT=1, plan-count line=1**, segtime2 div/sub lines 1 each.
  - Sanity: walk_switches=1, FREEZE-FIX=1.
- build slot: held 01:53:14Z → released **02:24:20Z** (read back
  state=free)
- Work dir `~/jsrf-switch-build-plancount` (6.2G) removed per the
  segtime2 precedent; debug ELF+map preserved in
  `~/plancount-debug/` (ELF 362,400,176 B sha256
  dc4a73327cecda1ffe767a71f66faacd740efa08a9c6995ca469e37c4cf7f645;
  map 12,245,727 B sha256
  ad5492e1a96826f1b5b024c71f572d0d133dfd82518679d36738b2d7d1b79975).
  segtime2 tree clean at 7247c59; scratch clone clean at a988d10
  (log: a988d10 fix, 9cf0adb counters, 7247c59 segtime2).

## Staging

- Flight options `options-plancount.txt` prepared (local):
  base `~/pgo2price3/opts-price.txt` (= opts-off.txt, 4,557 B,
  sha256 b91f6977...) + 4 appended lines:
  `RECOMP_SEGTIME2=1`, `RECOMP_DK_NOTE_TRIM=0`, `RECOMP_PB_REST=1`,
  `RECOMP_PB_PLANCOUNT=1`. Total **4,636 B**, sha256
  `26e691069a3e415795805ad151bfde07c336881acdc5370741b80627065b733e`.
  NOTE_TRIM=0 + PB_REST=1 turn the rest-top lines on (cross-check);
  SEGTIME2=1 keeps the dispatch buckets; PLANCOUNT=1 is explicit
  (default is already on in this lab build). Counting boot is
  counting-only and is NEVER pooled as a measurement boot.
- NRO staged: `jsrf-unleashed-plancount-a988d10.nro`
  (47,044,805 B, sha256 33017a0f... - verified on both sides:
  work copy `~/mw-plancount.nro` and Downloads copy identical).
- Options staged alongside:
  `options-plancount.txt`
  (4,636 B, sha256 26e69106... - verified after staging).
- Resident files untouched: segtime2 NRO still sha256 bc2cd91f...;
  no resident options or segtime2 options variants overwritten.
- Full build record: `~/workspace/jsrf-next-hunts/PLANCOUNT-BUILD.md`.
  Patch files: `plancount.patch` (+209/−0, 2 files) and
  `plancount-fix.patch` (+4, forward declaration).
  LOQ logs: `~/plancount.status`, `~/plancount-passA.log`,
  `~/plancount-chain1/2/3.log`, `~/plancount-passB1.log`,
  plus run-1 evidence `~/plancount-passA.run1.log` /
  `~/plancount.status.run1`.

## Deviations

- Run 1 failed (see Build): missing `plancount_draw` forward
  declaration - diagnosed from the pass A log, fixed with +4 lines,
  rerun clean. Not a blind retry.
- Driver comment line still names 9cf0adb while EXPECT_HEAD is
  a988d10 (cosmetic only; the gate used the hash).
- NRO size is byte-identical to segtime2 (47,044,805 B); only the
  sha differs. Expected: the added code is tiny against the
  generated-code-dominated image.
- No console contact, no session marker, no GitHub writes, no PC
  launches, no P1/P2 build. Flight NOT flown (queue's call).

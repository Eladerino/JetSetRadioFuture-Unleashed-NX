# Hot-function census mining - desk dossier

Hunt 4 of 4, JSRF performance chat, 2026-11-11. **Desk work only** - no
console contact, no builds. Purpose: everything settleable at the desk so
the eventual console A/B is plug-and-play.

Sources: LOQ `~/pgo-harvest-combine-2026-11-11` (12 `.gcda` files plus
`manifest.json` with SHA-256s; the combine tree's PGO training harvest);
`~/workspace/jsrf-combine/PGO-CYCLE.md`; combine tree on the LOQ
`~/jsrf-nx-combine` @ a04e6c1 (sources read live: `port/recomp/gen/recomp_types.h`,
`recomp_000{0,1,5,8,9}.c`, `recomp_dispatch.c`, `tools/regen/jsrf_fp_locals.py`
and the chain scripts); `~/workspace/jsrf-merge-push-INVENTORY.md` (FIX1/FIX2-A
records). Data files: LOQ `census-{mine,final,top25}-2026-11-11.json`
(raw rows, resolved rows, annotated top 25). Tooling on the LOQ:
devkitA64 gcc/gcov **16.1.0**.

**Headline:** the single hottest thing in the shipped tree is not a guest
function at all. It is `recomp_p32`, the float/signed-load memory accessor,
carrying **34.85% of all measured arc weight** - 12.13 billion executions in
the training run - as an *outlined* out-of-line copy, even though it is
declared `static inline`. The integer loads already got the fast spelling
(FIX1 era: `MEM32` goes through the inlined value-returning `recomp_ld32`,
which carries **zero** census weight), but float loads (`MEMF`) and signed
loads (`SMEM32`/`SMEM8`/`SMEM16`/`SMEM64`) still route through the
pointer-returning `recomp_p*` family, which GCC did not inline in the GEN
build. Runtime helpers as a whole are **49.3% of all arc weight**; guest
functions are 50.7%. The top candidate is a FIX1-style fast spelling for
the float/signed accessor path (candidate C1 below), with a planning
estimate of +5 to +15% steps/s on the patrol, to be settled by the
canonical patrol A/B. Every executed function in the harvest is now named:
the 26 unresolved records are all zero-weight.

---

## 1. Method

### 1.1 What the harvest is

The combine PGO cycle trained on the console (3 patrol cycles plus
front-end and garage driving, roughly five minutes, per PGO-CYCLE.md) and
dumped per-TU `.gcda` files into `~/pgo-harvest-combine-2026-11-11`. The
build dirs that produced them were cleaned on 2026-11-11, so **no `.gcno`
files survive anywhere on the LOQ** (a full `find` returned empty). That
rules out running `gcov` itself. Everything below comes from parsing the
`.gcda` files directly.

### 1.2 How per-function weight was extracted

A custom Python parser (`/tmp/census_mine.py`, run on the LOQ) reads each
`.gcda`: 16-byte header (magic bytes `adcg`, format version `B61*`),
then records of tag (little-endian u32) + signed length (LE i32) +
payload. `FUNCTION` records (tag `0x01000000`) carry ident,
lineno_checksum, cfg_checksum. Counter records (tag `0x01a10000 +
(ctr<<17)`) carry the arc counts; a **negative length means elided
all-zero counters** (no payload), which is how the zero-weight functions
are recognised.

Weight proxy: for each function, **total = sum of all its arc counters**,
plus narcs (arc count) and maxarc (hottest single arc). This is a block
execution proxy, not cycles: a function with one hot loop arc scores high
even if its body is cheap per iteration, and a function with many cold
arcs scores low. The dossier uses total for ranking and maxarc/entry
shape for interpretation, and says so wherever a claim leans on the proxy.

Validation: the parser's per-file FUNCTION counts matched the cycle
census **exactly**: recomp_0000..0009 = 1008/1007/1008/1007/1011/1015/
1013/1006/1019/348, dispatch 5, stubs 21, total **9,468**. Only **2,945
of 9,468** functions executed at all.

### 1.3 How functions were named (the hard part)

Public (non-static) functions identify by GCC's own `profile_id` rule,
recovered from GCC's `coverage.cc`: ident = `(crc & 0x7fffffff)`, 0 mapped
to 1, where crc = GCC `crc32_string` - an MSB-first CRC32 (poly
0x04c11db7) that processes the name **including its terminating NUL
byte**. Plain zlib crc32 does not match. Verified on 18/18 controlled
probe pairs compiled with the same toolchain, and 9,338 of 9,468 records
matched by name.

Static functions use the else-branch of the same routine: ident =
fin(crc_str(crc_str(crc_str(0, **defining file path**), name),
**base name**)). The base name turned out to be the **object path as
ninja passes it, relative**: `CMakeFiles/jsrf_recomp.dir/recomp/gen/<TU>`,
with the file path absolute
(`recomp_types.h`). That was
found by a probe series (probe6/probe7): a `static` helper in a header
matched the file>name>base rule with a same-directory object, but the
probe with the object in a different directory only matched when the
base was the object path stem. With that base, **104 of the 130
previously-unmatched records resolved in one pass** - all of them
`static inline` helpers from `recomp_types.h`, emitted out-of-line
per-TU. The remaining **26 unresolved records carry zero weight** (their
heaviest total is 0 arcs), so **100% of executed weight is named**.

### 1.4 Limits (read before acting on the numbers)

- **Arc counts are not cycles.** A 6-line helper called 12 billion times
  and a 400-instruction function looping 5 billion times both score by
  arc volume; the per-call cost of the helper and the per-iteration cost
  of the loop are different things. Headroom estimates in section 5 are
  labelled estimates with their reasoning chains, not measurements.
- **The census is the GEN build, not the USE build.** The instrumented
  GEN build's inlining decisions are not necessarily the shipped USE
  build's: profile-guided inlining in the USE build may already inline
  some of what is outlined here. That is the single most important
  unknown, and desk follow-up F1 exists to close it before console time.
- **counts[0] is not a reliable entry count.** Several hot functions show
  entry 0 with huge totals. Total and maxarc are the robust metrics.
- **One route, one window.** The harvest mixes front-end, garage and
  patrol. The patrol is the 3D-heavy part, so accessor weight on the
  patrol is probably *higher* than the harvest average, but that is an
  inference, not a measurement.
- **Guest roles are inferred.** The XBE is stripped; there are no guest
  symbol names. Subsystem labels below come from address range, callees,
  and body shape, and are marked as inferences.

---

## 2. The weight map

Grand total: **34,819,296,848 arcs** over the training window.

| Rank | Function | TU | Total arcs | Share |
| --- | --- | --- | --- | --- |
| 1 | recomp_p32 | recomp_0008 | 12,132,879,940 | 34.85% |
| 2 | sub_00191440 | recomp_0008 | 6,263,836,920 | 17.99% |
| 3 | recomp_w32 | recomp_0008 | 2,302,420,298 | 6.61% |
| 4 | XMM_MEM | recomp_0008 | 1,239,337,317 | 3.56% |
| 5 | sub_00196520 | recomp_0008 | 1,133,969,006 | 3.26% |

Concentration: top 10 = 74.3% of all weight; **top 25 = 83.5%**.
Per-TU totals: **recomp_0008 = 29,505,001,279 (84.7%)**; 0000 = 1.55B;
0001 = 1.46B; 0005 = 0.85B; 0009 = 0.60B; 0002 = 0.57B; 0006 = 0.25B;
dispatch = 17.5M; 0004 = 14.2M; 0007 = 1.4M; **0003 = 0**; stubs = 0.

TU address ranges (from the gen file headers): recomp_0008 covers
0x00189AF6-0x001A6160, recomp_0000 covers 0x00011000-0x00047230. The
patrol's guest hot range is 0008 with a secondary pocket in 0000.

**Helpers vs guest:** runtime helpers (non-`sub_` names, mostly
`static inline` copies from `recomp_types.h`) carry **17,181,096,888
arcs = 49.3%** of all weight. Guest functions carry 50.7%. The helper
aggregates across TUs:

| Helper | Aggregate arcs | Share |
| --- | --- | --- |
| recomp_p32 | 12,132,910,879 | 34.85% |
| recomp_w32 | 2,302,426,486 | 6.61% |
| XMM_MEM | 1,778,399,590 | 5.11% |
| XMM_STORE | 424,538,199 | 1.22% |
| recomp_p8 | 222,882,506 | 0.64% |
| recomp_cvt_si32 | 129,807,935 | 0.37% |
| recomp_frndint | 82,174,732 | 0.24% |
| recomp_fist | 38,703,663 | 0.11% |
| recomp_p64 | 31,071,579 | 0.09% |
| recomp_lookup | 17,450,335 | 0.05% |
| (rest: xmm_load_half, w8, rcpss, p16, rsqrtss) | ~14.5M | 0.04% |

Note `recomp_p32`'s aggregate is 99.9997% the recomp_0008 copy: the
other TUs' copies are negligible. The float-load storm lives in 0008.

---

## 3. Top 25, annotated

Form key: **helper** = `static inline` in `port/recomp/gen/recomp_types.h`,
emitted out-of-line per-TU in the GEN build; **guest** = recompiled
original function, header comment gives original bytes/insns. Fan-in =
static `RECOMP_ABI_CALL` sites naming it across all gen sources.
"FP markers" = references to `g_fp_stack` / `recomp_fp_*` (FP-VALUES
conversion) or `recomp_x87_in` calls.

### 3.1 The accessor helpers (ranks 1, 3, 4, 15, 18, 21, 23)

**1. recomp_p32 - recomp_0008 - 12,132,879,940 (34.85%), 3 arcs.**
6-line body: compute host pointer `RECOMP_HOST(volatile uint32_t, a)`
(= guest addr + `g_xbox_mem_offset`), MMIO range check; if MMIO, read
through `recomp_mmio_read_fast` into a TLS static scratch and return its
address; else return the pointer. The fast path fired 12,132,876,112
times; the MMIO path fired only 3,828 times. Called via `MEMF` (every
guest float load: `#define MEMF(addr) (*(volatile float *)recomp_p32(...))`)
and `SMEM32` (signed int32 loads), plus direct uses. Pattern: **register
-file / memory-accessor overhead, FIX1 family** - a call + volatile
pointer materialisation + lost cross-call CSE of `g_xbox_mem_offset` on
every float load. Rate: ~12.1B executions over the ~5-minute training
window, about 38M/s.

**3. recomp_w32 - recomp_0008 - 2,302,420,298 (6.61%), 3 arcs.** The
store twin: `RECOMP_WATCH(a, 4)` then MMIO write or volatile store.
Called via `MEMW32`. Pattern: write-accessor overhead. Same treatment
family as rank 1.

**4. XMM_MEM - recomp_0008 - 1,239,337,317 (3.56%), 5 arcs; aggregate
5.11% across TUs (0001 copy 193M at rank 18, 0009 copy 155M at rank 23).**
6-line body: four `MEM32` reads into a `RecompXmm` (16 bytes). Pattern:
SSE load helper, outlined per-TU. Its four loads ride the inlined
`recomp_ld32`, so the weight here is the call itself plus the struct
return, not the loads.

**15. recomp_p8 - recomp_0008 - 222,882,501 (0.64%), 3 arcs, total ==
counts[0] exactly (single hot arc).** Byte-load accessor via `SMEM8`
(and the non-fast MEM8 form). Same family as rank 1, smaller volume.

**21. XMM_STORE - recomp_0008 - 164,348,260 (0.47%), 5 arcs; aggregate
1.22%.** Four `RECOMP_STORE32` plus `RECOMP_WATCH`. Pattern: SSE store
helper, outlined. Note `RECOMP_WATCH` has two definitions in the header
(a live check and a no-op); which form the shipped build takes is a desk
follow-up (F4).

### 3.2 The hot guest functions (ranks 2, 5-14, 16, 17, 19, 20, 22, 24, 25)

All in recomp_0008 (0x00189AF6-0x001A6160, the 3D-heavy block) except
where noted. Roles are inferred from body shape and callees.

**2. sub_00191440 - 6,263,836,920 (17.99%), 94 arcs.** 83 guest insns /
230 bytes; 171 C lines; 34 MEM ops, 25 PUSH/POP, 4 ABI calls (to
sub_001910E0 x2, sub_00191390, sub_00191150), fan-in 9. Entry 55,056;
maxarc 5,621,180,398 - about 102K iterations per entry. Pattern:
**intrinsic guest loop** - a small function with a tight inner loop doing
dense memory traffic. This is the biggest single guest-side weight, and
its lever is cheapening its inner accesses (C1), not restructuring it.

**5. sub_00196520 - 1,133,969,006 (3.26%), 92 arcs.** 127 insns; 54 MEM,
14 PUSH/POP, calls sub_001964A0 + sub_001916B0, fan-in 2. Same pattern
as rank 2: loop over memory.

**6. sub_00195420 - 694,833,238 (2.00%), 96 arcs.** 142 insns; 55 MEM;
FP markers (recomp_cvt_si32 + recomp_x87_in, fpstack 12) - an FP-heavy
loop; calls sub_001916B0, fan-in 1.

**7. sub_00197F90 - 660,939,006 (1.90%), 230 arcs.** 362 insns; 102 MEM,
29 ABI calls including sub_00197EF0 x28 (the rank-17 shared leaf) and
sub_001916B0. Pattern: branchy dispatcher / loop nest that fans out to
the shared leaf. Fan-in 1.

**8. sub_001905F0 - 562,832,090 (1.62%), 78 arcs.** 56 insns; 31 MEM;
fan-in **29** (the most-shared top function); calls sub_001916C0 once.
A small shared utility with a hot loop.

**9. sub_001962B0 - 472,814,885 (1.36%), 242 arcs.** 150 insns; **96
XMM_MEM + 12 XMM_STORE static sites** - an SSE data mover; calls
sub_00190FB0 x4, sub_001916B0 x2, sub_00190A30 x2. Pattern: XMM traffic
dominates its source; its weight is partly the outlined XMM helpers'.

**10. sub_001993A0 - 415,998,209 (1.19%), 115 arcs.** 194 insns; 60 MEM;
calls sub_001916C0 x2, sub_00196520, sub_00191390; fan-in 4.

**11. sub_00190A30 - 355,040,137 (1.02%), 733 arcs.** 414 insns; 95 MEM;
**91 recomp_x87_in calls, fpstack 49** - the x87-heaviest top function,
branchy (733 arcs). Pattern: x87/FP traffic. FP-converted.

**12. sub_00017CC0 - recomp_0000 - 354,919,170 (1.02%), 188 arcs.** 80
insns; **0 ABI calls**; 27 MEM, 26 PUSH/POP, 7 preempt checks,
x87_in x12; fan-in 17. Self-contained loop in the early range
(0x00011000-0x00047230), called from many sites, never delegating.

**13. sub_00190FB0 - 289,979,451 (0.83%), 37 arcs.** 37 insns; **0 ABI
calls**; 36 MEM; fan-in 8. A tiny loop leaf. Chain3-inlining-miss shape
(see C4).

**14. sub_0018DF10 - 240,826,338 (0.69%), 70 arcs.** 114 insns; 52 MEM;
calls sub_001916B0 x2, sub_00192830; fan-in 12.

**16. sub_001957F0 - 199,492,867 (0.57%), 312 arcs.** 275 insns; 76 MEM;
x87_in x66, fpstack 28. FP-heavy, branchy.

**17. sub_00197EF0 - 195,332,544 (0.56%), 21 arcs.** 45 insns; **0 ABI
calls; fan-in 28**. The shared tiny leaf, called (statically) 28 times
by sub_00197F90 alone. Chain3-inlining-miss candidate number one.

**19. sub_001916C0 - 178,109,660 (0.51%), 11 arcs.** 24 insns; 0 ABI
calls; fan-in 8. Tiny leaf, chain3-miss candidate number two.

**20. sub_000110A0 - recomp_0000 - 166,449,934 (0.48%), 371 arcs.** 127
insns; **XMM_MEM x28 + XMM_STORE x22**, preempt x16; 88 MEM; calls
sub_000131A0; fan-in 4. SSE mover in the early range; the preempt
density (16 sites) is the highest in the top 25 and still not the
weight driver.

**22. sub_00012A20 - recomp_0000 - 161,653,220 (0.46%), 64 arcs.** 45
insns; 0 ABI calls; fan-in 8. Tiny leaf.

**24. sub_0018F3B0 - 151,974,134 (0.44%), 156 arcs.** 112 insns; 29 MEM;
x87_in x17, fpstack 12. FP loop.

**25. sub_000163D0 - recomp_0000 - 147,367,202 (0.42%), 887 arcs.** 449
insns (the largest top-25 guest function); 180 MEM, 10 ABI calls,
XMM_MEM/STORE x4 each, x87_in x29, fpstack 25; fan-in 1. The biggest
branchiest function in the early range; mixed SSE + x87 + memory.

### 3.3 A shared node worth naming

**sub_001916B0** is not in the top 25 (its own weight is below rank 30,
under 0.32%), but it is the callee of six top functions (ranks 6, 7, 9,
14, 16, plus rank 5's callee chain). It is a shared leaf the hot
functions all funnel through; if it ever gets a treatment, it rides
along with C4.

---

## 4. Patterns, stated plainly

- **The float accessor never got the fast spelling.** `recomp_ld32`
  (integer load, value-returning) is inlined at every site and carries
  zero weight. `recomp_p32` (pointer-returning, TLS scratch for the
  MMIO path) is outlined in the GEN build and carries 34.85%. The
  difference in form is small - return a pointer vs return a value -
  and the difference in outcome is the whole census. This is the FIX1
  pattern repeating: the win lives in how memory is spelled, not in the
  guest code.
- **The outlined helpers are per-TU copies.** Each TU that uses
  `XMM_MEM`/`XMM_STORE`/`recomp_p32` gets its own out-of-line copy with
  its own ident. That is why the same helper name appears at several
  ranks. A treatment applied in the header fixes all copies at once.
- **The guest weight is intrinsic loops, not call overhead.** The top
  guest functions are small (24-449 insns) with hot inner loops
  (up to ~102K iterations per entry) and dense MEM traffic. Chain3
  already inlined 962 leaves at 8,181 sites at the source level; the
  survivors are either too big, too branched, or called from too many
  sites to inline profitably. Their lever is C1.
- **Preempt checks are not the weight.** RECOMP_PREEMPT appears 1-16
  times per top function, but nothing in the arc shapes singles it out;
  the checks sit inside already-hot loop arcs. No thinning case is
  made by this data.
- **FP traffic is real but second-order.** The x87-heavy functions
  (ranks 6, 11, 16, 24, 25) and the conversion helpers (cvt_si32,
  frndint, fist: 0.72% aggregate) matter, but they are an order of
  magnitude below the accessor family.

---

## 5. Candidate treatments, ranked by weight x pattern-confidence

All headroom figures are **estimates**, labelled as such, with the
reasoning chain shown. The patrol A/B is the arbiter in every case.

### C1. Fast spelling for the float/signed accessor path (MEMF/MEMD/SMEM) - TOP

- **Weight covered:** recomp_p32 34.85% + recomp_w32 6.61% + recomp_p8
  0.64% + recomp_p64 0.09% + recomp_p16 0.01% + recomp_w8 0.01% - about
  **42% of all arcs** are these outlined accessor bodies. (The write
  side, w32/w8, is the same family and should ride the same change.)
- **Treatment (desk-level design, to be written as a patch by the owning
  chat):** give the float/signed loads the value-returning fast form
  the integer loads already have - a `recomp_ldf`/`recomp_ldd` pair
  (MMIO check, then load through the union/`RECOMP_HOST` form, exactly
  as `recomp_ld32` does), and re-spell `MEMF`/`MEMD`/`SMEM8`/`SMEM16`/
  `SMEM32`/`SMEM64` onto them; or, if the pointer form must stay for
  some callers, add `__attribute__((always_inline))` to the `recomp_p*`
  family and verify the USE build actually inlines them (F1). Either
  way the change is confined to `recomp_types.h` plus the macro spellings
  - the same shape as FIX1 (by-name accessor spelling in the same
  header), which is why pattern-confidence is high.
- **Why it may not already be fixed in the USE build:** the census is
  the GEN build. PGO in the USE build may inline these helpers on its
  own. F1 must be answered before console time, or the A/B measures
  nothing.
- **Headroom estimate:** if each outlined accessor call costs roughly
  6-12 host cycles more than its inlined form (call/ret, pointer
  materialisation, the MMIO compare that cannot hoist across the call,
  lost CSE of `g_xbox_mem_offset`), and accessor executions are ~40%
  of executed arc volume, the planning estimate is **+5 to +15% steps/s
  on the patrol**. The low end assumes the USE build already inlines
  the hottest sites; the high end assumes it does not. Precedent: FIX1
  (same header, same machinery) was a +20%-class win; FIX2-A + PGO
  stacked on top of it. This is the only candidate with a plausible
  double-digit ceiling.

### C2. Always-inline XMM_MEM / XMM_STORE

- **Weight covered:** 6.33% aggregate (5.11% + 1.22%).
- **Treatment:** `always_inline` on both, or macro-ify them (their
  bodies are 4 loads / 4 stores plus a WATCH). Lets the compiler
  schedule the four loads and drop the call/return and struct return.
  The heaviest single consumer is sub_001962B0 (96 + 12 static sites).
- **Headroom estimate:** **+1 to +3% steps/s**. The bodies are cheap;
  the gain is call overhead plus scheduling freedom.

### C3. x87 conversion helpers fast-path

- **Weight covered:** recomp_cvt_si32 0.37% + recomp_frndint 0.24% +
  recomp_fist 0.11% = 0.72% aggregate. `recomp_frndint` calls libm
  floor/ceil/fmod per invocation.
- **Treatment:** fast-path the common rounding modes inline (the
  default nearest-even case is already a few ops; the libm calls are
  the cost), and check whether `recomp_cvt_si32`'s range check can use
  the MXCSR mode directly.
- **Headroom estimate:** **under +1%**. Low priority; do it only if C1
  and C2 are done and the desk still wants FP work.

### C4. Residual leaf inlining (chain3 misses)

- **Weight covered:** sub_00197EF0 0.56% + sub_001916C0 0.51% +
  sub_00190FB0 0.83% + sub_00012A20 0.46% = **2.36%**, plus the shared
  sub_001916B0 (under 0.32%).
- **Treatment:** find why chain3 skipped them (all four have 0 ABI
  calls, small bodies, and high fan-in - the exact shape chain3 was
  built for; check chain3's size/site caps and whether RECOMP_PREEMPT
  placement or the RL spill bracket disqualified them), then inline
  them at their call sites or relax the cap for this shape.
- **Headroom estimate:** **+0.5 to +1.5% steps/s** if inlined at all
  sites. Second tier, but cheap to verify at the desk.

### C5. Preempt-check thinning - NO CASE

- No treatment. The data does not show preempt as a weight driver, and
  thinning a correctness-adjacent check on a hunch is the wrong trade.
  Revisit only if a dedicated counter experiment (a build with the check
  counted separately) shows otherwise.

### "Already optimal, leave it"

- The intrinsic guest loops (ranks 2, 5, 7, 8, 10, 12, 14, 20, 25):
  their weight is guest work. Do not restructure guest code on this
  evidence; cheapen their accesses (C1) and leave the loops alone.
- `recomp_lookup` (0.05%, the dispatch-table lookup) and the stub
  functions (0 weight): leave alone.

---

## 6. Desk follow-ups (in order)

- **F1. USE-build inlining check (do first, before any console time).**
  On the next GEN/USE build pair, keep the USE `.elf` and `nm` it for
  `recomp_p32` / `recomp_w32` / `XMM_MEM` / `XMM_STORE` copies. If the
  USE build already inlines them, C1's ceiling collapses to the
  residual and the A/B is re-scoped; if it does not, C1 is confirmed
  as live in the shipped binary.
- **F2. Why is p32 outlined while ld32 is inlined?** Read the two
  bodies side by side (TLS static scratch vs value return) and, if
  needed, a one-function compile probe with `-fdump-ipa-inline` to see
  which inlining rule refuses p32. The answer decides between the
  value-returning re-spell and `always_inline`.
- **F3. Chain3 miss audit.** Run chain3's criteria against
  sub_00197EF0, sub_001916C0, sub_00190FB0, sub_00012A20 and
  sub_001916B0 and record the disqualifying rule for each.
- **F4. RECOMP_WATCH form in the shipped build.** The header has a
  live-check form and a no-op form; confirm which the release build
  selects, since w32/XMM_STORE pay it on every store if live.
- **F5. Per-caller attribution for p32.** Rebuild a GEN variant with
  `--coverage` so `.gcno` files exist, then `gcov` the hot TUs to get
  per-call-site arc counts for `recomp_p32` (which callers drive the
  12.1B). This sharpens C1's estimate from a mechanism guess to a
  caller list.
- **F6. Lineno-checksum audit of the ident map.** The gcda FUNCTION
  records also carry lineno_checksum (= crc seeded with the start line,
  then file, then name); spot-check the resolved helper idents against
  it as an independent audit of section 1.3.

---

## 7. Console protocol - top candidate only (C1)

Arms: **control** = shipped v0.5.0 tag build (resident, stamp
0.5.0-switch); **candidate** = the same tree with the C1 change only
(no other hunt work mixed in). Both arms built FULL fit with the same
fit gate (chain exact, 12/12 fit, zero warnings) and staged + hash
checked before starting the console session.

Route: the canonical patrol (the project owner, 2026-11-11): start from the 99th
Street load's arrival state (pad, spiral tower in frame), no
displacement leg; cycles FWD 14 s / BACK 28 s / FWD 14 s from prior
ends; facing stated from every cycle-start capture; any different
arrival = STOP and report. Three patrol cycles per arm, alternating
arms, same session, same save state.

Gates: the run counts only if its own samples read uniformly
1020/384/1331 (stock clocks; GPU-307 boots recycled, never measured).
Standard console session protocol throughout (session start, capture-verified
foreground, session-start save backup, release on completion).

Verdict: house rule - the project owner's pre-registered **+2% bar** on pooled
steps/s, reported with per-pair deltas and the mechanism evidence
(did the USE build inline the accessors - F1 - and did the patrol's
produce-busy ms/pass move with it). A consistent positive under +2%
goes to the project owner for a ruling, never auto-closes. A sub-noise result
closes C1 as measured, not as assumed.

---

## Appendix: files and reproducibility

- Harvest: LOQ `~/pgo-harvest-combine-2026-11-11/*.gcda` (12 files) +
  `manifest.json` (SHA-256s).
- Parsed rows: LOQ `census-mine-2026-11-11.json` (9,468 rows,
  raw); `census-final-2026-11-11.json` (resolved + ranked);
  `census-top25-2026-11-11.json` (annotated top 25 with
  digests); `census-ident6-2026-11-11.json` (static
  resolutions, 104 records).
- Scripts used (VM `/tmp`, LOQ copies): `census_mine.py` (gcda parser),
  `census_ident{2,3,4,5,6}.py` (ident resolution attempts; v6 is the
  one that cracked it), `census_merge.py`, `census_annotate.py`,
  `census_fanin.py`; probes `recon-census{1..17}.sh` (probe trees on the
  LOQ at `/tmp/gcovprobe{,2,3,5,6,7}`).
- Method note for a future re-run: the parser needs only the `.gcda`
  set; the ident step needs the tree sources and the object-path base
  string (`CMakeFiles/jsrf_recomp.dir/recomp/gen/<TU>` for a CMake
  build in `$WORK/build-switch`). If the build dir name changes, the
  base changes with it - that is the one string that cost the most
  time in this hunt.

---

## 8. F1 RESOLVED - the shipped USE build already inlines the accessors (2026-11-11, desk)

**Verdict: NO - `recomp_p32` is not out-of-line in the shipped v0.5.0
product in the way the GEN census framed it.** The USE build's inlining
already did the work C1 was scoped to do, at roughly 93% of accessor
call sites. Outlined copies survive only as a residue (~7% of static
sites). C1's ceiling collapses accordingly; see the re-scope note at
the end. Evidence is from the shipped binary itself
(LOQ `~/mw-v050.nro`, SHA-256 `4f0f7500...`, byte-identical to the
release zip's NRO), disassembled with the devkitA64 toolchain
(objdump 16.1.0-era binutils) after extracting the NRO text segment
(36,380,672 B, 9,067,702 instructions).

### 8.1 What the NRO can and cannot prove

The NRO carries no symbol table for internal statics (a `strings`
probe for `recomp_p*` / `XMM_*` names is empty; elf2nro strips them).
So no identification below rests on a name. It rests on (a) code shape
matched instruction-by-instruction against
`port/recomp/gen/recomp_types.h` in the combine tree @ a04e6c1, (b)
caller-site accounting against the actual compiled gen sources (which
survive in the tree, git-ignored, post-chain + FP-converted), and (c)
the build configuration in the surviving release build log
(`~/jsrf-pgo-v050-build.log`): gen code at `JSRF_GEN_OPT=-O2` with the
-O3 TU list excluding recomp_0008, `RECOMP_FAST_MEM` on by default,
and **no** `RECOMP_VALUE_LOADS` / `RECOMP_PLAIN_LOADS` anywhere in the
route - so the shipped spellings are the pointer forms: `MEM32` /
`MEMF` / `SMEM32` all route through `recomp_p32`, `MEMW32` through
`recomp_w32`.

### 8.2 The stub is the tell

In the FAST_MEM spelling, every accessor expansion - inlined or not -
contains exactly one slow-path call to the register-preserving MMIO
stub (`recomp_mmio_read_preserving` / `recomp_mmio_write_preserving`,
the full-register-save trampolines from kernel_mmio.c; both bodies
were read in the binary at 0x1c62200 / 0x1c622c4: 0x230-byte frame,
all GPRs + q0-q31 saved, inner handler call, restore, ret). An
outlined accessor body contains one such call *in total*. An inlined
expansion contains one *per call site*. The binary's call-site counts
to the two stubs:

| Stub | bl sites in shipped text |
| --- | --- |
| read-preserving (0x1c62200) | **259,396** |
| write-preserving (0x1c622c4) | **66,247** |

Against the compiled sources' textual site counts (gen TUs): read
family ~190k (MEM32 145,574 + MEMF 30,598 + SMEM32 1,142 + MEM8/16
~10.6k + MEMD ~1.1k), plus XMM lanes where the XMM helpers are inlined
(up to +35.8k / +16.2k), plus non-gen port code - the same ~250k
order. Under the outlined hypothesis the stubs would have a few dozen
callers (one per outlined body). They have a quarter of a million.
**The expansions are inlined, at scale.** A worked example (text
+0x140) shows a complete inlined `*recomp_p32(a)`: the MMIO check in
its strength-reduced form `(a + 0x1800000) <= 0x5FFFFF` (which is why
the raw 0xFE800000 constant appears only 52 times in the whole text -
do not census constants naively), one shared load of
`g_xbox_mem_offset`, the volatile load inline, and on the cold path
`mov x1, #4; bl <read stub>` followed by the TLS-scratch store -
p32's `scr` logic inlined into the caller.

### 8.3 The residue: outlined copies that do survive

Classifying every bl target with >= 150 call sites by body shape
(MMIO consts + stub call + ret form), plus a 20-149-site sweep, finds
the surviving outlined copies:

| Body (text addr) | Identification | Call sites |
| --- | --- | --- |
| 0x12b9620 | `recomp_p32` (body read in full: check, offset load, ptr return; slow path stores to TLS scr at +0xb0) | 10,974 |
| 0x12b9580 | `recomp_w32` (same TU cluster; check + `str w1, [x2, w0, uxtw]`; slow path to write stub) | 3,216 |
| 0x5b4988 | `XMM_MEM` - outlined, but its four MEM32 lanes are *inlined inside it* (returns the 16B struct in regs) | 1,661 |
| 0xfa5b54 | `recomp_p64` (two stub calls, TLS scr at +0x98) | 1,310 |
| 0x5b4838 | `XMM_STORE` - outlined, lanes inlined inside (same TU as the XMM_MEM copy) | 604 |
| 0x12b96e0 / 0x12b9680 | same TU cluster as p32/w32 - smaller family members (p8/p16/w8/w16 class) | 392 / 158 |
| 10 further bodies | residual copies, 20-149 sites each | 487 total |

**Total outlined accessor call sites: ~18,800, against ~280k static
accessor sites overall - about 7%.** For p32 alone: 10,974 of
177,314 textual sites = **6.2%**. For w32: 3,216 of 68,097 = 4.7%.

### 8.4 The C2 gate, and F4 as a by-product

- `recomp_w32`: same state as p32 - inlined at ~95% of sites, one
  residual outlined copy (above). C2's write half inherits C1's
  re-scope.
- `XMM_MEM` / `XMM_STORE`: mixed per-TU. At least one TU keeps
  outlined copies (1,661 / 604 sites, lanes inlined inside them); no
  outlined XMM-shaped body matching the XMM-heaviest TU's traffic
  (recomp_0002: 3,238 textual XMM_MEM sites) exists among hot targets,
  so the heavy TUs' copies are inlined. Residual static shares:
  XMM_MEM >= 18.6% of its 8,945 sites sit in the one found copy;
  XMM_STORE 604 of 4,060 = 14.9%.
- F4: `RECOMP_WATCH` is the **no-op form** in the shipped build
  (`RECOMP_STORE_WATCH` is defined nowhere in the build route; the
  dumped w32 body confirms no watch code - check + store only).
  Closed: stores pay no watch cost.

### 8.5 Caveats, stated plainly

- Static site share is not dynamic execution share. The residue's
  dynamic weight is unmeasured. Two things bound it: the GEN census
  put 99.9997% of p32's weight in recomp_0008's copy, and the
  surviving big copy's 10,974 static sites do **not** match
  recomp_0008's textual count (~7,119 + <= 0.7k XMM-internal) - the
  balance of evidence says the patrol-hot TU is among the inlined,
  but site counts shift under optimisation and this is not a proof.
  Naming the residue's TU outright needs the unstripped `.elf`
  (next USE build: `nm` it before elf2nro - the local symbols plus
  these addresses settle it in one command) - that remains the cheap
  confirmation if anyone wants it.
- One TU evidently hit an inlining limit for p32 (a single 10,974-site
  copy reads as a unit-growth / per-callsite budget remainder, not a
  policy). If a future change wants the residue gone, the desk-cheap
  instrument is `always_inline` on the `recomp_p*` / `recomp_w*`
  family in the header - source-level, no console time needed to
  justify it, and its gain is bounded by the residue's dynamic weight
  (small, per above).

### 8.6 What this does to C1

The census weight (p32 = 34.85% of arcs) is a GEN-build artefact:
the instrumented build outlined what the shipped build inlines.
C1's planning estimate of +5 to +15% patrol steps/s assumed the
shipped binary pays an outlined call per float load; it does not -
at ~94% of p32 sites it already runs the inlined check + load, whose
cost shape is within a few instructions of the proposed value-returning
form (the forms differ mainly in pointer materialisation; the TLS
scratch is touched only on the never-taken MMIO path). **Re-scoped
ceiling: at most ~+1%, plausibly ~0. C1 as scoped is not worth
console time.** The residue-only variant (always_inline the family,
§8.5) is a desk tidy-up, not a patrol candidate. Recommend the hunt
order move to C4 / C2-residual, or close the accessor line entirely -
The project owner's call.

Reproducibility: LOQ `~/f1_dis3.py` / `~/f1_dis6.py` / `~/f1_dis7.py`
(streaming objdump histogram + body classifier), `~/f1work/blhist.json`
(full bl-target histogram of the shipped text). The 36 MB text extract
was deleted after use; it regenerates from `~/mw-v050.nro` in seconds
with the header parse in `f1_dis3.py`.

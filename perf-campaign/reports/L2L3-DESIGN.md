# L2 / L3 design study - JSRF Switch port (desk only)

Commissioned 2026-11-16 (JSRF round-2 chat, the project owner's direction:
desk performance work while the music repro waits). Source of
truth: the real tree on the LOQ, `~/jsrf-nx-combine` @ `f4370f7`
(v0.5.5 release commit, also remote main), read read-only this
session - no edits, no builds, no console contact. Records read:
GAME-THREAD-STUDY.md, PERDRAW-DOSSIER.md, P1-SEGTIME.md, LEG4.md,
AB-99TH.md (session folder). Every line number below is f4370f7
unless a record is named as the source. Theory is labelled
[THEORY]; planning estimates show their arithmetic.

File shorthands: **exec** = `src/kernel/nv2a_pb_exec_dk.c`,
**queue** = `src/kernel/nv2a_backend_queue.c`, **scan** =
`src/kernel/nv2a_pb_scan.c`, **dk** = `src/nv2a_dk/nv2a_dk.c`,
**ae16** = `src/kernel/nv2a_ae16_neon.h`.

## 0. Bottom line - the source re-ranks the two levers

1. **L2's priced mass is already gone from the shipped tree.**
   The study (GAME-THREAD-STUDY §6, L2) prices the executor's
   u32 index materialisation at ingest16's 1.069 ms/f (LEG4) and
   says "the executor-side unpack into s_gpu.idx remains
   [INFERENCE]". On f4370f7 it does not remain: U16IDX (shipped
   default-on in v0.5.3+) keeps pure ARRAY_ELEMENT16 batches in
   a u16 array (`s_idx16`, exec:1220) via a fused copy+range
   kernel (`nv2a_ae16_copy16`, ae16:89), and the queue consumes
   them as raw16 (queue:599-609). LEG4's 1.069 ms/f was measured
   on the pre-U16IDX segtime build (v0.5.0 lineage; P1-SEGTIME's
   identity argument is "bit-behaviour-identical to v0.5.0", and
   v0.5.0 predates U16IDX). It is not a current-tree number.
   What is left of L2 is enumerated in §2: one load-bearing copy,
   one NEON rebase, and two cold paths. Expected value of the
   whole residue is the brief's ~0.2-0.25 ms/f **gross at most**,
   ~0.05 ms/f of frame time at the measured ~22% conversion -
   under patrol pair noise. **L2 standalone is exhausted; do not
   build it.** Its remains are gated behind L3 counters (§2.6).
2. **L3 is therefore the next lever, and its first job is a
   same-build baseline.** The study's "91% unsplit" divides
   LEG4's segtime total (1.274 ms/f, pre-U16IDX build) by AB-99TH
   arm A's walk (14.234 ms/f, a different build) - the study
   flags the cross-build arithmetic itself. On f4370f7 the
   segtime segments no longer exist in their measured form
   (ingest is a different kernel; the queue's narrow loop no
   longer serves patrol batches). §1 designs RECOMP_SEGTIME2:
   per-run brackets over exec_run's actual segment structure on
   this tree, reconciled against the [perf] walk figure
   (`nv2a_exec_busy_us`, consumed at dk:5821) on one build.
3. Nothing in either section needs the renderer, the guest, or
   a record-format change. L3 is an additive instrument in the
   segtime pattern; L2's only recommended action is a pair of
   counters that ride along with it.

---

# 1. L3 - Split the walk's unsplit remainder (RECOMP_SEGTIME2)

## 1.1 The denominator, and what "the walk" actually covers

The [perf] pushbuffer line (dk:5819-5829, inside
`nv2a_dk_perf`, dk:5751) prints "executor per frame: %.1f ms in
the walk" from `nv2a_exec_busy_us` - the executor thread's
busy time, which covers **everything under the walk**: scan's
header decode and snapshot handling, exec_run/exec_method,
**and** the queue's producer side (q_draw runs on the executor
thread, called from raw_batch), including any prod_wait stalls
inside q_draw. Segment brackets inside exec_run alone will not
sum to it; the design therefore defines a top-level bucket set
whose sum is reconciled against the busy delta every [perf]
block, with the shortfall reported as an explicit **residual**
bucket (§1.4). A large residual is itself the finding (it would
move the hunt to scan).

The word-class accounting the split must agree with already
exists: `s_ws` (exec:2100-2106) counts words by class (total,
consts, prog, idx, inl, plain), exported via
`nv2a_pb_exec_words` and printed in the same [perf] block
(dk:5772). Segtime2 buckets reuse these as their word
denominators instead of counting words again.

## 1.2 Precedent and identity argument

RECOMP_SEGTIME (P1-SEGTIME.md) is the pattern: bracket timers
on CLOCK_MONOTONIC, one latched getenv per file, purely
additive (+139/-0), counters only read the clock and add to
file-local accumulators, report printed from `nv2a_dk_perf`
beside the word counts once per [perf] block (~2 s). With the
key absent it was bit-behaviour-identical by construction.
Segtime2 keeps every one of those properties, with two
differences forced by the tree:

- **The segtime code is not in this tree.** A grep for SEGTIME
  across src/port/templates/tools on f4370f7 returns nothing;
  the instrument lives only on the `archive/segtime-instrument`
  branch (commit 6bd5954). Segtime2 is a fresh patch written
  against f4370f7's exec structure, using the archived patch as
  the mechanical template (latch, accumulator, print wiring).
- **The old hook points moved.** Segtime bracketed the AE16
  prim block (the u32 unpack) and q_draw's narrow loop. On
  f4370f7 the AE16 case calls copy16 instead, and q_draw's
  index segment has four forms (§1.3, bucket qidx). The hooks
  below are placed on the current code, not transplanted.

## 1.3 Hook points and bucket list

All brackets are **per run or per draw, never per word** (the
tax reason is §1.5). Nested buckets are marked; the top-level
sum in §1.4 uses only un-nested buckets, and nested pairs are
reported as sub-splits.

### Top-level buckets (partition exec_run's fast path)

| # | Bucket | Hook (file:line) | What it times |
|---|---|---|---|
| 1 | ingest16 | exec:2770-2801, the AE16 noninc case; bracket the copy block only (`if (s_gpu.prim)` … idx_count update, ~2780-2797), excluding the shadow_run call at 2798 | `nv2a_ae16_copy16` (or the NEON/scalar unpack when idx_w16 is off) + range tracking |
| 2 | ingest32 | exec:2802-2822, the AE32 case; bracket the copy loop (~2811-2819), excluding its idx_widen (bucket 8) and shadow_run | scalar u32 copy + range |
| 3 | inline | exec:2823-2831, INLINE_ARRAY case memcpy | inline vertex staging into inline_buf |
| 4 | vpup | exec:2834 call site - bracket `vp_upload_run` (exec:2640-2738) whole | program/constant upload runs, incl. their shadow_write_run/shadow_write internals |
| 5 | shadow | the three `shadow_run` calls in exec_run's fast-path cases (exec:2798, 2820, 2830), one shared accumulator | non-increasing shadow settle for the three bulk cases, when DATASHADOW is off. (With DATASHADOW on - the shipped default - these calls are skipped and the bucket reads ~0 by construction; that reading is itself a check on the switch.) |
| 6 | restloop | exec:2836-2855, bracket the remainder loop whole, per exec_run call | the s_plain fast path (per-word shadow_write) + exec_method dispatch for everything else, minus buckets 9/10 which are nested inside it |

### Nested buckets (sub-splits, never added to the top level)

| # | Bucket | Hook | What it times |
|---|---|---|---|
| 7 | batch | `draw_primitive` (exec:1416-1424) entry to just before the `s_backend->draw_raw(&rb)` call in raw_batch (exec:~1400) | executor-side batch assembly: batch_index_range, raw_direct_attrs, convert_attrs, describe_state |
| 8 | widen | `idx_widen` body (exec:1233-1243) - instrument the function itself; all six call sites (1259, 1376, 2480, 2490, 2498, 2803) aggregate | u16→u32 materialisation when a batch leaves the AE16-only path |
| 9 | rangescan | `batch_index_range` fallback (exec:1259-1268): the widen + full u32 scan when idx_mm == 0 | per-draw range recomputation for batches no run path tracked |
| 10 | queue | the `s_backend->draw_raw(&rb)` call (exec:~1400) | q_draw producer side entire: regs_collect, rows_diff, record assembly, index segment, **and prod_wait stalls** - where queue backpressure hides inside "walk" |
| 11 | qidx | queue:599-624, the index segment of q_draw, with a sub-counter per form | raw16-rebase (606), raw16-copy (608), narrow (616-621), wide (622-624) - the direct descendant of segtime's narrow/wide split, on the current forms |

### The slow path

exec_run's fallback loop (exec:2857-2862, pb_fast off or
subch != 0) gets one whole-loop bracket (**slowloop**). It is
the A/B comparison path (RECOMP_PB_FAST=0) and must stay
behaviour-identical; a bracket around the loop changes nothing
inside it. On a normal patrol run it should read ~0 - if it
doesn't, the fast path is not where the walk lives and every
other bucket is suspect.

### What each bucket proves or exonerates

- **ingest16** - resets L2's baseline on the current tree. If
  it returns ≥0.5 ms/f, the copy+range pass is still real mass
  and §2 reopens. If it returns ~0.1-0.2 ms/f [THEORY estimate,
  §2.2], U16IDX took the lever and L2 stays closed. Either
  reading is decisive; that is why this bucket exists.
- **ingest32 / widen / rangescan** - the cold-path tripwires.
  The census says the patrol is 100% AE16 (exec:1211 comment;
  LEG4 ingest32 = 0.0). Any material reading falsifies the
  census on the current build and points at mixed batches
  (per-word appends at exec:2487-2502, DRAW_ARRAYS at 2470+,
  inline/immediate identity fills at 1477/1532) - a finding
  about the title's actual packet mix, not just a cost.
- **inline** - closes the word-class accounting (s_ws.inl is
  ~19% of words per PERDRAW §2's mix). Expected small (one
  memcpy per run); a large reading would make INLINE_ARRAY
  staging a lever in its own right.
- **vpup** - transform program/constant words are 16-24% of
  the stream (PERDRAW §2). VPBATCH already batched the shadow
  side; this prices what remains of the upload itself (the
  s_vp.prog / s_vp.c memcpy lanes, exec:2670-2735). ≥0.5 ms/f
  makes VP upload the next lever; <0.5 closes it.
- **shadow** - with DATASHADOW shipped on, this should read
  ~0; it exists to catch the configuration lying (an arm run
  with DATASHADOW off gets its shadow cost named instead of
  smeared across ingest buckets).
- **restloop − batch − queue (reported as "dispatch")** - the
  true remainder: per-word method dispatch and state methods
  (surface/texture/surface-format cases, exec_method
  exec:2266+), the s_plain shadow-only words, and exec_method's
  internal shadow writes. This is the bucket the study's 91%
  most likely lives in [THEORY - it is the only top-level
  bucket with no existing measurement at all]. Its per-method
  word counts already exist (`nv2a_pb_exec_rest_top`, consumed
  by the report), so a large dispatch reading can be followed
  by a per-method split without new counters.
- **batch** - per-draw fixed cost on the executor (~800
  draws/f). Prices describe_state/convert/direct-attrs as a
  class; PERDRAW §3a says most of it is already diffed/cached,
  so a large reading would contradict the dossier and reopen
  P4-class work (batch-struct copies).
- **queue / qidx** - separates "the walk is slow" from "the
  walk is waiting". If queue is large while qidx is small,
  the mass is record assembly or prod_wait stalls (ring room
  / two-frames-queued), which is a pipeline-depth question
  (study L4 territory), not an executor-code question. qidx
  also re-prices the queue half of the old P1 on current
  forms: raw16-rebase vs raw16-copy tells us whether index_base
  is usually 0 on the patrol (if rebase dominates, §2's RT-B
  is live; if copy dominates, it is already a memcpy).

## 1.4 Sum rules and the residual

Per [perf] block, the print carries: each bucket in µs/f and
µs/draw (draws from the same block, segtime's denominator
rule), bracket counts per bucket, the top-level sum
(ingest16+ingest32+inline+vpup+shadow+restloop+slowloop),
the busy figure from the same block, and **residual =
busy − top-level sum**. Residual covers scan's decode and
snapshot work, kick/poll overhead, and exec_method entries
reached outside exec_run. Pre-registered reading: residual
≤15% of walk = the split is trustworthy; residual >15% =
the next instrument iteration brackets scan, and no lever is
drawn from this run's smaller buckets until that is resolved.

## 1.5 Instrument tax - stated, not waved away

Bracket cost is two CLOCK_MONOTONIC reads per bracket pair.
Counts per frame on the patrol [THEORY, derived from measured
figures: ~236,900 words/f (ab-A), ~763-800 draws/f (LEG4 /
VPBATCH), index runs ≈ 1 per draw]:

- exec_run invocations: ~3,000-5,000/f (index runs ~800, VP
  runs ~300-600, inline and state runs the rest).
- Bracket pairs: ≤2 per exec_run (its segment + shadow where
  applicable) ≈ 4,000-8,000; per-draw pairs: batch 800 +
  queue 800 + rangescan (inside batch) 800 ≈ 2,400; qidx is
  inside queue's bracket at one extra pair per draw (800).
- **Total ≈ 7,000-11,000 pairs/f ≈ 14,000-22,000 clock
  reads/f.** At an assumed 25-50 ns per read [THEORY - A57-class
  core, libnx clock path; not measured on this tree], that is
  **0.35-1.1 ms/f of tax** - potentially as large as the
  segments being hunted. This is the design's main risk and
  it is handled three ways, in order:
  1. **Precedent bound.** Segtime ran ~1,600 pairs/f (per-run
     ingest + per-draw narrow) and LEG4 records the patrol
     "in family with CONTROL; instrument did not distort
     behaviour" at 36.67 steps/s. That bounds the per-read
     cost only loosely (patrol noise ~±1% ≈ ±0.15 ms/f), so
     it does not clear segtime2's 4-7× bracket count.
  2. **Sampling divisor.** `RECOMP_SEGTIME2_DIV` (default 1):
     each bucket brackets only every DIV-th invocation and
     scales by the count. DIV=4 cuts tax to ~0.1-0.3 ms/f
     [THEORY, same arithmetic] while keeping per-bucket
     means statistically usable over a ~2 s block (hundreds
     of samples per bucket per block even at DIV=4).
  3. **A pre-registered tax gate** (§1.6): the session's first
     pair is instrument-off vs instrument-on steps/s on the
     same build. Drag >0.5% → the measurement boots rerun at
     DIV=4 and the first boots are discarded as instrument
     data. The buckets' µs figures are only ever quoted from
     boots that passed the gate.

Cheaper-clock alternative, recorded for the implementer: the
renderer already times with the 19.2 MHz tick counter
(tick_ms conversion at dk:5770). If CLOCK_MONOTONIC proves
expensive on this build, the tick counter is the fallback -
but segtime's numbers are CLOCK_MONOTONIC, and continuity
with LEG4 argues for starting there.

## 1.6 Console protocol (outline only)

- One measurement session, canonical patrol (99th Street
  arrival, FWD14/BACK28/FWD14 cycles, whole-window Stg30→EOF
  per AB-99TH), stock-clock gate on every boot (own samples
  uniformly 1020/384/1331; GPU-307 boots recycled), session
  protocol in full.
- Boots: (1) tax-gate pair - instrument off vs on, steps/s
  only; (2) two instrument-on patrol boots at the DIV the
  gate selected. No A/B arms beyond the tax pair: this is a
  measurement run, not a pricing.
- Decision rules, pre-registered from the study's L3: any
  bucket <0.5 ms/f is closed on sight; the largest bucket
  ≥0.5 ms/f becomes the next lever design; ingest16's reading
  disposes of L2 per §2.6; residual >15% sends the next
  iteration to scan before any lever is drawn.

## 1.7 What segtime2 deliberately does not do

- No guest-side timers (that is the study's L4 / §7.1, a
  separate instrument on a separate thread's time).
- No per-word brackets anywhere, including inside
  exec_method. The dispatch bucket is a remainder with word
  counts, by design.
- No renderer hooks. Renderer idle is already in the same
  [perf] block.

---

# 2. L2 - Executor ingest round-trip removal, re-examined

## 2.1 The study's claim vs the shipped source

The study's L2 (GAME-THREAD-STUDY §6) targets "the u32 index
materialisation round trip": executor unpacks AE16 words into
`s_gpu.idx` as u32 (~1.1 MB/f written), the queue's narrow loop
reads it all back to u16 (~0.55 MB/f). Priced from LEG4:
ingest16 1.069 ms/f + narrow 0.204 ms/f. Variant (a) - U16IDX -
is described as having removed "the queue-side half's cost
class", with "the executor-side unpack into s_gpu.idx"
remaining [INFERENCE in the study].

The source on f4370f7 says variant (a) removed **both** halves
for the only index class the patrol uses:

- At BEGIN, a batch starts with `idx_w16` set when U16IDX is
  on (exec:2436 region, exec_method's SET_BEGIN_END case at
  2429). The bulk AE16 path (exec:2779-2783) then calls
  `nv2a_ae16_copy16` - on a little-endian host the guest word
  array read as u16 **is** the index sequence (ae16:81-88
  comment), so the "unpack" is a NEON copy that also folds
  the min/max range in ("the same idx[] values and range as
  the widening loop, at half the bytes stored and eight lanes
  per compare"). Indices land in `s_idx16` (exec:1220), never
  in `s_gpu.idx`.
- raw_batch (exec:1387-1389): with the shipped backend
  (RAW_ABS_INDICES registered by the deko backend, flags
  inherited by the queue at queue:1064) and no batch hook,
  `rb.indices` points straight at `s_idx16` with
  `indices_raw16=1` and `index_base=lowest`. No copy, no
  widen, no rebase on the executor.
- q_draw (queue:599-609): a raw16 batch's index segment is a
  NEON rebase (`nv2a_u16_rebase`, ae16:124) when index_base
  ≠ 0, else a straight memcpy into the record. The scalar
  narrow loop (queue:616-621) now serves only u32-source
  batches.

And LEG4's numbers cannot be re-read as current costs: the
segtime build was v0.5.0 + the additive segtime patch
(P1-SEGTIME identity argument), and v0.5.0 predates U16IDX
entirely (U16IDX first shipped in v0.5.3). **The 1.07 ms/f
ingest and the 0.20 ms/f narrow are the pre-fix prices of a
fixed problem.** Any L2 design that starts from them is
pricing a ghost.

## 2.2 The round trips that actually remain on f4370f7

**RT-A - the executor's copy16 pass (the load-bearing copy).**
Scan hands exec_run a pointer to the run's words; copy16
writes them to s_idx16 (0.55 MB/f at ~280k indices/f,
PERDRAW's count) with range tracking. Removing it means the
queue reads the words from somewhere else, later. §2.3 shows
why every "somewhere else" fails on this tree. Expected cost
of the pass itself [THEORY]: a streaming NEON copy of
0.55 MB with fused range - the data is L2-resident at these
sizes (s_idx16 is NV_MAX_INDICES × 2 B), so DRAM arithmetic
overstates it; plausibly 0.1-0.25 ms/f. Bucket 1 of segtime2
measures it; until then this is an estimate, not a price.

**RT-B - the queue's raw16 rebase (queue:605-606).** When
index_base (= the batch's lowest index) ≠ 0, q_draw rebases
every index (−base) with a NEON pass into the record instead
of memcpy. The record copy itself is structural (the record
is the consumer's only source of the indices; study §5's
staging rule). The rebase is movable, not removable: the
consumer re-materialises the batch with indices_raw16=0
(queue:851) and the renderer memcpys indices into the data
ring in upload_draw (PERDRAW §1 step 7) - a base carried in
the record could be applied during that existing copy, on
the thread that is ~67-72% idle. Saving: one NEON read+write
pass over 0.55 MB/f on the executor [THEORY: ~0.05-0.15
ms/f]. Cost: a record-format change and a renderer change,
plus preserving the exact u16 semantics (span ≤ 65536 by
construction, queue:600 comment).

**RT-C - the u32 detour for non-AE16 batches.** AE32 runs
(exec:2802-2822: idx_widen + u32 copy), per-word AE16/AE32
appends (exec:2487-2502: idx_widen at 2490/2498 + scalar
pairs into idx[]), DRAW_ARRAYS identity fills (exec:~2480),
and draw_inline_array / draw_immediate identity fills
(exec:1477-1481, 1532-1536) all materialise u32 in
`s_gpu.idx`; q_draw then narrows scalar (queue:616-621) or
memcpys u32 (622-624). Removal design, for completeness: a
per-batch segment list ({source pointer, count, kind}) built
during the walk instead of one materialised array, with
q_draw converting per segment. On the patrol this entire
class is ~zero (LEG4: ingest32 0.0; census 100% AE16), so
the design is recorded and **ranked last, gated**: it is
only worth building if segtime2's widen bucket fires
materially on a real patrol.

**RT-D - the rangescan fallback (exec:1259-1268).** A batch
whose writers cleared idx_mm gets, per draw, an idx_widen
plus a full scan of idx[] to find its range. Same gating as
RT-C (rangescan bucket). The cheap partial fix - track
min/max in the per-word paths too - is explicitly **not**
recommended as a drive-by: the per-word path is the
RECOMP_PB_FAST=0 comparison baseline, and changing it breaks
the A/B control property the campaign's pricing relies on.

**RT-E - not a target.** The consumer's record→batch
re-materialisation and the renderer's data-ring index memcpy
are the structural staging the study §5 already classifies
as required. Listed so the enumeration is complete.

## 2.3 What the surviving copy is secretly providing

This is the part PERDRAW's original P1 sketch flagged as
"must be written out and proven, not assumed" - and on
f4370f7 the proof goes the other way:

1. **Survival past GET.** Scan publishes GET **before** the
   walk reads the segment (scan:214) and the walk therefore
   reads a snapshot copy, not live guest memory (scan:205-248
   - the snapshot discipline exists precisely because the
   title may reuse the segment under the walk). The queue
   consumer runs later still, behind the executor. Any design
   that has the queue read pushbuffer words late - from guest
   RAM or from the snapshot - races title reuse of the ring
   or snapshot window movement ("the copy grows (and may
   move) only between commands", scan:657ff comment). The
   direct-vertex-array analogy does not transfer: vertex
   arrays live in title-owned buffers with title-side fence
   discipline; pushbuffer words are single-use stream data
   in a ring the title refills as GET advances. **copy16 +
   s_idx16 is the mechanism that makes index data outlive
   its ring slot. It is load-bearing, not waste.**
2. **Accumulation across runs.** A batch's indices arrive
   as several AE16 runs interleaved with state commands;
   s_idx16 is the accumulator that makes a batch one array
   with one range (idx_lo/idx_hi maintained incrementally,
   exec:2790-2796). A run-list design must reproduce the
   accumulation, the NV_MAX_INDICES truncation exactly
   (exec:2773's k clamp is per run against the running
   count), and the range - or compute the range in the
   queue, which moves raw_batch's `lowest` (needed on the
   executor for direct-attribute description) across the
   queue boundary. That is a batch-record redesign, not a
   copy removal.
3. **One canonical form for every other reader.** idx_widen
   + `s_gpu.idx` is the adapter that keeps raw_batch's
   !absolute path (exec:1376-1383), the batch hook
   (`nv2a_raw_batch_hook` forces !absolute), batch_index_
   range's fallback, and any non-queue backend correct.
   The widen discipline is centralised at six call sites;
   removing the u32 form means re-proving each of those
   readers against a segmented representation.

## 2.4 Failure modes of the removal designs

- **Stale-index corruption (RT-A run-list):** queue reads a
  ring slot the title has refilled → wrong indices for one
  batch, visually intermittent, save-independent, and nearly
  impossible to catch in a patrol A/B (it prices as noise
  until it renders garbage). This is the failure the snapshot
  discipline was built to prevent.
- **Range/span overflow (RT-B):** consumer-side rebase must
  preserve that raw16 batches span ≤ 65536 vertices by
  construction; a batch that violates it (mixed widen
  history) must never reach the raw16 form. The current
  code enforces this at the queue's idx16 decision
  (queue:463, `nv <= 65536`); moving the rebase moves the
  enforcement point.
- **Truncation drift (RT-C):** segment lists change where
  the NV_MAX_INDICES cap bites (per run vs per batch);
  a one-index difference at the cap is a one-triangle
  difference in one batch - invisible in pricing, wrong in
  output.
- **Baseline contamination (RT-D partial fix):** touching
  the per-word path invalidates RECOMP_PB_FAST=0 as the
  control arm for every future walk A/B.

## 2.5 How it would be A/B priced (if the gate ever opens)

Counting proof first, per house rules: `s_ws.idx` (exists),
`st_idx_bytes` (exists, queue:182), plus one new counter -
bytes through copy16 per frame - which is segtime2 bucket
1's count, so the proof and the instrument are the same
run. Then the PERDRAW protocol: walk µs/draw dwell A/B
(C1/X1/X2/C2, stock-clock gate), kill if walk µs/draw does
not move ≥ 0.2 µs/draw (the study's own L2 kill rule). Any
change ships behind an env off-ramp in the house pattern
(RECOMP_PB_U16IDX is the precedent: latched, default on,
`=0` restores the old path whole).

## 2.6 Verdict and re-rank

- **L2 as the study framed it: closed by U16IDX, before this
  study was commissioned.** The remaining residue (RT-A's
  fused copy, RT-B's rebase, RT-C/D cold paths) sums to the
  brief's ~0.2-0.25 ms/f gross at most [THEORY arithmetic in
  §2.2], ~0.05 ms/f of frame at the 22% conversion - not
  priceable above patrol noise, and RT-A is load-bearing
  besides.
- **Reopen condition, pre-registered:** segtime2 reports
  ingest16 + widen + rangescan + qidx ≥ 0.5 ms/f combined
  on the current tree. Below that, L2 stays closed and the
  walk's next lever is whatever L3's largest bucket names.
- **Order of work:** L3 first (it is also L2's counting
  proof), L2 only on L3's evidence. This reverses the
  study's L2-before-L3 numbering on source evidence, which
  is the correction this section exists to record.

---

## Caveats

- Line numbers are f4370f7's, read this session. PERDRAW's
  line numbers are an older lineage (a04e6c1) and differ;
  where this study cites PERDRAW it cites its analysis, not
  its lines.
- The walk/sleep conversion fraction (~22% non-converted)
  is AB-99TH/SEPARATOR arithmetic on the A/B build; the
  study notes it is a property of the current guest/executor
  balance, not a constant. L1 has since landed (v0.5.5), so
  the fraction on the current tree is unmeasured - one more
  reason L3's run reports walk **and** asleep from the same
  blocks (both already printed, dk:5821ff).
- Patrol generality: everything above is 99th Street.
  Off-loop areas have no walk split at all (study §7.5);
  segtime2's buckets would read there too, but no claim in
  this study extends past the patrol.

- The flight coordinator, 2026-11-16. Desk only: no tree
edits, no builds, no console contact

---

# Implementation - RECOMP_SEGTIME2 built 2026-11-16

Commissioned after the design landed (the project owner: "Continue
however you wish from here"). Desk/LOQ only; no console
contact. The console session below is still owed.

## Tree and commits

- Scratch clone `~/jsrf-nx-segtime2` (branch `segtime2`) on
  the LOQ, base **exactly f4370f7**; combine untouched
  (HEAD and tracked status verified clean after the build).
- One commit: `7247c59d306d489ae26eb570b2b7e6a94b026384`
  "Instrument: RECOMP_SEGTIME2 segment timers over
  exec_run's fast path" (the project owner, no AI attribution).
  3 files, +393/−54: `src/kernel/nv2a_pb_exec_dk.c`,
  `src/kernel/nv2a_backend_queue.c`, `src/nv2a_dk/nv2a_dk.c`.
- Plumbing follows the archived RECOMP_SEGTIME patch
  (6bd5954, fetched from `archive/segtime-instrument`)
  mechanically: per-file getenv latch, CLOCK_MONOTONIC
  brackets, file-local accumulators behind accessors, print
  from `nv2a_dk_perf` over the same window as the walk.
- As designed: top level ingest16 / ingest32 / inline /
  vpup / shadow / restloop / slowloop; nested batch /
  widen / rangescan / queue; qidx in the queue with
  per-form sub-counters. `RECOMP_SEGTIME2=1` enables
  (default off); `RECOMP_SEGTIME2_DIV` (default 1) samples
  every DIV-th invocation and scales. The two [perf]
  segtime2 lines carry each bucket in µs/f (and µs/draw
  where §1.3 asks), bracket counts per frame, the
  top-level sum, busy from the same block, residual =
  busy − sum with its % of walk, and dispatch =
  restloop − batch − queue.

## Deviations from §1 as written

All minimal; none change what is measured.

1. **batch hook at raw_batch entry**, not draw_primitive
   entry (§1.3 #7 spans "draw_primitive entry to just
   before the draw_raw call"). draw_primitive /
   raster_batch's prologue (two tests, two counter adds,
   one gen bump) sits outside the bracket and lands in
   restloop/dispatch instead. Every assembly step §1.3
   names (batch_index_range, raw_direct_attrs,
   convert_attrs, describe_state) is inside the bracket.
   Reason: the span's end point is inside raw_batch;
   carrying a t0 across the call chain buys ~ns per draw
   at the cost of a hand-off static.
2. **qidx has five sub-counters, not four.** §1.3's form
   list (raw16-rebase, raw16-copy, narrow, wide) omits
   q_draw's raw16 + !idx16 widen loop (the scalar
   u16→u32 copy). It is real code inside the segment, so
   it got its own sub-counter (`widen16`) instead of
   being folded into "wide" and corrupting that form's
   meaning. The four named forms are measured exactly
   as designed, and the qidx total covers the whole
   segment.
3. **qidx accumulates in nanoseconds** (converted to µs
   at print), not segtime's whole-µs truncation: the
   segment runs ~0.3 µs/draw and µs truncation would
   quantise it away. Per-form index and draw counts are
   exact (counted on every draw with the key set); only
   the time is DIV-sampled.
4. **ingest32's bracket starts after the AE32 case's
   idx_widen call**, as §1.3 specifies (the copy loop
   only, widen excluded); noted because the sample sits
   mid-block, after the case's declarations.

## Gate-off footprint (argued from the diff, not a boot)

Every hook is a `seg2_sample` call whose first act is the
latch test; with the key absent it returns without
touching the clock, the counters, or any state - the
design's "zero cost beyond a branch". Existing-path code
motion is limited to: idx_widen's early return braced
(same semantics), raw_batch's two early returns braced,
q_draw's index segment wrapped in a block with one local
pointer assignment per branch, exec_run's two loops
wrapped in bare blocks. No instrument statement writes
game, queue or draw state in either mode; accumulations
write file-local counters after the segment's own work,
so queue bytes and draw output are untouched with the
instrument on or off.

## Build and gates

- Route: unprofiled twin (pass A → chains 1-3 → pass B1
  FP), driver `~/segtime2-build.sh`, work dir
  `~/jsrf-switch-build-segtime2`, input
  `~/jsrf-nx-combine/game_extracted`. build slot
  held 2026-11-16T18:17:12Z, released at build finish
  (18:36Z);
- Gates, all exact: recomp **9333/9342 functions
  (0 failed)**; chain1 **9333 entries, 0 back edges**;
  chain2 **9222 of 9333, 42852 wrapped, 1459 x87**,
  fingerprints **d5e56da6 → 465aaa33**; chain3 **963
  functions, 8189 sites, 209 left**; RECOMP_PREEMPT
  markers **17566**; FP **763**.
- Product: `jsrf-unleashed-segtime2-7247c59.nro` in
  `Downloads\jsrf-unleashed-switch` - **47,044,805 B,
  sha256
  bc2cd91fb528a211d0d75a833010e5f3e723e159e0baf99f3a9001f77f9087ed**
  (work product `~/mw-segtime2.nro` byte-identical).
  Stamp **0.5.5-switch-1-g7247c59** (exact string once).
  0.gcda strings. Instrument strings present:
  RECOMP_SEGTIME2, RECOMP_SEGTIME2_DIV, both segtime2
  [perf] format lines. Sanity markers present (walk
  switches, [FREEZE-FIX]): the base tree is intact.
  NOT boot-tested - desk build only.

## Console-session checklist (from §1.6, for the future window)

- One measurement session, canonical patrol (99th Street
  arrival, FWD14/BACK28/FWD14 cycles, whole-window
  Stg30→EOF per AB-99TH), stock-clock gate on every boot
  (own samples uniformly 1020/384/1331; GPU-307 boots
  recycled unmeasured), session protocol in full.
- Set `RECOMP_SEGTIME2=1` in the installed options.txt
  for the session only; `RECOMP_SEGTIME2_DIV` unset
  (= 1) for the tax pair.
- Boots: (1) **tax-gate pair** - instrument off vs
  instrument on, steps/s only; drag >0.5% → the
  measurement boots rerun at DIV=4 and the first boots
  are discarded as instrument data. (2) Two
  instrument-on patrol boots at the DIV the gate
  selected. No A/B arms beyond the tax pair: this is a
  measurement run, not a pricing.
- Decision rules, pre-registered: any bucket <0.5 ms/f
  is closed on sight; the largest bucket ≥0.5 ms/f
  becomes the next lever design; ingest16's reading
  disposes of L2 per §2.6 (L2 reopens only if ingest16
  + widen + rangescan + qidx ≥ 0.5 ms/f combined on
  this tree); residual >15% of walk → the next
  iteration brackets scan before any lever is drawn;
  slowloop materially nonzero → the fast path is not
  where the walk lives and every other bucket is
  suspect.

- Implementation record, the flight coordinator,
2026-11-16.

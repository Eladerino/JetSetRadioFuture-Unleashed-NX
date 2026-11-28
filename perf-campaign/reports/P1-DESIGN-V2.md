# P1 design v2 - stop materialising indices as u32 in the executor

Desk design only, 2026-11-12. Revision of P1-DESIGN.md (v1) after
peer review of the performance brief. No builds, no
console, no tree edits. Line numbers and source facts are v1's
(residue tree @ bd42411) unless a section says otherwise.

**What changed and what did not.** v1's lifetime proof stands
except where §2 explicitly amends it (O3, O4 placement, O5 split
by variant). The justification changes completely: v1 argued in
bytes moved (3.3 → 1.65 MB/frame); the review's objection is
that bytes were never the cost. §1 re-derives the case in time,
per thread, and v1's byte figures are demoted to a footnote.
The consumer-side variant v1 §1.3 set aside is promoted to a
co-equal candidate (§1.3). Six edge cases from the review become
pre-build gates (§3). The checker gains a forced ring-wrap
stress (§4). A new measure-first instrument for shadow-write
elision is specified (§5). Every changed claim is also listed
in §7.

## 1. The cost model in time

### 1.1 The review's arithmetic, and what it does and does not show

Patrol basis (peer-review brief, appendix): ~215k pushbuffer
words/frame, ~800 draws/frame, walk 14.2 to 14.7 ms/frame at
1020 MHz. That is ~18.5 µs of walk per draw over ~280 words per
draw, i.e. **~68 cycles per pushbuffer word on average**. At
that price the walk is paying for dispatch and branching, not
memory bandwidth: streaming 215k words is 0.86 MB, which the
memory system moves in a small fraction of 14 ms.

But the average conceals the split that decides P1's ceiling.
The walk does not pay 68 cycles for every word. Method headers
and state words pay full dispatch (decode, subchannel/method
decode, handler, shadow store). Index data words pay almost
none of that: a whole ARRAY_ELEMENT run is consumed by one
method invocation whose inner loop is the bulk fast path
(PERDRAW-DOSSIER.md §2: the run is "unpacked straight" by the
NEON kernel with min/max fused). Indices are ~65% of the words
(~140k words, ~280k indices/frame) but they are the *cheap*
words. The naive inference "65% of words → ~9.4 ms of walk" is
wrong, and v2 explicitly disowns it: **P1's ceiling is the
index segment's own time, which nobody has measured yet.** The
estimates below are built per element so the deciding
instrument (§1.4) can replace each assumption with a number.

### 1.2 The index segment today, per element (estimates)

Two segments touch indices on the binding (ack/walk) thread:

- **Ingest unpack** (exec_run fast path): the NEON kernel reads
  each packed word once, widens AE16 halves to u32, stores
  ~280k u32 (1.1 MB) into `s_gpu.idx`, and reduces the batch
  min/max from registers. The loads and the min/max are not
  removable (every variant needs them). The removable part is
  the 1.1 MB store stream plus the widen/store pressure in the
  loop: an estimated 1 to 1.5 cycles/index amortised, i.e.
  **~0.3 to 0.45 ms/frame** of the segment's estimated
  0.4 to 0.8 ms/frame total.
- **Queue narrow** (q_draw, queue.c:598-607): a scalar loop
  reads all ~280k u32 back, subtracts `index_base`, stores
  ~280k u16 (0.55 MB). At an estimated 2 to 3 cycles/index that
  is **~0.6 to 0.9 ms/frame**, all of it removable from this
  thread in one form or another (v1 removes the u32 read stream
  and vectorises the rest; variant (b) removes the whole loop).

Total index segment: **an estimated 1.0 to 1.7 ms/frame
(~1.3 to 2.1 µs/draw)**, i.e. roughly a tenth of the walk, not
two thirds of it. That, not 9.4 ms, is the pool P1 fishes in.

### 1.3 The two variants, per thread

**(a) v1's design** (descriptors resolved at batch end; narrow
stays in q_draw on the binding thread; record bytes unchanged):

- Binding thread keeps: the packed loads for min/max
  (0.55 MB), the narrow's packed loads (0.55 MB) and u16 stores
  (0.55 MB), the NEON vsub narrow (near-free per word for AE16:
  the guest word read as u16 lanes *is* the index sequence).
- Binding thread drops: the 1.1 MB u32 store stream at ingest
  and the 1.1 MB u32 read stream at narrow.
- **Net binding-thread saving: an estimated 0.7 to 1.2 ms/frame
  (~1.0 ms central).** Renderer and consumer threads: untouched.

**(b) The review's variant** (v1 §1.3's deferred form, now
priced): q_draw copies the packed runs into the queue record
as-is (~0.55 MB); the consumer thread unpacks, rebases and
narrows while processing the draw record.

- Binding thread keeps: the packed loads for min/max, plus a
  per-run memcpy into the record (~0.55 MB read + 0.55 MB
  write, streaming, an estimated ~0.1 ms/frame).
- Binding thread drops: everything (a) drops, plus the narrow
  loop's remaining ~0.3 to 0.5 ms (packed read, vsub, u16
  store).
- Consumer/renderer thread gains: the full unpack + rebase +
  narrow, an estimated 0.9 to 1.5 ms/frame, against a renderer
  measured ~55% idle in the heavy window (data copies only
  1.8 to 2.6 ms/frame). The moved work fits inside that slack
  with an order of magnitude to spare in the measured window;
  §1.4's instrument run must confirm renderer headroom in the
  same run, because the idle figure comes from a different
  window than the patrol's.
- **Net binding-thread saving: an estimated 1.1 to 1.7 ms/frame
  (~1.4 ms central).**
- Costs (b) pays that (a) does not: the record format changes
  (record carries run table + base + encoding instead of
  narrowed bytes); the consumer and the renderer's index path
  change; the checker needs its second site (§4). One sizing
  caveat: with IDX16 on, an AE32-heavy batch's record segment
  is 4 B/index packed vs 2 B/index narrowed today, so worst-case
  record index bytes double for those batches. The existing
  `st_idx_bytes` accounting is the check; the ring sizing must
  be re-verified against the by-encoding index counts before
  (b) is priced. The oversized-record inline path (`q_run(big)`
  on the producer thread) unpacks from the record copy on
  whichever thread runs it: correct under (b), but the saving
  vanishes for oversized draws, so they are counted (§4).

**Steps/s translation, stated once:** the walk is ~14.5 ms of
a ~27 ms patrol frame and is the binding thread, so a fully
binding 1.0 to 1.4 ms saving is worth up to ~4 to 5% of frame
time; v1's +2 to +4% patrol band remains the honest outer
expectation for either variant. Estimates, all of §1.2-1.3.

### 1.4 The deciding measurement: a walk segment timer

Existing counters cannot settle (a) vs (b): `s_ws` reports
whole-pass walk ms and word counts (`s_ws.idx` already counts
index words), and the queue reports `st_idx_bytes`, but nothing
times a segment. Spec (design only):

- Two bracket pairs, using the same clock that backs the
  existing walk ms/pass figures: (i) around the two bulk fast
  paths in `nv2a_pb_exec_run` (the ingest segment, split AE16 /
  AE32), (ii) around q_draw's index segment (the narrow).
  Accumulate per frame into walk-stat counters beside `s_ws`;
  report µs/frame and µs/draw by segment and encoding in
  `nv2a_pb_exec_report`, beside the existing word counts, so
  cycles/word per segment falls out directly.
- The same instrumented build reports renderer busy ms/frame
  (the counters behind the ~55% idle figure) over the identical
  patrol windows, so (b)'s headroom is checked in-run, not
  borrowed from another window.
- One instrumented patrol session on the current shipped build
  (probe build, never a pricing arm; the brackets are a few
  cycles per run and per draw, but the standing rule applies).
- **Decision rule, registered now:** if ingest + narrow total
  < 0.7 ms/frame, P1's ceiling is too low for either variant's
  surgery; P1 closes or waits to be stacked, and §1.2's
  estimates were optimistic. If the total is ≥ 0.7 ms but the
  narrow segment is < 0.8 ms/frame, (b)'s premium over (a) is
  the narrow's residue (~0.3 to 0.5 ms) and does not pay for a
  record-format change: build (a). If the narrow segment is
  ≥ 0.8 ms/frame *and* renderer headroom in-run is ≥ 2× the
  moved cost, build (b). Per the review's statistics point,
  µs/draw on these segments is also the primary metric for
  whichever variant gets priced later; steps/s is secondary.

## 2. Lifetime proof: what carries, what is amended

Carried from v1 unchanged: **O1** (snapshot is a consistent
pre-GET copy), **O2** (guest pointers past q_draw are unsound;
neither variant carries one), **O6** (cap and min/max semantics;
descriptors record the clamped count), **O7** (eager discipline
gates the packed path off), **O8** (no other readers), plus
§2.5's mixing rules and fallback triggers. Amended:

**O3 amended - resolve by recorded offset, not by VA search.**
v1 resolved a descriptor's VA through `pb_win(va, bytes)` at
batch end. The review's JUMP/CALL case (§3B) shows why that is
one assumption too many: if the same guest range is ever
covered by two windows with different contents (a segment
window and a later `snap_ensure` window taken after the guest
rewrote the range behind GET, which F1 says it may), VA search
can return the window ingest did *not* read, and the narrowed
indices then disagree with the ingest min/max. v2 descriptors
therefore record the **snapshot offset** captured at ingest
(`win.off + (va - win.lo)`) alongside the VA. Resolution is
`s_snap + recorded_offset` with the base re-read at resolve
time (offsets are immutable once placed, F3). The VA is kept
in the descriptor solely so the checker can assert the two
resolutions agree (§4). Whether duplicate coverage can
actually arise is a source question about `snap_ensure`'s
coverage check; the design is safe under both answers, and
the checker assertion settles it empirically.

**O4 amended - the boundary flush moves to the common pass
epilogue.** v1 put `nv2a_pb_exec_segment_boundary` at the top
of `snapshot_take` and `snapshot_more`'s reset branch. v2
moves the flush to the walk pass's single common epilogue, so
every pass exit (normal end, flush, drain, bail; §3F) flushes
any open packed batch before any window reset can occur. The
take-site call is retained as a checker assertion: a packed
batch open at take time means the epilogue was missed, which
is a stop-and-report event, not a fallback.

**O5 split by variant.** For (a), v1's O5 stands verbatim: the
narrow runs synchronously before the record exists. For (b),
the narrow moves behind the record, so the obligation is
re-discharged on the queue's ordering instead: guest-visible
progress (semaphore release, the FLIP_STALL counter) travels
as its own queue records *behind* the draw record (F5), and
the consumer processes records in order, so the unpack inside
the draw record's processing still completes before the draw
is issued and before any later progress record is processed.
The hold-back argument depends on record order, not on which
thread narrows; nothing else reads the record's index bytes
before the consumer's unpack. The record carries **copies**
made at q_draw (same pass, same thread, source resolved under
the amended O3/O4 rules), so O2 is satisfied by ownership: the
record's bytes are the record's, under the ring's existing
discipline (v1 §1.3).

## 3. Edge cases as pre-build gates

Each case: the failure if unhandled, the design rule, and the
evidence the build must produce *before* pricing. "Gate" means
the P1 build does not proceed to a pricing boot without it.

### A. A packed run crosses the pushbuffer ring wrap

*Failure:* the run's tail lies at the ring base, a VA
discontinuity. A descriptor spanning it resolves into whatever
snapshot bytes follow the head: wrong indices, §3.3-class
visual corruption.
*Rule:* **fallback, not two descriptors.** A run is described
only if `pb_win(va, bytes)` covers it whole *at ingest* (v1
checked at resolve; v2 checks at both ends). A wrap-crossing
run can never satisfy that (the wrap is exactly a failure of
single-window coverage), so it takes the existing straddle
gather and is materialised at ingest, as today. The
two-descriptor split is rejected for v2: it adds a second
resolve path for a case whose frequency is unmeasured.
*Gate:* wrap/straddle fallbacks are counted separately (§4);
if they exceed ~1% of patrol index words in the checker
session, §1's estimates are restated and the split becomes a
v3 question. The forced wrap stress (§4) must show the
counter firing with zero mismatches.

### B. JUMP/CALL reachability into another window's region

*Failure:* a run entered via a jump into a range another
window snapshotted (possibly after a guest rewrite) resolves
to different bytes than ingest read; narrowed indices disagree
with the min/max the upload range was computed from, so an
index can name a vertex outside the uploaded [lo, hi] range.
*Rule:* the amended O3: descriptors carry the ingest window's
offset; resolution never re-searches by VA. This closes the
case regardless of how `snap_ensure` behaves.
*Gate:* the build commit records the source read of
`snap_ensure`/`pb_win` duplicate-coverage behaviour; the
checker asserts offset-resolution and VA-resolution agree on
every run, and any disagreement stops the session for report.

### C. Snapshot store growth (realloc) vs pointers taken early

*Failure:* `snap_place` grows `s_snap` with realloc mid-pass
(a `snap_ensure` append can trigger it during the walk). Any
host pointer into the buffer taken before the growth dangles.
"Append-only" protects offsets and contents, never pointers.
*Rule:* **offsets, not chunking** (the review's either/or,
decided). No pointer into `s_snap` may be stored with a
lifetime beyond the current command, with one exception: the
resolved-pointer array filled at raw_batch and consumed
synchronously inside the same `draw_raw` call stack, a window
in which no snapshot append can run (appends happen only in
the ack loop's take/ensure paths, and the oversized-record
inline path executes queue records, not walk code). The base
is re-read at resolve time, so a growth between ingest and
batch end is harmless. Chunking the store is rejected for v2:
no current lifetime crosses an append except through offsets,
and a chunked arena is a scan.c change with its own proof
burden. It becomes a *requirement* the day any design holds
snapshot references across a take.
*Gate:* the checker records `s_snap` base and capacity at
resolve and asserts both unchanged at consume, every draw.

### D. A BEGIN/END pair spans two walk passes

*Failure:* windows die at the next take (F4); a descriptor
resolved after it reads the new pass's bytes at best, fails
resolution at worst, and materialisation is then impossible.
*Rule:* v1's O4 as amended in §2: a packed batch never
survives a pass boundary. The epilogue flush materialises the
pending run list into `s_gpu.idx` and flips the batch to
materialised mode; later runs of the same batch take the
materialised branch under the §2.5 mixing rule. The cost is
paid only by batches that actually span a pass.
*Gate:* boundary flushes are counted by cause (§4). If the
counter never fires during the checker session, a desk-harness
case must drive a synthetic two-pass batch through the
scan/executor test seam before pricing; an unexercised flush
path does not ship on faith.

### E. Odd index counts, half-used final words, ELEMENT32 tails

*Failure:* an AE16 run with an odd index count ends in a
half-used word. If the descriptor's count semantics differ
from today's by one index, every subsequent run in the batch
shifts or the batch tail truncates: scrambled geometry.
*Rule:* bit-exact reproduction of today's treatment, whatever
it is. Three questions are pinned from source *before* the
build, and the answers recorded in the build commit: does the
current unpack write the padding half into `s_gpu.idx`; does
the fused min/max include it; does `idx_count` (and therefore
the narrow) emit it? The descriptor records the clamped
*word* count exactly as the bulk path received it, and the
narrow loop bounds itself by the same `idx_count` the current
code uses, so the padding half is treated identically by
construction. AE32 has no halves; its tail cases are the
NV_MAX_INDICES clamp cutting a run mid-way (already v1's O6)
and a run ending exactly at a window end (the `pb_win` bytes
boundary, covered by gate A's ingest check).
*Gate:* v1 §3.2's harness boundary set (which already includes
odd index counts) gains one *real* case: an odd-count run
captured from a checker session's traffic, replayed through
the harness bit-exact. The §4 memcmp is the backstop, but odd
counts may be rare in scripted traffic, so the harness case is
the primary evidence.

### F. A pass cut short: flush or NOP-trap drain discards work early

*Failure:* if a pass exits early while a packed batch is open,
the batch can be drawn from a later pass against dead windows
(the §3D failure arriving by a side door), or a drain can be
assumed to discard state it does not.
*Rule:* the boundary flush lives on the **common pass
epilogue** (§2, O4 amended), not on each exit, so no exit path
can miss it: normal end, flush-ack publication, NOP-trap
drain, and exec error bail all pass through it. Drains are
safe by construction in both variants: a queued record never
references the snapshot (v1: narrowed bytes; (b): copied
packed bytes), so discarding records discards nothing the
executor still needs. Under (b), the inline oversized path
unpacks from the record copy on the running thread; under
(a), q_draw already narrowed synchronously before any drain
could see the record.
*Gate:* the build commit enumerates the pass-exit paths found
in source (the list above is the expectation, not the
evidence). The checker session includes a flush-heavy segment
(a level load) and the flush-by-cause counters must show the
drain/flush causes firing, or the desk harness proves those
exits the same way as gate D.

## 4. Checker v2

v1 §3 stands (dual-path memcmp over every draw's full index
segment, per-draw FNV-1a hash log, resolve failures counted
and required to stay 0, fallback counters by cause, the
scripted session: patrol, seven-page menu pass, level load,
Shibuya and Chuo roam). Additions:

- **Second site (variant (b) only):** the memcmp moves to the
  consumer: the checker build unpacks each record's packed
  runs twice (the new consumer path, and the old
  materialise-then-narrow composition from a copy) and memcmps
  the resulting index segment before the draw is issued. Same
  hash log, so (a) and (b) checker runs diff hash-for-hash.
- **Offset/V-A agreement assertion** (gate B): every run, both
  resolutions computed, disagreement stops the session.
- **Resolve-window assertions** (gate C): snapshot base and
  capacity recorded at resolve, asserted at consume.
- **Flush-by-cause counters** (gates D, F): boundary flushes
  split by cause (pass end, flush, drain, bail, take-assert).
- **Forced ring-wrap stress** (gate A): a checker-only toggle,
  `RECOMP_PB_IDXPACK_WRAPTEST=1`, never in a pricing arm.
  (i) The ack thread's snapshot takes are capped to small
  slices (~8 KB), multiplying window boundaries. (ii) After
  the first pass, slice sizes are nudged so a take boundary
  lands *inside* the longest index run of the previous pass
  (the prior pass's run table makes this deterministic), so
  straddle runs are guaranteed, not incidental. (iii) One take
  per session is sized to end exactly at the ring wrap VA.
  Pass conditions: wrap/straddle fallback counter > 0 (a zero
  counter invalidates the session as a stress, it does not
  pass it), memcmp mismatches 0, resolve failures 0, and the
  narrowed output hash-identical to the unstressed checker run
  over the same scripted segment.

## 5. Shadow-write elision: measure first (design only)

The review's third executor angle: price how often a method
write's value already equals its shadow before building any
elision. The walk maintains shadow state for the guest's
method space and stores to it on method writes; a write that
changes nothing is pure overhead, *if* anything downstream
would have spent on it.

**The arithmetic that disciplines the decision.** Eliding the
store itself saves ~1 to 2 cycles. Even an extreme 50k
redundant writes/frame is ~0.1 ms: **the store alone never
pays.** What can pay is downstream fan-out: a shadow write
that marks state dirty and forces re-emission work in q_draw
or the renderer (state block rebuild, uniform re-upload, bind
re-issue). The probe therefore measures two things, not one.

**Instrument spec** (toggle `RECOMP_SHADOW_ELISION_PROBE`,
default off, never in a pricing arm):

- Site: the executor's shadow-write path in
  nv2a_pb_exec_dk.c's method dispatch. Build-time check,
  recorded in the probe commit: if shadow stores do not funnel
  through one helper or macro, the probe instruments the store
  sites it finds and lists them; an unlisted site invalidates
  the rates.
- Counters, per frame, reported in `nv2a_pb_exec_report`
  beside `s_ws`: shadow writes total; shadow writes whose
  value equals the current shadow (**redundant**); split by
  method class using the walk's existing word-class ranges
  (index runs / transform programs / constants / shadow-only
  state / other, per the census split: ~65 / ~9 / ~7-8 / ~8 /
  rest percent of words). Probe cost is one load, compare and
  branch per shadow write, toggle-gated.
- Phase 2 (same build, second counter set): for each redundant
  write, whether it *still* triggers the downstream consumer
  (the dirty flag / re-emit decision the write feeds). If the
  consumer already diffs values itself, redundant writes fan
  out to nothing and the angle is dead at any rate.

**Decision rule, registered now:**

- Redundancy < 15% of shadow writes: **dead.** Close the angle
  without a build.
- 15 to 40%: build only if at least half the redundant mass
  sits in one class with a *named* fan-out consumer whose cost
  is separately measured by the phase-2 counters. Otherwise
  dead.
- Over 40% *and* phase-2 fan-out confirmed: build elision
  behind a toggle for the fan-out classes only, and price it
  with walk µs/draw as the primary metric (§1.4).
- Any rate: if phase 2 shows redundant writes do not fan out,
  the angle is dead regardless of the headline rate.

## 6. Build and pricing deltas from v1

- **Sequencing unchanged in form:** no fork until the PGO
  round 2 cycle closes with a known shipping tree; fork point
  and the gcov-fit gate (none of the four edited files in the
  harvest's 12-file profiled set) are v1 §4.1 verbatim. The
  cycle's own gate has since been rewritten by the project owner's
  ruling on this review (the coverage floor is retired;
  partial-training verification plus the two pricing criteria
  replace it), which changes what the cycle produces, not
  P1's fork discipline. Variant (b) edits two further files
  (the queue record definition and the consumer/renderer index
  path); the fork-time gate extends to them: if either is in
  the profiled set, (b) rides the next GEN cycle on the same
  rule as v1's four.
- **Order of work:** the §1.4 segment-timer instrument runs
  first, on the shipped build, and its decision rule picks the
  variant *before* the fork. The §5 probe is independent and
  can ride the same instrumented session; its result is due
  before any elision build is proposed, and it does not gate
  P1.
- **Pricing protocol:** v1 §4.3 with the primary metric
  changed per §1.4 (walk µs/draw and the segment µs/draw
  first, steps/s second, pairs and pooled as before) and the
  +2% ship bar unchanged. The u32-bytes-written counting proof
  from v1 is retained as a sanity counter, no longer as the
  headline mechanism evidence.

## 7. Changed claims vs v1 (index)

1. §2.4's traffic arithmetic (3.3 → 1.65 MB/frame) is demoted
   from headline justification to footnote; the case is now
   made in ms/frame per thread (§1). The byte figures
   themselves are unchanged and still true.
2. The +2 to +4% expectation is restated as binding-thread
   estimates: (a) ~0.7 to 1.2 ms/frame, (b) ~1.1 to 1.7
   ms/frame (§1.3), with the steps/s band kept as the outer
   expectation.
3. O3: batch-end resolution by VA search → by recorded
   snapshot offset; VA retained for the checker assertion (§2).
4. §1.3's deferred consumer variant is promoted to candidate
   (b); its record-format change, AE32 record growth caveat
   and second checker site are admitted and priced (§1.3, §4).
5. O5: one obligation → per-variant discharge (§2).
6. O4: flush at the take sites → flush at the common pass
   epilogue, take site demoted to a checker assertion (§2, §3F).
7. Checker: v1 §3 plus wrap stress, offset/V-A assertion,
   resolve-window assertions, flush-by-cause counters (§4).
8. Unchanged: O1, O2, O6, O7, O8 (one clause added for (b)
   under O5's record-ownership argument), §2.5 mixing and
   fallback rules, §3.2 harness (gate E additions), §3.3
   failure signature (visual corruption, not a crash, under
   both variants; under (b) a torn record copy corrupts the
   same way and is caught at the consumer-side memcmp).

## Records relied on

P1-DESIGN.md (v1, this revision's base); PERDRAW-DOSSIER.md
(walk split, NEON unpack, counter inventory: `s_ws`,
`s_st.b_*/t_copy`, `st_idx_bytes`); the peer-review brief
(jsrf-perf-peer-review-2026-11-12.md) and peer-review answers as
relayed by the project owner (cycles-per-word framing, the consumer-side
variant, the six edge cases, the shadow-elision measurement).
Source citations are v1's, from the residue tree @ bd42411;
no new source was read for this revision, and §3's gates name
the source reads the build must still do.

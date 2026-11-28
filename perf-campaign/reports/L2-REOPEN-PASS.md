# L2 re-open pass - session 3 evidence, current tree

Desk only: no tree edits, no builds, no console contact
append. Source of truth: the real tree on the LOQ,
`~/jsrf-nx-combine` @ `e6c5cab`, read read-only this session.
Records read: L2L3-DESIGN.md in full, SEGTIME2-SESSION.md
session-3 grading (G.1-G.3). Every line number below is e6c5cab
unless a record is named as the source. Theory is labelled
[THEORY]; planning estimates show their arithmetic.

File shorthands: **exec** = `src/kernel/nv2a_pb_exec_dk.c`,
**queue** = `src/kernel/nv2a_backend_queue.c`, **scan** =
`src/kernel/nv2a_pb_scan.c`, **ae16** = `src/kernel/nv2a_ae16_neon.h`.

## Verdict - RE-CLOSE L2

**L2 as framed stays closed.** The pre-registered reopen condition
tripped mechanically on the sum (0.85/0.86/0.85 ms/f ≥ 0.5), but
the re-examination shows the tripping mass is 82% non-removable
and the only removable sliver - the queue's raw16 rebase at
0.157 ms/f - straddles the study's own 0.2 µs/draw kill line
(0.198-0.200 µs/draw across the three boots), converts to
~0.035 ms/f of frame (~0.1% steps/s, an order of magnitude under
patrol noise), and needs the most invasive change in the set
(record format + renderer). No counting proof is owed for it:
the qidx rebase sub-counter IS the measurement (three-boot
spread 0.6%). No build. The narrowed scope was examined inside
this pass and kills itself on the kill rule; it is recorded
below with its priced ceiling, not left open as a candidate.

Two independent bars against drawing anything from this pass
even if the sliver were bigger: (1) ingest16 alone - the
condition's actual intent (L2L3 §1.3: "if ingest16 returns
≥0.5 ms/f, the copy+range pass is still real mass and §2
reopens") - returned 0.46-0.47 ms/f, UNDER the bar by 35 µs/f;
only the letter of the sum tripped. (2) The split is UNPROVEN
(residual 33.1-33.3% vs the 15% bar), and the binding rule bars
any smaller-bucket lever until the scan split lands.

Next step for L2: none. The live next steps are the dispatch
step-0 counting proof (already prescribed by the session-3
grading) and the scan-bracketing instrument iteration. L2's
future reopen conditions are listed in §5.

---

## 1. The trip, exactly (graded aggregates, µs/f)

Quotable boots h3onb / h3on2 / h3on3 (all valid, uniform stock,
instrument ON, DIV=1; tax drag −2.50%, gate passes). Segment
pair counts 79 / 77 / 81. Reconciliation exact on all three
(dispatch printed vs restloop−batch−queue diff 0.0; residual
printed vs busy−sum diff 0.0).

| bucket | h3onb | h3on2 | h3on3 | mean |
|---|---|---|---|---|
| ingest16 | 464.4 | 471.6 | 460.3 | 465.4 |
| widen | 30.3 | 30.3 | 29.5 | 30.0 |
| rangescan | 84.3 | 83.3 | 84.8 | 84.1 |
| qidx | 275.4 | 275.8 | 275.1 | 275.4 |
| · rebase | 157.3 | 156.4 | 156.6 | 156.8 |
| · copy | 90.3 | 91.6 | 90.5 | 90.8 |
| · narrow | 27.8 | 27.8 | 28.0 | 27.9 |
| · wide | 0.0 | 0.0 | 0.0 | 0.0 |
| · widen16 | 0.0 | 0.0 | 0.0 | 0.0 |
| **trip sum** | **854.4** | **860.9** | **849.8** | **854.9** |
| busy | 15396.9 | 15522.5 | 15431.3 | 15450.3 |
| residual | 5131.7 (33.3%) | 5144.4 (33.1%) | 5112.0 (33.1%) | 5129.4 (33.2%) |
| draws/f | 786 | 791 | 783 | 786.7 |

Every bucket's three-boot spread is within ~2.4% (ingest16
2.4%, rebase 0.6%, residual 0.6%, steps/s 0.36%). The
instrument reproduces tightly; the trip is not a one-boot
fluke. h3on is VOID (GPU 307) and its buckets are never
quoted.

---

## 2. (a) The premise is still stale - verified on e6c5cab

**Tree identity.** Combine HEAD is exactly
`e6c5cabf0c5e5fc94eafbb0825c4b6398d3d9691`, and
`git diff f4370f7..HEAD` is README.md only (5+/5−). There is
NO source diff between the design study's tree and the current
tree. Every L2L3 line ref below was re-read on e6c5cab and
holds verbatim.

**U16IDX is still default-on, and the pure-AE16 path still
avoids the u32 round trip.**

- Latch (exec:1223-1231): `u16idx_on` reads
  `RECOMP_PB_U16IDX` once and latches it; absent the variable
  the default is on (`s_u16idx = e ? e[0] == '1' : 1`,
  exec:1226). The session-3 options (opts-price.txt, b91f6977)
  contain no U16IDX line, so the default applied on all three
  quotable boots.
- At BEGIN (exec:2429-2439, SET_BEGIN_END): `s_gpu.idx_w16 =
  u16idx_on && pb_fast && (flags & NV2A_BACKEND_RAW_ABS_INDICES)
  && nv2a_raw_batch_hook == NULL`.
- The AE16 case (exec:2770-2797) calls `nv2a_ae16_copy16(p, k,
  s_idx16 + s_gpu.idx_count, lo, hi, &lo, &hi)` (exec:2778)
  into `s_idx16` (exec:1220, `static uint16_t
  s_idx16[NV_MAX_INDICES]`, NV_MAX_INDICES 65536 on the dk
  path, exec:223 - a 128 KiB array). The kernel (ae16:89+)
  is a NEON copy with a fused 8-lane min/max range ("the same
  idx[] values and range as the widening loop, at half the
  bytes stored and eight lanes per compare", ae16:81-88).
  Indices never touch `s_gpu.idx` on this path.
- raw_batch (exec:1387-1389): `rb.indices` points straight at
  `s_idx16` with `indices_raw16 = 1` and `index_base =
  lowest`. No copy, no widen, no rebase on the executor.
- q_draw's index segment (queue:599-624) consumes raw16 as a
  NEON rebase (`nv2a_u16_rebase`, ae16:124) when
  `index_base ≠ 0`, else a straight memcpy into the record
  (queue:605-608). The scalar narrow loop (queue:616-621)
  serves only u32-source batches; the u32 memcpy
  (queue:622-624) and the scalar u16→u32 copy (`widen16`,
  queue:611-614) likewise.

The measured sub-counters corroborate the code reading:
rebase + copy dominate qidx (0.157 + 0.091 of 0.275),
narrow is small (0.028), wide and widen16 are exactly 0.0.
The patrol is pure AE16 on the current tree, as the census
said. **LEG4's 1.069 ms/f ingest and 0.204 ms/f narrow remain
the pre-fix prices of a fixed problem** (measured on a
pre-U16IDX build) and cannot be re-read as current costs.

**The surviving copy is still load-bearing.** All three legs
of L2L3 §2.3 hold on e6c5cab:

1. **Survival past GET.** Scan publishes GET before the walk
   reads the segment, and the walk reads the snapshot copy
   (scan:205-248, "Walking a copy" - the ack thread copies
   what it is about to acknowledge first, and the walk reads
   those words from the copy, because the title may reuse
   the ring segment under the walk). Empirically confirmed
   for the session-3 boots: every quotable log prints
   `NV2A flush ack: on its own thread during KickOff`
   (h3onb/h3on2/h3on3 logs, 2 occurrences each) - the
   flush-ack thread was on (session options carry
   `fast_gpu=1`, opts-price.txt:78, mapped to
   `RECOMP_NV2A_FLUSH_ACK` by the menu table,
   nv2a_dk_menu.c:221; the thread starts at
   xbox_memory_layout.c:326). Note for the record: the env
   var's code default is off (xbox_memory_layout.c:251),
   which is what the Nov 17 async study's "walk reads live"
   line describes; the shipped *options* turn it on, so on
   the session-3 boots the walk read the snapshot. Either
   way the conclusion is the same - the queue consumer runs
   behind the executor, the snapshot windows reset each pass
   (scan:205-248), and only the executor's copy into
   `s_idx16` makes index data outlive its ring slot.
2. **Accumulation across runs.** A batch's indices arrive as
   several AE16 runs interleaved with state commands;
   `s_idx16` is the accumulator that makes a batch one array
   with one incrementally maintained range (exec:2771-2796:
   lo/hi locals folded in per run, `idx_lo`/`idx_hi`/
   `idx_count` updated once per run). A run-list design must
   reproduce the accumulation, the per-run NV_MAX_INDICES
   truncation (exec:2772, `k` clamped per run against the
   running count), and the range - or move `lowest` across
   the queue boundary, which raw_batch needs on the
   executor for direct-attribute description. That is a
   batch-record redesign, not a copy removal.
3. **One canonical form for every other reader.** `idx_widen`
   + `s_gpu.idx` is the adapter that keeps raw_batch's
   !absolute path (exec:1376-1383), the batch hook, and
   `batch_index_range`'s fallback correct. The widen
   discipline is centralised at six call sites
   (exec:1259, 1376, 2480, 2490, 2498, 2803; def
   exec:1233-1243); removing the u32 form means re-proving
   each of those readers against a segmented representation.

---

## 3. (b) What carries the 0.85 ms/f - and what is in L2's reach

Cross-boot means, µs/f, with the L2L3 §2.2 round-trip labels:

| component | mean | share of trip | RT label | in L2's reach? |
|---|---|---|---|---|
| ingest16 (copy16 + fused range) | 465.4 | 54.4% | RT-A | **No - load-bearing** (§2 above) |
| qidx rebase | 156.8 | 18.3% | RT-B | **Yes - movable only** |
| qidx copy | 90.8 | 10.6% | RT-E | No - structural staging |
| rangescan | 84.1 | 9.8% | RT-D | No - under bar; fix breaks control arm |
| widen + qidx narrow | 30.0 + 27.9 = 57.9 | 6.8% | RT-C | No - under bar; fix breaks control arm |
| qidx wide / widen16 | 0.0 | 0% | - | Absent |
| **Total** | **854.9** | 100% | | **Reachable: 156.8 only (18.3%)** |

Notes per component:

- **ingest16, 0.465 ms/f.** The bracket covers the copy block
  only (copy16 + lo/hi update + idx_count), excluding the
  shadow_run call - so the figure is the copy+range pass
  itself. It is 2-4× the design study's [THEORY] estimate
  (0.1-0.25 ms/f, §2.2). [THEORY] candidates for the miss:
  the source words stream from DRAM (the snapshot/live
  guest words are not L2-resident, whatever `s_idx16`'s
  residency is); the fused range adds 8-lane compares plus
  a horizontal reduction per 16 indices; the bracket also
  carries the scalar lo/hi write-back. One further honesty
  note: at DIV=1 the bucket includes its own bracket cost
  (2 CLOCK_MONOTONIC reads per AE16 run), and bucket-level
  tax is not separated from copy cost - the tax gate passed
  on steps/s (−2.50% drag, within noise), so total tax is
  bounded loosely, but the true copy cost may sit somewhat
  below 0.46. Either direction shrinks L2's prize, not
  grows it: the pass is load-bearing at any price.
- **qidx rebase, 0.157 ms/f (RT-B).** The only removable
  piece. The record copy itself is structural (the record is
  the consumer's only source of the indices - RT-E); only
  the −base subtraction is movable, to the renderer's
  existing data-ring index memcpy (the consumer
  re-materialises the batch with indices_raw16=0,
  queue:851). Cost of the move: a record-format change, a
  renderer change, and moving the ≤65536 span enforcement
  (queue:463, `nv <= 65536`) with it. Ceiling, priced in
  §4.
- **qidx copy, 0.091 ms/f (RT-E).** The memcpy into the
  record. Structural staging per the study's §5; not a
  target, listed so the enumeration is complete.
- **rangescan, 0.084 ms/f (RT-D).** The fallback for batches
  whose writers cleared idx_mm (exec:1259-1268): a widen
  plus a full scan of idx[] per draw. Under the 0.5 bar by
  6×. The cheap partial fix - track min/max in the
  per-word paths too - is explicitly not recommended: the
  per-word path is the RECOMP_PB_FAST=0 comparison
  baseline, and changing it breaks the A/B control property.
- **widen 0.030 + narrow 0.028 = 0.058 ms/f (RT-C).** The
  u32 detour for non-AE16 batches: executor widens
  (idx_widen at the six call sites), queue narrows scalar.
  The round trip is real but small - 0.058 combined, under
  the bar by ~9× - and removing it needs the segment-list
  redesign (per-batch {source pointer, count, kind} built
  during the walk) plus the same per-word-path
  contamination problem as RT-D. The design study gated
  RT-C on "widen fires materially on a real patrol"; it
  fires at 0.030. Closed.
- **wide 0.0, widen16 0.0.** The u32-source forms that would
  need those paths are absent on the patrol.

**The trip is a sum effect, not a single mass.** ingest16
alone (0.46) is under the 0.5 bar by 35 µs/f; the condition
tripped only because four individually-closed buckets were
added. Of the sum, 0.465 is load-bearing, 0.091 is structural
staging, 0.142 is cold paths under the bar, and 0.157 is the
sole movable piece.

---

## 4. The rebase ceiling - priced, then killed

RT-B's ceiling, from the graded sub-counters (no new counting
needed - the measurement IS the proof):

- Walk: 156.8 µs/f (three-boot range 156.4-157.3, spread
  0.6%).
- Per draw: 156.8 / 786.7 draws/f = **0.199 µs/draw**.
  Per boot: h3onb 157.3/786 = 0.2001; h3on2 156.4/791 =
  0.1977; h3on3 156.6/783 = 0.2000. The study's own L2 kill
  rule (§2.5) kills a change whose walk does not move
  ≥ 0.2 µs/draw. RT-B **straddles the line and does not
  clearly clear it** - and that is the gross figure, before
  any implementation loss.
- Frame: at the AB-99TH/SEPARATOR conversion (~22% of freed
  walk time does not reappear as sleep - a property of the
  current guest/executor balance, unmeasured on the current
  tree since L1 landed in v0.5.5), 0.157 ms/f of walk is
  ~0.035 ms/f of frame, i.e. ~0.12% steps/s on a ~29.7 ms/f
  frame. Patrol pair noise is ~±1% steps/s (the tax pair
  alone spanned 2.5% across boots; the graded on-boots
  span 0.36%). **A perfect RT-B removal would be ~3-8×
  under the noise floor of the instrument that would have
  to price it.** It is not priceable, even if it were built.
- Change cost: the most invasive in the set (record format +
  renderer + span-enforcement move) for the smallest prize
  (0.157 ms/f, 2.3% of dispatch's 6.87 ms/f).

No counting proof is prescribed for RT-B: the rebase
sub-counter already counts exactly what a counting proof
would count (bytes through the rebase per frame are
`index_count × 2` for base≠0 batches, and the time is
bracketed). A counting proof would only re-derive 0.157.

---

## 5. (d) How the unproven-split caveat affects the conclusion

Residual is 33.3% / 33.1% / 33.1% of walk (5,112-5,144 µs/f
of a 15,397-15,523 µs/f busy) - far above the 15% bar, on
all three boots, stable across boots (spread 0.6%), so it is
unmeasured cost, not noise. Its effect on this verdict:

1. **It does not invalidate the decomposition.** The four
   tripped buckets are each directly bracketed (ingest16,
   widen, rangescan are bracketed; qidx is bracketed inside
   queue), dispatch reconciles exactly, and three-boot
   spreads are ≤2.4%. The 0.85 ms/f split stands as
   measured; the residual is additional unmeasured cost,
   not an error bar on the measured buckets.
2. **It independently bars drawing the lever.** Per the
   binding rule, the next iteration brackets scan before any
   lever is drawn from the smaller buckets. RT-B (0.157) is
   a smaller bucket - it waits for the scan split
   regardless of its kill status. (Dispatch, at 6.87 ms/f,
   is the largest bucket and the next lever design; the
   residual rule's constraint does not name it - but the
   split being unproven travels with that verdict too, per
   the session-3 grading.)
3. **It leaves one door open in principle.** The residual
   (5.13 ms/f) is 6× the tripped sum; if the scan split
   re-attributes residual mass into the index path, L2's
   ceiling changes and this verdict is revisited. [THEORY]
   that door is narrow in this configuration: with the
   snapshot active, scan's work is header decode,
   CALL/RETURN handling and window management, not index
   copies - the index words are copied exactly once, by
   copy16, in the executor. But that is unproven until
   bracketed, and the residual's leading hypothesis (scan
   decode + kick/poll + exec_method entries reached outside
   exec_run) is itself a hypothesis, not a measurement.
4. **Priority.** Even in a fully-proven split, L2's 0.157
   sliver would rank behind dispatch (6.87), queue (1.75),
   batch (0.68) and vpup (0.55). L2 is not the next lever
   under any reading of these numbers.

---

## 6. Reopen conditions (future)

L2 reopens only if one of these lands:

1. The scan-bracketing iteration re-attributes residual mass
   into the index path (a measured bucket, not a hypothesis),
   moving L2's reachable total clearly above the kill line.
2. A record-format change happens anyway for another reason
   (e.g. work on the queue/consumer boundary); carrying the
   index base through the record then costs nothing extra -
   opportunistic, not a lever, and priced at that time.
3. A future tree change alters the ingest path (e.g. the
   snapshot discipline or the AE16 case is reworked) so the
   §2 premises no longer hold; re-verify §2 from the source
   before drawing anything.

Until then: **L2 is RE-CLOSED.** The reopen condition did its
job - it forced this pass - and the pass finds no removable
mass above the pricing floor. The walk's next lever is
dispatch (prepared-plans step-0 counting proof, already
prescribed); the next measurement is the scan bracket.

- L2 re-open pass, the flight coordinator, 2026-11-20.
Desk only: no tree edits, no builds, no console contact.

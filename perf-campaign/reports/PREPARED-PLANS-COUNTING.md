# Prepared draw plans - step-0 counting proof (DESK ONLY)

Commissioned 2026-11-20 (JSRF round-2 chat), after segtime2
session 3. Desk only: no console contact, no builds, no
GitHub writes. Sources: `PREPARED-PLANS-DESIGN.md` §7 step 0;
session-3 graded table in
`session-2026-11-13-evening/SEGTIME2-SESSION.md`; the
session-3 logs on the LOQ (`~/stackcycle/logs/h3onb.log`,
`h3on2.log`, `h3on3.log`, `h3offb.log`); the combine tree
`~/jsrf-nx-combine` @ e6c5cab (read-only).

## 0. Verdict first

**Step 0 as written is NOT completable desk-side. The gate is
UNDECIDED - not passed, not failed.**

- The desk work measured the exact exec_method ("rest")
  population on the quotable boots: **38,634-38,981
  words/f, mean 38,864**. That is the hard upper bound on
  W (pure-set words/f): W ≤ 38,864. The bound clears the
  gate 3.1x - but the bound is not the count.
- The gate needs **W ≥ 12,500 words/f** (0.5 ms/f at the
  pessimistic 40 ns/word), i.e. an admitted share of
  **≥ 32.2% of the rest words**. Whether the admitted
  classes (§2.1: render-state, surface stores, surface
  clip trio, texture fields stage 0) reach 32% of the
  rest words is **unmeasured**: no per-method count
  exists in any log, and the counting mechanism was off
  in every run (§4).
- **No P1/P2 build decision follows from this document.**
  The design's own rule decides only on the counted W.
  What step 0 needs is one console patrol run with
  counting enabled (§5). That run is for the queue, not
  for this job - no console contact was made here, and
  no boot was fired.

## 1. What the desk work measured

Segment: Stg30 (99th Street) `[AREA]` marker → EOF, the
same segment the session-3 segtime2 grading used.
Extractor: `~/workspace/prepared-plans-count/count-pushbuffer.py`
(LOQ copy deleted after the run; the VM copy is the
record). It parses the `[perf] pushbuffer:` lines, which
carry exact per-block word-class shares from `s_ws`
(exec:2100-2106, printed at dk:5772ff).

| boot | blocks | words/f | consts | prog | idx | inl | plain | rest | rest words/f | draws/f |
|---|---|---|---|---|---|---|---|---|---|---|
| h3onb | 79 | 239,811 | 6.87% | 11.06% | 50.41% | 0.00% | 15.77% | 16.25% | **38,977** | 786.4 |
| h3on2 | 77 | 239,930 | 6.86% | 11.10% | 50.31% | 0.00% | 15.78% | 16.25% | **38,981** | 790.6 |
| h3on3 | 81 | 238,517 | 6.86% | 11.07% | 50.59% | 0.00% | 15.67% | 16.20% | **38,634** | 782.7 |
| h3offb (x-check, off-boot, NOT pooled) | 83 | 238,385 | 7.28% | 11.28% | 48.82% | 0.02% | 16.01% | 16.86% | 40,181 | 789.7 |

- "rest" = total − consts − prog − idx − inl − plain,
  computed from the `s_ws` deltas. `rest_note` is called
  for every non-plain remainder-loop word (exec:2850),
  i.e. exactly every word that reaches `exec_method` -
  so rest words/f IS the exec_method words/f, not an
  approximation. (The word-by-word path at exec:2860
  notes the same way.)
- Cross-boot agreement on the quotable boots is tight:
  rest words/f spans 38,634-38,981 (0.9%); words/f spans
  238,517-239,930 (0.6%). The off-boot reads 3% higher
  (40,181) - record-only cross-check, never graded or
  pooled; the patrol stream varies boot to boot.
- "the rest by method" lines in the segment: **0 of 320
  blocks** across all four logs. No per-method data
  exists anywhere in the session-3 record.

Derived (arithmetic on graded figures, not new
measurements):

- Dispatch (graded): 6,807.7 / 6,915.5 / 6,891.0 µs/f,
  mean 6,871.4 µs/f. Gate ≥ 0.5 ms/f met 13.6-13.8x.
- Dispatch per rest word: 6,871.4 µs/f ÷ 38,864
  words/f ≈ **177 ns per exec_method word** (total cost
  - shadow_write + field store + probe chain + call).
  The design's 40-90 ns/word is the machinery-only
  saving, a subset of that 177 ns: plausible, unproven.
- Rest words per draw: ≈ 49.5.
- If every rest word were pure-set, the saving at
  40 ns/word would be 1.55 ms/f; at 90 ns, 3.50 ms/f.
  The gate sits at 32.2% of that ceiling.

## 2. The gate arithmetic

Design §7 step 0: projected P1 saving = W × 40 ns must
reach ≥ 0.5 ms/f of walk, else the lever closes on
paper.

- W needed: 0.5 ms ÷ 40 ns = **12,500 words/f**.
- Measured rest population: 38,864 words/f (mean).
- Admitted share needed: 12,500 ÷ 38,864 = **32.2%**
  (per boot: 32.1% / 32.1% / 32.4%).
- Upper bound: W ≤ 38,864 → projected saving ≤ 1.55
  ms/f at 40 ns. The bound passes; the count is what
  decides.

## 3. Correction to the design's §1.1 word mix

The design's mix does NOT match the 99th patrol segment
on the current tree. Design §1.1 (from AB-99TH/LEG4)
claimed: AE16 46-58%, INLINE_ARRAY ≈ 19%, transform
program+constant 16-24%, remainder (plain + exec_method)
≈ 9-11% ≈ 21,000-26,000 words/f. Measured on the
quotable boots: idx 50.4% (inside the AE range),
consts+prog 18.0% (inside range), **inline 0.00%**
(not ≈19%), **plain+rest 32.0% ≈ 76,800 words/f**
(not 9-11% / 21-26k).

Consequences:

- The exec_method population alone (38.9k/f) is ~1.5x
  the design's figure for plain+exec_method combined.
  The dispatch bucket reading 2.3x the design's
  parametric assumption (6.87 vs 3.0 ms/f) is
  consistent with the same underestimate, not a
  separate surprise.
- The design's §5 expected-value arithmetic rested on
  the old mix (W = 12,000 mid-range). Its mid-range
  example gives 0.48 ms/f at 40 ns - just UNDER the
  gate - while the measured population is larger. The
  count, not the old arithmetic, decides.
- The inline-array 19% figure is not reproduced on
  this segment at all (0.00% across 237 blocks). It
  may belong to another scene or an older accounting;
  it is not the patrol's mix. Nothing in this
  document depends on it.

## 4. Why no desk source for the per-method split exists

Source-verified on combine @ e6c5cab:

- The counting infrastructure **already exists**:
  `s_rest[]` per-method table + `rest_note` (exec:2112-
  2122), `nv2a_pb_exec_rest_top` (exec:2125-2156),
  printed on the `[perf]` line as "; the rest by
  method: %04X %.0f%%" × up to 6 (dk:5834-5842).
  It is gated by `RECOMP_PB_REST=1`.
- It was **off in every run**: no log contains a
  "rest by method" line (0/320 blocks, §1).
- It would have been off anyway: `rest_note` is
  skipped whenever NOTE_TRIM is on (exec:2849,
  2859), and NOTE_TRIM is default-on since v0.5.3
  (walk gains, commit 3b7aa9d). `nv2a_perf_switch`
  (nv2a_perf_defaults.h:38-43) reads the env var when
  present, so `RECOMP_DK_NOTE_TRIM=0` does turn it
  off - but no run set it.
- The source comment at exec:2112-2115 claims "in
  JSRF's streets no method leads (none over 1% of the
  words)". That claim is from the walk-attribution
  dwell (2026-11-05) and is **untested for this
  segment** - the same era's mix figures (§3) do not
  reproduce here, so the claim is not relied on. If
  it were true, the top-6 rest methods would sum to
  at most ~6% of total words ≈ 14,300 words/f, barely
  above the gate - which is exactly why the count
  matters and why a coarse top-6 read may not decide
  it (§5, route A).
- No other desk source carries per-method words: the
  PGO `.gcda` harvests count function executions, not
  pushbuffer methods; the `[GPU]` unhandled report is
  a folded total under NOTE_TRIM; the segtime2 lines
  carry buckets only.

## 5. What step 0 needs: one console patrol run, counting on

Two routes, in order of precision. Both need console
time; neither was attempted here.

**Route A - no new build (env only, coarse).**
Options: `RECOMP_DK_NOTE_TRIM=0` +
`RECOMP_PB_REST=1` in options.txt, on the segtime2
build (7247c59, which carries this code) or the
shipped tree. The `[perf]` line then prints the top
6 rest methods per block as whole percents of total
words. Cost: the counting was 7% of the walk's own
time (source comment), plus the un-trimmed noting
path - a counting boot's steps/s is depressed and
must NEVER be pooled as a measurement boot.
Limits: top 6 only (admitted methods outside the
top 6 are invisible); whole-percent rounding
(±0.5% of ~239k words ≈ ±1,200 words/f per method
per block; means over ~80 blocks shrink this but
do not remove the systematic rounding). If the
admitted methods among the top 6 already sum past
12,500 words/f with margin, the gate passes; if
the top-6 total sits near the gate, route A cannot
decide it and route B is required.

**Route B - additive counter patch (the design's
step 0 as written, exact).** A segtime2-style
additive-counters patch on the priced base, twin
build, chain gates exact: per admitted class,
words/f summed over ALL its methods (not top 6);
exec_method calls/f; for admitted methods, the
fraction of calls whose param equals the current
shadow value; P2 epoch-bust rate per draw. One
99th patrol run, counting-only boot, same
never-pooled rule as route A. This is the
definitive count. The patch changes no behaviour
(counters only); the build is a lab build until
its counts are graded.

Recommendation (not a decision - the build call is
The project owner's): do NOT build P1/P2 on the current
evidence; commission route B (falling back to
route A only if a build slot is unavailable) and
fly its counting boot on the next console slot -
as an extra counting-only boot, never pooled with
measurement boots. If the counted W × 40 ns
reaches ≥ 0.5 ms/f, the design's step 1 proceeds;
if not, the lever closes on paper and nothing is
built. Queue placement is the parent chat's call.

## 6. Caveats (all travel with the verdict)

- **Unproven split.** Residual is 33.1-33.3% of walk
  on all three quotable boots, far above the 15% bar:
  the session-3 split is UNPROVEN. The residual rule
  counsels scan-bracketing before levers are drawn
  from the smaller buckets. Dispatch is the largest
  bucket, not a smaller one, so the rule does not
  name it - but the split's unproven status travels
  with every number here, including the 177 ns/word
  derivation (dispatch itself is bracketed and
  reconciles exactly; the residual is additional
  unmeasured cost elsewhere).
- **Whole-percent rounding.** The `[perf]` class
  shares print as whole percents per block. Means
  over 77-83 blocks per boot: the three boots agree
  on the rest share to 0.05 pp, so the rounding error
  on the mean rest words/f is ≲ ±240 words/f - small
  against the 12,500-word gate, and it does not
  change the verdict (the verdict is "undecided",
  not a near-miss).
- **Off-boot cross-check.** h3offb (instrument off)
  reads 40,181 rest words/f, 3% above the on-boots.
  Record-only; the patrol stream varies boot to
  boot, and off-boot figures are never graded or
  pooled.
- **Same-value fraction / P2 epoch-bust rate:**
  unmeasured; no counters exist in any log. They
  ride route B's patch (§5), as the design wrote
  them. The same-value fraction is context for how
  much of the chain is pure repetition, not part of
  the gate.
- **The 177 ns/word figure** is derived arithmetic
  (graded dispatch ÷ counted rest words), not a
  measurement of per-word cost. It bounds the
  machinery-only saving from above; it does not
  prove the 40-90 ns saving range.

- Desk worker, 2026-11-20. Desk only: no console
contact, no builds, no GitHub writes.

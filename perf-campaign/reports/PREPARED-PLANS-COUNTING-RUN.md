# Prepared draw plans - step-0 counting run (CONSOLE RECORD)

Flight coordinator: the flight coordinator. One counting-only 99th Street
patrol boot, Route B build, per PREPARED-PLANS-COUNTING.md §5 and the
SEGTIME2-RUNBOOK (phases 0-3, boot block, grading, closeout), adapted
to ONE boot. No P1/P2 build follows from this run.

## 0. Verdict

**GATE FAILED - the lever closes on paper (DESIGN §7 step 0).**

- Counted **W = 2,418.5 admitted words/f** (mean over 83 [plan-count]
  blocks in the Stg30 segment).
- Projected P1 saving: **W × 40 ns = 96.7 µs/f = 0.0967 ms/f**,
  against the **≥ 0.5 ms/f** gate (W ≥ 12,500 words/f).
- That is **19.3% of the gate**. Even the best single block
  (W = 2,990) sits 4.2× below the gate, so no aggregation choice
  changes the verdict; it is not a near-miss.
- **No step-1 build.** Nothing is built on this evidence.

## 1. Ordering and queue

- **Ordering applied: MUSIC FIRST, counting after.** The music
  session closed out just before this slot (~05:06 NST / 08:36Z):
  all three phases flown, ship gate FAILED (fix does not ship),
  card restored byte-exact, session closed, console free.
- Queue wait: CTTR vuprof held the console when this flight was
  dispatched (session since 2026-11-21T08:42:25Z, "vuprof per-program
  VU1 table flight", NRO 7432fd43). Five fresh read-only probes
  (~08:47Z, ~08:57Z, ~09:07Z, ~09:17Z, ~09:27Z); the session was
  still held on probes 1-4 and gone on probe 5. No contact
  beyond the reads while CTTR held it. N7 re-fly2 (6f55ddcf) was
  still queue-watching; SPM dlsplit quiet ~171 min at dispatch.
- Session started 2026-11-21T09:32:07Z,
  note "JSRF plancount counting run, one 99th Street patrol boot".
  Read back byte-identical before any input.

## 2. Build under test

- NRO: `jsrf-unleashed-plancount-a988d10.nro`, 47,044,805 B,
  sha256 `33017a0f50aea2f660bffa855ae418459e7c2d25b0001a48f4300ba57880bbd7`,
  stamp `0.5.5-switch-3-ga988d10` (verified on the LOQ before
  deploying; read-back verified on the card after the swap).
- Options: `options-plancount.txt`, 4,636 B, sha256
  `26e691069a3e415795805ad151bfde07c336881acdc5370741b80627065b733e`
  (base opts-price + RECOMP_SEGTIME2=1, RECOMP_DK_NOTE_TRIM=0,
  RECOMP_PB_REST=1, RECOMP_PB_PLANCOUNT=1). Installed explicitly,
  read-back OK.
- Resident files untouched by the flight except through the
  session-start snapshot + byte-exact restore (see §6).

## 3. Boot validity - VALID (no voids, no recycles)

- Boot tag pc1, launch pid 0x1C6. PRESS START card confirmed
  (fps 59). Front-end human-judged, pulse gate log-only:
  prompt 1 judged NO selected (both frames; pulse data
  yes=0.00 no=6.23), DRIGHT, prompt 2 judged YES selected
  (both frames; pulse data yes=20.82 no=1.28), seq B confirmed.
  Character select: Yoyo centred. Spawn, locked cadence,
  close - one queued batch, all 26 replies confirmed in the
  driver log, running=0 after.
- Boot stamp in log: `0.5.5-switch-3-ga988d10` ✓.
- **Clocks: PASS.** All 18 [SWPERF] samples in the boot's own
  log read 1020/384/1331. Zero 307 (or other non-stock) samples.
- **Purity: PASS.** 0 [MAP] / [TRACK] / [CUSTOM] lines.
- **Arrival: canonical.** arrival + arrival2 captures viewed:
  START pad + START marker + spiral tower ahead. Cycle
  captures c1start / c2start / c2end viewed: facings sane,
  Yoyo on the pad facing the tower at each cycle boundary.
- Segment: [AREA] Stg30 (99th Street) marker at log line 12248
  (t=353.4, game frame 21843) → EOF; 4,758 segment lines,
  83 [plan-count] blocks, 83 [perf] pushbuffer blocks,
  163 [SPEED] lines.

## 4. Counted numbers (Stg30 segment means, 83 blocks)

| Quantity | Mean / frame |
|---|---|
| exec_method calls/f | 41,340.6 |
| rs (render-state) words/f | 1,208.9 (same-value 80.3% word-weighted) |
| surf_store words/f | 88.6 (same-value 95.5%) |
| surf_clip words/f | 9.0 (same-value 77.8%) |
| tex0 (texture fields, stage 0) words/f | 1,112.0 (same-value 57.6%) |
| tex13 words/f (informational, never admitted) | 2,239.8 |
| **W (admitted: rs + surf_store + surf_clip + tex0)** | **2,418.5** |
| Projected P1 saving (W × 40 ns) | 96.7 µs/f = 0.0967 ms/f |
| key writes/f | 769.0 |
| draws/f | 802.2 |
| P2 busts/draw | 1.00 |
| P2 bust_draws | 71.2% |

W distribution over the 83 blocks: min 314, p25 1,551, median 2,884,
p75 2,927, max 2,990. Mean excluding the first+last (transition)
blocks: 2,437.4 - transition blocks do not move the verdict.

Cross-checks (segment means, same 83 blocks):

- Pushbuffer word mix: 241,928 words/f; consts 6.86%, prog 11.10%,
  idx 50.06%, inline 0.00%, plain 15.93%, rest 16.39% →
  rest words/f 39,641, vs the desk session-3 mean 38,864 (+2.0%).
  The exec_method population is real (41,341 calls/f vs 39,641
  rest words/f - the 4% gap is the word-by-word path plus
  boot-to-boot variation); the admitted share is just small:
  W is 6.1% of rest words and 5.8% of exec_method calls.
- The "rest by method" top-6 lines agree with the source comment
  that no single method leads (top methods ~1-3% of total words
  each); the admitted classes are thin because the stream's
  state traffic is spread across many small methods, not
  concentrated in the §2.1 whitelist.
- Same-value fractions are high (rs 80%, surf_store 96%) - most
  admitted words repeat the current shadow value - but the
  population is too small for that to matter: even at the
  optimistic 90 ns/word, W × 90 ns = 0.218 ms/f, still under
  the 0.5 ms/f gate.
- P2 context: epoch busts on 71.2% of draws (1.00 busts/draw),
  so a P2 epoch cache would hit only ~29% of draws - P2's
  rider value is also poor, though P2 was never gated on this
  run (its justification would have ridden P1's).

## 5. Record-only numbers (never pooled, never graded as measurement)

- steps/s (segment mean): 32.93 (min 15, max 52) - depressed by
  the counting itself (NOTE_TRIM=0 + PB_REST=1 + PLANCOUNT=1),
  exactly as the design warned. Never pooled with measurement
  boots.
- Segtime2 buckets (segment means, this counting boot only):
  ingest16 504.1, vpup 560.4, restloop 11,324.0, slowloop 0.0,
  sum 12,388.6, busy 17,619.4, residual 5,230.8 µs/f (29.5% of
  walk). These are inflated by the counting path and the residual
  is far above the 15% bar - record-only context, not a
  measurement of dispatch. No bucket verdict is drawn from them.

## 6. Closeout - verified

- Card restored byte-exact from the session-start snapshot
  (`~/patrol-backup-2026-11-21-plancount`, 1,300 save files
  hashed): resident NRO 40,265,925 B sha256
  `8fc1fd0c07d7b00ca4134a4376508f5908d6e98eb3db2dfb336de9d6b369e11e`,
  options.txt 4,576 B sha256
  `db433ef784782618ab733849805afb23f62ed699c9d19e727d8788fcb2703cc1`
  - both read-back verified after restore, and re-verified by
  an independent post-release probe (settings cc003010...,
  pak 073b367a..., keys e6666242... all as found).
- Save diff: changed = Partition0.img + Partition5.img only
  (normal play rewrites); new = 0; missing = 0.
- Session closed (this session, since
  09:32:07Z); verified three ways (RETR 550, SIZE 550,
  independent re-probe 550).
- Exit standard: three consecutive running=0 polls after close
  + clean HOME captures (probe0, home0, final - no Playing
  badge). Console at HOME, battery 100%, driver shut down
  (0 sc_ctl processes).
-

## 7. Artifacts

- This record: `~/workspace/jsrf-next-hunts/PREPARED-PLANS-COUNTING-RUN.md`
- Log: `~/workspace/jsrf-next-hunts/pc1.log` (2,374,367 B,
  sha256 `c3901bb188aa0deb58a318f51c9515eaefb04e216cdc08c5017fe56bd7a36e77`),
  17,005 lines; LOQ copy `~/stackcycle/logs/pc1.log`
- Grader: `~/workspace/jsrf-next-hunts/pc_grade.py`
- Captures: `~/workspace/jsrf-next-hunts/pc-*.jpg`
  (probe0, home0, nav1, start, prompt-f1/f2, prompt2-f1/f2,
  charsel, arrival, arrival2, c1start, c2start, c2end, close1,
  close2, final); LOQ originals in `~/stackcycle/shots/`
- Flight scripts (LOQ `the staging folder` + VM copies in
  `~/workspace/jsrf-next-hunts/`): pc_probe.py,
  pc_claim_snapshot.py, pc_swap_nro.py, pc_restore.py,
  pc_savediff.py, pc_release.py, pc_drv.py, pc_batch.py,
  pc_dumplog.py, pc_grade.py
- Note: pc_batch.py / pc_drv.py have a reader bug (re-reads
  ctl.out from a fixed offset each poll, duplicating reply
  lines in their own stdout). The driver and the console were
  unaffected - every batch was verified against ctl.out itself
  (pc_dumplog.py), which showed each batch executed exactly
  once, in order. The reader bug is a tooling wart to fix
  before the next flight, not a flight defect.

- The flight coordinator, flight coordinator, 2026-11-21.

# Segtime2 session - RECOMP_SEGTIME2 patrol measurement (2026-11-16)

Coordinator: the flight coordinator, this chat owns the session alone.
Governing spec: ~/workspace/jsrf-next-hunts/L2L3-DESIGN.md §1 +
implementation console checklist (§1.6 of the implementation
record). The project owner's all-clear 2026-11-16 19:39 NST lifted the
build pause and the session delay. The music session is NOT
part of this go.

## Build under test

- jsrf-unleashed-segtime2-7247c59.nro, 47,044,805 B, sha256
  bc2cd91fb528a211d0d75a833010e5f3e723e159e0baf99f3a9001f77f9087ed,
  stamp 0.5.5-switch-1-g7247c59. Verified on the LOQ (Downloads)
  2026-11-16 ~19:5x NST: size + sha256 match the brief exactly.
- Base options: ~/pgo2price3/opts-price.txt, 4,557 B, sha256
  b91f6977ecd06a0344a03e811ec8c2fb94b28324dd0e72f7d9243e1f51040f04
  (verified on the LOQ this session).

## Pre-registered rules (binding, from the design)

- Tax pair first: instrument OFF vs ON, same NRO, only the
  enable differs; steps/s only. Drag >0.5% -> the tax-on boot
  is discarded as instrument data and the measurement boots
  run at RECOMP_SEGTIME2_DIV=4. If the DIV=4 boots still drag
  (>0.5% vs tax-off), STOP cleanly (early exit): the
  instrument is too expensive as built.
- Then two instrumented patrol boots at the selected DIV.
- Canonical patrol: 99th Street, LEG2 locked cadence
  (charsel seq B -> sleep 10 -> cap arrival -> sleep 18 ->
  cap arrival2 -> sleep 15 -> trigger batch -> 2 cycles
  FWD14/BACK28/FWD14 -> close immediately; no coordinator
  reads between spawn and close). Segment = [AREA] Stg30
  marker -> EOF; metric = mean of per-second [SPEED] values.
- Clock gate: every graded boot's own [SWPERF] samples
  uniformly 1020/384/1331; GPU-307 boots void, recycled
  unmeasured. Purity: [MAP]/[TRACK]/[CUSTOM] lines void.
- Decision rules: bucket <0.5 ms/f closed on sight; largest
  bucket >=0.5 ms/f becomes the next lever design; residual
  (busy - top-level sum) <=15% of walk = trustworthy split,
  >15% = split unproven, next iteration brackets scan;
  slowloop materially nonzero = every bucket suspect; L2
  reopens only if ingest16+widen+rangescan+qidx >= 0.5 ms/f
  combined.
- Front-end: navigate via sc_ctl.py with capture-verified
  steps; pulse readings judged against MAIN-CYCLE.md's
  recorded clean family (selected box ~43-66, other ~0-3);
  anything outside that family = ambiguous = hard stop
  (abort boot, HOME-close, report). The rebuilt chain.sh
  pulse thresholds (6.0 / 4x) are NOT used as the judge.

## Session log

### Prep (2026-11-16 ~19:47-19:52 NST) - launch-ready, console sessioned by SPM

- LOQ session dir ~/segtime2-session built: NRO copy verified
  (47,044,805 B, bc2cd91f...); options variants built from
  opts-price.txt and hashed:
  - opts-off.txt 4,557 B sha256 b91f6977... (byte-exact base)
  - opts-on.txt 4,575 B sha256 a691f0c0... (base +
    RECOMP_SEGTIME2=1)
  - opts-ondiv4.txt 4,597 B sha256 bb71c591... (base +
    RECOMP_SEGTIME2=1 + RECOMP_SEGTIME2_DIV=4)
- Read-only probe (~19:48 NST): held by the SPM session -
  since=2026-11-16T23:17:48Z,
  note "replacing the SPM build with the lab build, no inputs". Standing
  down to wait-and-reprobe per the queue rule; no resources
  held.
- Card as found (probe hashes): resident NRO 40,265,925 B
  sha256 8fc1fd0c... (v0.5.5, as expected); options.txt
  4,576 B sha256 db433ef7... (NOT the main-cycle closeout's
  1f3df3f8/4,390 B - rewritten since, presumably by the project owner's
  hands-on v0.5.5 menu use; the session-start snapshot takes
  the card exactly as found); settings 156 B cc003010...;
  dk_shaders.pak 073b367a...; dk_keys.bin e6666242....
- Foreground (probe0 capture): launcher/HOME grid, running=0,
  battery 59%, console clock 7:48 PM. Visible tiles: Crash
  TTR, Minecraft, Scooby-Doo, Super Paper Mario; JSRF tile
  not in this viewport - launch nav will step right with
  capture verification until JSRF is focused.

### STAND-DOWN (2026-11-16 19:56 NST) - session stopped before starting

- The project owner's direct order (main chat): "Killed current. No
  boots for a bit again." relayed by the parent agent. NO
  console boots from any port until he lifts it.
- Where this session stopped: STAGING ONLY. This session
  never started a console session, never wrote anything to the
  card, never started the sc_ctl driver, and launched
  nothing. All contact was read-only (marker reads, status,
  one screenshot, read-only card file hashes) while waiting
  for SPM's S1 window to close the session.
- Boots run by this session: NONE. No partial logs exist;
  nothing to grade, nothing discarded.
- Card state as left: exactly as probed at prep - resident
  v0.5.5 NRO 40,265,925 B sha256 8fc1fd0c..., options.txt
  4,576 B sha256 db433ef7..., settings cc003010...,
  dk_shaders.pak 073b367a..., dk_keys.bin e6666242....
  Untouched by this session.
- Session state as left (final read-only check, ~19:57 NST):
  PRESENT, held by SPM -,
  since=2026-11-16T23:26:14Z, note "replacing the SPM build with the backup build, no inputs" (the SPM session's own post-kill restore swap; not this session's hold, left exactly as found).
- Readiness for resumption: everything staged and verified
  in ~/segtime2-session on the LOQ (NRO copy bc2cd91f...,
  opts-off b91f6977... / opts-on a691f0c0... / opts-ondiv4
  bb71c591..., claim_snapshot.py / swap_options.py /
  pulse.py / grade.py / start_driver.sh). The session plan
  is unchanged: start a session when the marker is absent and
  launch-ready, then tax pair (sg2off, sg2on) and two
  instrumented patrol boots per the pre-registered rules
  above. Nothing about the session is cancelled; it is
  stopped until the project owner lifts the stand-down.

### RESUMPTION (2026-11-16 ~20:59 NST) - stand-down lifted, CTTR priority in force

- The project owner lifted the stand-down 20:58 NST: "All boots clear
  to continue. CTTR priority, but don't hold anything when
  not actively playing or ready to play." New binding rule
  for this session: CTTR has console priority when actively
  playing or ready to play; yield and wait while it holds
  the session or is launch-ready ahead; when the console is
  genuinely free and CTTR is not ready, start a session and run.
- Staged prep re-verified on the LOQ (~21:00 NST), zero
  re-prep needed: NRO copy 47,044,805 B sha256 bc2cd91f...
  (match); opts-off b91f6977... / opts-on a691f0c0... /
  opts-ondiv4 bb71c591... (all match); tools present
  (claim_snapshot.py, swap_options.py, pulse.py, grade.py,
  probe_state.py, start_driver.sh, send.sh); sc_ctl.py
  present in ~/stackcycle; source clone ~/jsrf-nx-segtime2
  @ 7247c59 intact.
- Read-only session probe (~21:00 NST): held by the CTTR session -
  since=2026-11-17T00:29:00Z,
  project=cttr-ps2-switch, note "D2 round-12 boots 1+2
  (V-ADDR, V-SPLIT swaps on NRO 246611b2)". YIELDING per
  the priority rule: no session, no writes, nothing held.
  Waiting and re-probing until CTTR releases.

### SESSION START + STAGING (2026-11-16 ~21:05-21:08 NST)

- CTTR released; waiter saw console free at 21:05 NST.
- claim_snapshot.py ran clean: session started as the flight coordinator (JSRF
  chat), since=2026-11-17T00:35:12Z, read back
  byte-identical. Snapshot to
  ~/patrol-backup-2026-11-16-segtime2: resident NRO
  40,265,925 B sha256 8fc1fd0c... (v0.5.5), options.txt
  4,576 B sha256 db433ef7..., settings, pak, keys, and
  1,300 save files hashed.
- Card NRO swapped to the segtime2 build and read-back
  verified (bc2cd91f...). opts-off installed via
  swap_options.py (4,557 B, b91f6977..., readback OK).
- Driver started (start_driver.sh): READY; status
  running=0. Capture sg2-home0 viewed: HOME grid,
  Crash Tag Team Racing tile focused, JSRF tile not in
  the viewport; console clock 9:08 PM, battery 35%.

### WINDOW LOST (2026-11-16 ~21:09-22:11 NST) - no boots, no inputs

- The tile-navigation step (pair DRIGHT + cap sg2-nav1)
  was issued as a chained LOCAL command (loqrun + scp
  fetch). The chain hung in the local SSH/scp pipeline,
  backgrounded, and produced zero output for ~1 h; it
  was killed at 22:11 NST. The WSL-side script NEVER
  executed - proven by the 22:11 re-probe: no
  sg2-nav1.jpg in ~/stackcycle/shots, no PAIR/cap lines
  in ctl.out (only READY + the one STATUS).
- The coordinator then ended its turn instead of
  verifying the step had landed. The session sat idle
  under the session for the whole window. That is the
  failure; no console-side cause contributed.
- Compounding: at the 22:11 re-probe the sc_ctl driver
  process was also gone from WSL (verified alive
  21:07; absent 22:11 - consistent with a WSL instance
  recycle during the idle hour), so no live control
  path existed either.
- The project owner's firsthand report (22:12 NST) - console on
  the HOME screen the whole window, nothing launched -
  is accurate: ZERO inputs were ever sent and ZERO
  boots were launched under this session.

### RELEASE (2026-11-16 ~22:14 NST) - per the urgent order, option 2

- Not launch-ready at the order's arrival (no live
  driver), so the session was closed rather than held
  for a restart.
- Card restored byte-exact from the session-start
  snapshot BEFORE deletion, read-back verified:
  jsrf-unleashed.nro 40,265,925 B sha256 8fc1fd0c...
  (v0.5.5), options.txt 4,576 B sha256 db433ef7....
  Settings, dk_shaders.pak, dk_keys.bin and all saves
  were never modified (no boot ever ran).
- Session closed; console returned free. Console left at HOME, running=0.
- Disposition: NO boots run - tax pair (sg2off/sg2on)
  and both instrumented boots are all still owed. All
  prep remains staged and verified in
  ~/segtime2-session; the snapshot backup remains at
  ~/patrol-backup-2026-11-16-segtime2.
- Lessons for the next attempt (binding): run every
  console step as a single server-side loqrun call and
  confirm its output before issuing the next; never
  chain a local scp fetch onto a console step; never
  end a turn with an unverified input outstanding;
  re-verify the driver is alive immediately before
  first input.

---

## RE-RUN (2026-11-19) - called by the project owner

- The project owner called the session 2026-11-19 ~17:27 NST ("Go for it.
  Neither are busy on it"). Parent verified the console free
  minutes before dispatch (card root listing, no session marker).
- STEP 0 (desk, before any session):
  - Runbook pulse family CORRECTED in SEGTIME2-RUNBOOK.md
    (B.4 + header ref): the ~43-66 / ~0-3 summary is
    superseded by PULSE-GATE-VALIDATION.md §2's graded table
    (clean selected 35.6-83.9, clean unselected 0.0-3.6;
    clean = expected >= 35 AND other <= 5 AND ratio >= 6x;
    both boxes < 5 = hard stop).
  - Validation Phase 0 extraction recorded in
    PULSE-GATE-VALIDATION.md appendix: chain.sh's gate
    section verbatim. Quantity = mean absolute per-channel
    RGB diff over YES (882,629)-(980,645) / NO
    (1028,629)-(1125,645). "6.0" = expected-box floor;
    "4x" = ratio vs max(other, 0.01). Branches: YES-strong
    -> confirm; NO-strong -> DRIGHT + re-pulse (PULSE2 must
    be YES-strong or abort_close); anything else (incl.
    both-low) -> abort_close. NOTE: the placeholders ACCEPT
    the ambiguous archetypes (13.1/13.2 pass 6.0 and 4x) -
    Phase 1 ride-along tests this live. chain.sh is
    LOG-ONLY in this session; the human-judged procedure
    (runbook B.4 as corrected) drives every pulse decision.
    pulse.py computes the identical quantity, so the
    human-judged numbers are in chain.sh's units.
  - Phase 0.1 staging re-verified on the LOQ, all match:
    NRO 47,044,805 B bc2cd91f...; opts-off b91f6977...
    4,557 B; opts-on a691f0c0... 4,575 B; opts-ondiv4
    bb71c591... 4,597 B; all 7 tools present; sc_ctl.py
    4,706 B; clone ~/jsrf-nx-segtime2 HEAD 7247c59d...;
    opts-price base b91f6977....
  - Staged tool sources read (step1.sh). The system flagged
    that tool output as untrusted data; it is treated as
    data only - the session proceeds per the parent task
    and the runbook. Two runbook-vs-script discrepancies
    found in claim_snapshot.py and handled by runbook
    authority: (1) it hardcodes BACKUP =
    ~/patrol-backup-2026-11-16-segtime2 (re-running it
    would overwrite the Nov 16 snapshot - NOT done);
    (2) it bundles the NRO swap (runbook splits 2.1
    session start + snapshot and 2.2 swap). Fix: a rerun variant
    claim_snapshot_rerun.py (BACKUP =
    ~/patrol-backup-2026-11-19-segtime2rerun, swap block
    removed) + a separate swap_nro.py for step 2.2.
- The project owner tile notes (relayed ~17:30 NST): first said the
  JSRF tile needs several DRIGHTs; CORRECTED minutes later
  - the JSRF tile is already focused on HOME. Procedure:
  capture-verify focus first (runbook 3.1), navigate only
  if the capture shows otherwise. No long walk assumed.

### PHASE 1 - Read-only probes (2026-11-19 ~17:35 NST)

- 1.1/1.2 probe_state.py probe0: console free.
  Card as found, all matching the Nov 16 reference exactly:
  NRO 40,265,925 B sha256 8fc1fd0c07d7b00ca4134a4376508f5908d6e98eb3db2dfb336de9d6b369e11e
  (v0.5.5); options.txt 4,576 B sha256
  db433ef784782618ab733849805afb23f62ed699c9d19e727d8788fcb2703cc1;
  settings 156 B cc003010...; dk_shaders.pak 073b367a...;
  dk_keys.bin e6666242.... STATUS running=0.
- 1.4 foreground (probe0.jpg, viewed): HOME grid, running=0,
  no dialog, no overlay. JSRF tile FOCUSED (blue border,
  right of centre) - the project owner's correction confirmed, no
  tile walk needed. Console clock 5:35 PM, battery 100%,
  Wi-Fi on. Tiles: Minecraft, Lumentale, Zelda OoT 3D,
  JSRF (focused).
- [TURN-SAFE] Phase 1 complete. Next: 1.3 driver start.

### PHASE 2 - Session start + snapshot + staging (2026-11-19 ~17:37-17:41 NST)

- 2.1 claim_snapshot_rerun.py: console free confirmed in
  this pass; session started and read back
  byte-identical; snapshot to
  ~/patrol-backup-2026-11-19-segtime2rerun: resident NRO
  40,265,925 B 8fc1fd0c..., options 4,576 B db433ef7...,
  1,300 save files hashed, manifest written. (Nov 16
  backup folder untouched.)
- 2.2 swap_nro.py: staged NRO verified on disk; card NRO
  swapped and read-back verified (bc2cd91f...).
- 2.3 swap_options.py opts-off: 4,557 B b91f6977...,
  readback OK.
- 2.4 RULE 3: exactly one sc_ctl; status round-trip
  running=0.
- [TURN-SAFE] Phase 2 complete. Next: Phase 3 foreground.

### PHASE 3 - Foreground (2026-11-19 ~17:40 NST)

- 3.1 cap sg2-home0 (driver) + viewed: HOME grid, JSRF
  tile FOCUSED (blue border), no overlay/dialog, battery
  100%, clock 5:40 PM. Foreground confirmed.
- 3.2 navigation: NOT NEEDED - JSRF already focused
  (the project owner's correction + probe0 + home0 all agree).
  Zero DRIGHTs sent.
- LESSON (this session): cap steps must wait on file
  MTIME FRESHNESS, not mere existence - stale Nov 16
  shots exist under the same names (sg2-home0.jpg first
  read Nov 16 21:07; the fresh capture landed ~25 s
  after the send). All later cap waits use freshness.

### BOOT sg2off - ABORTED at the pulse gate (2026-11-19 ~17:41-17:47 NST)

- B.1 launch: pair A, running=1 on first poll (titleId
  0579552CB0223000, "JSRF Unleashed NX").
- B.2 start card: settled PRESS START, viewed (99th
  attract, "PLEASE PRESS START TO BEGIN"). Note: small
  "47" readout top-left (FPS counter; not a menu, did
  not eat input).
- B.3 front-end batch: complete, all sub-steps
  acknowledged (PLUS/PLUS/DDOWN/B/B + sleeps).
- B.4 PULSE1: yes=0.00 no=21.59 (pulse.py, size
  1280x720). E0 retrospective (HOME pair, no prompt):
  yes=0.00 no=0.00.
  - chain.sh verdict (verbatim 6.0/4x rule): NO.
  - Human verdict (corrected clean family: expected
    >= 35 AND other <= 5 AND ratio >= 6x): NOT CLEAN -
    expected box 21.59 < 35 floor. DISAGREEMENT.
  - Ground truth (f1 viewed): the load prompt, Game
    Data 1 / Chapter: 3 / Play Time: 03:56, "You wanna
    load this one?", NO visibly selected. Screen correct,
    selection correct, direction correct - magnitude
    alone is below the floor. Phase-dependent partial
    swing is the leading hypothesis (1 s window catching
    the highlight mid-fade); systematic weakness on this
    build/timing is the alternative. NOT decided here.
  - RULE 4 HARD STOP executed: no confirm sent, Close
    block (HOME/X/A) complete, status running=0
    verified, driver alive (count=1).
- B.8 log (record-only): 1,109,129 B sha256
  f88eb2cdba21a0d873c5a15e8b860f14e6eb75cc50071120371f9b8318c606e5;
  steps/s 0.00 (marker MISSING, never loaded); purity
  0/0/0; [FREEZE-FIX] x0; stamp 0.5.5-switch-1-g7247c59;
  segtime2 lines 0 (prep proof: instrument OFF, absent
  as required).
  - CLOCKS: {(1020, 307, 1331): 10} - GPU 307.2 lottery.
    This boot would have been VOID on the clock gate
    anyway, independently of the pulse abort.
- PULSE-VALIDATION RIDE-ALONG (Phase 1):
  | event | chain.sh raw | chain.sh verdict | human verdict | ground truth |
  | E0 (HOME) | yes=0.00 no=0.00 | ABORT | ABORT (both-low, no prompt) | no prompt exists | AGREE |
  | sg2off PULSE1 | yes=0.00 no=21.59 | NO | AMBIGUOUS (21.59 < 35) | prompt, NO selected | DISAGREE |
  The disagreement is a Phase 1 finding: the 6.0/4x
  placeholders ACCEPT a state the human rule rejects.
  (One instance; the validation FAIL condition names
  exactly this shape.)
- Disposition: sg2off VOID (two independent causes:
  pulse hard stop + GPU 307). Recycle as sg2offb per
  the runbook (same tag + suffix, same opts-off
  installed). If sg2offb also reads weak, that is a
  systematic pattern (2/2) - stop and report rather
  than burn a third boot; a repeat capture pair may be
  taken as read-only diagnostics before the hard stop
  to test the phase hypothesis (no game input).

### BOOT sg2offb - ABORTED at the pulse gate, 2nd weak reading (2026-11-19 ~17:48-17:53 NST)

- Foreground re-check: cap sg2offb-home0 viewed - HOME,
  JSRF focused (row scrolled, JSRF leftmost), no
  overlay, battery 100%, 5:48 PM. Driver count=1,
  status running=0.
- B.1 launch: pair A, running=1 first poll (pid 0x17D).
- B.2 start card: settled PRESS START, viewed (FPS
  readout "55" top-left).
- B.3 front-end batch: complete, all sub-steps
  acknowledged (SLEPT-8 count 1->2).
- B.4 PULSE1: yes=0.36 no=15.61. chain.sh verdict NO.
  Human verdict: NOT CLEAN (15.61 < 35 floor).
  REPEAT pair (read-only diagnostics, same prompt,
  seconds later): yes=1.30 no=20.45. chain.sh verdict NO.
  Human verdict: NOT CLEAN (20.45 < 35).
  - Ground truth (f1 viewed): load prompt, Game Data 1 /
    Chapter: 3 / Play Time: 03:56, NO selected. Screen
    correct, selection correct, twice over.
  - RULE 4 HARD STOP executed: no confirm sent, Close
    block complete, status running=0 verified, driver
    alive (count=1).
- B.8 log (record-only): 923,206 B sha256
  a9b98ead1a9df76069369d5c8033119b636bb62940073b8889e357fdd57adf5d;
  steps/s 0.00 (marker MISSING); purity 0/0/0;
  [FREEZE-FIX] x0; stamp 0.5.5-switch-1-g7247c59;
  segtime2 lines 0 (instrument OFF, absent as required).
  - CLOCKS: {(1020, 384, 1331): 8} - uniform STOCK. The
    ONLY void cause on this boot was the pulse (sg2off
    had been doubly void: pulse + GPU 307).
- PULSE-VALIDATION RIDE-ALONG (Phase 1, cumulative):
  | event | chain.sh raw | chain.sh verdict | human verdict | ground truth |
  | E0 (HOME) | yes=0.00 no=0.00 | ABORT | ABORT | no prompt | AGREE |
  | sg2off PULSE1 | yes=0.00 no=21.59 | NO | AMBIGUOUS (21.59 < 35) | prompt, NO sel. | DISAGREE |
  | sg2offb PULSE1 | yes=0.36 no=15.61 | NO | AMBIGUOUS (15.61 < 35) | prompt, NO sel. | DISAGREE |
  | sg2offb REPEAT | yes=1.30 no=20.45 | NO | AMBIGUOUS (20.45 < 35) | prompt, NO sel. | DISAGREE |
  Three consecutive selected-box readings cluster at
  15.61 / 20.45 / 21.59 with the other box ~flat
  (0.00-1.30). This is NOT phase noise (a phase catch
  would scatter, including clean values) - it is a
  stable, systematic ~15-22 band in pulse.py/chain.sh
  units on this build/timing.

### THE x3 SCALE HYPOTHESIS (desk, post-abort, UNPROVEN)

- Observation: if gate.py's quantity divided by pixel
  count ONLY (sum(|dR|+|dG|+|dB|) / pixels) while
  chain.sh/pulse.py divides by (pixels x 3), then
  gate.py reads exactly 3x chain.sh on identical pixel
  data. The three readings x3: selected 64.77 / 46.83 /
  61.35 - ALL inside the graded clean range 35.6-83.9;
  unselected x3: 0.00 / 1.08 / 3.90 - inside/near the
  graded clean range 0.0-3.6 (3.90 marginally above).
- The fit is striking and the factor is mechanistically
  motivated (both are defensible readings of "mean RGB
  diff"), but it is NOT proven: gate.py's source is
  lost; no surviving record (HARNESS-RESTORE.md,
  DRIVING.md, MAIN-CYCLE.md pair log) states its
  division; no graded-era prompt capture survives to
  test directly (~/stackcycle/shots holds only Nov 16
  + today; graded-era patrol material was deleted in
  the Nov 16 cleanup).
- Alternative (physical pulse weaker on the segtime2
  build) is also unproven; nothing in the segtime2
  build should change the prompt animation, and the
  instrument was OFF for both aborted boots.
- CONSEQUENCE: the session HALTS at the tax pair. The
  pulse gate blocks every boot (sg2on would abort
  identically; without a valid sg2off there is no tax
  baseline). No third boot was burned. The decision
  owed: the project owner's call on the re-derived floor (Phase 2
  derivation from the corpus incl. these three events,
  with the x3 hypothesis as the leading candidate) or
  another route to the front-end confirm. The gate must
  NOT be moved mid-session on a desk inference - that
  is exactly what pre-registration forbids.

### CLOSEOUT (2026-11-19 ~17:57-18:02 NST)

- C.1 restore: card NRO back to v0.5.5 8fc1fd0c
  (40,265,925 B) + options back to db433ef7 (4,576 B),
  each verified on disk from the session snapshot and
  read-back verified from the card. RESTORE DONE.
- C.2 save-walk diff vs snapshot manifest: 1,300 =
  1,300 files, 0 added, 0 missing, 4 changed:
  Partition0.img, Partition5.img (expected), plus
  Cache/Media/Mark/DEFAULT/JSRF_TEXS0.JTX and
  JSRF_TEXS1.JTX (texture-cache churn from two title
  boots reaching the attract screen; no save data
  touched - neither boot ever loaded the save).
- C.3 Session closed; console returned free, verified two ways.
- C.4 HOME hardened standard: three consecutive
  running=0 polls + two clean HOME captures, both
  viewed (JSRF focused, no Playing badge, no overlay,
  6:01 PM, battery 100%).
- C.5 driver quit (BYE in ctl.out), ps sweep count=0.
- C.6 Session log noted (tail verified).
- Console state at closeout: FREE (no session), HOME,
  running=0, card byte-exact as found (v0.5.5 NRO +
  resident options). Session HALTED, not completed.

### SESSION VERDICT

- ZERO graded boots. Tax pair never formed (no valid
  sg2off); sg2on never launched; no segtime2 buckets
  measured; no drag calculation possible.
- The pulse gate, as pre-registered (expected >= 35),
  blocks every boot on this build/timing: three
  consecutive readings 15.61 / 20.45 / 21.59, all on
  the correct screen with the correct selection.
- Owed: the project owner's call on the re-derived floor (Phase
  2 derivation from the corpus incl. these three
  events, x3 hypothesis leading) or another route to
  the front-end confirm. The gate must NOT be moved
  on a desk inference alone.
- All session evidence is in this file + the graded
  logs (~/stackcycle/logs/sg2off.log f88eb2cd...,
  sg2offb.log a9b98ead...) + captures
  (~/stackcycle/shots/sg2off*-*.jpg,
  sg2offb-*-*.jpg, sg2-closeout-home*.jpg).

---

## RE-FLY (2026-11-19) - Phase 3 confirmation + full session

- Authorized by the project owner 2026-11-19 ("Go for it" on the
  session + "Whatever you recommend" on the pulse-gate
  fix). This is the Phase 3 confirmation run: the
  candidate gate (11.5 / 1.8 / 6x, chain.sh units)
  DRIVES the tax pair, human shadows every pulse
  event with the expected verdict stated from the
  capture BEFORE the gate's verdict is read. One
  disagreement = fall back to human driving, gate
  log-only for the remainder. Falsifiers F1-F4 watched
  per PULSE-GATE-VALIDATION.md Phase 2 Step 3.

### PHASE 0 - chain.sh patch + desk-check (2026-11-19, desk, before any session)

- chain.sh before: sha256
  59bb6bc6a1a48ea8c427765957587b0f12c3508f9209cc70c61e57a5ad0599ab,
  11,423 B (matches the restore record and the Phase 0
  extraction). Gate tests found at lines 198 / 201 /
  209 (the validation doc's 199/202/210 are off by one;
  patch targeted exact text, occurrence counts verified:
  YES-test x2, NO-test x1).
- Patch applied (python3 exact-string replace, counts
  asserted): floor 6.0 -> 11.5, ratio 4 -> 6, ceiling
  conjunct (other <= 1.8) added, all three gate tests.
- chain.sh after: sha256
  7d918835e2c7831bf93de47086c0354fd1e45d308f75d818f7f3b4e7cf44d967.
- Patched gate section verbatim (lines 195-212):
  ```
  wait_file "$SC/shots/$TAG-prompt-f2.jpg" 60 "$T0" || abort_close
  read -r YESD NOD <<< "$(pulse_py "$SC/shots/$TAG-prompt-f1.jpg" "$SC/shots/$TAG-prompt-f2.jpg")"
  say "pulse1: yes=$YESD no=$NOD"
  if python3 -c "exit(0 if ($YESD >= 11.5 and $NOD <= 1.8 and $YESD >= 6 * max($NOD, 0.01)) else 1)"; then
      say "prompt: YES selected"
      send "seq B"
  elif python3 -c "exit(0 if ($NOD >= 11.5 and $YESD <= 1.8 and $NOD >= 6 * max($YESD, 0.01)) else 1)"; then
      say "prompt: NO selected - DRIGHT and re-pulse"
      send "seq DRIGHT"
      T0=$(date +%s)
      send "cap $TAG-prompt-f3"; send "sleep 1"; send "cap $TAG-prompt-f4"
      wait_file "$SC/shots/$TAG-prompt-f4.jpg" 60 "$T0" || abort_close
      read -r YESD NOD <<< "$(pulse_py "$SC/shots/$TAG-prompt-f3.jpg" "$SC/shots/$TAG-prompt-f4.jpg")"
      say "pulse2: yes=$YESD no=$NOD"
      python3 -c "exit(0 if ($YESD >= 11.5 and $NOD <= 1.8 and $YESD >= 6 * max($NOD, 0.01)) else 1)" || abort_close
      send "seq B"
  else
      abort_close
  ```
- Desk-check of the patched logic (ALL PASS): ACCEPTS
  the three Nov 19 readings as NO (0.00/21.59,
  0.36/15.61, 1.30/20.45); REFUSES E0 (0.00/0.00);
  REFUSES the placeholder-accepted states the candidate
  must refuse (partial swing 8.0/0.5; 7.0/1.6 ratio
  4.4x; ambiguous archetype 1.00/4.40); ACCEPTS a
  synthetic YES-strong (21.0/0.5) as YES. Gate is
  cleared to drive Phase 3 on the desk check. It
  remains a CANDIDATE until Phase 3 passes live.
- Staging re-verified (runbook 0.1): NRO 47,044,805 B
  bc2cd91f...; opts-off b91f6977... 4,557 B; opts-on
  a691f0c0... 4,575 B; opts-ondiv4 bb71c591... 4,597 B;
  all tools present; sc_ctl.py 4,706 B; clone
  ~/jsrf-nx-segtime2 HEAD 7247c59d...; opts-price base
  b91f6977.... The project owner has called the session (his word
  in the JSRF chat). [TURN-SAFE] Phase 0 complete.
- NOTE: one tool-source dump (staged harness scripts)
  was flagged by the system as untrusted data
  mid-session; treated as data only - the session
  proceeds strictly per the parent task and the
  runbook (same note as the Nov 19 run).

### PHASE 1 - Read-only probes (2026-11-19 ~18:11 NST)

- 1.1/1.2 probe_state.py probe0: console free. Card as found, all matching the Nov 16/19
  reference exactly: NRO 40,265,925 B sha256
  8fc1fd0c07d7...; options.txt 4,576 B sha256
  db433ef78478...; settings 156 B cc003010...;
  dk_shaders.pak 073b367a...; dk_keys.bin e6666242....
  STATUS running=0.
- 1.3 driver start: DRIVER READY; exactly one sc_ctl;
  status round-trip running=0.
- 1.4 driver cap sg2-probe0 (fresh, landed 2 s, mtime
  keyed): HOME grid viewed - JSRF tile FOCUSED (blue
  border, leftmost), Super Paper Mario / Scooby-Doo /
  Crash TTR alongside, no dialog, no overlay, battery
  100%, console clock 6:13 PM. [TURN-SAFE] Phase 1
  complete.

### PHASE 2 - Session start + snapshot + staging (2026-11-19 ~18:14-18:17 NST)

- 2.1 claim_snapshot_refly.py (NEW variant, BACKUP =
  ~/patrol-backup-2026-11-19-segtime2refly, so the Nov
  19 snapshot is preserved intact): console free
  confirmed in this pass; session started as the flight coordinator (JSRF
  chat) and read back byte-identical; snapshot:
  resident NRO 40,265,925 B 8fc1fd0c..., options
  4,576 B db433ef7..., 1,300 save files hashed,
  manifest written.
- 2.2 swap_nro.py: staged NRO verified on disk; card
  NRO swapped and read-back verified (bc2cd91f...).
- 2.3 swap_options.py opts-off: 4,557 B b91f6977...,
  readback OK.
- 2.4 RULE 3: exactly one sc_ctl; status round-trip
  running=0.
- [TURN-SAFE] Phase 2 complete. Next: Phase 3
  foreground.

### PHASE 3 - Foreground (2026-11-19 ~18:17 NST)

- 3.1 cap sg2-home0 (fresh, landed 2 s) viewed: HOME
  grid, JSRF tile FOCUSED (blue border, leftmost), no
  overlay/dialog, battery 100%, clock 6:17 PM.
- 3.2 navigation: NOT NEEDED - JSRF already focused
  (probe0 + home0 agree with the project owner's correction).
  Zero DRIGHTs sent.
- 3.3 RULE 3: exactly one sc_ctl; status round-trip
  running=0.
- [TURN-SAFE] Phase 3 complete. Next: boot r3off
  (tax-off). NOTE on tags: this re-fly uses r3*
  tags (r3off = sg2off re-fly, r3on = sg2on re-fly)
  so the Nov 19 graded logs/captures (sg2off.log
  f88eb2cd..., sg2offb.log a9b98ead...) are preserved
  intact and never overwritten.

### E0 CHECK - r3off pre-launch (2026-11-19 ~18:18 NST)

- HOME capture pair (r3off-e0a/e0b, 1 s apart); e0a
  viewed: HOME, JSRF focused, no prompt, no overlay.
- HUMAN EXPECTED VERDICT (stated before reading the
  gate): REFUSE - no prompt exists; both boxes ~0.
- Gate evaluation (pulse.py + installed tests):
  yes=0.00 no=0.00 -> REFUSE. AGREE (event 1 of 6).

### BOOT r3off - ABORTED at the pulse gate, F1 FIRES (2026-11-19 ~18:19-18:25 NST)

- B.1 launch: pair A, running=1 first poll (pid 0x17E,
  titleId 0579552CB0223000, "JSRF Unleashed NX").
- B.2 start card: settled PRESS START, viewed (99th
  attract, "PLEASE PRESS START TO BEGIN"; FPS readout
  "50" top-left, as Nov 19).
- B.3 front-end batch: complete, all 10 sub-steps
  acknowledged (ack-count wait: 7 -> 17 in 19 s; PAIR
  PLUS x2, SEQ DDOWN, SEQ B x2, SLEPT 3/3/1/3/8).
- B.4 PULSE1: f1 viewed - load prompt, Game Data 1 /
  Chapter: 3 / Play Time: 03:56, "You wanna load this
  one?", NO visibly selected.
  - HUMAN EXPECTED VERDICT (stated from the capture
    before reading the gate): NO selected.
  - Gate evaluation: yes=1.46 no=8.27 -> REFUSE
    (NOD 8.27 < 11.5 floor).
  - The gate's REFUSE agrees with the candidate family
    (the reading fails the floor) - this is NOT a
    Phase 3 gate disagreement. What fired is the
    HYPOTHESIS falsifier: on a capture-proven clean
    prompt with NO selected, the selected box reads
    8.27 < 11.87. **F1 FIRES.** x3 = 24.81, below the
    graded clean band minimum 35.6.
  - Diagnostic REPEAT pair (read-only, unchanged
    prompt; r1 viewed: same prompt, NO still selected):
    yes=0.00 no=8.29 -> REFUSE. Selected 8.29 < 11.87
    - F1 fires a second, independent time. Repeat-pair
    ratio 8.29/8.27 = 1.00x - the quantity is STABLE
    at ~8.28, NOT phase scatter (F4 does not fire:
    1.00x << 2x). F2 does not fire (8.27/8.29 <
    27.97). F3 does not fire (unselected 1.46/0.00
    <= 1.50 - 1.46 is 0.04 under the line).
  - The Nov 19 cluster (15.61/20.45/21.59) and
    today's 8.27/8.29 are each stable within their
    boot but differ ~2x between boots. The pulse in
    chain.sh units is boot-variable in the 8-22 band;
    no single absolute floor derived from the graded
    table via x3 can hold it. The x3 hypothesis is
    DEAD.
  - RULE 4 HARD STOP executed: no confirm sent, Close
    block (B.7) complete - note: the close script's
    ack-count wait miscounted (caps emit hex, not
    non-hex acks; delta 6 of a wrongly-expected 8),
    but the tail proves the batch completed (PAIR HOME
    done, SLEPT 3, PAIR X done, SLEPT 2, PAIR A done,
    SLEPT 5 all present); status then confirmed
    running=0 twice over.
- B.8 log (record-only): 963,924 B sha256
  1b37d911a8eb095d4fdd623b9e38924ebb74d38779a8d4f7737f95583a319c24;
  steps/s 0.00 (marker MISSING, never loaded); purity
  0/0/0; [FREEZE-FIX] x0; stamp
  0.5.5-switch-1-g7247c59; segtime2 lines 0 (prep
  proof: instrument OFF, absent as required).
  - CLOCKS: {(1020, 384, 1331): 9} - uniform STOCK.
    The ONLY void cause on this boot was the pulse
    (contrast Nov 19 sg2off, doubly void: pulse + GPU
    307).
- PHASE 3 AGREEMENT TABLE (gate drives, human shadows):
  | event | chain.sh raw (yes/no) | gate verdict | human verdict | ground truth | agree? |
  | E0 (HOME) | 0.00 / 0.00 | REFUSE | REFUSE (no prompt) | no prompt exists | YES |
  | r3off PULSE1 | 1.46 / 8.27 | REFUSE | REFUSE (8.27 < 11.5 floor) | prompt, NO selected | YES |
  | r3off REPEAT | 0.00 / 8.29 | REFUSE | REFUSE (8.29 < 11.5 floor) | prompt, NO selected | YES |
  Gate and human agree on all three events - but the
  agreement is a shared refusal: the candidate floor
  cannot be satisfied by a genuine clean event, which
  is exactly what F1 convicts. Phase 3 does NOT pass
  (no confirm could be sent; the tax pair cannot
  form). Per the brief: halt, do NOT re-derive
  mid-session. sg2on (r3on) never launched.

### CLOSEOUT (2026-11-19 ~18:25-18:32 NST)

- C.1 boot already closed (running=0 verified twice
  over after the Close block).
- C.2 restore: card NRO back to v0.5.5 8fc1fd0c
  (40,265,925 B) + options back to db433ef7 (4,576 B),
  each verified on disk from the re-fly snapshot and
  read-back verified from the card. RESTORE DONE.
- C.3 save-walk diff vs re-fly snapshot manifest:
  1,300 = 1,300 files, 0 added, 0 missing, 2 changed:
  Partition0.img, Partition5.img (expected ONLY -
  no texture-cache churn this time: the boot never
  reached the attract screen, only the load prompt).
- C.4 Session closed; console returned free, verified two ways.
- C.5 HOME hardened standard: three consecutive
  running=0 polls + two clean HOME captures, both
  viewed (JSRF focused, no Playing badge, no overlay,
  6:29 PM, battery 100%).
- C.6 driver quit (BYE in ctl.out), ps sweep count=0.
- C.7 Session log noted (tail verified).
- chain.sh REVERTED to its pre-session state (sha
  59bb6bc6..., placeholders 6.0/4x, log-only) so the
  dead candidate thresholds cannot drive a future run;
  revert verified by sha. The candidate set survives
  only in the records (PULSE-GATE-VALIDATION.md Phase
  2 + this file), not installed anywhere.
- Console state at closeout: FREE (no session), HOME,
  running=0, card byte-exact as found (v0.5.5 NRO +
  resident options). No build slot was held at
  any point.

### RE-FLY VERDICT

- ZERO graded boots, again. Tax pair never formed (no
  valid r3off); r3on never launched; no segtime2
  buckets measured; no drag calculation possible.
- **The x3 hypothesis is DEAD (F1, twice over).** The
  candidate gate (11.5 / 1.8 / 6x) is dead with it:
  its floor rested on the converted graded min, which
  has lost provenance. The gate returns to log-only
  permanently.
- What the corpus now says: the pulse in chain.sh
  units reads 8-22 on genuine clean NO-selected
  prompts across two boots (Nov 19: 15.61/20.45/
  21.59; today: 8.27/8.29), stable within a boot
  (repeat ratios 1.31x and 1.00x) but ~2x variable
  between boots. No graded-table rescaling explains
  it. Any future gate must be derived from live
  chain.sh-unit data only - and the between-boot
  variance means a single absolute floor is suspect
  until more live events are collected.
- Owed: the project owner's call on the next route to the
  front-end confirm. Options as they stand (his
  decision, none taken here): (a) a live-data-only
  gate derivation from a larger corpus of
  capture-proven prompt readings (needs more boots
  whose front-ends are driven human-judged, as the
  Nov 19/Phase 3 boots were); (b) human-judged
  front-ends for the segtime2 session itself, with
  the gate permanently log-only (the §5 fallback
  procedure - slower per boot, no gate to fix); (c)
  another route entirely. Until one is chosen, any
  segtime2 re-fly aborts identically at the first
  prompt - do not re-fly.
- All re-fly evidence is in this file + the graded
  log (~/stackcycle/logs/r3off.log 1b37d911...) +
  captures (~/stackcycle/shots/r3off-*.jpg,
  sg2-final1/2.jpg). The Nov 19 snapshot
  (~/patrol-backup-2026-11-19-segtime2rerun) is
  untouched; the re-fly snapshot is
  ~/patrol-backup-2026-11-19-segtime2refly.

## Status - 2026-11-19 ~18:32 NST

Re-fly halted: F1 fired twice (8.27/8.29 vs 11.87 floor) - the x3 hypothesis is DEAD, candidate gate reverted to placeholders (sha 59bb6bc6), log-only permanently. The project owner approved the recommended route: segtime2 runs HUMAN-JUDGED front-ends (gate log-only, pulse events still recorded for a later live-data derivation). QUEUE: the session goes to the BACK OF THE CONSOLE LINE - it fires only on the project owner's call, behind CTTR/SPM. The music repro session stays queued behind segtime2. Desk-only static-brightness discriminator study dispatched (STATIC-PULSE-STUDY.md, owed) - costs no console time.

## Queue - 2026-11-19 ~21:25 NST

The project owner: "Join back on end of queue if you haven't." JSRF was NOT yet in the main-chat queue, so this chat registered it at the end via the main chat: segtime2 (human-judged) first, music repro behind it. Fires only when the queue reaches JSRF.

## SESSION 3 (2026-11-20) - human-judged front-ends, called by the project owner

- Called from the main chat: JSRF next in the queue, console free (CTTR r89 crashed, closeout verified complete). Session goes NOW. Music repro stays queued behind segtime2; NOT run in this session.
- Route: HUMAN-JUDGED front-ends, pulse gate permanently log-only (x3 dead Nov 19, F1 twice). chain.sh NOT patched, NOT installed as a driver. PULSE2 captures ride along (gating validation item for the static-pulse rule - no YES-selected capture exists yet). Static dR computation desk-side afterward where cheap.
- Tags this session: h3* (h3off, h3on,...) - never overwrite Nov 19 sg2*/r3* logs/captures.

### PHASE 0 - Staging re-verification (2026-11-20, desk, before any session)

- 0.1 ALL MATCH: NRO 47,044,805 B bc2cd91f...; opts-off b91f6977... 4,557 B; opts-on a691f0c0... 4,575 B; opts-ondiv4 bb71c591... 4,597 B; all 7 tools present in ~/segtime2-session; sc_ctl.py 4,706 B; clone ~/jsrf-nx-segtime2 HEAD 7247c59d...; opts-price base b91f6977....
- chain.sh: NOT at ~/stackcycle/chain.sh (first check looked in the wrong place) - found at ~/pgo2price3/chain.sh, sha256 59bb6bc6a1a48ea8c427765957587b0f12c3508f9209cc70c61e57a5ad0599ab, 11,423 B - the reverted placeholder state (6.0/4x, log-only). Confirmed, not patched, not to be installed.
- 0.2 the project owner called the session (main-chat order). [TURN-SAFE] Phase 0 complete.
- Phase 2 prep (desk): claim_snapshot_h3.py created from the refly variant - diff is exactly the BACKUP path line (~/patrol-backup-2026-11-20-segtime2); NOTE updated to "segtime2 human-judged session (L3): tax pair + 2 instrumented patrol boots, build 7247c59, 2026-11-20"; no swap block (snapshot only, swap is step 2.2 via swap_nro.py). Nov 16/19 snapshots untouched.

### PHASE 1 - Read-only probes (2026-11-20 ~01:12-01:15 NST)

- 1.1/1.2 probe_state.py probe0: console free. Card as found, all matching the Nov 16/19 reference exactly: NRO 40,265,925 B sha256 8fc1fd0c07d7b00ca4134a4376508f5908d6e98eb3db2dfb336de9d6b369e11e (v0.5.5); options.txt 4,576 B sha256 db433ef784782618ab733849805afb23f62ed699c9d19e727d8788fcb2703cc1; settings 156 B cc003010...; dk_shaders.pak 073b367a...; dk_keys.bin e6666242.... STATUS running=0.
- probe0.jpg viewed: HOME grid, running=0, no dialog, no overlay. Crash TTR tile FOCUSED (blue border, leftmost); tiles: Crash TTR, Super Paper Mario, Scooby-Doo, JSRF (4th), 5th partial. Battery 100%, clock 1:13 AM, Wi-Fi on. JSRF is NOT focused - Phase 3 navigation will be needed (3 DRIGHTs, capture-verified).
- 1.3 driver start: DRIVER READY (fresh start, no stale driver); exactly one sc_ctl (pid 214614); status round-trip {'ok': 'OK', 'running': '0'}.
- 1.4 driver cap h3-probe0 (fresh, mtime 01:15:20 NST): viewed - same HOME state as probe0, Crash TTR focused, JSRF 4th, battery 100%, 1:15 AM.
- [TURN-SAFE] Phase 1 complete. Next: Phase 2 session start + snapshot + staging.

### PHASE 2 - Session start + snapshot + staging (2026-11-20 ~01:17-01:19 NST)

- 2.1 claim_snapshot_h3.py: console free confirmed in this pass; session started and read back byte-identical; snapshot to ~/patrol-backup-2026-11-20-segtime2: resident NRO 40,265,925 B 8fc1fd0c..., options 4,576 B db433ef7..., 1,300 save files hashed, manifest written. (Nov 16/19 snapshots untouched.)
- 2.2 swap_nro.py: staged NRO verified on disk; card NRO swapped and read-back verified (bc2cd91f...).
- 2.3 swap_options.py opts-off: 4,557 B b91f6977..., readback OK.
- 2.4 RULE 3: exactly one sc_ctl (pid 214614, same driver); status round-trip running=0.
- [TURN-SAFE] Phase 2 complete. Next: Phase 3 foreground.

### PHASE 3 - Foreground (2026-11-20 ~01:19-01:20 NST)

- 3.1 cap h3-home0 (fresh, 01:19:01) viewed: HOME grid, Crash TTR FOCUSED (leftmost), JSRF 4th, no overlay/dialog, battery 100%, 1:19 AM.
- 3.2 navigation - 3 DRIGHTs, one pair + capture per call, each capture viewed before the next pair:
  - nav1 (01:19:25): focus on Super Paper Mario. Landed.
  - nav2 (01:19:42): focus on Scooby-Doo. Landed.
  - nav3 (01:20:00): focus on JSRF (blue border, 4th tile). Landed. No overlay/dialog, battery 100%, 1:20 AM.
- 3.3 RULE 3: exactly one sc_ctl; status round-trip running=0.
- [TURN-SAFE] Phase 3 complete. Next: boot h3off (tax-off).

### BOOT h3off - tax-off (2026-11-20 ~01:21 NST)

- B.1 launch: pair A sent, acked. The launch script's poll loop reported "LAUNCH TIMEOUT: still not running=1" after 120 s - FALSE ALARM, a script bug: sg2h3-cmd.sh truncates reply lines over 200 chars, and the launch script grepped the TRUNCATED output, so the running=1 envelope (340 chars) never matched. Read-only re-probe (raw envelope, no truncation) proved the title IS running: running=1, pid 0x187, titleId 0579552CB0223000, name "JSRF Unleashed NX". Fix applied: truncation threshold raised 200 -> 1000 chars so STATUS envelopes print in full (hex capture lines still truncated). No input was sent on top of the ambiguous state; the launch step's outcome was proven from console state before proceeding, per the abort guidance.

- B.2 start card: settled PRESS START viewed (99th attract, "PLEASE PRESS START TO BEGIN"; FPS readout "60" top-left, the known counter).
- B.3 front-end batch: complete, all 10 sub-steps acknowledged.
- B.4 PULSE1 (human-judged): f1 viewed - load prompt, Game Data 1 / Chapter: 3 / Play Time: 03:56, "You wanna load this one?". HUMAN JUDGMENT (stated from the capture before reading any number): NO selected (NO box visibly darker/dimmer than YES). Log-only readings: motion yes=0.00 no=19.98 (NO box moves, YES flat - same shape as the Nov 19 cluster 15.61/20.45/21.59); static on f1: YES (105.40/97.58/83.09) lum 98.19 - exactly the study's frozen unselected-YES values; NO (90.30/81.82/70.15) lum 82.78; dR=-15.10, dLum=-15.41 -> static rule says NO. All three agree: NO selected. NOTE: this boot's static readings are weaker than the Nov 19 corpus weakest (dR -17.1, dLum -21.25) but still past the -10 floors by ~5.
- PULSE2: seq DRIGHT sent; f3 viewed - same prompt. HUMAN JUDGMENT (stated from the capture before reading numbers): YES selected (selection arrow moved to YES; YES box now the dim one). Log-only readings: motion yes=22.73 no=1.21 (YES box moves, NO flat - selection moved, confirmed); static on f3: YES (106.20/97.72/81.84) lum 98.38; NO (90.43/82.98/67.23) lum 83.43; dR=-15.77, dLum=-14.95 -> static rule says NO - WRONG.
  - **F-S2 FIRES - the static rule is falsified as a selection discriminator.** This is the FIRST YES-selected capture in existence, and it proves dR/dLum do NOT track selection: the NO box is darker than YES in BOTH states (NO lum 82.78 on f1 vs 83.43 on f3; YES lum 98.19 vs 98.38 - box means essentially unchanged by selection). The static measure detects "prompt present" (vs no-prompt), not which box is selected. The symmetric static rule is dead, and the PULSE1-only candidate is falsified as a front-end judge for the full sequence (it would answer NO on a YES frame). The MOTION quantity does track selection (selected box animates: PULSE1 no=19.98, PULSE2 yes=22.73). The PULSE2 captures are saved (h3off-prompt-f3/f4.jpg) - the gating validation item now exists.
- Confirm: seq B sent (YES selected).
- B.5 charsel: Yoyo centred, viewed (Rhyth left, Gum right, stats panel). seq B spawn sent.
- B.6+B.7 locked batch: dispatched as one 26-command batch (sleep 10 / cap arrival / sleep 18 / cap arrival2 / sleep 15 / trigger R,ZR,L,ZL / cap c1start / FWD14/BACK28/FWD14 / cap c2start / cycle 2 / cap c2end / CLOSE HOME/X/A). Result pending at time of writing.

- B.6+B.7 locked batch: 26/26 acks, BUT cycle-1 BACK28 returned "ERR seq: TimeoutError: timed out" (the only ERR in the batch; cycle-2 BACK28 completed, estMs 28050). B.7 status running=0 confirmed after close.
- B.8 log: h3off.log 2,309,969 B sha256 7660d5b94e62d5fc4618050dd609ee31cad181b0fa9b59bc325bd545b9289cab; steps/s 33.23 from 166 SPEED lines (record-only); clocks {(1020, 307, 1331): 19} - uniform-stock=False. **CLOCK GATE FAILS (GPU 307.2) - BOOT VOID.** Purity 0/0/0 PASS; [FREEZE-FIX] x0; stamp 0.5.5-switch-1-g7247c59; segtime2 lines 0 (instrument OFF, absent as required).
- B.9 post-hoc captures: arrival + arrival2 CANONICAL (START pad + START marker + spiral tower ahead). c1start on the pad ("Get movin', kid!" dialog). c2start: back ON the START pad after cycle 1 - the BACK28 DID execute despite the ERR (net displacement 0; had it not executed, FWD14+FWD14 would have left the character 28 s down the street). c2end: on the pad after cycle 2. Route canonical throughout. The ERR was a driver-side ack timeout with no console effect. (FPS readout "28" in all patrol captures - the 307-clock boot.)
- VERDICT: h3off VOID on the clock gate alone. Recycle as h3offb, same opts-off installed (no options change). Steps/s 33.23 is record-only, never graded or pooled.

### BOOT h3offb - tax-off recycle (2026-11-20 ~01:33-01:37 NST)

- Foreground re-check: cap h3offb-home0 viewed - HOME, JSRF tile FOCUSED (leftmost, row scrolled), no overlay/dialog, battery 100%, 1:33 AM. Driver count=1, status running=0. No navigation needed.
- B.1 launch: pair A, running=1 first poll (pid 0x188, titleId 0579552CB0223000, "JSRF Unleashed NX"). The fixed launch script (truncation threshold 1000) works.
- B.2 start card: settled PRESS START viewed (station attract scene, FPS "54" top-left).
- B.3 front-end batch: complete, 10/10 acks.
- B.4 PULSE1 (human-judged): f1 viewed - load prompt, Game Data 1 / Chapter: 3 / Play Time: 03:56, "You wanna load this one?". HUMAN JUDGMENT (stated before numbers): NO selected (NO box carries the orange highlight glow; arrow points to NO). Log-only: motion yes=1.36 no=12.20 (NO moves); static on f1: YES (105.40/97.58/83.09) lum 98.19 (frozen); NO (85.40/65.32/53.08) lum 68.71; dR=-20.00, dLum=-29.49 -> static rule says NO. All agree: NO selected.
- PULSE2: seq DRIGHT sent; f3 viewed - same prompt. HUMAN JUDGMENT: YES selected (bright white border on YES; NO dim). Log-only on f3/f4: motion yes=23.22 no=23.99 - BOTH moved. Ambiguous motion, so a read-only REPEAT pair was taken before any confirm (Nov 19 procedure): f5 viewed - YES highlighted (bright pinkish glow; NO plain), HUMAN JUDGMENT: YES selected; repeat motion yes=19.49 no=1.20 - clean YES signature. CONCLUSION: the f3/f4 pair straddled the DRIGHT highlight transition (both boxes changing as the highlight swept); the settled state is YES, confirmed by two visual reads (f3, f5) + settled motion. Static on f5: YES (98.73/73.47/62.51) lum 78.05 (selected box caught at a DIM pulse phase); NO (89.46/81.40/67.11) lum 82.08; dR=-9.27, dLum=+4.04 -> static rule says NOT-NO. So on YES-selected frames the static rule fires NO twice (h3off f3, h3offb f3) and NOT-NO once (h3offb f5) - its output on YES frames is phase-dependent noise. Further confirmation the static rule is not a selection discriminator.
- Confirm: seq B sent (YES selected).
- B.5 charsel: Yoyo centred, viewed (FPS "55"). seq B spawn sent.
- B.6+B.7 locked batch: dispatched as one 26-command batch for h3offb. Result pending at time of writing.

- B.6+B.7 locked batch: 26/26 acks, BUT cycle-1 FWD14 returned "ERR seq: TimeoutError: timed out" (second consecutive boot with a cycle-1 first-leg ERR; h3off's was the BACK28). Cycle-2 legs all completed. B.7 status running=0 confirmed after close.
- B.8 log: h3offb.log 1,925,970 B sha256 9414147469b58d93d6da99117265aa5d07c86f5255e314d2184ac408d2185f6c; steps/s 32.82 from 162 SPEED lines (segment marker found); clocks {(1020, 384, 1331): 16} - uniform-stock=True, CLOCK GATE PASSES. Purity 0/0/0 PASS; [FREEZE-FIX] x0; stamp 0.5.5-switch-1-g7247c59; segtime2 lines 0 (instrument OFF, absent as required).
- B.9 post-hoc captures: arrival CANONICAL (START pad + START marker + spiral tower ahead). c2start: back ON the START pad after cycle 1 - the FWD14 DID execute despite the ERR (net displacement 0). c2end: on the pad after cycle 2. Route canonical throughout. (On-screen FPS readout "28" in all patrol captures of both h3 boots - the same as h3off; the graded metric is steps/s, not this counter.)
- VERDICT: h3offb is a VALID tax-off boot: steps/s 32.82. OBSERVATION (not a gate): 32.82 is -10.5% vs the LEG2 v0.5.0 control (~36.65). The segtime2 NRO was built as an unprofiled twin (no PGO profile); LEG1 measured the unprofiled penalty at -4.56% on Rokkaku-dai, and the profile's benefit is area-dependent, so a larger gap on 99th is plausible. The tax comparison is within the same NRO (off vs on), so the absolute level does not affect the drag verdict - recorded for the owning chat, not gated here.

### BOOT h3on - tax-on (2026-11-20 ~01:45-01:49 NST)

- S.2: opts-on installed (4,575 B, a691f0c0, readback OK). RULE 3: exactly one sc_ctl, status running=0.
- Foreground re-check: cap h3on-home0 viewed - HOME, JSRF tile FOCUSED (leftmost), no overlay/dialog, battery 100%, 1:45 AM. No navigation needed.
- B.1 launch: pair A, running=1 first poll (pid 0x189, titleId 0579552CB0223000, "JSRF Unleashed NX").
- B.2 start card: settled PRESS START viewed (city attract scene, FPS "59" top-left).
- B.3 front-end batch: complete, 10/10 acks.
- B.4 PULSE1 (human-judged): f1 viewed - load prompt, Game Data 1 / Chapter: 3 / Play Time: 03:56, "You wanna load this one?". HUMAN JUDGMENT (stated before numbers): NO selected (orange/pink highlight glow on NO; arrow points to NO). Log-only: motion yes=0.25 no=13.90 (NO moves); static on f1: YES (105.40/97.58/83.09) lum 98.19 (frozen); NO (83.91/57.77/47.24) lum 62.57; dR=-21.48, dLum=-35.62 -> static rule says NO. All agree: NO selected.
- PULSE2: seq DRIGHT sent; f3 viewed - same prompt. HUMAN JUDGMENT: YES selected (bright white border on YES; arrow under YES). Log-only on f3/f4: motion yes=22.88 no=0.64 - clean YES signature (no transition straddle this time). Static on f3: YES (105.57/96.37/81.25) lum 97.23; NO (89.46/81.79/66.72) lum 82.34; dR=-16.11, dLum=-14.90 -> static rule says NO - WRONG (third YES frame where it fires NO; the fourth, h3offb f5, said NOT-NO).
- Confirm: seq B sent (YES selected).
- B.5 charsel: first cap (after 3 s) showed "Now Loading" (teal, FPS "7") - the save load ran long on this boot. After sleep 10, re-cap showed character select, Yoyo centred, viewed. seq B spawn sent.
- B.6+B.7 locked batch: dispatched as one 26-command batch for h3on. Result pending at time of writing.

- B.6+B.7 locked batch: 26/26 acks, ZERO errors - all six legs completed clean (first error-free batch of the session). B.7 status running=0 confirmed after close.
- B.8 log: h3on.log 1,751,275 B sha256 7f745dbafbdfeb540d7927d83aadf03d247ecca1f86402ca8ac92a3f5f8e0f02; steps/s 33.04 from 149 SPEED lines (record-only); clocks {(1020, 307, 1331): 13} - uniform-stock=False. **CLOCK GATE FAILS (GPU 307.2) - BOOT VOID.** Purity 0/0/0 PASS; [FREEZE-FIX] x0; stamp 0.5.5-switch-1-g7247c59; segtime2 lines 371 (instrument ON, present as required).
- B.9 post-hoc captures: arrival is a DARK spawn-intro frame (FPS "1", fade-in) but positionally canonical (Yoyo on the START pad, START marker faintly visible, spiral tower ahead). c2start: ON the START pad after cycle 1. c2end: ON the START pad after cycle 2. Route canonical throughout.
- FIRST segtime2 lines (record-only, single-block snapshots, NOT the graded aggregate): early blocks (1-2 br/f): ingest16 0.3-0.4, vpup 6.6-11.9, restloop 2072-6021, slowloop 0.0-0.1, sum 2079-6034, busy 2142-6133, residual 63-99 us/f (1.6-2.9%); sub batch 4.2, widen 0.2, rangescan 0.3, queue 9.9, dispatch 2058.0, qidx 0.6. LAST block (976-1795 br/f, patrol): ingest16 517.2 us/f (0.53 us/draw), ingest32 0.0, inline 0.1, vpup 630.6, shadow 0.0, restloop 11059.3, slowloop 0.0, sum 12207.2, busy 18427.9, residual 6220.7 us/f (33.8%); sub batch 838.1 (0.86 us/draw), widen 31.8, rangescan 87.7, queue 2100.5 (2.15 us/draw), dispatch 8120.7 us/f, qidx 300.0 (rebase 160.5, copy 110.0, narrow 29.6, wide 0.0, widen16 0.0). NOTE: these are FIRST/LAST single blocks, not the segment aggregate; the LAST block's 33.8% residual does NOT by itself trigger the >15% UNPROVEN rule, which applies to the graded aggregate. The aggregate is computed at grading time from all 371 lines - and only from a QUOTABLE (valid-clock) boot.
- VERDICT: h3on VOID on the clock gate alone. The naive drag vs h3offb (33.04 vs 32.82, -0.67%) is INVALID - the boots' clocks differ (307 vs 384) and 307 boots are known to read higher. Recycle as h3onb, same opts-on installed (no options change).

### BOOT h3onb - tax-on recycle (2026-11-20 ~01:53-01:56 NST)

- Foreground re-check: cap h3onb-home0 viewed - HOME, JSRF tile FOCUSED (leftmost), no overlay/dialog, battery 100%, 1:53 AM. No navigation needed.
- B.1 launch: pair A, running=1 first poll (pid 0x18A, titleId 0579552CB0223000, "JSRF Unleashed NX").
- B.2 start card: first capture showed the attract scene with FPS "60" but the "PLEASE PRESS START TO BEGIN" text absent (blink-off phase); re-cap showed the text clearly over the street attract scene. Settled start card confirmed.
- B.3 front-end batch: complete, 10/10 acks.
- B.4 PULSE1 (human-judged): f1 viewed - load prompt, Game Data 1 / Chapter: 3 / Play Time: 03:56, "You wanna load this one?". HUMAN JUDGMENT (stated before numbers): NO selected (orange/pink highlight glow on NO; arrow points to NO). Log-only: motion yes=1.31 no=1.49 - BOTH boxes nearly flat (the 1 s pair caught the pulse at a turning point; uninformative, not a contradiction). Static on f1: YES (105.40/97.58/83.09) lum 98.19 (frozen); NO (85.43/51.95/39.17) lum 58.15; dR=-19.96, dLum=-40.05 -> static rule says NO. Human + static agree: NO selected.
- PULSE2: seq DRIGHT sent; f3 viewed - same prompt. HUMAN JUDGMENT: YES selected (bright white border on YES; arrow under YES). Log-only on f3/f4: motion yes=22.03 no=1.20 - clean YES signature. Static on f3: YES (105.41/96.07/81.72) lum 97.02; NO (89.46/81.40/67.11) lum 82.08; dR=-15.95, dLum=-14.93 -> static rule says NO - WRONG (fourth YES frame where it fires NO; the fifth, h3offb f5, said NOT-NO).
- Confirm: seq B sent (YES selected).
- B.5 charsel: Yoyo centred, viewed (FPS "60"). seq B spawn sent.
- B.6+B.7 locked batch: dispatched as one 26-command batch for h3onb. Result pending at time of writing.

- B.6+B.7 locked batch: 26/26 acks, BUT cycle-2 BACK28 returned "ERR seq: TimeoutError: timed out" (third boot of four with exactly one leg ERR, always a different leg). B.7 status running=0 confirmed after close.
- B.8 log: h3onb.log 1,684,265 B sha256 fdc07cdacf4be8f437f930e21f616218bfdae42a5d2288b7eab7ef12bedc9240; steps/s 33.64 from 157 SPEED lines; clocks {(1020, 384, 1331): 12} - uniform-stock=True, CLOCK GATE PASSES. Purity 0/0/0 PASS; [FREEZE-FIX] x0; stamp 0.5.5-switch-1-g7247c59; segtime2 lines 351 (instrument ON, present as required).
- B.9 post-hoc captures: arrival CANONICAL (START pad + START marker + spiral tower ahead). c2start: ON the START pad after cycle 1. c2end: ON the START pad after cycle 2 - the cycle-2 BACK28 DID execute despite the ERR (net displacement 0). Route canonical throughout.
- FIRST segtime2 lines (record-only snapshots): early blocks: ingest16 0.3-0.6, vpup 7.0-12.2, restloop 2057-7426, slowloop 0.0-0.1, sum 2065-7439, busy 2128-7532, residual 63-93 us/f (1.2-3.0%); sub batch 4.2, widen 0.1, rangescan 0.3, queue 9.6, dispatch 2043.3, qidx 0.7. LAST block (982-1800 br/f, patrol): ingest16 508.5 us/f (0.52 us/draw), ingest32 0.0, inline 0.1, vpup 642.9, shadow 0.0, restloop 11111.4, slowloop 0.0, sum 12263.0, busy 18540.1, residual 6277.1 us/f (33.9%); sub batch 823.4 (0.84 us/draw), widen 33.0, rangescan 86.4, queue 2115.8 (2.15 us/draw), dispatch 8172.2 us/f, qidx 303.8 (rebase 163.6, copy 110.3, narrow 29.9, wide 0.0, widen16 0.0). The two on-boots' LAST blocks agree closely (h3on: ingest16 517.2, restloop 11059.3, dispatch 8120.7, residual 33.8%) - the instrument readings reproduce across boots. Same caveat as h3on: FIRST/LAST are single blocks, not the graded aggregate.
- VERDICT: h3onb is a VALID tax-on boot: steps/s 33.64.

### S.3 TAX VERDICT

- drag = (h3offb − h3onb) / h3offb = (32.82 − 33.64) / 32.82 = −0.82 / 32.82 = **−2.50%**.
- Gate: drag > 0.5% -> DIV=4 branch; drag ≤ 0.5% -> DIV=1 measurement boots. **−2.50% ≤ 0.5% -> DIV=1 PATH (S.4).** The instrument-ON boot read FASTER than the instrument-OFF boot by 2.5% - that is boot-to-boot noise on this metric (the two valid 384-clock boots span 32.82-33.64), not a real speedup; the gate as pre-registered passes on the number. No DIV=4 branch, no early exit.

### BOOT h3on2 - DIV=1 measurement boot 1 (2026-11-20 ~02:00-02:03 NST)

- Foreground re-check: cap h3on2-home0 viewed - HOME, JSRF tile FOCUSED (leftmost), no overlay/dialog, battery 100%, 2:00 AM. No navigation needed.
- B.1 launch: pair A, running=1 first poll (pid 0x18B, titleId 0579552CB0223000, "JSRF Unleashed NX").
- B.2 start card: first capture showed the attract scene with the PRESS START text barely ghosted (mid-fade, FPS "50"); re-cap showed the text clearly over the station attract scene (FPS "44"). Settled start card confirmed.
- B.3 front-end batch: complete, 10/10 acks.
- B.4 PULSE1 (human-judged): f1 viewed - load prompt, Game Data 1 / Chapter: 3 / Play Time: 03:56, "You wanna load this one?". HUMAN JUDGMENT (stated before numbers): NO selected (orange/pink highlight glow on NO; arrow points to NO). Log-only: motion yes=1.23 no=12.23 (NO moves); static on f1: YES (105.40/97.58/83.09) lum 98.19 (frozen); NO (85.43/51.95/39.17) lum 58.15 - byte-identical to h3onb's f1 NO stats (same pulse phase caught); dR=-19.96, dLum=-40.05 -> static rule says NO. All agree: NO selected.
- PULSE2: seq DRIGHT sent; f3 viewed - same prompt. HUMAN JUDGMENT: YES selected (bright white border on YES; arrow under YES). Log-only on f3/f4: motion yes=22.76 no=0.36 - clean YES signature. Static on f3: YES (105.54/95.93/81.34) lum 96.92; NO (89.52/81.44/66.78) lum 82.10; dR=-16.01, dLum=-14.82 -> static rule says NO - WRONG (fifth YES frame where it fires NO; the sixth, h3offb f5, said NOT-NO).
- Confirm: seq B sent (YES selected).
- B.5 charsel: Yoyo centred, viewed (FPS "60"). seq B spawn sent.
- B.6+B.7 locked batch: dispatched as one 26-command batch for h3on2. Result pending at time of writing.

- B.6+B.7 locked batch: 26/26 acks, ZERO errors - all six legs completed clean. B.7 status running=0 confirmed after close.
- B.8 log: h3on2.log 1,674,503 B sha256 79dd0e6dc0e11972f29bac26f5112a6ac654f3b7f9ef89a659805b82a7f55dda; steps/s 33.76 from 152 SPEED lines; clocks {(1020, 384, 1331): 12} - uniform-stock=True, CLOCK GATE PASSES. Purity 0/0/0 PASS; [FREEZE-FIX] x0; stamp 0.5.5-switch-1-g7247c59; segtime2 lines 345 (instrument ON, present as required).
- B.9 post-hoc captures: arrival CANONICAL (START pad + START marker + spiral tower ahead). c2start: ON the START pad after cycle 1. c2end: ON the START pad after cycle 2. Route canonical throughout.
- FIRST segtime2 lines (record-only snapshots): early blocks: ingest16 0.4-0.5, vpup 9.3-11.7, restloop 4232-7950, slowloop 0.0, sum 4242-7963, busy 4314-8049, residual 72-87 us/f (1.1-1.7%); sub batch 5.8, widen 0.2, rangescan 0.6, queue 12.8, dispatch 4213.6, qidx 0.9. LAST block (994-1825 br/f, patrol): ingest16 532.1 us/f (0.54 us/draw), ingest32 0.0, inline 0.1, vpup 646.4, shadow 0.0, restloop 11173.8, slowloop 0.0, sum 12352.4, busy 18698.4, residual 6346.0 us/f (33.9%); sub batch 823.6 (0.83 us/draw), widen 33.2, rangescan 86.7, queue 2110.6 (2.12 us/draw), dispatch 8239.5 us/f, qidx 309.4 (rebase 166.2, copy 112.4, narrow 30.8, wide 0.0, widen16 0.0). The three on-boots' LAST blocks agree closely (dispatch 8120.7 / 8172.2 / 8239.5; residual 33.8% / 33.9% / 33.9%). Same caveat: FIRST/LAST are single blocks, not the graded aggregate.
- VERDICT: h3on2 is a VALID measurement boot: steps/s 33.76. (Valid on-boots so far: h3onb 33.64, h3on2 33.76 - 0.36% apart.)

### BOOT h3on3 - DIV=1 measurement boot 2 (2026-11-20 ~02:07-02:12 NST)

- Foreground re-check: cap h3on3-home0 viewed - HOME, JSRF tile FOCUSED (leftmost), no overlay/dialog, battery 100%, 2:07 AM. No navigation needed.
- B.1 launch: pair A, running=1 first poll (pid 0x18C, titleId 0579552CB0223000, "JSRF Unleashed NX").
- B.2 start card: settled PRESS START confirmed on the first capture (city attract scene, FPS "60").
- B.3 front-end batch: complete, 10/10 acks.
- B.4 PULSE1 (human-judged): f1 viewed - load prompt, Game Data 1 / Chapter: 3 / Play Time: 03:56, "You wanna load this one?". HUMAN JUDGMENT (stated before numbers): NO selected (orange/pink highlight glow on NO; arrow points to NO). Log-only: motion yes=1.37 no=15.52 (NO moves); static on f1: YES (105.40/97.58/83.09) lum 98.19 (frozen); NO (85.17/70.94/61.19) lum 73.26; dR=-20.23, dLum=-24.93 -> static rule says NO. All agree: NO selected.
- PULSE2: seq DRIGHT sent; f3 viewed - same prompt. HUMAN JUDGMENT: YES selected (bright white border on YES; arrow under YES). Log-only on f3/f4: motion yes=24.73 no=0.00 - clean YES signature (strongest YES motion of the session). Static on f3: YES (106.22/97.30/85.14) lum 98.31; NO (89.46/81.40/67.11) lum 82.08; dR=-16.75, dLum=-16.23 -> static rule says NO - WRONG (sixth YES frame where it fires NO; the seventh, h3offb f5, said NOT-NO).
- Confirm: seq B sent (YES selected).
- B.5 charsel: Yoyo centred, viewed (FPS "60"). seq B spawn sent.
- B.6+B.7 locked batch: dispatched as one 26-command batch for h3on3. Result pending at time of writing.

- B.6+B.7 locked batch: 26/26 acks, BUT cycle-1 BACK28 returned "ERR seq: TimeoutError: timed out" (fourth boot of six with exactly one leg ERR). B.7 status running=0 confirmed after close.
- B.8 log: h3on3.log 2,083,628 B sha256 c6e4dd2036d703ecf8638f876d73b9ede4bb650a22e80b81b77f538e31601884; steps/s 33.71 from 158 SPEED lines; clocks {(1020, 384, 1331): 16} - uniform-stock=True, CLOCK GATE PASSES. Purity 0/0/0 PASS; [FREEZE-FIX] x0; stamp 0.5.5-switch-1-g7247c59; segtime2 lines 461 (instrument ON, present as required).
- B.9 post-hoc captures: arrival CANONICAL (START pad + START marker + spiral tower ahead). c2start: ON the START pad after cycle 1 - the cycle-1 BACK28 DID execute despite the ERR (net displacement 0). c2end: ON the START pad after cycle 2. Route canonical throughout.
- FIRST segtime2 lines (record-only snapshots): early blocks: ingest16 0.4-0.6, vpup 9.0-11.4, restloop 4259-7951, slowloop 0.0-0.1, sum 4269-7963, busy 4343-8050, residual 74-88 us/f (1.1-1.7%); sub batch 6.0, widen 0.2, rangescan 0.6, queue 13.0, dispatch 4240.1, qidx 0.8. LAST block (997-1829 br/f, patrol): ingest16 509.1 us/f (0.51 us/draw), ingest32 0.0, inline 0.1, vpup 651.7, shadow 0.0, restloop 11261.3, slowloop 0.0, sum 12422.1, busy 18767.8, residual 6345.7 us/f (33.8%); sub batch 845.0 (0.85 us/draw), widen 31.1, rangescan 87.3, queue 2122.5 (2.13 us/draw), dispatch 8293.7 us/f, qidx 307.7 (rebase 164.1, copy 112.3, narrow 31.3, wide 0.0, widen16 0.0). The four on-boots' LAST blocks agree closely (dispatch 8120.7 / 8172.2 / 8239.5 / 8293.7; residual 33.8% / 33.9% / 33.9% / 33.8%). Same caveat: FIRST/LAST are single blocks, not the graded aggregate.
- VERDICT: h3on3 is a VALID measurement boot: steps/s 33.71. (Valid on-boots: h3onb 33.64, h3on2 33.76, h3on3 33.71 - all within 0.36% of each other.)
- [TURN-SAFE] All six boots complete. S.4 done. Next: GRADING (aggregate ALL [perf] lines per quotable boot), then CLOSEOUT.

### GRADING (runbook G.1-G.3, pre-registered rules, binding)

Method: aggregator `sg2h3-agg.py` (VM `~/workspace/sg2h3-agg.py`, LOQ copy `sg2h3-agg.py`) - plain mean per bucket across ALL [perf] div/sub pairs in the graded segment (Stg30 [AREA] marker -> EOF, the same segment as steps/s), per the runbook: "NOT from grade.py's FIRST/LAST single-block print". Segment pair counts: h3onb 79, h3on2 77, h3on3 81. Reconciliation checks exact on all three boots (dispatch printed vs restloop-batch-queue diff 0.0; residual printed vs busy-sum diff 0.0). The graded facts are the PER-BOOT tables below; the cross-boot mean is shown only as agreement, never as a pooled grade (numbers are never pooled across the tax pair and the measurement boots).

#### G.1 Tax pair
- h3offb (valid off-boot): steps/s 32.82. h3onb (valid on-boot): steps/s 33.64. drag = (32.82 − 33.64) / 32.82 = **−2.50%** - tax gate PASSES at DIV=1. Measurement boots ran at DIV=1. Quotable boots: h3onb, h3on2, h3on3 (all valid, uniform stock, instrument ON). h3on is VOID (GPU 307) - its buckets are never quoted. h3off is VOID (GPU 307) - its steps/s is record-only.

#### G.2 Bucket tables per quotable boot (us/f; us/draw where carried)

h3onb (79 pairs) - steps/s 33.64:
- top: ingest16 464.4 (0.633/draw), ingest32 0.0, inline 0.1, vpup 553.5, shadow 0.0, restloop 9247.2, slowloop 0.0, sum 10265.2, busy 15396.9, residual 5131.7 (33.3% of walk)
- nested: batch 681.6 (0.885/draw), widen 30.3, rangescan 84.3, queue 1758.0 (2.284/draw), dispatch 6807.7, qidx 275.4 (rebase 157.3, copy 90.3, narrow 27.8, wide 0.0, widen16 0.0)
- mean br/f 1519; mean batch br/f 786

h3on2 (77 pairs) - steps/s 33.76:
- top: ingest16 471.6 (0.644/draw), ingest32 0.0, inline 0.1, vpup 557.9, shadow 0.0, restloop 9348.5, slowloop 0.0, sum 10378.1, busy 15522.5, residual 5144.4 (33.1% of walk)
- nested: batch 680.8 (0.894/draw), widen 30.3, rangescan 83.3, queue 1752.1 (2.264/draw), dispatch 6915.5, qidx 275.8 (rebase 156.4, copy 91.6, narrow 27.8, wide 0.0, widen16 0.0)
- mean br/f 1522; mean batch br/f 791

h3on3 (81 pairs) - steps/s 33.71:
- top: ingest16 460.3 (0.636/draw), ingest32 0.0, inline 0.1, vpup 551.8, shadow 0.0, restloop 9307.2, slowloop 0.0, sum 10319.3, busy 15431.3, residual 5112.0 (33.1% of walk)
- nested: batch 689.8 (0.917/draw), widen 29.5, rangescan 84.8, queue 1726.4 (2.259/draw), dispatch 6891.0, qidx 275.1 (rebase 156.6, copy 90.5, narrow 28.0, wide 0.0, widen16 0.0)
- mean br/f 1511; mean batch br/f 783

Cross-boot agreement (descriptive only): every bucket's three-boot spread is within ~2.5% (dispatch 6807.7-6915.5, 1.6%; residual 5112.0-5144.4, 0.6%; ingest16 460.3-471.6, 2.4%; steps/s 33.64-33.76, 0.36%). The instrument reproduces tightly. Cross-boot means for reference: ingest16 465.4, vpup 554.4, restloop 9301.0, sum 10320.9, busy 15450.3, residual 5129.4 (33.2%), batch 684.1, queue 1745.5, dispatch 6871.4, qidx 275.4.

#### G.3 Decision rules, applied per boot (identical verdict on all three boots)
- CLOSED on sight (< 0.5 ms/f): ingest16 0.46-0.47, ingest32 0.0, inline 0.0, shadow 0.0, slowloop 0.0, widen 0.03, rangescan 0.08, qidx 0.28 (rebase 0.16, copy 0.09, narrow 0.03, wide 0.0, widen16 0.0). **ingest16 is closed by 35 us/f - just under the bar.**
- NOT closed (>= 0.5 ms/f): vpup 0.55, batch 0.68, queue 1.75, dispatch 6.81-6.92, restloop 9.25-9.35 (container).
- **Largest bucket >= 0.5 ms/f: dispatch, 6.81 / 6.92 / 6.89 ms/f - becomes the next lever design.** dispatch is 44% of busy and 66% of the bucket sum. Note: the prepared-plans design's parametric assumption was dispatch ~3.0 ms/f; measured is 2.3x that - the design's sub-1% estimate was built on the lower figure, which makes the step-0 counting proof more valuable, not less. No new saving estimate is claimed here; the counting proof computes it.
- **Residual 33.3% / 33.1% / 33.1% of walk - FAR above 15%: the split is UNPROVEN on all three boots.** Per the binding rule, the next iteration brackets scan before any lever is drawn from the smaller buckets. The residual is 5.11-5.14 ms/f of the 15.40-15.52 ms/f busy - a third of the walk is in no bucket, stable across boots (not noise). Leading hypothesis [THEORY, not a measurement]: the residual is dominated by the scan phase (nv2a_pb_scan has no bucket in this instrument - the design's bucket list has no scan bracket) plus any prod_wait stalls; the scan-bracketing iteration is what resolves it. The residual does NOT invalidate the directly-measured buckets (each is bracketed; dispatch is derived from three bracketed quantities and reconciles exactly) - it means there is additional unmeasured cost, and levers sized from the smaller buckets carry that uncertainty.
- slowloop 0.0 on all three boots: the "every bucket suspect" rule does NOT fire - the fast path IS where the walk lives.
- **L2 REOPEN CONDITION TRIPS on all three boots:** ingest16 + widen + rangescan + qidx = 854.4 / 860.9 / 849.8 us/f = 0.85 / 0.86 / 0.85 ms/f >= 0.5 ms/f combined. L2 is owed a fresh desk pass against these numbers. Composition: ingest16 (0.46) + qidx (0.28) dominate; widen (0.03) + rangescan (0.08) are small. The reopen is a re-examination trigger, not a build authorization - and the L2 design study already established the pure-AE16 path avoids the copy, so the fresh pass must say what, if anything, remains to remove beyond the measured ingest path. The residual rule also counsels scan-bracketing before drawing this lever.

#### Downstream verdicts
- **Prepared draw plans: dispatch gate MET** (6.81-6.92 ms/f vs the 0.5 ms/f gate - 13.6-13.8x). Next prescribed step is the step-0 counting proof (desk, no behaviour change; projected saving at pessimistic 40 ns/word must reach >= 0.5 ms/f of walk or the lever closes on paper). Dispatch is the largest bucket, not a smaller one, so the residual rule's constraint does not name it - but the split is UNPROVEN, and that fact travels with the verdict. Build/no-build is the project owner's call after the counting proof.
- **Vertex cache: priced ceiling 0.68 ms/f of walk** (the batch bucket, which contains the per-batch conversion+upload work the cache would skip on a hit). batch is a smaller bucket - the residual rule counsels scan-bracketing before drawing this lever. The cache cannot recover more than batch's 0.68 ms/f even at a 100% hit rate (it will not reach that); the realistic win is a fraction of it.
- **Draw census: segtime2 prong for same-state merging MET** (batch + queue = 2.43 ms/f >= 0.5). The census prong (zero-delta adjacency + range-overlap >= 10%) still needs the RECOMP_DRAWCENSUS instrument, unbuilt. Frustum-culling gate (>= 10% conservative frustum-fail) likewise needs the census. The census instrument remains the next measurement step for those directions.
- **L2: reopens** (see above) - fresh desk pass owed, no build authorized by this alone.

### CLOSEOUT (2026-11-20 ~02:20-02:24 NST) - CLOSEOUT OK

- C.1 No boot running (h3on3 B.7 confirmed running=0). Nothing to close.
- C.2 Restore from this session's snapshot (~/patrol-backup-2026-11-20-segtime2), read-back verified from the card: NRO back to v0.5.5 8fc1fd0c (40,265,925 B) OK; options back to db433ef7 (4,576 B) OK. settings untouched OK; dk_shaders.pak untouched OK; dk_keys.bin untouched OK. RESTORE DONE.
- C.3 Save-walk diff vs snapshot manifest (1,300 files): 1,300 = 1,300 files, 0 added, 0 missing, 4 changed - Partition0.img, Partition5.img (expected ONLY) + Cache/Media/Mark/DEFAULT/JSRF_TEXS0.JTX and JSRF_TEXS1.JTX (texture-cache churn from boots reaching the attract screen; same benign pattern as the Nov 19 rerun; no save data touched). Unexpected diffs: none.
- C.4 Session closed; console return verified two ways.
- C.5 Hardened HOME standard: three consecutive running=0 polls + two clean HOME captures (sg2h3-final1/2, 02:23 NST) - HOME, JSRF tile focused, no overlay/dialog, no Playing badge, battery 100%.
- C.6 Driver quit (BYE in ctl.out); ps sweep sc_ctl count=0. This session's FIFO keeper (pid 214613, started 01:15:01) killed by exact PID. Two stale `sleep infinity` keepers from Nov 19 (pids 179120, 181788) left alone - not this session's, not holding this FIFO (fuser confirms only 214613 held it).
- C.7 Session log noted (tail verified). No build slot was held at any point.
- Console FREE, card byte-exact as found. [TURN-SAFE] Session complete.

### SESSION 3 PULSE-EVENT TABLE (all 13 events; motion/static are LOG-ONLY, human judgment drove)

| Boot / event | Human (from capture, stated first) | Motion log-only (yes/no) | Static log-only (dR/dLum) | Ground truth |
|---|---|---|---|---|
| h3off PULSE1 | NO | 0.00 / 19.98 | -15.10 / -15.41 -> NO | NO |
| h3off PULSE2 | YES | 22.73 / 1.21 | -15.77 / -14.95 -> NO (wrong) | YES |
| h3offb PULSE1 | NO | 1.36 / 12.20 | -20.00 / -29.49 -> NO | NO |
| h3offb PULSE2 (f3/f4) | YES | 23.22 / 23.99 (both - transition straddle) | -22.67 / -42.33 -> NO (wrong) | YES |
| h3offb PULSE2 repeat (f5/f6) | YES | 19.49 / 1.20 | -9.27 / +4.04 -> NOT-NO | YES |
| h3on PULSE1 | NO | 0.25 / 13.90 | -21.48 / -35.62 -> NO | NO |
| h3on PULSE2 | YES | 22.88 / 0.64 | -16.11 / -14.90 -> NO (wrong) | YES |
| h3onb PULSE1 | NO | 1.31 / 1.49 (both flat - phase artifact) | -19.96 / -40.05 -> NO | NO |
| h3onb PULSE2 | YES | 22.03 / 1.20 | -15.95 / -14.93 -> NO (wrong) | YES |
| h3on2 PULSE1 | NO | 1.23 / 12.23 | -19.96 / -40.05 -> NO | NO |
| h3on2 PULSE2 | YES | 22.76 / 0.36 | -16.01 / -14.82 -> NO (wrong) | YES |
| h3on3 PULSE1 | NO | 1.37 / 15.52 | -20.23 / -24.93 -> NO | NO |
| h3on3 PULSE2 | YES | 24.73 / 0.00 | -16.75 / -16.23 -> NO (wrong) | YES |

- Human visual read (highlight border/glow + arrow position): right on all 13 events (6 PULSE1 NO, 7 PULSE2 YES incl. the h3offb repeat).
- Motion quantity: tracks selection on 11 of 13 events; uninformative on 2 (h3offb PULSE2 f3/f4 transition straddle - both boxes moved; h3onb PULSE1 phase artifact - both flat). Settled-state motion is clean: selected box 12.20-24.73, unselected box 0.00-1.49 across the session. Motion is log-only and stays log-only.
- Static rule (dR <= -10 AND dLum <= -10 -> NO): fires NO on 6 of 7 YES-selected frames and NOT-NO on the 7th (h3offb f5). **F-S2 fired on h3off and is confirmed across the session: the static rule is falsified as a selection discriminator.** The NO box is darker than YES in both selection states (NO lum 58-83 vs YES lum 96-98 on every prompt frame); the measure detects "prompt present", not which box is selected. The PULSE1-only candidate is dead as a front-end judge for the full sequence (it would answer NO on a YES frame). No further static-rule work is owed; the captures themselves are the record.
- PULSE2/static validation status: the gating item (YES-selected captures) now EXISTS - 7 YES-selected prompt frames across 6 boots (h3off f3, h3offb f3+f5, h3on f3, h3onb f3, h3on2 f3, h3on3 f3), plus the f4/f6 pair frames, all in ~/stackcycle/shots/ as h3*-prompt-f3/f4 (and h3offb-prompt-f5/f6). The validation outcome is the falsification above.

### SESSION 3 VERDICT

- Six boots flown, four valid (h3offb 32.82 off; h3onb 33.64, h3on2 33.76, h3on3 33.71 on), two void on the GPU 307 clock lottery (h3off, h3on). Tax drag -2.50% - DIV=1 path, no early exit.
- The segtime2 instrument WORKS and reproduces: 351/345/461 segtime2 lines on the on-boots, bucket means within ~2.5% across three boots, reconciliation exact.
- The headline finding is dispatch at 6.87 ms/f - the largest bucket, the next lever design (prepared-plans gate met 13.7x; step-0 counting proof next). The binding caveat travels with it: residual 33% makes the split UNPROVEN; the next instrument iteration brackets scan before levers from the smaller buckets. L2 reopens (0.85 ms/f) for a fresh desk pass.
- The human-judged front-end procedure worked end to end: 13/13 events driven correctly with zero hard stops, zero wrong-state confirms. The pulse gate stayed log-only throughout (chain.sh untouched at sha 59bb6bc6 placeholders).
- Cycle-1 first-leg seq ERR pattern: 4 of 6 boots had exactly one leg ERR (h3off c1 BACK28, h3offb c1 FWD14, h3onb c2 BACK28, h3on3 c1 BACK28); B.9 proved the leg executed in every case (net displacement 0). Driver-side ack timeout, no console effect, not a void cause. h3on and h3on2 were error-free.
- Downstream: prepared-plans counting proof (desk) is the next prescribed action; scan-bracketing instrument iteration is owed; vertex-cache ceiling priced at 0.68 ms/f; draw-census segtime2 prong met (batch+queue 2.43 ms/f), census instrument still unbuilt; L2 fresh desk pass owed. Music repro is now unblocked and queued behind this session - it fires only on the project owner's call.
- No LOQ build session held; console handed back free at 02:24 NST.

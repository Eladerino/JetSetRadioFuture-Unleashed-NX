# Walksplit flight - 2026-11-24 (~02:07-02:19 NST)

## Verdict up front

**The walksplit boots did NOT fly. The instrument build crashes deterministically
on boot whenever RECOMP_WALKSPLIT is set - no walksplit data exists.** Two
identical crashes at the first KickOff (2/2, same call stack), zero
`[WALKSPLIT]` lines in either log. A control boot of the **same NRO with the
instrument off boots cleanly to PRESS START**, so the NRO, the deploy, and the
options are all fine - the crash is gated on the instrument being active. The
~5.1 ms/f unattributed walk cost is still open; the instrument needs a fix
before any boots can run. Card restored byte-exact to resident v0.5.5, session
closed, console free.

The project owner go-ahead: "Please go ahead and do the flight" (02:05:45 NST), covering
the execution-risk notice on the runbook read that stopped the first attempt
(which had done nothing). This flight started fresh from step 1.

## Flight record

### Step 1 - read-only probe (02:07 NST)
- Console free.
- CARD NRO: 40,265,925 B, sha256
  `8fc1fd0c07d7b00ca4134a4376508f5908d6e98eb3db2dfb336de9d6b369e11e`
  = resident v0.5.5 (8fc1fd0c).
- CARD options.txt: 4,576 B, sha256
  `db433ef784782618ab733849805afb23f62ed699c9d19e727d8788fcb2703cc1`.
- STATUS: running=0. Capture probe0.jpg: HOME menu, 2:07 AM, battery 82%.
  Tiles: Crash (focused), Scooby-Doo, SPM, JSRF (4th), USM (5th). No Playing
  badge. Foreground verified HOME.

### Step 2 - session start (02:07 NST)
- Session started, read back MATCH: True,
  since=2026-11-24T02:07:32-03:30, note=walksplit boots A+B.

### Step 3 - snapshot/backup
- Instrument NRO on LOQ verified: 47,040,709 B, sha256
  `5b49661c175a164decd1e9f9d43a670233e1eb9168afb63cf21c22f7aa7e87c9`
  (exact match to the Nov 23 build record).
- Card NRO + options.txt backed up to
  `walksplit-flight/backup` (hashes as in step 1).

### Step 4 - deploy instrument NRO
- PUT verified: card NRO 47,040,709 B, sha256 5b49661c…, MATCH: True.

### Step 5 - Boot A (RECOMP_WALKSPLIT=1): CRASH, deterministic
- Options armed and read-back verified: 4,598 B, log=1, RECOMP_WALKSPLIT=1.
- HOME nav: Crash (tile 1) → DRIGHT x3, capture-verified each step
  (Scooby, SPM, JSRF focused). Pair A launch 02:11 NST.
- Poll +10 s: running=0. Capture A-launch1.jpg: **"The software was closed
  because an error occurred."** (OK dialog). No title card, no PRESS START.
- Dismissed (pair A). Log pull: `Logs/last-run.log` = 6,659 B
  (A-last-run.log); no stderr.log at the top level.
- Log read: boot got through DK bring-up, XBE load, memory layout init, then
  crashed at "NV2A flush ack: on its own thread during KickOff".
  `[CRASH] pc nro+0x23acbb0, far 0xded8067fb, x08=0x0ccccccccccccccc`.
  **No `[WALKSPLIT]` line anywhere in the log.**
- Retry (identical options, 02:13 NST): running=0 at +15 s, capture
  A-launch2.jpg shows the SAME error dialog. **Crash deterministic, 2/2.**
- Crash #2 log pulled (8,139 B, A2-last-run.log; the buffered log interleaves
  garbage from the torn write, but the `[CRASH]` frames are identical to
  crash #1: nro+0x23a7d84, 0x27be8d8, 0x23ac100, 0x27beef4, 0x2390db0,
  0x23ac100, 0x2390e70, 0x299f4f8). Same crash, same call stack.
- Atmosphere crash report for crash #2
  (`/atmosphere/crash_reports/01795499023_0579552cb0223000.log`, pulled as
  A2-crash-report.log): **Result 0xCA8 (2168-0006), Exception Type: User
  Break, Address jsrf_recomp+0x29b00b0, PC jsrf_recomp+0x29b00ac.**
  This is a deliberate break/abort, not a wild memory access - the game's
  own log far value is the handler's view, Atmosphere's is the break
  instruction. Stack trace return addresses match the game log frames.

### Step 6 - Control boot (same NRO, instrument OFF): BOOTS CLEAN
- Options armed: 4,576 B (resident size), log=1, NO RECOMP_WALKSPLIT line,
  MATCH: True.
- Launch (pair A, 02:14 NST): **running=1**, title "JSRF Unleashed NX",
  titleId 0579552CB0223000. Capture C-title.jpg (02:15 NST): PRESS START
  card over the Shibuya Terminal vista, FPS 42.
- Control log pulled (352,355 B, C-last-run.log): 3,703 lines, **0 [CRASH]
  lines**, no RECOMP_WALKSPLIT anywhere, ends with normal runtime thread
  lines. No new Atmosphere crash report appeared after this boot.
- Closed cleanly: pair HOME (JSRF tile showed "Playing"), pair X, "Close the
  software?" dialog (Close highlighted), pair A, running=0.

### Steps 9-10 - restore + closeout
- Card restored from the session-start backup, hashes verified against the
  step-1/3 snapshot: NRO 40,265,925 B sha256 8fc1fd0c… (MATCH,
  EXPECTED-MATCH: True); options.txt 4,576 B sha256 db433ef7… (MATCH,
  EXPECTED-MATCH: True). Card is byte-exact resident v0.5.5 again.
- Exit verification: 3 consecutive running=0 polls + 2 clean HOME captures
  (exit1.jpg, exit2.jpg, 02:18 NST, battery 80%), JSRF tile focused, NO
  Playing badge on any tile.
- Session closed; console returned free.

## What this means

- The walksplit instrument, as built (commit ebd66e7 on bdda28e), **cannot run
  on hardware with RECOMP_WALKSPLIT set** - it dies at the first KickOff,
  before its first `[WALKSPLIT]` print and before any game frame. Boot B
  (level 2) was not attempted: it would hit the same crash, and the level-1
  crash already proves the instrument's active path is broken.
- The fault is a **User Break (abort) at jsrf_recomp+0x29b00b0**, reached
  through the backend-queue/flush-ack path the patch touches
  (`nv2a_backend_queue.c` is in the patch's file list). The `x08 =
  0x0ccccccccccccccc` in the game log smells of an uninitialised value or a
  failed check tripping a trap - but that is a lead for the patch author, not
  a diagnosis. What is proven: instrument on = crash, instrument off =
  clean boot, same NRO, same deploy, same card.
- Next step for the instrument: fix the crash in the patch (the patch -
  the desk check was compile-only, never run on hardware), rebuild, and
  re-fly. Nothing in this flight's data bears on the ~5.1 ms/f walk cost.

## Evidence files

- This report: `~/workspace/jsrf-next-hunts/WALKSPLIT-FLIGHT.md`
- Logs (on this VM, `~/workspace/jsrf-next-hunts/`):
  `walksplit-flight-A-last-run.log` (crash #1, 6,659 B),
  `walksplit-flight-A2-last-run.log` (crash #2, 8,139 B),
  `walksplit-flight-C-last-run.log` (control, clean boot, 352,355 B),
  `walksplit-flight-A2-crash-report.log` (Atmosphere report, 76,927 B)
- Captures (same dir): `walksplit-flight-probe0.jpg` (HOME, free),
  `walksplit-flight-A-nav1/2/3.jpg` (HOME walk), `walksplit-flight-A-launch1/2.jpg`
  (both crash dialogs), `walksplit-flight-A-home-retry.jpg`,
  `walksplit-flight-C-home.jpg`, `walksplit-flight-C-title.jpg` (PRESS START),
  `walksplit-flight-C-close1/2.jpg`, `walksplit-flight-exit1/2.jpg` (clean HOME)
- LOQ: `walksplit-flight/backup` (resident NRO + options.txt),
  `walksplit-flight/shots` (all captures),
  `walksplit-flight/logs` (A/A2/C last-run logs)
- Flight scripts (LOQ `the staging folder`, local copies in
  `~/workspace/jsrf-next-hunts/`): walksplit-probe.py, walksplit-claim.py,
  walksplit-release.py, walksplit-backup.py, walksplit-deploy.py,
  walksplit-opts.py, walksplit-logpull.py, walksplit-restore.py,
  walksplit-crashpull.py

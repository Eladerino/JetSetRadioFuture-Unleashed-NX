# Walksplit clean rebuild + re-fly - 2026-11-24 (~19:44-20:05 NST)

## Verdict up front

**Step (a) is done: the clean-tree rebuild is complete and verified. The
re-fly did NOT happen - the console is held by the live CTTR VU
session (cttr-nx in-game at probe time), so per the task the flight is
QUEUED, not forced.** The crash question is still open: whether the clean
build reproduces the first-KickOff crash is untested. The build result
itself already answers one question - the +6.8 MB is a build-path
artifact, not the dirty tree.

## Step 1 - clean rebuild

### Dirty-state inventory (recorded before the build)

Branch `walksplit` in LOQ `~/jsrf-nx-combine`, HEAD `ebd66e7` (on
`bdda28e`). `git status` on the branch showed exactly two entries:

- `M tools/switch/build.sh` - 1 file, 2 insertions / 2 deletions. The
  diff is only the EXPORT_DIR staging-path tweak: the comment default
  and the `EXPORT_DIR=.../Downloads/jsrf-unleashed-switch` line changed
  to `.../Switch Ports/JSRF/jsrf-unleashed-switch`. It changes only
  where the finished NRO is copied, never the NRO's contents. This is
  the same tweak the runbook documents as expected ("your EXPORT_DIR
  path change"), and it is also what puts `-dirty` in the version
  string.
- `?? game_extracted/` - untracked build input (the extracted game
  files the build command takes as its argument). Left in place by
  design; a plain stash does not touch untracked files.

No other uncommitted content existed. The "dirty tree" at the original
build was exactly this: the 2-line staging tweak + the untracked input
dir. There was no mystery uncommitted code.

The tweak was preserved under named stash
`stash@{0}: On walksplit: walksplit-refly-20261124-buildsh-exportdir`,
the tree was verified clean at `ebd66e7` (status: only
`?? game_extracted/`), the build ran, and the stash was then popped
cleanly - working tree restored (`M tools/switch/build.sh`,
`?? game_extracted/`), stash list empty. Nothing was dropped or
discarded. The clone was returned to `main` @ `75a0bd1` at closeout.

### Build

- build slot: taken for jsrf-walksplit-clean
  (since 2026-11-24T23:18:33Z) after the CTTR session's hold freed; released
  immediately after the build (verified `state=free` since
  2026-11-24T23:29:56Z).
- Command (same as the original): `SKIP_RECOMP=1 tools/switch/build.sh
  ~/jsrf-nx-combine/game_extracted`, held foreground SSH session,
  BUILD_EXIT=0, ~9 min. Log:
  `build-20261124-195022.log`.
  (A first nohup/detached attempt died with its session, as the LOQ
  lesson predicts - detached builds die with the session; the
  foreground held session is the working form.)
- Version string: **`0.5.6-switch-3-gebd66e7`** - no `-dirty` suffix.
  The clean tree produces a clean version string.
- Flags (identical to the original build and to the graffiti build):
  devkitA64 gcc 16.1.0, `-march=armv8-a+crc+crypto -mtune=cortex-a57
  -mtp=soft -ftls-model=local-exec -ffunction-sections
  -fdata-sections -D__SWITCH__`, Release `-g -O2 -DNDEBUG`,
  `JSRF_GEN_OPT` unset (generated code built with devkitPro's flags
  only), no `-fsanitize` anywhere in either log. Deko3D shader
  generator stamp `fb74ca1609978dd9`, shader seed 118,240 bytes -
  same as the original build.

### Clean NRO vs original - the size finding

| | Original (Nov 23, dirty) | Clean (Nov 24) |
|---|---|---|
| Size | 47,040,709 B | **47,040,709 B - byte-identical** |
| SHA-256 | `5b49661c…` | `9092c45362345205a8255d9acddcf4cc3905d20d02c263cb440977db29d4430f` |
| Version | `0.5.6-switch-3-gebd66e7-dirty` | `0.5.6-switch-3-gebd66e7` |

**The clean build is the same size to the byte.** The +6.8 MB vs
v0.5.6 (40,265,925 B) is reproducible from a clean tree at `ebd66e7`
with identical flags - it is a build-path artifact (the `-g` debug info
in the Release flags of every build.sh-built NRO; the Nov 14 A/B build
was 47,675,589 B and the graffiti build 47,036,613 B the same way), NOT
the dirty tree. The hash differs, as expected: the version string lost
`-dirty` (6 bytes, absorbed by NRO padding) and the link re-ran.
Diagnosis hypothesis 2 ("the trap is in the extra ~6.8 MB of the
dirty-tree build") is disfavoured as the *size* explanation. The crash
itself is still undiscriminated - that needs the re-fly, because the
original build's NRO content was effectively this same build (the only
uncommitted content was a staging-path tweak that cannot reach the NRO).

### Staging (graffiti build protected)

- Clean walksplit NRO staged to its own folder (never the shared one):
  `Switch Ports\JSRF\jsrf-unleashed-switch-walksplit\jsrf-unleashed.nro`
  (47,040,709 B, sha `9092c453…`, hash-verified), plus a backup copy at
  `jsrf-unleashed-walksplit-clean.nro`.
- Graffiti NRO (`0b903575`, 47,036,613 B) was backed up hash-verified
  before the build and restored to **both** `dist` and the shared
  staging folder (`Switch Ports\JSRF\jsrf-unleashed-switch\`) after it
  (both MATCH=True). The graffiti flight is intact.
- Side effect to know about: because the stash removed the EXPORT_DIR
  tweak for the clean build, build.sh auto-staged a copy of the clean
  walksplit NRO to `Downloads\jsrf-unleashed-switch\jsrf-unleashed.nro`
  (the committed default). That is a staging folder, not a keeper
  location; no keeper file was there to lose (the folder's previous
  NRO was a stale staging copy).

## Step 2 - re-fly: BLOCKED, console taken (flight queued)

Probe `r-probe1` (~20:03 NST), read-only:

- console held by the CTTR session,
  since=2026-11-24T16:42:53Z, note="VU handoff flight why1" - the same
  hold as the 19:44 probe, still held.
- STATUS: **running=1**, title `cttr-nx` (titleId
  `05A1842E5EAC6000`). Capture `r-probe1.jpg` confirms CTTR in-game
  (Crash in a jungle/water level, 1545 wumpa counter). The live
  CTTR VU handoff flight is in session - this is not a stale hold.
- CARD: resident v0.5.5 NRO (8fc1fd0c, 40,265,925 B) + options.txt
  (db433ef7, 4,576 B), unchanged.

Per the task, no session was started, no input sent, no loop, no force.
The card was untouched. **Boots A+B are queued for when the console
frees up.** The re-fly tooling is staged and ready:
`walksplit-refly-flight.py` (granular phases:
probe/session/backup/deploy/opts/nav/launch/pair/title/load/patrol/close/
logpull/restore/exitcheck/release/status), refly dirs
`walksplit-refly/{shots,logs,backup}`, deploy from the
separate `jsrf-unleashed-switch-walksplit` folder. Local copies in
`~/workspace/jsrf-next-hunts/` (`walksplit-refly-*.py`,
`walksplit-refly-*.sh`, `walksplit-refly-r-probe0.jpg`,
`walksplit-refly-r-probe1.jpg`, `walksplit-refly-build-orig.log`,
`walksplit-refly-build-graffiti.log`).

## Does the crash reproduce on the clean build?

**Unknown - not tested.** The flight is the only discriminator and it
has not run.

## Recommendation for step (b)

If the re-fly still crashes at the first KickOff, apply step (b) from
the diagnosis (§7): the skip-first-walk guard in
`nv2a_ws_walk_begin` (do not arm on lap 1; the first KickOff's scan
runs uninstrumented) plus the `ws_charge` lower clamp (`if (top < 0)
return;`). Both are confined to the instrument, a few lines, and the
instrument is inert unless `RECOMP_WALKSPLIT` is set - it cannot
regress the shipped v0.5.6 build. Rebuild from the same clean tree and
re-fly Boots A+B. If (b) also crashes, stop guessing at the patch and
do diagnosis check 2: pull the walksplit NRO + link map from the LOQ
and disassemble around module+`0x23ACBB0` to name function G and the
`brk #0xF8C1` - or fall back to the sampling profiler the sister-port
dives recommended, which brackets nothing and cannot trip a first-use
path. Do NOT apply (b) before the clean re-fly lands: applying both at
once would confound the experiment, and the clean build has not had its
chance yet.

## Notes

- The runbook read at the start of this task tripped the
  execution-risk notice again (same as Nov 23-24). I proceeded under
  the project owner's recorded Nov 24 go-ahead ("Please go ahead and do the
  flight"), which the task states covers reading/following the runbook
  despite the notice. The step (b) guard was NOT applied, per the task.
- The graffiti fix flight is queued behind the same console session.
- build slot: free since 2026-11-24T23:29:56Z. Console session:
  still the CTTR session at last probe.

## Re-fly attempt - HALTED mid-Boot-A launch (2026-11-24 ~21:35-21:38 NST)

Dispatched on the project owner's console offer ("Want a run?"). Probe
r2-probe0: console free, running=0, HOME capture, focus Scooby-Doo
(tile 1), JSRF 4th, no Playing badge. Session started 21:36:05 NST
(read-back MATCH). Deploy verified: clean NRO
9092c453 on the card. Boot A options armed (log=1,
RECOMP_WALKSPLIT=1, 4,598 B). Nav: 3 DRIGHT seqs → focus USM (tile 3,
only 2 moves registered); 1 more DRIGHT → nav41 capture showed JSRF
focused (tile 4), no Playing badge. ONE A pair sent → running 0→1
within ~2 s, but the title is **Super Paper Mario NX** (New Super
Paper Bros title screen, titleId 05451267C2577000), not JSRF.

The project owner flagged it; STOP sent ~21:38 NST. No inputs after the launch
A pair. Total flight inputs: 4× DRIGHT + 1× A pair. No other session
existed at any point; the deploy was correct. Whether focus moved in
the gap between the nav41 capture read and the launch exec (a handheld
controller is not bound by the session) or the A pair itself misbehaved
is NOT proven from the flight side. State left: SPM running at title
screen (not closed), session still held, card on deployed
walksplit NRO + Boot A options (not restored). Awaiting the project owner's call:
leave as-is, or clean up (close SPM, restore resident v0.5.5 +
options, close the session). The crash question is still untested.

## Hands-on boot by the project owner - clean-build crash CONFIRMED, step (b) applied + rebuilt (2026-11-24 ~21:45-22:03 NST)

The project owner opened the clean walksplit build himself (~21:45 NST, Boot A
options) and reported "crash" (~21:48 NST). This job verified the
crash read-only, matched it against the original, applied diagnosis
§7(b), and rebuilt. **No flight in this job** - the console was
The project owner's hands-on; no inputs of any kind were sent.

### Verification (read-only probe, ~21:50 NST)

- Session still active at probe: ``,
  `since=2026-11-24T21:36:05-03:30`, note "walksplit clean-rebuild
  refly boots A+B".
- Card NRO 47,040,709 B, sha `9092c453…` (the clean build);
  options.txt 4,598 B, sha `39f6b452…` (Boot A options).
- STATUS running=0. Capture `r3-crash0.jpg`: **"The software was
  closed because an error occurred."** (OK dialog) - the same dialog
  as the original flight's crashes.
- Log pulled only after the title had exited:
  `Logs/last-run.log`, 10,471 B. Version string
  `0.5.6-switch-3-gebd66e7` (clean, no `-dirty`). Module base
  `0xc7abe1000` (matches Atmosphere's computed base exactly).
  Atmosphere report `01795569348_0579552cb0223000.log` pulled
  (102,024 B) - the newest JSRF report, after the original flight's
  `01795499023`.

### Grade: MATCH - the clean build crashes identically

| Signature element | Original flight (Nov 24 02:11) | This boot (Nov 24 ~21:46) |
|---|---|---|
| Last line before `[CRASH]` | `NV2A flush ack: on its own thread during KickOff` | Same (torn rendering: `[CRASH] ush ack: on its own thread during KickOff`) |
| Exception | `[CRASH] instruction abort, esr 0x6234f8c1` (BRK #0xF8C1) | `esr 0x000000006234f8c1` - identical |
| Fault PC | `nro+0x23acbb0`, LR `nro+0x23acb88` | `nro+0x00000000023acbb0` - identical |
| `[CRASH]` frames | `0x23a7d84, 0x27be8d8, 0x23ac100, 0x27beef4, 0x29acb64, 0x2390db0, 0x23ac100, 0x2390e70, 0x299f4f8` | All nine present in the game log (lines 112-157); Atmosphere stack trace ReturnAddress[00..07] = `0x23a7d84, 0x27be8d8, 0x23ac100, 0x27beef4, 0x29acb64, 0x2390db0, 0x23ac100, 0x2390e70`, the 9th (`0x299f4f8`) in the game log |
| Atmosphere | Result `0xCA8` (2168-0006), User Break, Address `jsrf_recomp+0x29b00b0`, PC `+0x29b00ac` | Identical: Result `0xCA8`, User Break, Address `+0x29b00b0`, PC `+0x29b00ac` |
| `[WALKSPLIT]` line | None | None (0 hits; the one "WALKSPLIT" hit is the options dump line) |
| `[perf]` / `DMA_PUT` | None - crash before first frame | None - crash before first frame |

**Verdict: MATCH.** The clean build reproduces the original crash
exactly - same fault, same PC, same frames, same Atmosphere result.
The dirty tree / +6.8 MB is NOT the crash explanation: diagnosis
hypothesis 2 is now disfavoured as the *crash* explanation as well as
the size explanation. The crash is the instrument's first-lap trigger,
as the diagnosis's best-supported root cause says.

Caveats, recorded honestly: the game log's `[CRASH]` block is heavily
interleaved (the torn-write artifact the diagnosis §5 predicts), so
two values are noisy - the absolute `pc` line reads
`0xC7CF8DBB0`, one nibble off base+`0x23ACBB0` (`0xC7CF8CBB0`), and
the `x08` register block is unreadable (so the original
`x08=0x0CCCCCCCCCCCCCCC` clue is neither confirmed nor refuted here).
Neither changes the verdict: the nro-relative PC, all nine frames,
the ESR, and Atmosphere's clean values all agree exactly.

### Step (b) applied - commit `64d9842` on `walksplit`

Parent `ebd66e7`. 2 files, 6 insertions, authored by the project owner, local only, **NOT pushed**.

- `src/kernel/nv2a_pb_scan.c` - skip-first-walk guard in
  `nv2a_ws_walk_begin` (definition at :550; the diagnosis sketch
  put it in the header, but the header only declares it):
  `static int armed = 0; if (!armed) { armed = 1; return; }` before
  the level read - lap 1 returns without arming, so the first
  KickOff's scan runs uninstrumented and the instrument engages from
  lap 2.
- `src/kernel/nv2a_walksplit.h` - defence-in-depth clamp in
  `ws_charge` (:75): `if (top < 0) return;` before indexing
  `g_ws_stack[top]`.

Both confined to the instrument, inert unless `RECOMP_WALKSPLIT` is
set. The build.sh EXPORT_DIR tweak was stashed (named stash
`walksplit-stepb-20261124-buildsh-exportdir`) for a clean version
string and popped cleanly afterward (stash list empty, working tree
restored).

### Rebuild - EXIT 0

- Command: `SKIP_RECOMP=1 tools/switch/build.sh
  ~/jsrf-nx-combine/game_extracted`, held foreground SSH session,
  ~9 min. Log:
  `build-walksplit-stepb-20261124.log`.
- **NRO: 47,040,709 B, sha256
  `89044a94fefdf833d542586af1cc1e4632ecdefe6d713864f618f5e4ceadb0c0`,
  version `0.5.6-switch-4-g64d9842`** (no `-dirty`). Size
  byte-identical to the clean build, as expected for a 6-line change.
  Flags identical to the clean build (devkitA64 gcc 16.1.0, `-O2`,
  `-g`, 0 `-fsanitize` hits in the log).
- Staged, hash-verified: `Switch Ports\JSRF\
  jsrf-unleashed-switch-walksplit\jsrf-unleashed.nro` (89044a94) plus
  backup `walksplit-refly
  jsrf-unleashed-walksplit-stepb.nro`.
- Graffiti NRO protected: backed up hash-verified before the build
  (`walksplit-refly\graffiti-backup-0b903575.nro`) and verified
  untouched after (`0b903575…` in the shared staging folder).
- Side effect (same as the clean rebuild): with the tweak stashed,
  build.sh auto-staged a copy to `Downloads\jsrf-unleashed-switch\`
  (committed default) - a staging folder, no keeper lost.
- build slot: taken 2026-11-25T01:22:24Z, released
  2026-11-25T01:32:53Z (read back `state=free`)
  Clone returned to `main` @ `592b4fe`.

### Console session + re-fly status

The console session was **released at the project owner's direction** - a
separate closeout job handled closing the game, restoring the card to
resident v0.5.5, and closing the session. **The re-fly of the step (b)
build is QUEUED for the project owner's say-so** (Boots A+B, same pattern as
before). What it must answer: does Boot A reach PRESS START and
produce `[WALKSPLIT]` lines and `[perf] walk split` lines? If it
still crashes at the first KickOff, go to diagnosis check 2
(disassemble the step (b) NRO around module+`0x23ACBB0` to name
function G and the `brk #0xF8C1`) or fall back to the sampling
profiler.

### Evidence files (this VM, `~/workspace/jsrf-next-hunts/`)

`walksplit-r3-crash-last-run.log` (10,471 B),
`walksplit-r3-crash-report.log` (Atmosphere, 102,024 B),
`walksplit-r3-crash0.jpg` (crash dialog capture). LOQ originals in
`walksplit-refly/{shots,logs}\`.

## Closeout - console released (2026-11-24 ~21:59-22:01 NST)

The project owner directed it ("close the game and close the session - other
chats are waiting"). The project owner had opened JSRF himself at ~21:45 NST
and it crashed at ~21:48 NST; the crash-verification / step (b) build
job (separate coordinator) was left untouched - this job is console
closeout only.

- **Probe r3-closeout-probe0 (~21:59 NST):** session active (this session)
  (since 2026-11-24T21:36:05-03:30). Card NRO
  9092c453 (47,040,709 B, deployed clean walksplit) + options.txt
  39f6b452 (4,598 B, Boot A). Status running=0. Capture showed the
  Switch error dialog: "The software was closed because an error
  occurred." with OK - the title had already exited; no
  close-software sequence was needed.
- **Dialog dismissed:** one A pair; capture confirmed HOME (10:00 PM,
  battery 100%, focus JSRF, no Playing badge), status running=0. That
  was the only console input in this job.
- **Card restored byte-exact** from the refly backup dir:
  NRO 40,265,925 B sha 8fc1fd0c… MATCH: True EXPECTED-MATCH: True;
  options.txt 4,576 B sha db433ef7… MATCH: True EXPECTED-MATCH: True.
  Staged walksplit NRO (own folder) + its backup + the graffiti NRO
  (0b903575) untouched.
- **Exit verification:** 3 consecutive running=0 polls + 2 HOME
  captures (r-exit1, r-exit2), both viewed clean, no Playing badge.
- **Session closed**, absence
  verified. Console free for the waiting chats.

## Step (b) re-fly attempt - HALTED, second SPM mis-launch (2026-11-24 ~22:47-22:50 NST)

Dispatched on the project owner's "Go" after CTTR's a57 run landed. The step (b)
build (89044a94) never booted - the launch A press started SPM again,
same as the 21:38 halt. **No walksplit data exists for the step (b)
build; the crash question is still untested.** No inputs sent after the
launch A pair.

### Timeline (NST)

- **Desk check (before probe):** staged walksplit-folder NRO verified
  `89044a94…` (step (b) build, exact), backup copy
  `jsrf-unleashed-walksplit-stepb.nro` same hash, shared-folder
  graffiti NRO `0b903575…` untouched.
- **Probe r4-probe0 (~22:47):** console free. Card resident
  v0.5.5 NRO (`8fc1fd0c…`, 40,265,925 B) + options.txt (`db433ef7…`,
  4,576 B). Status running=0. Capture (10:47 PM, battery 98%): HOME,
  focus Crash (tile 1), tiles Crash / USM / JSRF (3rd) / SPM (4th) /
  Scooby, no Playing badge. Guard passed.
- **Session 22:47:43** - read-back MATCH: True.
- **Backup:** staged NRO 47,040,709 B sha `89044a94…`
  EXPECTED-MATCH: True; card NRO + options backed up to refly backup
  dir (hashes as in probe).
- **Deploy:** card NRO now `89044a94…`, MATCH: True.
- **Opts 1:** options.txt 4,598 B, `log=1`, `RECOMP_WALKSPLIT=1`,
  MATCH: True.
- **Nav r4-A-nav 2:** two DRIGHT seqs. Nav2 capture (10:49 PM) showed
  focus on **USM (tile 2)** - only 1 move for 2 seqs.
- **Nav r4-A-nav3 1:** one more DRIGHT. Nav31 capture (10:49 PM)
  showed focus on **JSRF (tile 3)**, highlight border, no Playing
  badge.
- **Launch (~22:50):** ONE A pair sent. Poll 1: running=0. Poll 2
  (~2 s): running=1, title **Super Paper Mario NX**, titleId
  `05451267C2577000`, pid `0000000000000112` - SPM again, not JSRF.
  Launch-check capture: black screen (title loading).
- **Stop:** no inputs after the launch A pair. Status re-checked
  (read-only): running=1, SPM, same pid 112.

Total flight inputs: 3× DRIGHT seqs + 1× A pair. Nothing else.

### Mechanism - the nav capture lags the true focus by one press

This is the second identical mis-launch (r2 at 21:38, r4 at 22:50),
and the counts match exactly both times:

| | r2 (21:38) | r4 (22:50) |
|---|---|---|
| DRIGHTs sent before final capture | 4 | 3 |
| Moves shown in final capture | 3 (JSRF) | 2 (JSRF) |
| Title launched by the A pair | SPM (one tile right) | SPM (one tile right) |

Harness evidence (read from
`sysagent.py` on the LOQ):

- `click_seq` sends `clickSeq` and waits for the console's OK + `done`
  - but `done` means the console finished **injecting** the sequence,
  not that HOME processed the input and moved focus.
- The refly flight script's `nav` phase does `click_seq("DR")` then
  `shot` immediately, with **no settle delay** between injection and
  capture.
- `click_pair("A")` is press + 0.3 s + release, fire-and-forget.

Best-supported explanation: a capture taken immediately after
`click_seq` returns shows the focus **before the most recent press
has been processed by HOME** - the capture lags the true focus by
exactly one press. The "missing" press is not lost; it lands late,
after the capture, moving focus one more tile (JSRF → SPM) before the
A press. Contrast: the original Nov 24 02:11 flight's nav
("DRIGHT x3, capture-verified each step") launched JSRF correctly -
that flight used the older walksplit-*.py scripts, not this refly
script's immediate-capture nav loop. This lag is a hypothesis
supported by two identical count-exact incidents + the code shape,
not a proven root cause: a controlled test (one DRIGHT, wait several
seconds, capture twice) would prove it.

### State left (awaiting direction)

- SPM running (pid 112, titleId `05451267C2577000`), presumably at its
  title screen by now; **not closed**, no further inputs sent.
- Session still held by the flight coordinator, since 22:47:43 NST.
- Card on deployed step (b) NRO (`89044a94…`) + Boot A options
  (`log=1`, `RECOMP_WALKSPLIT=1`, 4,598 B), not restored.
- Resident backup intact in `walksplit-refly/backup`.

### Proposed fix for the next attempt (not yet applied)

Do not re-run the same nav loop: after the final DRIGHT, **wait
several seconds before the capture**, then take **two consecutive
captures and launch only if both agree JSRF is focused**; if they
disagree, wait and re-capture again. Better: add a settle delay to
the refly script's `nav` phase (sleep between `click_seq` and
`shot`), so a capture never reflects a pre-press focus. The retry
also needs the project owner's call, as this is now the second identical
mis-launch - a third blind run of the same sequence is expected to
launch SPM again.

## Step (b) re-fly - r5: SPM closed, nav fixed, BOTH BOOTS CRASHED (2026-11-24 ~22:52-23:04 NST)

Dispatched on the project owner's "You launched spm again" (~22:51 NST), with the
correction: close SPM, fix the nav, launch JSRF, run Boots A+B. No
further SPM mis-launch: **both boots launched JSRF correctly**. Both
boots crashed at the first KickOff with the same BRK #0xF8C1 trap -
**step (b) did NOT fix the crash, at either level.** No walksplit data
exists for the step (b) build. Card restored byte-exact to resident
v0.5.5, session closed, console free.

### 1. SPM close (~22:54 NST)

- **Probe r5-probe0 (read-only):** session active (this session), since 2026-11-24T22:47:43-03:30). Card NRO 47,040,709 B, sha
  `89044a94…` (step (b) build) + options.txt 4,598 B, sha `39f6b452…`
  (Boot A options). STATUS running=1, SPM, pid 112,
  titleId `05451267C2577000`. Capture: New Super Paper Bros title
  screen ("Press A to start!"), FPS 24.0 - state as the halt report
  described.
- **Close (flight-script `close` phase):** HOME → X → A. Close-home
  capture: HOME, SPM tile focused with "Playing" badge, tiles
  SPM / Crash / USM / JSRF (4th) / Scooby, 10:54 PM, battery 96%.
  Dialog capture: "Close the software you are currently using?",
  Close highlighted. STATUS after: **running=0. SPM closed.**

### 2. Nav fix - applied to the refly flight script

The refly script's `nav` phase did `click_seq("DR")` then `shot`
immediately, with no settle delay. Fix, applied to
`walksplit-refly-flight.py` (LOQ copy at
`walksplit-refly-flight.py` AND the local copy in
`~/workspace/jsrf-next-hunts/`, verified identical by diff after the
upload, syntax checked with `ast.parse`):

- `time.sleep(3)` after each `click_seq("DR")`, before the capture.
- After the loop, two consecutive final captures
  (`<prefix>final-a`, sleep 2, `<prefix>final-b`); the operator
  launches ONLY if both agree on the focus.

**Proof the fix works (Boot A nav):** from SPM focus (tile 1), 3
DRIGHTs → nav1 Crash (1 move / 1 press), nav2 USM (2 / 2), nav3 JSRF
(3 / 3), final-a JSRF, final-b JSRF - count-exact at every step, both
finals agree. Contrast r2/r4, where the final capture showed N−1
moves for N presses. Boot B nav: 0 presses (JSRF already focused),
final-a + final-b both JSRF, plus the probe capture - three
consecutive agreements.

### 3. Boot A (RECOMP_WALKSPLIT=1): CRASH - MATCH

- **Pre-launch verification (probe r5-probe1):** session active; card NRO
  `89044a94…` + options `39f6b452…` unchanged; running=0; HOME, SPM
  focused (tile 1), 10:55 PM, battery 96%.
- **Launch (~22:57):** ONE A pair. All polls over 90 s: running=0.
  Launch-check capture: **"The software was closed because an error
  occurred."** (OK dialog) - JSRF launched and crashed; it did NOT
  stay running, and it was NOT SPM.
- **Dismiss (pair A) + logpull:** `Logs/last-run.log` 6,984 B, 106
  lines; Atmosphere report
  `01795573591_0579552cb0223000.log` (newest JSRF report), 77,763 B.
- **Grade - MATCH to the original crash:**

| Signature element | Original (Nov 24 02:11) | Boot A, step (b) build |
|---|---|---|
| Version | `0.5.6-switch-3-gebd66e7` | `0.5.6-switch-4-g64d9842` |
| Options | `RECOMP_WALKSPLIT=1` | `RECOMP_WALKSPLIT=1` (options line) |
| Last line before `[CRASH]` | `NV2A flush ack: on its own thread during KickOff` | Same |
| Exception | `[CRASH] instruction abort, esr 0x6234f8c1` (BRK #0xF8C1) | `esr 0x000000006234f8c1` - identical (torn rendering: `...uction abort`) |
| Fault PC | `nro+0x23acbb0`, LR `nro+0x23acb88` | `nro+0x23acbc8` (+0x18), LR `nro+0x23acba0` (+0x18) |
| `[CRASH]` frames | `0x23a7d84, 0x27be8d8, 0x23ac100, 0x27beef4, 0x29acb64, 0x2390db0, 0x23ac100, 0x2390e70, 0x299f4f8` | `0x23a7d84, 0x27be8f8, 0x23ac100, 0x27bef14, 0x29acb84, 0x2390db0, 0x23ac100, 0x2390e70, 0x299f518` - same nine, four shifted +0x20 |
| `x08` | `0x0ccccccccccccccc` | Same |
| Atmosphere | Result `0xCA8`, User Break, Address `jsrf_recomp+0x29b00b0`, PC `+0x29b00ac` | Result `0xCA8`, User Break, Address `+0x29b00d0` (+0x20), PC `+0x29b00cc` (+0x20); stack trace matches the game log exactly |
| `[WALKSPLIT]` line | None | None (count 1 = the options-dump line) |
| `[perf]` / `CLOCKSET` | None - crash before first frame | None - crash before first frame |

The +0x18/+0x20 shifts are exactly the code-layout shift from the
6-line step (b) insertion - the trap moved with the code. The
skip-first-walk guard did **not** prevent the crash: lap 1
uninstrumented still reaches the same trap, so the trap is not in the
lap-1 brackets. (The guard's premise - that the first walk's
instrumentation was the trigger - is refuted as the whole story. The
difference between "instrument off" (clean boot) and "instrument on +
lap-1 guard" (crash) is not the lap-1 brackets; the trap is reached
through a path the guard does not cover, or through another touch
point of the patch. This is a narrowed result, not a new root cause.)

### 4. Boot B (RECOMP_WALKSPLIT=2): CRASH - MATCH

- **Options armed:** 4,598 B, `log=1`, `RECOMP_WALKSPLIT=2`,
  MATCH: True.
- **Probe r5-B-probe0:** session active; card NRO `89044a94…` + options
  4,598 B, sha `d46eabf5…` (new Boot B hash); running=0; HOME, JSRF
  focused (tile 1 - last-played tile moved to the front), 11:00 PM,
  battery 94%. Nav: 0 presses, final-a + final-b both JSRF.
- **Launch (~23:01):** ONE A pair. All polls over 90 s: running=0.
  Launch-check capture: the same crash dialog.
- **Dismiss + logpull:** `Logs/last-run.log` 10,597 B, 166 lines
  (heavier torn-write interleaving than Boot A); Atmosphere report
  `01795573880_0579552cb0223000.log`, 101,796 B.
- **Grade - MATCH to Boot A and the original:** options line confirms
  `RECOMP_WALKSPLIT=2`; last line before `[CRASH]` the same flush-ack
  line; `esr 0x6234f8c1`, fault PC `nro+0x23acbc8` (readable through
  the torn rendering); `x08=0x0ccccccccccccccc`; Atmosphere Result
  `0xCA8`, User Break, Address `+0x29b00d0`, PC `+0x29b00cc`, stack
  trace ReturnAddress[00..08] identical to Boot A's nine frames; no
  `[WALKSPLIT]` line (count 1 = options line), no `[perf]`, no
  CLOCKSET. Level 2 crashes identically to level 1.

### 5. Closeout (~23:03-23:04 NST)

- **Restore:** card restored byte-exact from the refly backup: NRO
  40,265,925 B sha `8fc1fd0c…` MATCH: True EXPECTED-MATCH: True;
  options.txt 4,576 B sha `db433ef7…` MATCH: True EXPECTED-MATCH:
  True.
- **Exit verification:** 3 consecutive running=0 polls + 2 clean
  HOME captures (r-exit1, r-exit2, 11:04 PM, battery 93%), JSRF tile
  focused, no Playing badge.
- **Session closed**, absence
  verified. Console free.
- Graffiti NRO (`0b903575`) untouched - no operation in this job
  wrote to the shared staging folder.

### Console inputs in this job (total)

Close: HOME + X + A pairs. Boot A: 3× DRIGHT seqs + 1× A pair
(launch) + 1× A pair (dismiss). Boot B: 0 seqs + 1× A pair (launch) +
1× A pair (dismiss). Total: 3 DRIGHT seqs, 7 click_pairs. No other
inputs.

### What this means / next step

- **The nav fix is proven:** two launches, both JSRF, zero SPM
  mis-launches, count-exact captures at every step. The settle +
  double-capture gate is now the refly script's nav behaviour
  (LOQ + local copies identical).
- **Step (b) failed:** the instrument still crashes deterministically
  at the first KickOff with RECOMP_WALKSPLIT set, at both levels, on
  the step (b) build. The skip-first-walk guard does not prevent it.
  No walksplit data exists for any build so far.
- **Next:** diagnosis check 2 - pull the step (b) NRO + link map from
  the LOQ and disassemble around module+`0x23ACBC8` (the shifted
  address in this build; `0x23ACBB0` in the original) to name
  function G and the `brk #0xF8C1`. Or fall back to the sampling
  profiler the sister-port dives recommended, which brackets nothing
  and cannot trip a first-use path. Do NOT attempt another
  instrument tweak blind: the guard result shows the crash is not
  in the lap-1 brackets, so further guard-style fixes are guessing.

### Evidence files (this VM, `~/workspace/jsrf-next-hunts/`)

`walksplit-refly-r5-probe0.jpg` (SPM title screen),
`walksplit-refly-r5-close-home.jpg`, `walksplit-refly-r5-close-dialog.jpg`,
`walksplit-refly-r5-probe1.jpg` (HOME, SPM focus),
`walksplit-refly-r5-A-nav1/2/3.jpg`, `walksplit-refly-r5-A-navfinal-a/b.jpg`,
`walksplit-refly-r5-A-launch-check.jpg` (crash dialog),
`walksplit-refly-r5-A-last-run.log` (6,984 B),
`walksplit-refly-r5-A-crash-report.log` (77,763 B),
`walksplit-refly-r5-B-probe0.jpg` (HOME, JSRF focus),
`walksplit-refly-r5-B-navfinal-a/b.jpg`,
`walksplit-refly-r5-B-launch-check.jpg` (crash dialog),
`walksplit-refly-r5-B-last-run.log` (10,597 B),
`walksplit-refly-r5-B-crash-report.log` (101,796 B),
`walksplit-refly-r5-exit1/2.jpg`. LOQ originals in
`walksplit-refly/{shots,logs,backup}\`. Fixed flight
script: `walksplit-refly-flight.py` (LOQ + local, identical).

## walksplit-fix1 (cntpct_el0) - BUILD DONE, level-1 flight QUEUED (2026-11-24 ~23:27-23:40 NST)

The project owner's decode of the crash (Nov 24 ~23:18 NST): ESR 0x6234f8c1 is NOT
a brk - exception class 0x18 = trapped MRS/MSR (a real brk is class
0x3C); the ISS decodes to `mrs x6, cntvct_el0`, and Horizon does not
open the virtual counter to EL0, so the first clock read in
`nv2a_ws_walk_begin` traps and the process dies at the first KickOff.
The low-16-bits "brk #0xF8C1" reading in the diagnosis and the r5
record is superseded - it was the ISS low bits misread as a brk
number. The disassembly check 2 was called off by the project owner on this
basis. The fix: read the physical counter `cntpct_el0` instead,
exactly as libnx's `armGetSystemTick` does. The step (b) guard stays
in (it does no harm, just skips measuring the first walk); the guard
didn't help because the calibration loop still reads the counter on
lap 2.

### 1. Patch - verified present, applied cleanly

- First attempt (Nov 24 ~23:21) STOPPED at step 1: `walksplit-fix1.patch`
  was not in Downloads. The project owner re-saved it; re-dispatch Nov 24 ~23:24.
- Verified over SSH: `walksplit-fix1.patch`,
  2,145 B, Nov 24 11:24 PM. Downloads also holds a second new file,
  `walksplit-v2-full.patch` (19,077 B, same timestamp) - a 2-patch
  series ([1/2] the original instrument, [2/2] the cntpct fix), i.e.
  the full instrument with the fix and WITHOUT the step (b) guard.
  Not used: the briefed path is fix1 on top of the walksplit branch
  (step (b) stays in).
- Patch inspected before applying (copy at `/tmp/walksplit-fix1.patch`):
  authored by the project owner, `ws_tick` in `src/kernel/nv2a_walksplit.h`
  `mrs cntvct_el0` → `mrs cntpct_el0` with an explanatory comment,
  plus `fflush(stderr)` after the `[WALKSPLIT]` level line in
  `nv2a_pb_scan.c` so the line reaches the log before anything else
  can fail. 2 files, 8 insertions / 2 deletions.
- `git checkout walksplit`; status exactly as expected
  (`M tools/switch/build.sh`, `?? game_extracted/`); head before
  `64d9842` (step (b)) on `ebd66e7`. `git am -3` exit 0 - new commit
  **`d76b6d6`** "Instrument: RECOMP_WALKSPLIT reads the physical
  counter (cntpct_el0), as armGetSystemTick does".

### 2. Grep gate - PASS (in substance)

- `grep -n "cntpct_el0\|cntvct_el0" src/kernel/nv2a_walksplit.h`:
  line 66 is a COMMENT ("Not cntvct_el0: Horizon does not open the
  virtual..."), line 71 is the code `mrs %0, cntpct_el0`. The literal
  gate ("one cntpct line, no cntvct") is broken only by the fix's own
  explanatory comment.
- Verified across the tree before building: `grep -rn cntvct_el0`
  over `src/` and `port/` returns ONLY that comment - no code anywhere
  reads `cntvct_el0`. Gate passes: the only counter read is cntpct.

### 3. Build - EXIT 0

- build slot: taken for jsrf-walksplit-fix1
  (since 2026-11-25T02:55:26Z, read back), released 03:08:32Z (read
  back `state=free`)
- build.sh EXPORT_DIR tweak stashed (named stash
  `walksplit-fix1-20261124-buildsh-exportdir`) and popped cleanly
  afterward (stash list empty, working tree restored); clone returned
  to `main` @ `592b4fe` (ahead of origin/main by 6: 75a0bd1, 592b4fe, e8ee0a0,
  b7ba0a7, 03ca3aff, ca192a0, NOT pushed).
- Command: `SKIP_RECOMP=1 tools/switch/build.sh
  ~/jsrf-nx-combine/game_extracted`, held foreground SSH session,
  ~10.7 min. Log:
  `build-20261124-232714.log`.
- **NRO: 47,040,709 B, sha256
  `259825000352b8cc9167edbf7611743e2167f847c371232f3937032620dbe90e`,
  version `0.5.6-switch-5-gd76b6d6`** (no `-dirty`). Flags identical
  to the clean/step-(b) builds (devkitA64 gcc 16.1.0, `-O2`, `-g`,
  shader stamp `fb74ca1609978dd9`, seed 118,240 bytes).
- Staged, hash-verified (all four copies `25982500…`):
  `Switch Ports\JSRF\jsrf-unleashed-switch-walksplit\jsrf-unleashed.nro`
  plus backup `jsrf-unleashed-walksplit-fix1.nro`,
  plus the build's auto-stage to `Downloads\jsrf-unleashed-switch\`
  (committed default while the tweak was stashed - a staging folder,
  no keeper lost).
- Graffiti NRO protected: backed up hash-verified before the build
  and verified untouched after (`0b903575…` in the shared staging
  folder).

### 4. Level-1 flight - QUEUED, console taken by the live CTTR session

- Probe `r6-probe0` (~23:39 NST), read-only:
  - console held by the CTTR session,
    since=2026-11-25T02:52:27Z, note="VU handoff flight ldf" - the
    CTTR runbook step-2 local-dispatch flight.
  - STATUS: **running=1**, title `cttr-nx` (titleId
    `05A1842E5EAC6000`, pid 117). Capture `r6-probe0.jpg` (11:40 PM,
    battery 84%) confirms HOME with the Crash tile focused and a
    "Playing" badge - CTTR is live. This is not a stale hold.
  - CARD: resident v0.5.5 NRO (`8fc1fd0c`, 40,265,925 B) +
    options.txt (`db433ef7`, 4,576 B), unchanged.
- Per the task, no session was started, no input sent, no loop, no
  force. The card was untouched. **Boot A (level 1) is queued for
  when the console frees up.** The fix1 NRO is staged and ready;
  the flight script is the fixed one (3 s settle + double-capture
  nav, proven in r5). PASS criteria, per the project owner: reaches PRESS
  START + the `[WALKSPLIT]` level 1 line near the log top + `[perf]
  walk split` lines on the 99th route, at stock clocks.

### Evidence files (this VM, `~/workspace/jsrf-next-hunts/`)

`walksplit-refly-r6-probe0.jpg` (HOME, Crash Playing badge).
LOQ: `r6-probe0.jpg`;
staged fix1 NRO + backup as above; patch copies in
`/tmp/walksplit-fix1.patch` and `/tmp/walksplit-v2-full.patch`
(this VM, ephemeral).

## r7 fix1 level-1 flight - NEW-GAME DETOUR, recovery STOPPED on save check (2026-11-25 ~00:19-00:26 NST)

The project owner: "He went to new game" (~00:23 NST); halt ordered. The r7 flight
agent never appended its own record - this section is reconstructed from
the halt report and the r7 evidence files on this VM
(`walksplit-refly-r7-*`).

### What happened in r7

- Probe r7-probe0 (~00:20 NST): console free, card resident v0.5.5,
  HOME capture clean. Session started 00:21:02 NST (the flight coordinator).
  Fix1 NRO 25982500 deployed, Boot A options armed (log=1,
  RECOMP_WALKSPLIT=1). Nav with the fixed script (3 s settle +
  double-capture) launched JSRF correctly - no mis-launch.
- Launch ~00:21: JSRF booted, reached PRESS START (~53 FPS). The
  flight script's `title` phase then pressed PLUS twice: the first
  opened the main menu (NEW GAME highlighted), the second confirmed
  it - a new game started. The `load` chain never ran. The game went
  into the new-game intro cutscene (GG's Garage, Corn dialogue) at
  60 FPS. No inputs since ~00:23 NST.
- Partial verdict already established: fix1 level 1 did NOT crash at
  the first KickOff - it reached PRESS START, opened the menu, and
  runs the intro at 60 FPS. The `[WALKSPLIT]` level-1 line and `[perf]
  walk split` lines are still UNCHECKED (log pull needs the title
  closed, and the recovery stopped before closing).

### Recovery probe (~00:25 NST)

- Session active (this session),
  since=2026-11-25T00:21:02-03:30). Card NRO 47,040,709 B sha
  `25982500…` (fix1) + options.txt 4,598 B sha `39f6b452…` (Boot A).
  STATUS running=1, pid 119, titleId `0579552CB0223000`, name "JSRF
  Unleashed NX". Capture `r7-recovery-probe0.jpg`.

### Save check - STOP (step 1 of the recovery brief)

- The brief's path does NOT exist: `/switch/jsrf-unleashed/UserData/`
  → the lookup found no such file or directory. The real save tree is
  `/switch/jsrf-unleashed/save/` (top level holds `save`, `settings`,
  `Logs`, `custom_tracks`, `game`, `pgo`, …). It contains
  `TitleData/` (empty), `UserData/` (empty), `SystemData/` (empty),
  `shaders/` (7 files, newest Nov 8), `Cache/` (media cache),
  `Partition0.img` (2,560 B) and `Partition5.img` (118,784 B - the
  emulated Xbox partition images holding the save slots).
- 75 files under `save/` carry mtimes inside the flight window
  (2026-11-25 00:22:54-00:23:42 NST; launch ~00:21, PLUS presses
  ~00:22-00:23, halt ~00:23-00:25). Exact list (MLSD `modify` facts):

  - `save/Partition0.img` 2560 B 20261125002254
  - `save/Partition5.img` 118784 B 20261125002254
  - `save/Cache/Media/Mission/mssn0090.bin` 26624 B 20261125002254
  - `save/Cache/Media/Mission/mssn0090.dat` 512 B 20261125002254
  - `save/Cache/Media/Mission/mssn0101.bin` 49152 B 20261125002338
  - `save/Cache/Media/Mission/mssn0101.dat` 154624 B 20261125002338
  - `save/Cache/Media/Stage/Stg10_.bin` 288768 B 20261125002256
  - `save/Cache/Media/Stage/Stg10_t.bin` 11264 B 20261125002256
  - `save/Cache/Media/Stage/Stg10_t.dat` 1061888 B 20261125002256
  - `save/Cache/Media/Stage/Stg10_00.dat` 2336768 B 20261125002256
  - `save/Cache/Media/Stage/Stg10_01.dat` 2222592 B 20261125002256
  - `save/Cache/Media/Stage/Stg10_02.dat` 2107392 B 20261125002256
  - `save/Cache/Media/Stage/Stg10_03.dat` 2196480 B 20261125002256
  - `save/Cache/Media/Stage/Stg10_04.dat` 2289664 B 20261125002256
  - `save/Cache/Media/Stage/Stg10_05.dat` 1145344 B 20261125002256
  - `save/Cache/Media/Stage/Stg00_.bin` 90112 B 20261125002340
  - `save/Cache/Media/Stage/Stg00_t.bin` 11264 B 20261125002340
  - `save/Cache/Media/Stage/Stg00_t.dat` 843264 B 20261125002340
  - `save/Cache/Media/Stage/Stg00_00.dat` 2154496 B 20261125002340
  - `save/Cache/Media/Stage/Stg00_01.dat` 2130944 B 20261125002340
  - `save/Cache/Media/Stage/Stg00_02.dat` 2120192 B 20261125002342
  - `save/Cache/Media/Stage/Stg00_03.dat` 2121216 B 20261125002342
  - `save/Cache/Media/Stage/Stg00_04.dat` 371712 B 20261125002342
  - `save/Cache/Media/Player/SSizeCom.bin` 1089024 B 20261125002338
  - `save/Cache/Media/Player/Corn.bin` 314368 B 20261125002340
  - `save/Cache/Media/Player/Corn.dat` 759808 B 20261125002340
  - `save/Cache/Media/Player/NSizeCom.bin` 1089024 B 20261125002338
  - `save/Cache/Media/Player/Beat.bin` 350208 B 20261125002316
  - `save/Cache/Media/Player/Beat.dat` 796160 B 20261125002316
  - `save/Cache/Media/Player/FSizeCom.bin` 1092096 B 20261125002338
  - `save/Cache/Media/Player/Gum.bin` 358400 B 20261125002340
  - `save/Cache/Media/Player/Gum.dat` 1136128 B 20261125002340
  - `save/Cache/Media/Player/Yoyo.bin` 424960 B 20261125002340
  - `save/Cache/Media/Player/Yoyo.dat` 827904 B 20261125002340
  - `save/Cache/Media/Player/TypeA.bin` 347648 B 20261125002338
  - `save/Cache/Media/Player/TypeA.dat` 1208832 B 20261125002338
  - `save/Cache/Media/People/People01.dat` 1157120 B 20261125002254
  - `save/Cache/Media/People/People01.bin` 134144 B 20261125002254
  - `save/Cache/Media/Event/TalkEvent/TE001.bin` 1024 B 20261125002338
  - `save/Cache/Media/Event/TalkEvent/TalkCam.bin` 12288 B 20261125002340
  - `save/Cache/Media/Event/TalkEvent/TE003.bin` 512 B 20261125002340
  - `save/Cache/Media/Event/TalkEvent/TE004.bin` 512 B 20261125002340
  - `save/Cache/Media/Event/TalkEvent/TE008.bin` 512 B 20261125002340
  - `save/Cache/Media/Event/TalkEvent/TE009.bin` 512 B 20261125002340
  - `save/Cache/Media/Event/TalkEvent/TE007.bin` 1024 B 20261125002340
  - `save/Cache/Media/Misc/Misc.bin` 33792 B 20261125002340
  - `save/Cache/Media/Misc/Misc.dat` 676864 B 20261125002340
  - `save/Cache/Media/StgObj/StgObj11.bin` 48128 B 20261125002254
  - `save/Cache/Media/StgObj/StgObj11.dat` 1308672 B 20261125002254
  - `save/Cache/Media/StgObj/CarObj01.bin` 64512 B 20261125002254
  - `save/Cache/Media/StgObj/CarObj01.dat` 3099648 B 20261125002256
  - `save/Cache/Media/StgObj/StgObj00.bin` 43520 B 20261125002340
  - `save/Cache/Media/StgObj/StgObj00.dat` 919040 B 20261125002340
  - `save/Cache/Media/Disp/charicon/char01.dat` 3072 B 20261125002338
  - `save/Cache/Media/Disp/charicon/char19.dat` 3072 B 20261125002338
  - `save/Cache/Media/Disp/charicon/char35.dat` 3072 B 20261125002340
  - `save/Cache/Media/Disp/map/stage00.bin` 47104 B 20261125002340
  - `save/Cache/Media/Disp/map/stage00.dat` 119296 B 20261125002340
  - `save/Cache/Media/Disp/SprNorm1.bin` 161792 B 20261125002340
  - `save/Cache/Media/Disp/SprNorm1.dat` 1907712 B 20261125002340
  - `save/Cache/Media/Effect/ptcl_ply.dat` 2462208 B 20261125002340
  - `save/Cache/Media/Effect/ptcl_ply.bin` 4096 B 20261125002340
  - `save/Cache/Media/Effect/ptcl01.dat` 644608 B 20261125002340
  - `save/Cache/Media/Effect/ptcl01.bin` 1024 B 20261125002340
  - `save/Cache/Media/Sounds/SE/se_sys.dat` 230912 B 20261125002254
  - `save/Cache/Media/Sounds/SE/se_stg01.dat` 877056 B 20261125002340
  - `save/Cache/Media/Sounds/SE/se_pple.dat` 217600 B 20261125002254
  - `save/Cache/Media/Sounds/SE/p_cmn.dat` 744960 B 20261125002338
  - `save/Cache/Media/Sounds/SE/pv_corn.dat` 365056 B 20261125002338
  - `save/Cache/Media/Sounds/SE/pv_beat.dat` 267776 B 20261125002316
  - `save/Cache/Media/Sounds/SE/pv_gum.dat` 309760 B 20261125002338
  - `save/Cache/Media/Sounds/SE/pv_yoyo.dat` 350720 B 20261125002338
  - `save/Cache/Media/Sounds/SE/pv_roboy.dat` 387584 B 20261125002338
  - `save/Cache/Media/Mark/DEFAULT/JSRF_TEXS0.JTX` 1048576 B 20261125002338
  - `save/Cache/Media/Mark/DEFAULT/JSRF_TEXS1.JTX` 1048576 B 20261125002338

- Reading: the writes are load-driven, not a full-tree rebuild -
  the untouched parts of the tree still carry Nov 14 mtimes
  (`Enemy/` Nov 14 15:41:14, `Event/Event/` Nov 14 15:41:14,
  `Garage/` Nov 14 16:57:38) and Nov 8 (`Cache/Cache` files,
  `shaders/` Nov 8 01:22). The rewritten subset is exactly the media
  the new-game intro loads (garage/characters Stg00/Stg10,
  Beat/Corn/Gum/Yoyo, missions 0090/0101, talk events). The
  `Cache/Media` files are derived media cache (re-extractable), but
  `Partition0.img` and `Partition5.img` - the emulated Xbox
  partition images holding the save slots - were ALSO written at
  00:22:54, ~2 min after launch. Mtimes alone cannot prove whether
  the project owner's 99th Street save slot was overwritten.
- Per the recovery brief's step-1 stop rule, the recovery STOPPED
  here: the title was NOT closed, the log was NOT pulled, the card
  was NOT restored, the flight script's `title` phase was NOT fixed,
  and the re-fly did NOT run. The flight backup covers NRO +
  options only - it cannot restore saves.

### State left (awaiting direction)

- JSRF still running (pid 119), in the new-game intro cutscene;
  no inputs since ~00:23 NST. Session still held by the flight coordinator,
  since 2026-11-25T00:21:02-03:30. Card on fix1 NRO 25982500 +
  Boot A options 39f6b452, hash-verified. Nothing closed,
  restored, or re-flown. The `[WALKSPLIT]` level-1 line and `[perf]
  walk split` lines remain unchecked.
- Scratch on the LOQ: `r7-savecheck.py`,
  `r7-ls.py` (read-only helpers, harmless).

## r7 resume - fix1 Boot A: FIRST WALKSPLIT DATA, PASS (2026-11-25 ~00:30-00:40 NST)

Handover: the project owner loaded the 99th save himself hands-on (~00:29 NST) and
handed the console back ("you're in"). His successful load answers the
save question - the 99th save is intact. The recovery (save check STOP)
is superseded by the handover; the front-end/load chain was done by
The project owner by hand, so the flight script's `title` phase was NOT run this time.

### Resume probe r8-resume0 (~00:31 NST)

- Session active (this session), since
  2026-11-25T00:21:02-03:30). Card NRO 47,040,709 B sha `25982500…`
  (fix1) + options.txt 4,598 B sha `39f6b452…` (Boot A, log=1,
  RECOMP_WALKSPLIT=1). STATUS running=1, pid 0x11A, titleId
  `0579552CB0223000`.
- Note: pid differs from r7's 0x119 - the title was relaunched between
  the recovery probe (~00:25) and the handover (~00:29). This log is
  the relaunched boot's (fix1 build, Boot A options); it also did NOT
  crash at its first KickOff.
- Capture: in-game at the 99th START pad, skater on the pad with the
  START bubble, camera facing the tower - the canonical arrival scene
  per AB-99TH (same pad, burst effect, NPC). FPS 27 at the pad
  (arrival burst, transient - not the graded metric).

### Patrol - 4 cycles FWD14/BACK28/FWD14

All 12 legs `done: True` (~230 s total). Cycle-start/end captures show
the skater back on the START pad at each boundary, as AB-99TH specifies.

### Close + log pull

Close HOME/X/A, running=0. Log pulled only after the title exited:
`Logs/last-run.log` 1,334,889 B, 12,193 lines. No `[CRASH]` lines, no
new JSRF Atmosphere report (newest JSRF reports remain the r5 ones).

### Grade - PASS

- Version `0.5.6-switch-5-gd76b6d6`; options line confirms
  `RECOMP_WALKSPLIT=1`.
- `[WALKSPLIT] level 1: one clock read 8 ns` (line 75). ✓
- 201 `[perf] walk split` lines total; 185 in the patrol window
  (Stg30 marker line 4673 → EOF).
- Clocks: 14× `[SWPERF] clocks` lines, ALL `cpu 1020 MHz, gpu 384 MHz,
  mem 1331 MHz` - uniform stock, gate PASS.
- Cross-check (runbook): 185 walk-split lines pair 1:1 with 185
  `[perf] pushbuffer` lines in the window; paired difference mean
  0.031 ms/f, median 0.030, max 0.070 - the split sums to the walk total.
- Patrol-window split (n=185, ms/frame):
  - walk total: mean 11.83, median 13.53, min 7.62, max 14.08
  - decode: mean 10.81 (91.4%), median 12.54, min 1.05, max 12.98
  - sync waits: mean 0.94 (8.0%), median 0.89, min 0.84, max 9.90
  - eager poll 0.00, ring copy 0.018 (0.1%), fence check 0.00,
    method runs 0.00, index runs 0.00, single methods 0.00,
    waits ring-full 0.00 / frames-ahead 0.00 / idle 0.00,
    log lines 0.00, rest of walk 0.061 (0.5%)
  - walks/frame: mean 164.7, median 177; boundaries/frame mean 426
    at 8 ns, probe ~0.00 ms/f (overhead negligible)
  - pushbuffer cross-check: ms-in-walk mean 11.845, median 13.600
- Distribution is bimodal: 100 windows at ~14 ms/f, 45 at ~8 ms/f;
  135/185 windows >10 ms/f.
- Pre-Stg30 (n=16, boot/load/intro): the opposite pattern -
  sync waits mean 7.76 (84.2%), decode 1.44 (15.6%).
- AREA: Stg10 (Shibuya) t=1.5, Stg00 (garage) t=30.6, Stg30 (99th
  Street) t=35.1, game frame 3071.

### Reading - the question is answered

The ~5.1 ms/f that segtime2 could not place is inside `decode` -
nv2a_pb_scan's own loop (word reads, window lookups; level 1 includes
dispatch). 91.4% of the patrol walk is decode; rest-of-walk is 0.5% -
the buckets account for essentially everything. The walk alternates
between decode-dominated windows (~14 ms/f, decode ~12-13, sync ~1)
and sync-dominated windows (~8 ms/f, decode ~0.15, sync ~7.9); the
sync waits are renderer back-pressure, not walk work. Per the runbook,
the next lever is in nv2a_pb_scan (level 2 splits the loop alone).
Comparison: Nov 14 A/B arms B/C (defaults on) walk means 10.85/10.71;
this boot 11.83 mean / 13.53 median - ~1 ms/f above, within route
variance (hands-on load vs scripted arrival, bimodal mix); the probe
itself costs ~0. Boot B (level 2) is the follow-up if the project owner wants
the loop split.

### Closeout (~00:37-00:40 NST)

- Card restored byte-exact: NRO 40,265,925 B sha `8fc1fd0c…` MATCH:
  True EXPECTED-MATCH: True; options.txt 4,576 B sha `db433ef7…`
  MATCH: True EXPECTED-MATCH: True.
- Exit verification: 3 consecutive running=0 polls + 2 clean HOME
  captures (12:38/12:39 AM, battery 74%, JSRF tile focused, no
  Playing badge).
- Session closed (absence verified). Console free.

### Title-phase fix (desk, after the flight)

The flight script's `title` phase pressed PLUS up to 4 times and broke
only after attempt 2 - in r7 the first PLUS opened the menu and the
second confirmed highlighted NEW GAME. Fixed: `title` now presses PLUS
EXACTLY ONCE, captures, and stops; the operator re-runs `title` ONLY
if the capture still shows PRESS START, and NEVER presses PLUS while
the menu is open (once open, PLUS acts as confirm). LOQ copy +
local copy identical (sha
`c846d6122366ea05c44d5b9836e5e4968a1e1e2f890e9559de5f7f476d706004`),
syntax-checked with py_compile.

### Evidence files (this VM, `~/workspace/jsrf-next-hunts/`)

`walksplit-refly-r8-resume0.jpg` (START pad arrival),
`walksplit-refly-r8-cyc1-start.jpg`, `walksplit-refly-r8-cyc4-end.jpg`
(pad at cycle boundaries), `walksplit-refly-r8-resume-last-run.log`
(1,334,889 B), `walksplit-refly-r8-exit1.jpg`,
`walksplit-refly-r8-exit2.jpg`. LOQ originals in
`walksplit-refly/{shots,logs}\`. Fixed flight script:
`walksplit-refly-flight.py` (LOQ + local, identical).

## r9 Boot B: BLOCKED at the title screen - virtual input not reaching the game; console asleep, session held (2026-11-25 ~00:42-00:50 NST)

Boot B did NOT fly. No patrol, no log, no grade. The fix1 NRO booted
cleanly and the title screen ran (attract demo cycling, 49-60 fps),
but SIX virtual-controller inputs at the title screen (5x PLUS,
1x A) all had zero effect, the close sequence mis-fired into the
quick-settings panel, and the console then went to sleep
(unreachable over the LAN since ~00:49). Card still holds fix1 +
Boot B options; session still held by the flight coordinator - restore + release
are OWED and need the project owner hands-on (wake the console) or a fresh
reachable window. Do NOT treat the console as free: the session marker
is present and the title is suspended, not exited.

### Pre-flight (all verified)

- LOQ flight script sha `c846d612…` MATCHES the fixed local copy.
- Probe r9-b-probe0 (~00:42): console free; card NRO 40,265,925 B
  sha `8fc1fd0c…` (resident v0.5.5) + options.txt 4,576 B sha
  `db433ef7…`; running=0; capture HOME menu, 12:42 AM, battery 77%,
  JSRF tile already focused.
- Session started 00:42:33 NST (note walksplit
  clean-rebuild refly boots A+B), read back MATCH.
- Backup: staged fix1 NRO 47,040,709 B sha `25982500…`
  EXPECTED-MATCH True; card backup NRO `8fc1fd0c…` + options
  `db433ef7…` as expected.
- Deploy: card NRO after PUT 47,040,709 B sha `25982500…` MATCH True.
- Opts 2: options.txt 4,598 B MATCH True, `log=1`,
  `RECOMP_WALKSPLIT=2` on read-back.
- Nav 0 presses (JSRF already focused): two consecutive final
  captures agree, JSRF focused, 12:43 AM, 77%.

### Launch (~00:43)

- A pair: running 0→1, pid 0x11B, titleId `0579552CB0223000`,
  name "JSRF Unleashed NX". Launch capture: dark loading screen
  with progress bar. Right title.

### Title phase - the block (~00:44-00:47)

`title` run 1 (PLUS x1): pre-press capture logo screen (no PRESS
START text - early boot), post-press "PLEASE PRESS START TO BEGIN"
over the logo. `title` run 2: pre-press attract demo with PRESS
START text, post-press logo + PRESS START. `title` run 3: same -
pre-press attract demo (56 fps), post-press logo + PRESS START
(57 fps). Then `pair PLUS` x2 (2 s capture delay each) and
`pair A` x1: every capture still "PLEASE PRESS START TO BEGIN",
no menu ever opened. Totals: 5x PLUS pairs + 1x A pair, zero
effect, across ~4 min and all attract phases (logo splash and
attract demo). Game otherwise healthy: attract cycling, FPS
49-60, no crash, no freeze.

Diagnosis (unproven, for the parent): the virtual controller is
reaching the OS but not the game in this boot - the launch A pair
worked at the HOME menu (OS level), while every game-level input
at the title screen was ignored. The attract-skip hypothesis was
tested and killed: the 5th PLUS landed while the logo screen was
already showing (previous capture was logo) and still did nothing.
Note the contrast with r7, where the old title loop's first PLUS
opened the menu and the second confirmed NEW GAME - same harness
primitive (click_pair, press / 0.3 s / release), and Boot A's
scripted patrol legs moved the skater in-game. What differs this
boot: it was launched by the virtual A pair, not by the project owner
hands-on. Possibly the game binds input to the first controller
seen at boot, or the virtual controller attaches as a slot the
title screen does not poll. Needs a desk look at how sys-agent
input attaches, or a re-fly with the project owner loading hands-on as in
Boot A (known-good path: he loads, the agent patrols).

### Close attempt + sleep (~00:48-00:50)

- `close` (HOME/X/A): FAILED, game still running (exit 2).
  Captures show why: the HOME pair opened the Switch
  QUICK-SETTINGS side panel (Sleep Mode highlighted, brightness /
  volume / Airplane Mode), not the HOME menu - the 0.3 s HOME pair
  read as a hold this time (same command closed cleanly in Boot A).
  Behind the panel the game frame shows the Dolby Digital logo on
  blue (unexplained - not an attract frame). X did nothing in the
  panel; the trailing A pair's effect is unclear from the captures,
  but the status poll at the end of `close` still read running=1,
  pid 0x11B.
- `pair B` to dismiss the panel (~00:49): FAILED - sys-agent
  connect `OSError: [Errno 113] No route to host`.
- `probe r9-b-probe1` (~00:49): FAILED the same way at the connect - console off the LAN entirely.
- `status` retry after 45 s (~00:50): FAILED, No route to host
  (third failure). Console is asleep (most likely the A press on
  the highlighted Sleep Mode row did register, delayed past the
  close status poll) - it cannot be woken over the network from
  here. No further inputs sent.

### State owed

- Session held: since 2026-11-25T00:42:33-03:30.
  NOT released (release needs the console reachable over the network).
- Card NOT restored: fix1 NRO `25982500…` + Boot B options
  (4,598 B, log=1, RECOMP_WALKSPLIT=2) still on the card. Restore
  must wait until the console is awake and the title is exited -
  do NOT write the NRO over a suspended title.
- No log pulled (title never closed; before the log pull).
  The [WALKSPLIT] level-2 line, clocks, and patrol numbers are all
  unmeasured. Boot B needs a full re-fly once the input issue is
  understood - no re-deploy needed if the card state is kept, but
  the safe path is the normal closeout + fresh flight.
- Battery 81% and charging (bolt icon) at 00:48 - no battery
  concern for the re-fly.

### Evidence files (this VM, `~/workspace/jsrf-next-hunts/`)

`walksplit-refly-r9-b-probe0.jpg` (HOME, JSRF focused),
`walksplit-refly-r9-b-navfinal-a.jpg` (both finals agree),
`walksplit-refly-r9-b-launch-check.jpg` (loading screen),
`walksplit-refly-r9-b-title-menu-1.jpg` + `walksplit-refly-r9-b-title3-menu-1.jpg`
(PRESS START after PLUS), `walksplit-refly-r9-b-pair-plus2.jpg`,
`walksplit-refly-r9-b-pair-a.jpg` (still PRESS START),
`walksplit-refly-r9-b-closeout-home.jpg` + `walksplit-refly-r9-b-closeout-dialog.jpg`
(quick-settings panel, Dolby logo behind). LOQ originals in
`walksplit-refly/shots` (r-title-*, r9-b-pair-*,
r-closeout-*). No log file - none was pulled.

## r10 Boot B resume - fix1 Boot B: LEVEL-2 SPLIT, PASS (2026-11-25 ~00:58-01:06 NST)

Handover: the project owner woke the console and loaded the 99th save himself
hands-on (~00:58 NST) and handed it back ("you're in"). The r9 state
owed (session held, card on fix1 + Boot B options, title suspended) is
now fully resolved by this flight.

### Resume probe r10-resume0 (~00:59 NST) - branch (a)

- Session active (this session), since
  2026-11-25T00:42:33-03:30). Card NRO 47,040,709 B sha `25982500…`
  (fix1) + options.txt 4,598 B sha `d46eabf5…` - content read back:
  `log=1`, `RECOMP_WALKSPLIT=2` (sha differs from Boot A's `39f6b452`
  as expected - level 2 vs level 1).
- STATUS running=1, pid 0x11B - the SAME pid as r9. The title was
  never exited or relaunched; the project owner woke the suspended session
  and loaded the save in it. This log is the r9 boot's log: title
  screen 00:43-00:50, sleep, wake, save load, patrol.
- Capture: in-game at the 99th START pad, skater on the pad with
  the START bubble, burst effect, NPC, camera facing the tower -
  the canonical AB-99TH arrival scene. FPS 28 at the pad (arrival
  burst, transient - same as Boot A's 27). Battery 100%.

### Patrol - 4 cycles FWD14/BACK28/FWD14

All 12 legs `done: True` (~230 s total). Cycle-boundary captures
(cyc1-start, cyc4-end) show the skater back on the START pad at
each boundary, as AB-99TH specifies.

### Close - stepwise, verified at each step (r9 lesson applied)

The r9 blind `close` (HOME/X/A in one run) failed because the HOME
pair opened quick-settings instead of the HOME menu. This time:
`pair HOME` → capture read FIRST: HOME menu properly open, JSRF
tile focused with Playing badge, 1:04 AM, 90% charging - NOT
quick-settings. `pair X` → close dialog ("Close the software you
are currently using?", Close highlighted). `pair A` → running=0.
Stepwise close works; the blind close is what failed in r9.

### Log pull

Pulled only after the title exited: `Logs/last-run.log` 2,463,563 B,
21,088 lines. `stderr.log` absent ( - normal, not always
written). No `[CRASH]` lines, no new JSRF Atmosphere report needed
(the crash-report listing shows no report newer than the r5 ones
for this title).

### Grade - PASS

- Version `0.5.6-switch-5-gd76b6d6`; options line (line 6) confirms
  `RECOMP_WALKSPLIT=2`.
- `[WALKSPLIT] level 2: one clock read 8 ns` (line 79). ✓
- 497 `[perf] walk split` lines total; 175 in the patrol window
  (Stg30 marker line 14009, t=878.4, game frame 37920 → EOF).
- Clocks: 34× `[SWPERF] clocks` lines, ALL `cpu 1020 MHz, gpu 384
  MHz, mem 1331 MHz` - uniform stock, gate PASS.
- Cross-check (runbook): 175 walk-split lines pair 1:1 with 175
  `[perf] pushbuffer` lines in the window; paired difference mean
  0.026 ms/f, median 0.020, max 0.070 - the split sums to the walk
  total. Buckets-vs-walk diff mean 0.0014, max 0.020.
- Patrol-window split (n=175, ms/frame):
  - walk total: mean 13.28, median 15.30, min 8.50, max 15.75
  - decode (scan loop ALONE): mean 2.50 (18.8%), median 2.93,
    min 0.20, max 3.03
  - method runs: mean 8.47 (63.8%), median 9.92, min 0.82,
    max 10.24
  - fence check: mean 0.71 (5.3%), median 0.83, max 0.86
  - index runs: mean 0.51 (3.8%), median 0.55, max 0.57
  - single methods: mean 0.085 (0.6%)
  - sync waits: mean 0.94 (7.1%), median 0.88, min 0.84,
    max 10.20
  - eager poll 0.00, ring copy 0.017 (0.1%), log lines 0.00,
    rest of walk 0.054 (0.4%)
  - walks/frame: mean 150.9, median 161; boundaries/frame mean
    117,813, median 138,972; probe ~0.90 ms/f (median 1.06,
    max 1.10)
  - pushbuffer cross-check: ms-in-walk mean 13.295, median 15.300
- Bimodal, but different from Boot A: walk>10 (n=128): walk 14.95,
  decode 2.84, method 9.62, sync 0.96; walk<=10 (n=47): walk 8.74,
  decode 1.55, method 5.34, sync 0.86. The low windows are
  dispatch-light, NOT sync-dominated - Boot A's sync-dominated
  ~8 ms/f windows did not repeat.
- Pre-Stg30 (n=322, title screen / load / sleep): walk mean 17.56,
  sync waits 13.69 (78.0%), decode 0.67, method 2.71. Includes the
  sleep itself: one window with a 1950.12 ms sync wait - the
  suspend caught in a single 2-s window.

### Reading - the loop is NOT the cost; dispatch is

Level 1's "decode" (10.81 ms/f, 91.4%) included dispatch. Level 2
splits it: the scan loop alone is only 2.50 ms/f (18.8%), while
method runs - the per-command dispatch - are 8.47 ms/f (63.8%).
Fence check (0.71) + index runs (0.51) + single methods (0.085)
are small. The walk is dominated by what each dispatched method
costs, not by the scan loop's word reads / window lookups.
Caveat: the level-2 probe costs ~0.90 ms/f (117,813 boundaries ×
8 ns), charged inside the brackets, mostly inside method runs -
even subtracting all of it from method runs (~7.6 ms/f), dispatch
still dominates. Boot B walk 13.28 vs Boot A 11.83 (+1.45, ~0.90
of it probe; the rest is route/bimodal mix - median 15.30 vs
13.53). The runbook's question is answered: the next lever is
inside method dispatch (a per-method split would be the next
instrument), not in nv2a_pb_scan's loop.

### r9 input finding, refined

In the SAME boot (pid 0x11B), title-screen virtual input was
ignored (6 inputs, zero effect) but in-game patrol input worked
(all 12 legs moved the skater, verified at the pad boundaries).
So the "game binds input to the first controller seen at boot"
hypothesis is weakened - the split is title-screen vs in-game,
not virtual vs physical. The title screen apparently does not
poll the virtual pad slot; gameplay does. Practical rule stands:
virtual launch is fine for patrol, but the front-end (menu/load)
needs the project owner hands-on.

### Closeout (~01:04-01:06 NST)

- Card restored byte-exact: NRO 40,265,925 B sha `8fc1fd0c…`
  MATCH: True EXPECTED-MATCH: True; options.txt 4,576 B sha
  `db433ef7…` MATCH: True EXPECTED-MATCH: True.
- Exit verification: 3 consecutive running=0 polls + 2 clean HOME
  captures (1:06 AM, battery 91%, JSRF tile focused, no Playing
  badge).
- Session closed (absence verified). Console free. Nothing owed from the r9 block.

### Evidence files (this VM, `~/workspace/jsrf-next-hunts/`)

`walksplit-refly-r10-resume0.jpg` (START pad arrival),
`walksplit-refly-r10-cyc1-start.jpg`, `walksplit-refly-r10-cyc4-end.jpg`
(pad at cycle boundaries), `walksplit-refly-r10-close-home.jpg`
(HOME menu, JSRF Playing), `walksplit-refly-r10-close-dialog.jpg`
(close dialog), `walksplit-refly-r10-close-confirm.jpg`,
`walksplit-refly-r10-bootb-last-run.log` (2,463,563 B),
`walksplit-refly-r10-exit1.jpg`, `walksplit-refly-r10-exit2.jpg`.
LOQ originals in `walksplit-refly/{shots,logs}\`.

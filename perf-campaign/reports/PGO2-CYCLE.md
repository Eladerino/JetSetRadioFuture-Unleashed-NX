# PGO ROUND 2 CYCLE - record (in progress)

Commissioned Nov 12, 2026 (the project owner, via the JSRF performance chat):
round 2 per PGO2-DESIGN.md, with the two residue commits folded in
(the RESIDUE-BUILD §5 shipping route). Plus, added mid-cycle by
The project owner: the CAM_WALLS default flip (absent key = OFF) lands in this
tree as committed work for the next build.

## Leg 1 - GEN build: COMPLETE, all gates pass

- Tree: ~/jsrf-nx-combine @ **dc56a634dd16a2583c6953d1cc22e21bd16146b3**
  (describe v0.5.0-switch-4-gdc56a63), clean before/after.
  On top of 1925e4a: c716a13 (leaf hot-set, ex-8e11510) + dc56a63
  (accessor force-inline, ex-bd42411). Only the two expected files
  changed. (First cherry-pick failed "bad revision" - the clones
  share no objects; recovered via git fetch from the residue tree.)
- Chain (verbatim): chain1 entries 9333; chain2 9222 of 9333,
  42852 calls wrapped, 1459 with x87, fingerprints
  d5e56da67f975162 → 465aaa333c3b63bd; chain3 **8189** sites
  inlined (8181 + 8), sub_00190FB0 inlined markers 8 / ABI sites
  left 0; post-chain markers **17544 across 11 files**; FP 763.
- Stamp: JSRF_PGO_GCOV_STRIP=3 baked (boot line ends "strip 3");
  12 recorded.gcda path strings; DESC ends PGO[gen].
- Census adopted: **9,584** FUNCTION records (round 1: 9,468;
  +116 entirely from bd42411's forceinline helper emission under
  -fprofile-generate; per-object table in the Leg 1 report:
  0000-0003 1030/1029/1030/1029, 0004 1030, 0005 1010, 0006 1008,
  0007 1005, 0008 1030, 0009 357, dispatch 5, stubs 21; ELF
  __gcov0 cross-check exact).
- GEN product: 65,042,629 B, sha256
  3a9e33351247cacd8fbf7f1fc6db1cd03302db1d1aaf9bbab8506025a390441f,
  staged ~/mw-r2-pgogen.nro + NTFS copy (hash-verified).
  Build log: LOQ ~/jsrf-pgo-r2gen-build.log.

## CAM_WALLS flip - LANDED (timing case B)

Pass A had already compiled when the addition arrived.
recomp_manual.c is NOT in the profiled set (proven: CMake applies
-fprofile-generate only to JSRF_GEN_SOURCES; recomp_manual.o has
__gcov0 count 0; round-1 harvest = 12 files, all recomp/gen/), so
the flip landed after GEN and before USE, as Case B prescribes.

Commit **238a3a5** "Camera walls: default off unless
RECOMP_CAM_WALLS=1" (the project owner's identity, not pushed). Tree HEAD is
now 238a3a5972475fb52670988ff598580ace557608 (describe
v0.5.0-switch-5-g238a3a5), clean, ahead of origin/main by 3.
Diff: port/recomp_manual.c latch `on = !(e && e[0] == '0');` →
`on = (e && e[0] == '1');` + header comment corrected (off unless
RECOMP_CAM_WALLS=1); src/nv2a_dk/nv2a_dk_menu.c helper comment
corrected the same way (comment only). Desk verification by
re-read: absent → off, "0" → off, "1" → on. Tree-wide grep: no
remaining statement of the old default.
FLAG (still open, for the project owner's ruling): nv2a_dk_menu.c:719 - the
hidden row's helper DUPLICATES the latch logic in code
(`return !(e && e[0] == '0');`). It was left untouched per the
brief's wording-only scope, so the helper's read still implements
the OLD default and disagrees with the flipped gate until ruled on.

## Leg 2 - training: BLOCKED at the console gate (stood down clean)

At the pre-session probe (~11:40Z, 2026-11-12) the console state had
changed ~1 minute after dispatch: Session held by
**the SPM session** since 2026-11-12T11:37:18Z ("SPM stock-clock perf
session"), with SPM NX live (running=1, titleId
05451267C2577000). Absolute stand-down per the session protocol:
read-only probes only, zero console writes, no session started.
Training boots, harvest, census gate (9,584) and coverage gate
(≥3,400) were NOT run and NOT evaluated. Full record + exact
resume procedure: PGO2-TRAINING.md. Staging verified ready in the
same pass (GEN hash exact; card NRO/options/settings/pak/keys all
match the brief; round-1 stale.gcda chain still on the card -
hygiene deletion owed under the future session). The cycle resumes
at Leg 2 the moment the session is closed and a capture verifies
HOME with nothing running. Legs 3-5 have not started.

## Continuation (2026-11-12, the project owner's do-not-stop order + helper ruling)

- CAM_WALLS helper alignment - LANDED: commit **4e3db16**
  "Menu: camwalls_get now mirrors the flipped gate default" on
  ~/jsrf-nx-combine (on top of 238a3a5, tree clean, not pushed).
  One line: camwalls_get's own latch copy
  `return !(e && e[0] == '0');` → `return (e && e[0] == '1');`,
  matching cam_walls_on and the comment above it. Row stays
  hidden. Unprofiled host TU; lands before the USE build.
- Top-up training boot, USE build, pricing and verdict follow
  below in this record.

## Leg 2 - training: RUN (resumed 2026-11-12), harvest gate MISSED on coverage - cycle STOPPED before USE

Resumed the same day after SPM released the console (session marker
absent, card baseline byte-exact, running=0 - all verified
read-only first). Session started, read back byte-identical. Session-start
byte backup: ~/patrol-backup-2026-11-12-pgo2r (NRO/options/
settings/pak/keys + 1,190 save files hashed). GEN swapped onto
the card and read-back verified (3a9e3335...). Training options
built from an LF-normalised copy of the project owner's session-start bytes +
the arm0 overlay (log=1, RECOMP_VBLANK_NS=1, RECOMP_SPEED_LOG=1,
JSRF_FRAME_LOG=1, RECOMP_FLIPQ_LOG=1): 4,557 B, sha256
b91f6977..., literal RECOMP_CAM_WALLS=0 present, no
RECOMP_WORKERS. (the project owner's resident options are CRLF; the driver
hard-errors on CRLF, hence the LF copy. Closeout restored the project owner's
CRLF bytes byte-exact.) Round 1's 12 stale.gcda deleted during
the session; PREP chain verified empty before Boot A.

GEN stamp note: both boots stamp 0.5.0-switch-4-gdc56a63 - the
GEN build predates 238a3a5, whose flip touches only
port/recomp_manual.c (outside the profiled set, Leg 1 timing
case B). Expected, not a defect.

Boot A (pid B7): HOME gate capture clean (Super Paper Mario tile
focused; one DRIGHT to the JSRF tile, capture-verified). Title
chain: first PLUS pair eaten (mechanism), picker signature exact
(Game Data 1 / Chapter: 3 / Play Time: 03:49), prompt pulse check
PASS (YES delta (0.32, -5.58, -6.75) vs NO (-0.95, -1.83, 0.39)),
Yoyo centred, spawn arrival CANONICAL (START pad, START marker,
spiral tower ahead). Trigger batch fired at the pad. Patrol: 3
cycles FWD 14 / BACK 28 / FWD 14, all legs SEQ done tokens=7,
cycle-start facings verified (pad crossings each cycle).
[MISSION] mssn0397 t=189.5 -> [AREA] Stg00 t=191.9; mssn03350
t=217.0 -> Stg30 t=218.2. Warps: Shibuya Terminal [AREA] Stg10
t=1004.5, dwell 3 leg loops (~180 s); Chuo Street [AREA] Stg11
t=1076.7, dwell 3 leg loops (~180 s) - the Chuo dwell crossed
into Stg10 at t=1153.1 mid-dwell and returned to Stg11 t=1300.1
during the closing idle (boundary excursion, training content
unaffected). Closing idle 80 s. [pgo] ticks 1-25 monotonic,
strip 3. Log: 6,440,860 B pulled, sha256 7938a87e....

Boot B (pid B8): front-end identical (pulse YES (-9.14, -26.22,
-21.03) vs NO (1.62, 3.56, 0.08)); arrival canonical. Route:
mssn0397 -> Stg00 t=163.2; mssn03350 -> Stg30 t=206.8; warp
Rokkaku-dai Heights mssn09130 -> [AREA] Stg20 t=390.2, dwell 3
loops (~180 s); warp Dogenzaka Hill mssn09120 -> [AREA] Stg12
t=677.4, dwell 2 loops + 1 leg (~126 s); seven-page menu pass
(all 7 pages displayed - MUSIC needed a corrective visit after
tab pairs double-registered past it; nothing changed on any
page); warp BENTEN-CHO mssn09155 -> Stg30 t=1310.7; one top-up
patrol cycle; closing idle 80 s. [pgo] ticks 1-23 monotonic.
Log: 5,984,065 B pulled, sha256 d2960758....

CLOCK CERTIFICATION (the SPM-session flag, binding): Boot A
55/55 [SWPERF] clock samples uniform (1020, 384, 1331); Boot B
51/51 uniform (1020, 384, 1331). No elevation, no GPU-307 boot.
The elevated-clock state SPM hit does not reproduce under JSRF;
both training boots are valid stock-clock training. Underruns
0 and crashes 0 in both logs. Stage codes learned: Shibuya
Terminal Stg10, Chuo Street Stg11, Dogenzaka Hill Stg12,
Rokkaku-dai Heights Stg20.

Menu mechanics proven this leg (for future sessions): the
CHEAT WARNINGS toggle is ON in the project owner's settings, so the
BEFORE YOU CHEAT modal opens on first CHEATS entry per session.
ImGui nav sleeps until the first directional input: A presses
are swallowed before that while raw key checks (tabs, B-cancel)
still work; wake nav with a d-pad press on a safe page first
(a DDOWN inside the modal moves focus to GO BACK - check the
focus outline before confirming). Tab L/R as click PAIRS
double-register roughly half the time in this menu; seq clicks
move exactly one tab. RETURN TO BOOKMARK becomes a focusable
row once any warp has set a bookmark (+1 row in CHEATS counts).

Harvest: ~/pgo-harvest-r2-2026-11-12 - 12.gcda, 3,809,664 B,
all MDTM 202611120933. Census (census2.py, validated exact
against round 1): FUNCTION 9,584 - GATE PASS, per-object table
exact (1030/1029/1030/1029/1030/1010/1008/1005/1030/357/5/21).
Executed coverage 3,269 - GATE FAIL (pre-registered >= 3,400;
round 1: 2,945; missed by 131). Per file executed:
0000: 472, 0001: 472, 0002: 465, 0003: 0, 0004: 288, 0005: 499,
0006: 377, 0007: 19, 0008: 510, 0009: 165, dispatch: 2,
stubs: 0.

VERDICT AT THE GATE: per the pre-registered rule the cycle
STOPS before the USE build. Legs 3 (USE + stub census), 4
(pricing) and 5 (verdict) did NOT run; no USE product exists;
v0.5.0 stays shipped on its round-1 profile. Remedy priced for
The project owner's ruling: one top-up training boot on the same GEN
(Hikage Street - the one listed area never visited - plus
graffiti spraying and trick/grind play, the systems the route
never touched; recomp_0003 executed 0 and 0007 only 19, so
unexecuted mass is concentrated, not diffuse). The card's
.gcda chain was left INTACT (12 files, final sizes identical
to the harvest) and the harvest is on the LOQ, so a top-up
resumes accumulation from exactly this state.

Closeout (closeout2.py, verified): resident NRO restored to
v0.5.0 (39,405,765 B, sha256 4f0f7500...), options restored
byte-exact (4,593 B, sha256 f277f752...), settings untouched,
UDATA diff = Partition0.img + Partition5.img only (by-design
rewrites; no cache exceptions, no unexpected diffs), session
closed and verified, console running=0.
No LOQ build ran in this leg; build slot untouched
(read: free, released by SPM fnpair at 12:04:52Z).

## Leg T - top-up training boot: RUN (2026-11-12), coverage gate MISSED again (3,304 < 3,400) - cycle STOPPED, no second top-up without a new ruling

Staging (swaptopup.py, session verified,
read back byte-identical): GEN NRO swapped in and read-back
verified (65,042,629 B, sha256 3a9e3335...); training options
rebuilt byte-identical to Leg 2's (4,557 B, sha256 b91f6977...);
PREP.gcda chain verified intact first (12 files, sizes ==
Leg 2 harvest manifest) so the boot accumulated onto it.
Session-start backup: ~/patrol-backup-2026-11-12-pgo2topup
(resident files + 1,190 save files hashed, chain-pre.json).

Boot narrative: launched from the capture-verified HOME (JSRF
tile focused). The front-end batch reached the load picker and
opened the "You wanna load this one?" prompt with YES selected
(two-frame pulse checks: YES delta (-10.08, -28.22, -21.06) vs
NO ~0 on the 16:31 frames; fresh pair before confirming: YES
(8.63, -11.12, -12.44) vs NO (-1.31, -2.96, 0.04)) - but the
confirm did not land for ~69 min: the ctl driver process died
with a WSL instance churn (also wiped the VM-side helper
scripts) between the prompt captures and the confirm, and sat
dead until the project owner's 17:38 NST photo showed the prompt still
open. Driver restarted on a fresh connection; prompt state
re-verified by pulse check, confirmed, character select read
(Yoyo centred), spawned on the Stg30 START pad. Pad lock freed
by the recorded recipe (trigger batch R/ZR/L/ZL, then a stick
LEFT leg onto the plaza-rim sidewalk; plain FWD legs off the
pad did not free it, same as session 3). Menu: DISPLAY ->
GRAPHICS -> CONTROLLER -> CHEATS by single seq R clicks;
BEFORE YOU CHEAT modal handled per record (first A swallowed;
DDOWN woke nav and moved focus to GO BACK (outline verified);
DLEFT moved the outline to I UNDERSTAND; A confirmed; no cheat
toggled, TELEPORT sliders untouched at -70/0/-503). MAP JUMPS:
SHIBUYA-CHO popup (A opens it; DRIGHT does not cycle the row),
DDOWN x3 to Hikage Street, MAP JUMP modal "Jump to Hikage
Street?" confirmed. Warp landed in Stg13 (Hikage Street; the
log's area table leaves Stg13 unnamed - identity is from the
modal text, the destination popup, and the captures).

Route actually run (log [AREA] stamps): Stg00 garage t=4166.5,
Stg30 t=4198.3, Stg13 Hikage t=4687.0, Stg10 Shibuya Terminal
t=5535.7. Hikage dwell: ~6 min idle at the landing (second
driver death, same WSL churn; game unaffected; restarted and
state re-verified by capture) plus 4 active batches (~4.5 min)
of varied play: legs in all directions and diagonals, jump/
trick inputs (A/X/Y/B taps in motion), ZR spray holds with a
stick-rotation spray motion, R/ZR/L/ZL taps. Shibuya pass
~3 min (same variety + patrol legs) after a second warp
(popup highlight starts on the current value; DUP x3 to
Shibuya Terminal; modal confirmed; pad freed by the LEFT leg
again). Closing idle 80 s; closed via HOME/X/A; running=0.

Boot verification (log ~/pgo2r/logs/topup.log, 19,085,367 B,
sha256 0e52f12b...): [pgo] ticks 1-89, monotonic, all dumped;
clock samples 193, ALL uniform 1020/384/1331 (stock gate clean
for the whole boot, prompt sit included); no crash, underrun
or fatal lines.

Harvest (new dir ~/pgo-harvest-r2t-2026-11-12; the Leg 2
harvest untouched): 12 files, 3,860,280 B (chain grew by
50,616 B over Leg 2's 3,809,664). Census (census2.py):
FUNCTION 9,584 (unchanged, PASS); executed 3,304 - Leg 2's
3,269 + 35. Per file, Leg 2 -> top-up: 0000 472->475,
0001 472->474, 0002 465->476, 0003 0->0, 0004 288->305,
0005 499->501, 0006 377->377, 0007 19->19, 0008 510->510,
0009 165->165, dispatch 2, stubs 0.

VERDICT ON THE GATE: 3,304 < 3,400 by 96. The pre-registered
remedy has now been executed in full - the one unvisited area,
the graffiti and trick/grind systems, ~100 min of additional
instrumented runtime including the whole front-end - and the
concentrated mass did not move: recomp_0003 (1,029 functions)
has executed 0 in every training boot ever run, and 0007 is
frozen at 19. The +35 all landed in already-warm files.
Whatever 0003/0007 hold is not reachable by free-skate play in
any of the six areas the cycle has visited (99th, Shibuya,
Chuo, Dogenzaka, Rokkaku-dai, Hikage) on this save. Per the
pre-registered rule the cycle STOPS here: no second top-up,
no USE build, no pricing - those legs need a new ruling
(options the record supports: accept 3,304 and build USE
anyway (rule change, the project owner's call only); aim a further boot
at progress/mode-gated content rather than free-skate; or
close round 2 with the round-1 profile shipped). v0.5.0 stays
shipped on its round-1 profile. The card chain and both
harvests remain on the LOQ/card for any ruled resumption.

Closeout (closeout2.py against the top-up backup): resident
NRO restored to v0.5.0 (39,405,765 B, sha256 4f0f7500...),
options restored byte-exact (4,593 B, sha256 f277f752...),
settings untouched, session closed and verified, final status running=0. UDATA diff: the two
by-design save partitions (Partition0.img, Partition5.img)
plus 13 NEW files (26 with their ~ twins), ALL under
save/Cache/Media/ and ALL proven absent at session start from
the backup manifest: the Stg13 stage-media cache set
(Stg13_.bin/.dat, Stg13_00..05.dat, Stg13_t.bin/.dat),
StgObj41.bin/.dat and Mission/mssn0825.bin/.dat - the game's
own first-visit cache generation for Hikage Street, the same
class as Leg 2's graffiti JTX exceptions; the script's banner
reads "CLOSEOUT WITH FAILURES" only because its exception
list names just those two JTX files. No pre-existing file
other than the save partitions changed. The new cache files
were left in place (the game regenerates them on any Hikage
visit; deleting them would be a post-release card write for
zero state gain). ctl driver quit cleanly (BYE / DRIVER
EXIT). No LOQ build ran in this leg; build slot
untouched. No build, push or lab ran; the console session cycle
above is the leg's whole footprint.

## Leg T2 - gated-content top-up via the mission hook (2026-11-12 evening)

The project owner's ruling: aim a top-up at the gated content. Two scan
boots forced chapter-8 content missions through
JSRF_MISSION_AT + JSRF_ROBO_LOG=5, per GATED-CONTENT.md's plan
(0811/0812: the pair of ~536 KB content scripts unique to
chapter 8). STOP RULE HIT: both boots produced the forced
request and no enemy creation; the leg stops here and Legs
3-5 do not run. Fallback (the project owner plays the story forward /
supplies a later save) is his decision.

Staging: session started at launch-readiness (read back byte-identical); session-start byte
backup ~/patrol-backup-2026-11-12-pgo2t2 (1,216 save files
hashed); card chain verified intact vs the r2t manifest (12
.gcda, 3,860,280 B); GEN NRO (3a9e3335...) swapped in and
read-back verified; training options 4,601 B with the literal
RECOMP_CAM_WALLS=0 line, JSRF_ROBO_LOG=5 and the mission
line. Gate captures verified HOME with the JSRF tile focused
before each launch.

Boot 1 (mssn0811, JSRF_MISSION_AT=375:0x8000B, options sha256
1f19a070...): natural chain mssn0397 t=296.9 (the picker
detour below cost ~107 s vs Leg 2), mssn03350 t=367.7, Stg30
active t=368.9. THE HOOK FIRED at exactly t=375.0:
"[MISSION] t=375.0 asking mgr 010E2D60 for mission 0008000B"
-> ".bin request mssn0811 (id 0008000B)... from 00030490"
-> "request returned 1". And then nothing: no.dat request,
no [AREA] change, no further mssn0811 file activity in the
remaining ~6 min of play. [ROBO] lines: 0. [pgo] ticks: 10.
Clocks: 24/24 samples (1020, 384, 1331) - stock PASS.
Front-end incident (recorded for the recipe): the picker
prompt's confirm is seq B, NOT pair A (TRAINING-SESSION-3's
recipe is explicit); a pair A at the prompt closed it without
loading and cost a re-drive of the slot step. The prompt was
re-opened, pulse-checked (YES moving, NO flat) and confirmed
with seq B; spawn was the canonical START-pad arrival.

Boot 2 (mssn0812, JSRF_MISSION_AT=480:0x8000C, options sha256
904c3bfa...): front-end batch executed clean to the prompt,
but the driving shell job's wrapper hung past its batch
(the console sat at the picker ~11 min; the batch itself had
completed - ctl.out held the prompt capture; the hung wrapper
was killed). Pulse check passed (YES delta (5.03, -26.95,
-25.32), NO flat); load confirmed with seq B; Yoyo spawn;
~6 min of active skating. Log: mssn0397 t=853.3, mssn03350
t=890.2, Stg30 active t=891.5; THE HOOK FIRED at t=892.8 -
the first frame after arming, pad time already past 480
because the step arms only during the save-load path - again
".bin request mssn0812 (id 0008000C)" -> "request returned
1" -> no.dat, no [AREA], nothing. [ROBO] lines: 0. [pgo]
ticks: 16. Clocks: 35/35 samples (1020, 384, 1331) - stock
PASS.

Mechanism finding (the leg's real product): the hook itself
is reliable - it fires on time, calls sub_00030490, and the
request is accepted (return 1) in both boots. But a mission
request issued while the free-skate mission (mssn03350)
occupies the mission slot is never consumed: both fires
landed within 6.1 s / 1.3 s of the free-skate mission's
activation (arming happens during that very load, so a
settled-state fire is structurally hard to arrange), and the
mgr never follows with the.dat load a natural request gets.
Whether a request fired minutes into settled free-skate
would be consumed is untested; the pre-registered stop rule
(two scan boots, no enemy-created line) ends the leg before
that variant. recomp_0003 remains at 0 executed.

Harvest + census: chain pulled to the NEW dir
~/pgo-harvest-r2t2-2026-11-12 (12 files, 3,860,664 B; r2t
untouched). census2.py: FUNCTION 9,584 (unchanged - chain
integrity holds); executed 3,305 total (+1 vs Leg T's
3,304; the single gain is recomp_0001 474 -> 475). Per file:
0000 475, 0001 475, 0002 476, 0003 0, 0004 305, 0005 501,
0006 377, 0007 19, 0008 510, 0009 165, dispatch 2, stubs 0.
GATE: 3,305 vs 3,400 - NOT cleared (short 95). Legs 3-5
(USE build, pricing, verdict) do not proceed under this
commission.

Closeout (closeout2.py against
~/patrol-backup-2026-11-12-pgo2t2): resident NRO restored to
v0.5.0 (39,405,765 B, sha256 4f0f7500...), options restored
byte-exact (4,593 B, sha256 f277f752...), settings untouched,
UDATA diff exactly the two by-design save partitions
(Partition0.img, Partition5.img) with no cache exceptions
and no unexpected diffs, session closed and verified, final status running=0. CLOSEOUT OK
(no failures banner this time). ctl driver quit cleanly
(BYE / DRIVER EXIT). No LOQ build ran; build slot
untouched; no

Round 2 state after Leg T2: coverage 3,305 / gate 3,400.
Options the record supports: (a) the project owner supplies story
progress (plays forward or a later save) so the robot
missions can be entered through their natural start points
and trained; (b) a further hook variant fired deep into
settled free-skate (untested mechanism, outside this leg's
stop rule); (c) accept 3,305 and build USE anyway (rule
change, the project owner's call only); (d) close round 2. v0.5.0
stays shipped on its round-1 profile either way.

## Leg T3 - settled-state fire variant (2026-11-12 evening)

The project owner's ruling: try the settled-state fire variant (Leg
T2's option (b)) - the one untested case, a mission request
fired minutes into settled free-skate instead of within
seconds of free-skate activation. Agreed fallback if it
failed: the project owner makes a new save and plays to the first
Rokkaku encounter at Dogenzaka (see round 2 state below).

Staging: session started by the flight coordinator; session-start byte backup
~/patrol-backup-2026-11-12-pgo2t3 (1,216 save files hashed);
same GEN binary (3a9e3335...); harvest accumulated into
~/pgo-harvest-r2t3-2026-11-12.

Boot (mssn0811, JSRF_MISSION_AT set for guest t=1500):
natural chain mssn03350 at t=142.3, Stg30 active t=143.5.
The boot then dwelled in settled free-skate (skate cycles,
99th/Shibuya) and THE HOOK FIRED at exactly t=1500.0,
1,356.5 s (22.6 min) after free-skate activation:
"[MISSION] asking mgr for mission 0008000B" -> ".bin
request mssn0811 (id 0008000B)" -> "request returned 1".
And then nothing: no.dat request, no [AREA] change, no
[ROBO] lines; mssn0811 appears exactly once in the whole
log. Clocks: 58/58 samples (1020, 384, 1331) - stock PASS.
Boot log ~/pgo2r/logs/t3.log (6,458,220 B, sha256
67cb9532...). Boot closed cleanly (final status running=0);
ctl driver quit (BYE / DRIVER EXIT).

Outcome (ii) per the commission: accepted, never consumed -
the identical signature to both Leg T2 boots. The mechanism
is now settled at any settle depth: a mission request issued
while the free-skate mission (mssn03350) occupies the mission
slot is never consumed, whether it fires 1.3 s or 22.6 min
after activation, because the hook arms during the save-load
path and the slot is already held. The mission-forcing route
is exhausted; no further hook variant is owed.

Census (harvest ~/pgo-harvest-r2t3-2026-11-12): FUNCTION
9,584, executed 3,305 - per-file identical to r2t2 (0003
still 0, 0007 still 19). Gate 3,400 NOT cleared. Legs 3-5
(USE, pricing, verdict) do not run under this commission.

Closeout: the leg's coordinator ended without a final
report and closeout2.py left no output file of its own, so
completion was established by a follow-up verification pass
(read-only read-back against the pgo2t3 session-start
manifest, run after the coordinator ended): resident NRO
restored to v0.5.0 (39,405,765 B, sha256 4f0f7500...),
options restored byte-exact (4,593 B, sha256 f277f752...),
settings untouched (cc003010...), UDATA diff exactly the
two by-design save partitions (Partition0.img,
Partition5.img) with no cache exceptions and no unexpected
diffs (1,216 files walked), console free re-verified
, final status running=0. CLOSEOUT OK (verified
on read-back).

Round 2 state after Leg T3: coverage 3,305 / gate 3,400.
The forcing route is closed. Remaining routes: (a)
The project owner's agreed Dogenzaka plan - a new save in the second
slot (Game Data 1 untouched for the patrol/pricing anchors),
played to the first Rokkaku encounter and dwelled in on the
GEN training binary during a hands-on session (held in the project owner's
name), so the mission-spawned actor code executes naturally
and accumulates onto the round-2 chain; (b) accept 3,305 and
authorize the USE build anyway (rule change, the project owner's call
only); (c) close round 2. v0.5.0 stays shipped on its
round-1 profile either way.

## Partial-training desk verification (2026-11-12 night, post-peer-review)

The project owner's ruling (Nov 12, 2026, following peer review of
the round-2 brief): **the 3,400 coverage gate is RETIRED.** New
acceptance for a USE build from the r2t3 harvest: (a) unseen code
verified not penalized in the build (the partial-training property
tested below), (b) patrol pooled at -1.0% or better vs v0.5.0,
(c) at least one priced off-loop area at +3.0% or better with
none regressing beyond +/-2%. Also adopted tonight: 6-8 shorter
A/B pairs with a confidence interval for close calls; walk
us/draw as the primary metric for executor-only changes; sub-bar
items may be bundled and priced as one stack against the +2% bar.
Pricing still queues behind SPM's console session; this leg is
desk-only (builds + codegen evidence), no console contact.

CLAIM UNDER TEST (peer review, Q1): with -fprofile-use,
GCC treats any function the profile never saw as cold and
optimizes it for size; -fprofile-partial-training (GCC 10+)
instead compiles unseen functions at normal optimization while
keeping profile benefits on trained ones.

Toolchain: aarch64-none-elf-gcc (devkitA64) **16.1.0**.
-fprofile-partial-training accepted: test compiles rc 0 alone and
with -fprofile-use (only the expected -Wmissing-profile warning
for an absent.gcda); a bogus-flag control errors rc 1,
"unrecognized command-line option"; the flag shows "[disabled]"
by default in -Q --help=common.

Builds (one work dir ~/jsrf-switch-build-r2use, shared passes;
tree ~/jsrf-nx-combine @ 4e3db16d0133524f8d8572993d6857ee0fafb9e3,
clean before/after; the two post-GEN commits 238a3a5 + 4e3db16
are outside the profiled set per the Leg 1 timing-case-B proof,
and CAM_WALLS therefore ships default OFF in both products):
- Pass A (unprofiled, raw gen): 39,471,301 B, sha256 579bc711...
- Chain 1-3 EXACT vs Leg 1: 9,333 entries; chain2 9,222 of
  9,333, fingerprints d5e56da67f975162 -> 465aaa333c3b63bd;
  chain3 8,189 sites; post-chain markers 17,544 across 11 files.
- Pass B1 (unprofiled twin, FP fired, 763 marks): 47,671,493 B,
  sha256 22c36f885568e7f1807ee0d23a3d6d288f3aa8d1287a30dff37cf055a985f583.
-.gcda placed from ~/pgo-harvest-r2t3-2026-11-12 (12 files,
  3,860,664 B), manifest.json sha256-verified at source, after
  placement, and after EACH profiled pass.
- Pass B2 PLAIN (JSRF_PGO_USE=ON): fit FULL - 12/12 gen TUs,
  0 -Wmissing-profile, 0 -Wcoverage-mismatch; footprint zero;
  version 0.5.0-switch-6-g4e3db16. Product: **43,776,197 B,
  sha256 2bdf56fb492a5457527639ccff911eb0bbc472cd80591d0bffbe6c8a5ca13644**,
  staged ~/mw-r2-pgouse.nro + NTFS copy (cmp-verified).
- Pass B3 PARTIAL-TRAINING (same, plus JSRF_GEN_OPT="-O2
  -fprofile-partial-training" in the profiled pass only; its
  DESC names the flag, the plain DESC does not): fit FULL -
  12/12, 0, 0; footprint zero; same version. Product:
  **50,464,965 B, sha256 0072852b4b62c48e0284825afecf9979748d02686f4973692c4d00c19a475f0c**,
  staged ~/mw-r2-pgousept.nro + NTFS copy (cmp-verified).
  Per-stash CMakeCache proves the only config delta:
  JSRF_GEN_OPT "-O2" (plain) vs "-O2 -fprofile-partial-training"
  (pt), JSRF_PGO_USE=ON in both. Analysis stashes (12.o + ELF +
  CMakeCache + flags.make per arm): LOQ ~/jsrf-r2use-analysis/;
  full comparison output: ~/jsrf-r2use-analysis/codegen-compare.txt.
  Build log: LOQ ~/jsrf-pgo-r2use-build.log.

Codegen evidence on recomp_0003 (1,029-function TU; executed 0
in the r2t3 harvest - the never-trained test case; -ffunction-
sections build, so placement is per-function):
- PLAIN: **1,006 of 1,006 FUNC symbols in.text.unlikely.*
  sections, 4,211,336 B total. The entire TU was exiled to
  unlikely sections.**
- PARTIAL-TRAINING: 1,000 of 1,000 FUNC symbols in regular
.text.* sections, 5,711,564 B total.
- Delta: **+1,500,228 B (+35.62%)**; of the 1,000 functions in
  both builds, 918 grew, 71 shrank, 11 unchanged; 6 small
  functions exist only in the plain build (absorbed under
  normal optimization). ROBO-cluster samples (plain -> pt):
  sub_000ECF50 (Terror Drone factory, type 27) 4,160 -> 5,404 B;
  sub_000EAC20 (type 12 factory) 2,036 -> 2,576 B;
  sub_000EB830 (shared rails/spots) 856 -> 1,792 B - all
.text.unlikely ->.text. Largest movers: sub_000E5030
  29,024 -> 57,276 B; sub_000E89C0 37,820 -> 58,512 B;
  sub_000D22E0 39,424 -> 57,932 B.
- Corroboration, recomp_0007 (19 of 1,005 executed): plain puts
  983 of 1,001 functions (601,072 B) in unlikely; pt puts all
  997 in text; FUNC bytes 623,948 -> 708,408 (+13.54%).
- Control, recomp_0000 (most-trained TU; 475 of 1,030 executed):
  plain still exiles its 547 unexecuted functions (1,832,372 B)
  to unlikely alongside 457 in text; pt places all 1,004 in
  text; FUNC bytes 4,485,456 -> 5,120,760 (+14.16%). The
  flag's effect is exactly scoped to profile-unseen functions;
  trained functions keep the profile in both arms (identical
  fit discipline, same placed.gcda, same twin upstream).
- Whole-ELF:.text 40,743,024 B (plain) -> 47,373,552 B (pt),
  +6,630,528 B; the 0003-range symbols in the linked ELFs read
  4,210,792 B (plain) vs 5,711,564 B (pt), matching the.o
  totals - the TU delta survives linking. Whole-NRO delta
  +6,688,768 B. Note the twin comparison: plain is 3,895,296 B
  SMALLER than the unprofiled twin (unseen code pushed below
  heuristic treatment), pt is 2,793,472 B LARGER than the twin
  (profile-driven hot growth + normal unseen treatment).

VERDICT ON THE CLAIM: **CONFIRMED on this toolchain.** Under
plain -fprofile-use, profile-unseen code is exiled wholesale to
.text.unlikely and built materially smaller (recomp_0003 at
74% of its normal size - the cold/size-class treatment described in peer review); -fprofile-partial-training restores normal
-O2/-O3 codegen for exactly the unseen functions while the
trained code keeps the profile. New acceptance criterion (a)
is therefore satisfiable by construction with the pt build:
~/mw-r2-pgousept.nro is the round-2 USE candidate for the
queued pricing legs ((b) patrol and (c) off-loop, under the
new 6-8-pair/CI statistics). The Dogenzaka hands-on training
plan is now optional (only if partial-training disappoints
at pricing).

Process notes: a VM runtime restart interrupted the monitoring
session mid-B1; the LOQ-side build was verified still running
from checkpoints and completed under observation (no restart
of the build). The parent build script stopped after B2 on a
stash-path bug (it tried to copy build.ninja; this tree's
generator is Unix Makefiles) with product A already staged and
verified; B3 ran under the same held session via a continuation
script, and the session was closed at the end. No console contact; nothing pushed.

## Pricing session + recovery (2026-11-13 morning)

Session commissioned under the project owner's adopted gate: v0.5.1 smoke
first (his Nov 13 re-ruling made it the PRE-publish gate), then
the off-loop regression check, patrol (b) and off-loop (c) for
the partial-training candidate. The session coordinator ended
WITHOUT a final report and appended nothing; this entry is the
recovery pass's reconstruction from the session's own artifacts
(LOQ ~/pgo2price: ctl.out, logs/, shots/, session-start backup
~/patrol-backup-2026-11-13-pgo2price), graded and closed out
after the fact.

What the session actually did: session started by the flight coordinator at
2026-11-13T12:10:45Z with the full session-start byte backup
(resident NRO 4f0f7500..., options 4,593 B f277f752...,
settings cc003010..., 1,216 save files hashed). It swapped in
the v0.5.1 hotfix NRO (a61a0684..., per HOTFIX-051.md) with
opts-smoke.txt (the resident options with the RECOMP_CAM_WALLS
line removed entirely; mkopts.py asserts the absence and
swap2p.py's absent mode enforces it at swap time) and ran TWO
smoke boots:

- Boot 1 (logs/smoke-bad.log, 1,721,907 B, sha256 9cf77010...):
  the front-end fumbled; the load-prompt captures were static
  frames and the save never loaded (no mission chain in the
  log; t=641.8 still in menus). Same build, CAMWALL 0, CRASH 0.
  The coordinator closed it cleanly (running=0), named the log
  "smoke-bad" itself, and redid the boot properly.
- Boot 2 (logs/sm2.log, 2,006,780 B, sha256 87a1491a...): the
  full smoke arc - title, picker, pulse-checked load confirm
  (prompt captures differ frame to frame), character select,
  arrival, in-menu INFO/CONTROLLER captures, free-skate legs,
  clean HOME/X/A close (running=0), log pulled.

SMOKE VERDICT (boot 2, graded from sm2.log + captures):
- Version: PASS. Log line 2 "[SWITCH] JSRF Unleashed
  0.5.1-switch" (2 hits for 0.5.1-switch, 0 for 0.5.0-switch).
  Caveat: the capture named sm2-info.jpg actually landed on
  the CHEATS first-entry warning modal during tab navigation,
  so the version evidence is the log header line, not an INFO
  page capture.
- Absent-key configuration: PASS. The log's parsed-options
  dump contains NO RECOMP_CAM_WALLS entry at all - the exact
  merge-install configuration from the public crash report.
- Save load (the Woronokin repro): PASS. mssn0397 at t=158.3,
  [AREA] Stg00 (garage) t=160.5, mssn03350 t=174.8, [AREA]
  Stg30 (99th Street) t=176.0; 482 [SPEED] lines of play
  followed, and the boot later closed cleanly.
- [CAMWALL] lines: PASS, 0 (any-case camwall/cam_walls/
  camera_walls also 0).
- [CRASH]: PASS, 0 (fatal/panic also 0).
- Menu: PASS. shots/sm2-controller.jpg shows the CONTROLLER
  CAMERA section with four rows (RIGHT-STICK CAMERA, EASES
  BACK ON, HOLDS OFF, GRAFFITI CAMERA) and NO camera walls
  row.
The smoke gate for v0.5.1 publication is therefore PASSED on
console evidence (desk verification had already passed per
HOTFIX-051.md).

The pricing legs NEVER RAN: no regression-check, patrol or
dwell boots exist in the session's artifacts; the coordinator
died mid-analysis, still holding the session with the hotfix
build and smoke options resident.

Closeout (by this recovery pass, direct read-back and
restore against the session-start manifest): resident NRO
restored to v0.5.0 (39,405,765 B, sha256 4f0f7500...) and
options restored byte-exact (4,593 B, f277f752...), both
read-back verified; settings, dk_shaders.pak and dk_keys.bin
were already byte-exact. Save walk: 1,216 files, 1,214
identical, changed exactly Partition0.img and Partition5.img
(the two by-design partitions), no new files (no cache
exceptions this session), none missing. Session closed and verified in a final independent probe;
final game status running=0. The dead session's leftover ctl
driver did not take its quit (the token arrived mangled as
'quitnquit' through the cmd.exe layer, the known failure
class), so the recovery killed the session's own driver pids;
no driver processes remain. CLOSEOUT OK (recovery-verified).

Still owed from this session's commission (none ran):
(1) off-loop regression check, v0.5.0 vs its unprofiled twin;
(2) patrol pricing (b) for mw-r2-pgousept.nro, pooled -1.0%
or better, 6-8 pairs with CI; (3) off-loop pricing (c), one
area at +3.0% or better with none beyond +/-2%. Round 2 state
is otherwise unchanged: coverage 3,305, criterion (a)
satisfied by the partial-training build, (b)/(c) unpriced.

## Recovery addendum: second pricing coordinator (2026-11-13 evening)

A second session coordinator was dispatched to run the owed
legs (its working dir ~/pgo2price2). It too ended WITHOUT a
final report and appended nothing; this addendum is the third
pass's reconstruction from artifacts, plus its own verified
closeout. The project owner then moved the session work to a fresh chat;
the legs below remain owed and are the new chat's commission.

What the second coordinator actually did (all timestamps NST):
- Commissioned the twin rebuild and prepped session tooling
  in ~/pgo2price2 (ctl2s/heldctl2s driver pair, claim_backup2,
  swap2s, mkopts2; patrol metric settled: segment from the
  [AREA] Stg30 marker, mean of per-second [SPEED] values).
- Took the console session as the flight coordinator at
  2026-11-13T21:02:52Z with a complete session-start byte backup
  (~/patrol-backup-2026-11-13-pgo2price2: NRO 4f0f7500,
  options 4,593 B f277f752, settings cc003010, dk_shaders.pak
  2c3a820f, dk_keys.bin 127d15cb, 1,216 save files hashed).
- Prepared opts-price.txt and opts-segtime.txt (the latter =
  the former + RECOMP_SEGTIME=1) and started its ctl driver
  at 17:34. IT NEVER SWAPPED ANY FILE AND NEVER RAN A BOOT:
  its logs/ and shots/ are empty, and the card was verified
  byte-identical to its session-start backup at recovery (below).
  It died at ~17:34 NST leaving the session held and its driver
  idle-connected; the recovery killed the leftover driver
  processes (no inputs had ever been sent through them).

Twin identity (leg (a)'s missing arm - now exists): the
v0.5.0 release build's original pass-B1 unprofiled twin did
not survive as a file (release log: 47,028,421 B, sha256
c940a76d...; pass B2 overwrote it and the work dir was later
removed). Session prep rebuilt it 2026-11-13 from the tag
state: isolated tree ~/jsrf-nx-v050tag @ 9a17410 (tag
v0.5.0-switch), bind-mounted at the combine path, release
route pass A + chain 1-3 EXACT (9,333 entries; fingerprints
d5e56da6 -> 465aaa33; 9,222 of 9,333; 8,181 sites; 17,536
markers / 11 files) + FP pass B1 (763 marks); pass B2 not
run. Product: **~/mw-v050-twin.nro, 47,028,421 B, sha256
5fbadc940100fb0b205599755d4c06558817f2f293f1010a67a8bf4fec00e1dc**
(+ NTFS copy, hash-verified). The hash differs from the lost
original (rebuild), the size and provenance route are exact;
build log jsrf-pgo-v050twin-build.log. build slot released.

Recovery's own console contact: read-only probes only (marker
read, file hashes, applicationStatus running=0) plus ONE
screen capture verifying the foreground before any input
could be considered: HOME menu, Super Paper Mario tile
focused, JSRF tile beside it, battery 100%, nothing running.
No launch, no game input, no swap was made by the recovery;
its ctl driver (~/pgo2price3) was started for the probes and
quit cleanly (BYE) before the release.

Closeout (this pass, verified): all seven backed-up card
files re-read and byte-identical to the session-start manifest
(resident NRO v0.5.0 sha 4f0f7500, options f277f752,
settings cc003010, dk_shaders.pak 2c3a820f, dk_keys.bin
127d15cb, Partition0 6e53b710, Partition5 d143cff1) - since
no boot ran under either dead session, UDATA is untouched
outright, not merely by-design. Session closed and verified twice (in the releasing
session and again from an independent probe). Console left
at the HOME menu, game not running, card clean. SPM's queued
gpupass session is next in the console queue per the session log


STILL OWED (unchanged from the recovery entry above, now
with every arm staged on the LOQ):
(1) off-loop regression check, v0.5.0 (4f0f7500) vs its
unprofiled twin (~/mw-v050-twin.nro, 5fbadc94);
(2) patrol pricing (b) for ~/mw-r2-pgousept.nro (0072852b),
pooled -1.0% or better, 6-8 pairs with CI;
(3) off-loop pricing (c), one area at +3.0% or better with
none beyond +/-2% (protocol PGO2-DESIGN.md sec. 3: warp
dwells, 120 s leg-loop windows, R1/R2/R2/R1 interleave);
(4) P1 segtime patrol on ~/mw-segtime.nro (fbe43009) with
RECOMP_SEGTIME=1 (rule in P1-SEGTIME.md).
Round 2 state otherwise unchanged: coverage 3,305,
criterion (a) satisfied, (b)/(c) unpriced.

## Pricing session 3 (2026-11-13 evening) - CHECKPOINT 0: prep done, queue watch

Third coordinator commissioned to run
the four owed legs: (1) off-loop regression v0.5.0 vs twin,
(2) patrol pricing (b), (3) off-loop pricing (c), (4) P1 segtime.
Desk prep COMPLETE before any session: harness built fresh in
~/pgo2price3 on the LOQ from the pgo2price2 set with OWNER
renamed to the flight coordinator throughout (claim_backup3,
ctl3s FIFO driver, swap3s, closeout3, probe3 - all compile-
verified); opts-price.txt (4,557 B, sha b91f6977...) and
opts-segtime.txt carried over. (The folder already held the
recovery pass's probe files under the old owner name; untouched,
session-3 files carry the 3s suffix.) Arms re-verified on the
LOQ this session: CONTROL ~/mw-v050.nro 4f0f7500..., TWIN
~/mw-v050-twin.nro 5fbadc94..., CANDIDATE ~/mw-r2-pgousept.nro
0072852b..., SEGTIME ~/mw-segtime.nro fbe43009... - all exact.
Analysis: patrol via harness analyze.py; dwell via a new
line-index window analyzer (skip 8 SPEED lines settle after the
warp [AREA] marker, up to 120 lines, stop at the next marker) -
the pgo2r analyze2.py t-keyed windows are NOT used ([SPEED] t is
epoch seconds, [AREA] t is guest elapsed); segtime via a new
parser averaging [perf] segtime + renderer idle over the Stg30
segment. Leg 2 protocol fixed in advance: per boot 2 patrol
cycles, pair = adjacent CANDIDATE/CONTROL boots with order
alternating, 6-8 pairs, pooled delta + t-CI on pair deltas.
QUEUE: SPM took the console session at 2026-11-13T21:13:33Z
(gpupass session) - ahead of this session
per the dispatch order. This session waits read-only for SPM's
release (takeover rule (a)), or rule (b) if the console stays
continuously free for 60 min from 21:12Z with running=0 and
no SPM driver alive. Live status:
~/workspace/jsrf-next-hunts/session-2026-11-13-evening/STATUS.md.

### INCIDENT 2026-11-13 ~19:13 NST (22:43Z) - freeze in Chuo, Leg 1 Boot 1 (CONTROL)
- Boot: L1-C1, CONTROL shipped v0.5.0 (sha 4f0f7500, swap read-back verified pre-launch). Second dwell (Chuo Street, Stg11) froze; reported from the room by the project owner.
- Evidence: captures l1c1-ch-end.jpg / l1c1-freeze1.jpg / l1c1-freeze2.jpg byte-identical (md5 bb8b8d119d3fa7ae67c1a9c7e15bffcb, 232,701 B) across ~3+ min; status while frozen running=1 pid 0xCC; log pull while frozen failed (file held open); frozen frame = Yoyo mid-grind on a Chuo guardrail, fps overlay 60.
- Log (pulled after close): ~/pgo2price3/logs/l1c1.log, 4,477,662 B, sha256 97f5f5757cb015c435d7f7fbe4d281a838552793594084d91d61ade5c28a62cb, 32,401 lines. NO fatal/crash/assert/exception lines anywhere - a hang, not a crash. Tail: [GPU] register dump, NV2A DMA_PUT=DMA_GET=0x1098 (pushbuffer drained), last guest t=1141.6 ([ADXT]). AREA markers: Stg20 t=471.0, Stg11 t=845.1.
- Clocks: all 38 [SWPERF] clock samples uniform cpu 1020 / gpu 384 / mem 1331 - boot passes the stock gate.
- Rokkaku-dai (Stg20) window: COMPLETE BEFORE the freeze and log segment intact - SALVAGED for Leg 1 CONTROL: steps/s mean 60.21 (min 55, max 61, 120 lines), draws/frame 304.6, walk 15.10 ms/f, gpu 4.92 ms/f, produce-busy 15.36 ms/pass (7164 passes), renderer idle 43.9%, present 3+ share 0.00%.
- Chuo (Stg11) window: VOID for pricing (freeze in area, per protocol a frozen frame is not a dwell) - not graded, not usable. Record-only figures from its segment: steps/s 57.08 (54-58), draws/f 308.1, produce-busy 17.67 ms/pass.
- Recovery: HOME responded at OS level (capture-verified), X -> A clean close, running=0 verified. No forced kill needed. Battery 76% at 19:14 NST.
- Restoration: fresh CONTROL boot L1-C1b re-runs the Chuo dwell only, BEFORE the TWIN boots, preserving C/T/T/C per-area interleave (Rokkaku: C1,T1,T2,C2; Chuo: C1b,T1,T2,C2). First freeze of the session; a second freeze on a different arm/area gets flagged as a pattern.

### ROUTE CHANGE 2026-11-13 ~20:1x NST (the project owner's call) - Chuo dwell legs halved
- Evidence: L1-T1 Chuo window voided by Stg10 crossings at guest t=752.3 and t=830.1, both inside BACK28 legs (diagnosis from l1t1.log); the Nov 12 round-2 training Boot A Chuo dwell crossed the same way. FWD14/BACK28/FWD14 from the Chuo warp landing is geometrically too long for Stg11.
- New contained Chuo pattern for every remaining Chuo dwell in the session (T1b, a fresh CONTROL comparator boot L1-C1d, T2, C2, Leg 3 both arms): FWD7/BACK14/FWD7 x6 cycles, window grading unchanged, boundary check at grading.
- C1c's Chuo steps/s 57.47 (old route) remains in the record but is SUPERSEDED for the Leg 1 comparison; arm comparisons only on the same segment. Rokkaku and Shibuya routings unchanged.

### INCIDENT 2026-11-13 ~20:5x NST - freeze #2, L1-C1d CONTROL at the title card
- Boot froze on the JSRF title-logo card before any area (byte-identical captures md5 ad8f3f4a across ~2 min + inputs; HOME/X/A clean close). Log l1c1d-frozen.log (608,494 B, sha256 93c702b6): title phase only, thread-state-dump tail, no crash/fatal lines - a hang. Clocks 7/7 gpu 307 MHz: the boot had also lost the clock lottery. VOID on both grounds; comparator relaunching as L1-C1d2.
- Pattern for the record: both session freezes are on CONTROL v0.5.0 (Chuo at stock clocks; title at GPU 307), both hangs. No freeze yet on TWIN, CANDIDATE or SEGTIME.

### AMENDMENT 2026-11-13 20:37 NST - the project owner removes Chuo from the session; Dogenzaka substituted
- The project owner's order: "just go somewhere else" - Chuo is done for this session, no further Chuo dwell in any leg. L1-C1d3 (launched, title phase) closed clean, abandoned by order, nothing measured. Battery 46% at 20:38 NST.
- Chuo chain record: five failed/contaminated attempts (C1 freeze in Chuo; C1b GPU-307 void; T1 crossing void; C1d title freeze; C1d2 contained-v1 crossing void). All Chuo figures are record-only, not gate inputs: C1c 57.47 steps/s (old route), T1b 49.78 (contained v1), C1d2 56.65 (partial window).
- Leg 1 second area is now Dogenzaka (Stg12): T2 and C2 chain Rokkaku + Dogenzaka; Leg 1 verdict rests on Rokkaku (C1 60.21 vs T1 58.66 steps/s so far) + Dogenzaka. Optional second Dogenzaka pair skipped by the coordinator (battery/time; Legs 2-4 ahead).
- Leg 3 area set: Shibuya (Stg10), Dogenzaka (Stg12), Rokkaku-dai (Stg20); a Shibuya window voids on any Stg11 marker inside it.

### INCIDENT 2026-11-13 20:54 NST - Dogenzaka teleport destination is a mission trigger; Hikage substituted
- L1-T2 Rokkaku #2 GRADED: TWIN steps/s 56.11 (draws/f 337.3, produce-busy 17.67 ms/pass, uniform stock, log sha256 d3d2ec95). Rokkaku set now C1 60.21 / T1 58.66 / T2 56.11.
- The Dogenzaka warp landed the character on a mission/race trigger. The project owner's correction: the fault is the port's TELEPORT DESTINATION for Dogenzaka - upstream's latest release fixed their teleport points; the v0.5.0-lineage table still points at the wrong spot, and the other areas named in that upstream fix likely carry the same stale destinations here. Desk follow-up owed after the session: diff upstream's teleport destinations against this tree and list every differing point.
- The project owner pressed A to clear the prompt, entered the race, and handed the console back immediately (not interested in the mission); boot closed clean. Scripted dwell legs overlapped the mission briefly before the coordinator killed his own driver on the stop order. Dogenzaka window VOID; Dogenzaka out of the session's dwell set.
- Second area is now Hikage Street (Stg13) for Leg 1 and Leg 3 (Leg 3 set: Shibuya Stg10, Hikage Stg13, Rokkaku Stg20), one locked leg pattern from the first Hikage landing, both arms.

### LEG 1 CHECKPOINT - off-loop regression, CONTROL (v0.5.0 PGO) vs TWIN (unprofiled) - COMPLETE 2026-11-13 ~21:40 NST
All windows at uniform stock clocks (own [SWPERF] samples), 120-line dwell windows, steps/s primary.
- Rokkaku-dai Heights pair 1: CONTROL 60.21 steps/s / produce-busy 15.36 ms/pass vs TWIN 58.66 / 16.68 (TWIN -2.57% steps/s, +8.6% produce-busy).
- Rokkaku-dai Heights pair 2: CONTROL 60.05 / 15.79 vs TWIN 56.11 / 17.67 (TWIN -6.56%, +11.9%).
- Rokkaku pooled: CONTROL 60.13 vs TWIN 57.39 steps/s - unprofiled penalty -4.56% steps/s, +10.3% produce-busy, same direction in both pairs and both metrics. The v0.5.0 profile is worth real money off-loop; this is the penalty class gate (a) exists to exclude from the round-2 candidate.
- Hikage: CONTROL 60.51 vs TWIN 60.50 steps/s (produce-busy 16.52 vs 16.61) - flat at the 60 fps cap, saturated, no discrimination.
- Area history: Chuo abandoned on the project owner's order after five failed/contaminated attempts (freeze, GPU-307 void, two boundary-crossing voids, comparator-chain title freeze); its figures (C1c 57.47, T1b 49.78, C1d2 record-only 56.65) are record-only, never gate inputs. Dogenzaka removed: our teleport destination for it is a mission/race trigger (upstream fixed their destinations in their latest release; desk diff of all teleport destinations owed). Hikage substituted and completed, one window per arm. Optional second Hikage pair skipped (saturated; no information).
- The project owner-confirmed next steps: a hand-driven Chuo starter-path recording (replay-verified, locked) runs before Leg 2; Leg 3 area set is Shibuya (Stg10), Chuo (Stg11, starter-path entry + contained v2 window), Rokkaku-dai (Stg20), with Hikage (Stg13) chained as the extra area.

### 2026-11-14 coordinator-7 resume: FRZ test dwell GRADED PASS; session paused on the project owner's order
- Takeover: console free at probe (550), card exact (CONTROL 4f0f7500 + price options b91f6977; SPM 0fc64d8c untouched), session re-started 05:22:31Z byte backup ~/patrol-backup-2026-11-14-resume (1,274 save files). Old FIFO driver session was stale; relaunched, READY.
- FRZ dwell (fresh CONTROL boot, pid 0xF7): canonical arrival, CHEATS modal handled, KOGANE-CHO popup -> Fortified Residential Zone, clean free-roam landing (no mission trigger). Contained v2 x11. Log frz7.log 3,664,379 B sha e19085f7: FRZ = Stg24 (marker t=628.2, last of the boot; zero crossings), window 120/120, steps/s 55.01 (52-61), draws/f 211.6, walk 11.19 ms/f, gpu 3.55 ms/f, produce-busy 18.36 ms/pass, idle 75.0%. Clocks uniform stock 31/31. VERDICT: FRZ qualifies, takes Chuo's seat in Leg 3 (Shibuya Stg10 / FRZ Stg24 / Rokkaku Stg20 / Hikage Stg13; FRZ pattern contained v2 both arms).
- STOP (the project owner 02:02 NST): paused after the FRZ verdict. Legs 2/3/4 not started. Boot closed clean (running=0); card left as-is post-boot; session left held deliberately (no options restore, no release). Resume point = this state.

### 2026-11-14 coordinator-9 resume: LEG 2 patrol pricing COMPLETE - GATE (b) FAIL
- Takeover: coordinator 8 resumed clean (backup ~/patrol-backup-2026-11-14-legs234) but held on power (battery 25%, draining, no bolt). The project owner plugged in 03:22 NST; coordinator 9 verified charging (23% + bolt), adopted the session, ran legs 2 onward.
- Procedure fix: pair 1's first attempt was VOID for asymmetric coordinator latency inside the settled full-segment metric (X1 segment 232 s vs C1 201 s; record-only X1 34.44 / C1 35.88). All graded boots ran the LOCKED CADENCE: one driver-side dispatch from charsel-confirm to patrol end, fixed sleeps, no coordinator reads until after close; arrivals verified canonical post-hoc on every boot.
- Graded patrol steps/s (all uniform stock clocks, purity PASS, 2 cycles/boot):
  CONTROL: 36.65, 36.65, 36.75, 36.86, 36.65, 36.69 - mean 36.71
  CANDIDATE (r2 PT-USE 0072852b): 35.62, 35.67, 35.86, 35.68, 35.92, 35.75 - mean 35.75
- Pair deltas (X vs adjacent C): -2.81%, -2.67%, -2.42%, -3.20%, -1.99%, -2.56%. Paired mean -2.61% (sd 0.40%, SE 0.16%), 95% t-CI [-3.03%, -2.18%]. Pooled -2.61%.
- **GATE (b) VERDICT: FAIL.** the project owner's bar was pooled >= -1.0%; the CI lies entirely below it, so pairs 7-8 were not run (extension was for an inconclusive CI only). The round-2 partial-training USE build is ~2.6% slower than shipped v0.5.0 on the patrol it was harvested from. Walk us/draw agrees in direction, smaller (~23.0 vs ~22.8).
- Voids: three CONTROL clock-lottery losses (C2, C4, C4b all uniform GPU 307) against zero CANDIDATE losses in 7 boots; noted as a streak, unexplained - the lottery is documented boot-time and arm-independent.
- Incidents: X3's locked chain was dispatched twice by coordinator error; driver-log + capture-timestamp audit proved exactly one execution, boot graded (same proof standard as the FRZ restart incident). Battery recovered fully (91% + bolt by C5 close).
- Full per-boot tables: session folder LEG2.md. Legs 3 (gate c dwells) and 4 (P1 segtime) proceed per the run order; the cycle ship verdict is already constrained by (b).

### 2026-11-14 coordinator-9: LEG 3 gate (c) dwells + LEG 4 segtime + CLOSEOUT - SESSION COMPLETE
- LEG 3 (detail: session folder LEG3.md). All windows 120/120 at uniform stock clocks. Pooled CANDIDATE vs CONTROL steps/s: Shibuya (contained v2; standard legs crossed into Stg11 at +42 s) C 55.63 vs X 55.30 = -0.59%; FRZ C 55.21 vs X 55.73 = +0.94%; Rokkaku (standard) C 59.87 vs X 59.31 = -0.93%; Hikage C 60.49 vs X 60.52 = +0.05% (cap-saturated both arms, no information). **GATE (c) VERDICT: FAIL** - no area reaches the +3.0% gain prong (best FRZ +0.94%); the no-regression prong passes (worst -0.93%, inside +/-2%).
- Leg 3 attrition: GPU-307 voids A4, B2, B2b, B4 (each redone); freeze #3 on A2 (CANDIDATE, after its Shibuya window completed - window graded 55.29); freeze #4 on A4b (CONTROL, mid-dwell, 93/120 lines, void). A1 warp-1 dwell voided by the menu staying open after the jump (post-jump MINUS added to the template thereafter). FRZ X2 chained into B2c after A2's freeze broke the C/X/X/C order (deviation recorded in LEG3.md).
- LEG 4 (detail: LEG4.md): segtime patrol, uniform stock, 88 lines. ingest16 1069.07 us/f (1.402 us/draw), ingest32 0, narrow 204.46 us/f (0.277 us/draw), wide 0; **total 1.274 ms/f**. Renderer idle 66.9% in-window. Registered rule: total >= 0.7 keeps P1 open; narrow 0.204 < 0.8 -> **variant (a) host-side selected**; variant (b) and its headroom test not reached. No P1 build started (the cycle had to close first; it now has).
- CYCLE VERDICTS: gate (a) PASS (codegen proof, earlier); gate (b) FAIL (-2.61%, CI [-3.03%, -2.18%]); gate (c) FAIL (best area +0.94% vs +3.0% needed). **The round-2 partial-training USE build (0072852b) does not ship.** v0.5.0's profile stands as the shipped optimum on every priced surface this cycle: the r2 harvest's broader coverage bought nothing on the patrol (-2.61%) and nothing off-loop (all areas within +/-1%).
- CLOSEOUT: card restored byte-exact (NRO 4f0f7500, options f277f752 resident, settings cc003010; read-back verified via closeout3.py). dk_shaders.pak/dk_keys.bin differ from the Nov-13 backup manifest but exactly match this session's own takeover backup (073b367a/e6666242 - play-grown caches, untouched by this session's swaps); save partitions rewrote during play (by design; map jumps note they can move story progress - the session's jumps were the registered measurement warps). running=0, battery 100%, session closed and verified twice (RETR 550 + root listing). Session log noted. Desk follow-up still owed: upstream teleport-destination diff (Dogenzaka + the other areas upstream's latest release fixed).

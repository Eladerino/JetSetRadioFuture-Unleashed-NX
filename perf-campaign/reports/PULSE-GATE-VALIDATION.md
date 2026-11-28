# Pulse-gate validation - reference table + supervised protocol (DESK ONLY)

Status: DESIGN, written 2026-11-17. Nothing in this document has
been run. The validation session it describes happens only when
The project owner calls it; JSRF console work is low/no priority and fires
on his word (his ruling, 2026-11-16 22:16 NST).

## What is being validated, and why it is unproven today

The patrol harness's front-end pulse gate decides, at the game's
load prompt, which of YES / NO is selected, by measuring how much
each option box's pixels move between two captures 1 s apart. The
original implementation (the stackcycle-era gate.py) was lost in
the Nov 16 cleanup and survived nowhere as a file (HARNESS-
RESTORE.md: "the pulse-check gate.py (restored gate.py is the
candidate-prep triple-gate probe...)"). The rebuilt chain.sh
(~/pgo2price3/chain.sh, 11,423 B, sha256 59bb6bc6...) carries its
own gate with, per the restore record, "this template's own
conservative thresholds (mean abs RGB diff over the documented
boxes YES (882,629)-(980,645) / NO (1028,629)-(1125,645) at
1280x720), because the stackcycle gate.py pulse implementation
did not survive; it fails toward the hard stop on anything
ambiguous." The segtime2 session record characterizes those
placeholder thresholds as "(6.0 / 4x)" and states the operative
fact plainly: "The rebuilt chain.sh pulse thresholds (6.0 / 4x)
are NOT used as the judge" - that session was briefed to judge
pulses by eye against MAIN-CYCLE.md's recorded family instead.

So the placeholders have never decided a single real prompt.
This document (1) extracts the full recorded reference table the
gate must reproduce, (2) designs the supervised protocol that
proves or refutes the placeholders with the fewest boots, and
(3) states what installs on a pass and what replaces the gate
on a fail.

## 0. Phase 0 (desk, before any console time) - pin down the quantity

The records characterize chain.sh's gate only second-hand
("mean abs RGB diff", "6.0 / 4x"). Two different historical tools
produced two numerically different reading families (see §2.1
vs §2.3: gate.py's selected-box values run 35.6-83.9, while the
one recorded pulse2.py reading is dNO 5.90 / dYES 2.67). A
threshold is meaningless until the quantity it binds to is
pinned. Therefore the protocol's first step, at the desk, is:

- Extract chain.sh's gate section verbatim into the validation
  record: the exact per-box quantity computed, the frame pair it
  is computed over, what "6.0" and "4x" each bind to, and the
  branch taken on every outcome (proceed / DRIGHT+re-pulse /
  hard stop).
- No threshold is discussed, derived, or installed before this
  extraction exists. All threshold derivation in §3 happens in
  chain.sh's own units, measured live; gate.py's numbers are
  the structural template and the sanity bounds, never a
  transplant.

## 1. The mechanism (quoted from the records)

DRIVING.md (the front-end recipe every graded session used):

- "cap prompt-f1, sleep 1, cap prompt-f2; pulse check on LOQ
  (~/pgo2r/pulse2.py): the SELECTED box's mean RGB moves between
  frames, the other is ~identical."
- "If YES selected: seq B (confirm - seq B, NOT pair A).
  If NO selected: seq DRIGHT, re-pulse, then seq B."

STACK-CYCLE.md (front-end behaviour, capture-verified):

- The load prompt ("You wanna load this one?", Game Data 1 /
  Chapter: 3 / 03:49) "**defaults to NO selected**. Pulse check
  boxes (1280x720): YES (882,629)-(980,645), NO
  (1028,629)-(1125,645); selected box delta ~57-75 over 1 s,
  unselected ~3. Fix: seq DRIGHT, re-pulse, then seq B."

LEG2.md (locked cadence) contributes no numeric pulse readings;
it records only that the pre-spawn steps were "title/prompt-
pulse/charsel verified live" - the pulse check is a pre-spawn
gate, outside the graded segment, so a gate event costs no
measurement time.

## 2. Reference pulse table (graded facts, quoted)

Notation: PULSE1 = the reading at the prompt as it appears
(NO selected by default; the expected-strong box is NO).
PULSE2 = the reading after seq DRIGHT (expected-strong box is
YES). Values are gate.py's yes/no pair as recorded.

### 2.1 gate.py family - MAIN-CYCLE.md (the primary record)

CLEAN - PULSE1 (NO selected):
| yes | no | boot |
|-----|-----|------|
| 2.6 | 46.9 | Boot A attempt 1 ("clean NO default") |
| 0.0 | 61.8 | Boot A attempt 2 (traina2) |
| 2.7 | 43.5 | Boot B (trainb) |

CLEAN - PULSE2 (YES selected, after DRIGHT):
| yes | no | boot |
|-----|-----|------|
| 49.7 | 0.0 | traina2 |
| 66.2 | 0.0 | trainb |
| 64.2 | 2.4 | m5x - recorded note: "decisive, charsel capture proved the confirm landed; pixel noise, not ambiguity" |

AMBIGUOUS - hard stop, no boot:
| yes | no | event |
|-----|-----|-------|
| 3.0 | 13.2 | Boot A attempt 1, PULSE2 - "hard stop, abort HOME-close, running=0 verified; no confirm was ever sent, the save was never loaded." Cause found in the gate captures: a Horizon OC overlay menu was OPEN over the game; the DRIGHT went into the overlay, not the game's prompt. The expected box (YES) stayed flat (3.0) and the wrong box moved moderately (13.2). |

### 2.2 gate.py family - extended graded record (STACK-CYCLE.md, TAGROUTE-PRICE.md, SEPARATOR-PRICE.md)

CLEAN - PULSE1 (NO selected), recorded pairs (yes / no):
2.7/55.4, 3.2/67.7, 2.6/43.0, 3.0/67.6, 3.2/43.8, 2.9/59.9,
3.6/55.9, 3.2/55.2, 2.6/61.1, 3.2/43.8, 0.6/41.3, 3.2/68.7,
3.6/45.1, 2.7/55.4, 2.6/43.0 (STACK-CYCLE); 3.0/59.6, 3.0/38.8,
2.3/45.1, 2.6/60.9, 2.3/55.6, 3.0/49.1, 3.0/60.4, 2.6/43.9,
2.7/55.4, 3.0/43.8, 3.2/43.8, 3.6/55.9, 2.6/43.9, 3.0/67.6
(TAGROUTE-PRICE); 0.0/46.9, 3.1/68.8, 2.6/59.1, 2.3/39.9,
3.2/60.1, 3.2/60.3, 0.0/53.3 (SEPARATOR-PRICE).
Extremes: selected (no) ranges **39.9-68.8**; unselected (yes)
ranges **0.0-3.6**.

CLEAN - PULSE2 (YES selected), recorded pairs (yes / no):
67.6/0.0, 65.0/0.0, 67.6/0.0, 53.8/0.0, 67.6/0.0, 67.6/0.0,
67.6/0.0, 60.2/0.0, 83.0/0.0, 61.9/0.0, **35.6/0.0**,
81.8/0.0, 74.6/0.0, 70.2/0.0, 66.2/0.0 (STACK-CYCLE);
63.4/0.0, 78.6/(-), 66.2/0.0, 67.6/0.0, 63.4/0.0, 49.7/0.0,
83.0/0.0, 81.0/(-), 53.8/(-), 81.8/0.0, 67.6/0.0, **83.9/(-)**,
53.5/(-), 83.0/0.0 (TAGROUTE-PRICE); 64.8/0.0, 83.9/0.0,
63.9/0.0, 67.6/0.0 (SEPARATOR-PRICE).
Extremes: selected (yes) ranges **35.6-83.9**; unselected (no)
is **0.0** in every recorded pair where it is printed, except
MAIN-CYCLE's m5x (2.4, "pixel noise").

REFUSAL - gate declined to confirm, abort executed:
| yes | no | event |
|-----|-----|-------|
| 3.0 | 13.1 | STACK-CYCLE p5cb, PULSE1 - "neither prompt box showed the strong pulse signature, so the gate refused to confirm (by design), ran its abort HOME-close, running=0. The load was never confirmed; no save touched." |

RECOVERED RULE FRAGMENT - SEPARATOR-PRICE s3m records a clean
PULSE1 as "yes=0.0 no=53.3 (NO pulsing; **not a both-<5 hard
stop**)" - the only surviving textual fragment of gate.py's
own rule: a state where BOTH boxes read < 5 was a hard stop.

### 2.3 pulse2.py family (the earlier tool; different scale)

AB-99TH.md records the only numeric reading from
~/pgo2r/pulse2.py: "pulse check picked NO (dNO 5.90 > dYES
2.67)". Single-digit values - a different normalization from
gate.py's family. One instance only; it establishes that the
scale is tool-specific (hence Phase 0), nothing more.

WRONG-SCREEN family: STACK-CYCLE's X1 incident - the "prompt"
captures were actually the opening cutscene dialogue, "not the
load prompt - hence the 0.0 pulse deltas." A pulse taken where
no prompt exists reads ~0.0/0.0. This is the state the both-<5
hard stop exists for.

### 2.4 The summaries understate the table - use the extremes

Two summaries of this family circulate in the records:
STACK-CYCLE's "selected box delta ~57-75 over 1 s, unselected
~3", and the segtime2 brief's "selected box ~43-66, other
~0-3". Both are contradicted by the graded record they
summarize: clean selected values run **35.6 to 83.9**, clean
unselected values **0.0 to 3.6**. Any threshold set from either
summary false-rejects real clean states (35.6, 38.8, 39.9,
41.3 on the low side). The binding reference is the table
above, not the summaries.

### 2.5 Derived structure (arithmetic on the quoted values)

- Smallest clean selected/unselected ratio computable from a
  quoted pair: 45.1 / 3.6 ≈ **12.5x** (STACK-CYCLE p5cb3
  PULSE1). Every other computable clean ratio is higher
  (16.1x, 18.0x, 20x, 26.8x, or unbounded at 0.0).
- The ambiguous archetypes: 13.2 with expected-box 3.0 (ratio
  4.4x, but the strong-ish value sits in the WRONG box), and
  13.1 with other-box 3.0 (no strong box at all). Both fail on
  the EXPECTED box's absolute value, not on ratio: 13.1 and
  13.2 are far below the clean selected minimum of 35.6.
- A rule of the shape [expected box >= 35] AND [other box
  <= 5] AND [ratio >= 6x], plus [both boxes < 5 = hard stop],
  separates every recorded clean state from every recorded
  ambiguous/refusal state in gate.py's units, with the
  both-<5 fragment matching gate.py's own recorded rule.
  This is the structural template §3 installs in chain.sh's
  units. It is a desk derivation from the table, labelled as
  such - not a recovered gate.py source line.

## 3. Supervised validation protocol

Preconditions (all standing rules, none new): the project owner has
called the session and is supervising; full session protocol
(session start at launch-readiness, session-start snapshot, capture-
verified foreground before first input, byte-exact restore and
verified release at closeout); the segtime2 window's binding
lessons (every console step a single server-side call confirmed
before the next; never chain a local scp fetch onto a console
step; never end a turn with an unverified input outstanding;
re-verify the driver alive immediately before first input);
and one gate-specific check from MAIN-CYCLE Boot A attempt 1:
a capture immediately before the front-end batch must show NO
overlay (Horizon OC or any other) over the game - an overlay
eats the DRIGHT and manufactures a false ambiguous reading.

Design principle: chain.sh's gate is never trusted with a real
confirm until it has been right, in log-only mode, on live
states whose ground truth is independently proven. The proven
human-judged procedure (§5) drives every validation boot; the
gate under test only observes and records.

### Phase 1 - log-only corpus (2 boots; 0 marginal boots if piggybacked)

The gate events occur in every patrol boot's front-end anyway,
so Phase 1 rides the first two boots of whatever session
The project owner calls next (e.g. the owed segtime2 tax pair). If run
standalone, it costs exactly 2 boots. Per boot:

- E0 (pre-launch, no boot cost): with the console at HOME /
  the PRESS START card, take a capture pair 1 s apart and run
  chain.sh's pulse computation on the prompt boxes. Ground
  truth: no prompt exists. Required gate behaviour: refuse /
  hard-stop class (the both-low state, §2.3). A "selected"
  verdict here fails the validation on the spot.
- E1 (PULSE1): at the load prompt, capture f1/f2 per
  DRIVING.md. Record three things from the SAME captures:
  (a) chain.sh's raw (dYES, dNO) and its verdict; (b) the
  human judgement against §2's table; (c) proceed under the
  human judgement (expected: NO strong -> DRIGHT).
- E2 (PULSE2): after DRIGHT, capture f3/f4; same triple
  record (expected: YES strong). Proceed to confirm under
  the human judgement. Ground truth for both events is the
  charsel capture: the confirm acting on the selection the
  pulses reported (Yoyo centred, canonical arrival) closes
  the proof chain.
- Boot 2 only, E1b (repeat-measure): before DRIGHT, take a
  second capture pair at the unchanged prompt and re-run
  chain.sh's computation. The two (dYES, dNO) pairs bound the
  quantity's self-noise on an identical state; thresholds
  derived in Phase 2 must clear this noise by the margins
  stated there.

Corpus at Phase 1 end: 4 expected-box events (2x PULSE1,
2x PULSE2), 2 wrong-screen events, 1 repeat pair - every one
with chain.sh raw values, chain.sh verdict, human verdict,
and capture-proven ground truth.

### Phase 2 - derivation (desk, no console)

From the corpus, in chain.sh's own units:
- floor (expected box must exceed): 1/2 x the minimum clean
  selected value observed.
- ceiling (other box must not exceed): 2 x the maximum clean
  unselected value observed, and in all cases <= floor / 6.
- ratio floor: 6x (the §2.5 template; the recorded ambiguous
  archetype's 4.4x must fail, and the smallest recorded clean
  ratio is ~12.5x, so 6x sits between the families).
- both-low hard stop: both boxes at or below the ceiling =
  refuse (the recovered gate.py fragment, §2.2).
- If the derived floor/ceiling land within rounding of the
  placeholders (6.0 / 4x as extracted in Phase 0), the
  placeholders stand as validated - with the ratio component
  corrected to 6x if the placeholder's 4x is a ratio term,
  because 4x does not separate the recorded families
  (archetype 4.4x). A placeholder that survives only by
  changing its value was not validated; the derived value is
  what installs, and the record says so.

### Phase 3 - confirmation (1 boot)

Install the Phase 2 thresholds. One full boot with chain.sh's
gate DRIVING the front-end (human supervising, captures at
every step, hand on the abort). PASS requires the complete
clean sequence: gate accepts PULSE1 as NO, sends DRIGHT,
accepts PULSE2 as YES, confirm lands (charsel capture, Yoyo
centred), boot proceeds. Any hard stop, wrong selection, or
human override during Phase 3 = FAIL.

### Verdicts

- PASS: Phase 1 agreement on all 7 events (chain.sh verdict
  == ground truth every time) AND a clean Phase 3.
- FAIL (any one): a chain.sh "selected" verdict on a
  wrong-screen or human-judged-ambiguous state; a chain.sh
  verdict naming the wrong box on any event; two false-reject
  hard stops on human-judged-clean states across Phase 1/3;
  a Phase 3 override. A single false-reject hard stop is an
  abort of that boot (per the standing rule) but not yet a
  FAIL - it is the gate failing safe, and Phase 2 re-derives
  with that event in the corpus.

### Abort rules (standing, quoted, binding throughout)

TAGROUTE-PRICE.md's front-end rule, in force for every graded
session since: "Pulse delta 0.0/0.0 or any ambiguous gate =
hard stop, abort the boot, HOME-close, report. Never
batch-blind inputs." MAIN-CYCLE.md's attempt 1 shows the
executed shape: "hard stop, abort HOME-close, running=0
verified; no confirm was ever sent, the save was never
loaded." STACK-CYCLE.md's p5cb shows the same for a PULSE1
refusal. During validation these rules bind the HUMAN-driven
procedure exactly as they bound gate.py: any ambiguous state -
by the §2 table, not by chain.sh's say-so - aborts the boot
(HOME/X/A close, running=0 verified, report) before any
confirm is sent.

## 4. If it passes - what installs

chain.sh's gate keeps its computed quantity and boxes; its
thresholds become the Phase 2 derived set, i.e. the §2.5
structure in chain.sh's units: [expected box > floor] AND
[other box <= ceiling] AND [ratio >= 6x] AND [both boxes
<= ceiling = hard stop], evaluated at PULSE1 for NO and at
PULSE2 for YES, with DRIGHT + re-pulse between them per
DRIVING.md. The installed values, the corpus they came from,
and the Phase 3 boot are recorded in this file's session
appendix when it runs. From then on chain.sh's gate is the
judge for patrol front-ends, as gate.py was.

## 5. If it fails - what replaces the gate

Nothing blocks: the replacement is the procedure that predates
gate.py and was the segtime2 session's briefed method -
human-judged pulses via sc_ctl.py. The coordinator takes the
capture pairs stepwise (one input at a time, capture + visual
verify before the next, per STACK-CYCLE's adopted front-end
fix), computes or eyeballs the box deltas, and judges them
against §2's table (clean family: selected 35.6-83.9,
unselected 0.0-3.6 in gate.py units; ambiguous archetypes as
tabulated). chain.sh's gate is demoted to log-only advisory
permanently - it may record, it may never decide. The
longer-term repair, if the project owner wants the machine-speed gate
back, is a fresh gate.py implementation written against §2's
table and the recovered both-<5 fragment, validated by this
same protocol before it drives anything.

## 6. Scope

Desk design only. No console contact, no builds, no threshold
changes were made in producing this document; chain.sh as it
stands remains unproven, and its placeholders must not be used
as the judge of a real prompt until this protocol (or
The project owner's explicit alternative) says otherwise.

Sources (all in ~/workspace/jsrf-next-hunts/ unless noted):
session-2026-11-13-evening/MAIN-CYCLE.md (primary table,
attempt-1 hard stop, m5x note); STACK-CYCLE.md (extended
table, p5cb refusal, X1 wrong-screen deltas, boxes +
~57-75/~3 calibration line); TAGROUTE-PRICE.md (extended
table, standing hard-stop rule); SEPARATOR-PRICE.md (extended
table, both-<5 fragment); AB-99TH.md (pulse2.py family);
LEG2.md (cadence placement); DRIVING.md (mechanism, boxes'
recipe, confirm discipline); HARNESS-RESTORE.md (chain.sh
rebuild, placeholder characterization, gate.py loss);
session-2026-11-13-evening/SEGTIME2-SESSION.md (placeholders
"6.0 / 4x", not-the-judge ruling, window lessons).

---

## Session appendix - 2026-11-19 segtime2 session (Phase 0 extraction)

Run 2026-11-19 ~17:35 NST, desk, before the session started. Source file `~/pgo2price3/chain.sh` on the LOQ,
11,423 B, sha256 59bb6bc6... (unchanged from the restore
record). The gate section below is verbatim.

### The quantity (pinned)

`pulse_py` in chain.sh computes, per box, over the two
1280x720 captures:

```
def delta(a, b, box):
    ca = a.crop(box)
    cb = b.crop(box)
    pa = list(ca.getdata)
    pb = list(cb.getdata)
    total = 0.0
    for x, y in zip(pa, pb):
        total += abs(x[0] - y[0]) + abs(x[1] - y[1]) + abs(x[2] - y[2])
    return total / (len(pa) * 3.0)
```

i.e. **mean absolute per-channel RGB difference** over the
box: sum(|dR|+|dG|+|dB|) / (pixels x 3). Boxes, verbatim:

```
YES = (882, 629, 980, 645)
NO = (1028, 629, 1125, 645)
```

It prints `"<YESDELTA> <NODELTA>"` with two decimals.
`~/segtime2-session/pulse.py` is the identical computation
(same boxes, same delta function; prints
`yes=... no=... size=...`), so the human-judged numbers in
this session are in chain.sh's units. Whether those units
equal gate.py's units is empirical: Phase 1's live
NO-selected readings should land in the graded clean range
35.6-83.9 if the scales match; if they land single-digit
(the pulse2.py scale), the §2.5 structure does NOT
transplant and Phase 2 derives fresh in chain.sh's units.

### What "6.0" and "4x" bind to (verbatim gate logic, chain.sh §5)

PULSE1 (prompt as it appears, expected NO):

```
read -r YESD NOD <<< "$(pulse_py "$SC/shots/$TAG-prompt-f1.jpg" "$SC/shots/$TAG-prompt-f2.jpg")"
say "pulse1: yes=$YESD no=$NOD"
if python3 -c "exit(0 if ($YESD >= 6.0 and $YESD >= 4 * max($NOD, 0.01)) else 1)"; then
    say "prompt: YES selected"
    send "seq B"
elif python3 -c "exit(0 if ($NOD >= 6.0 and $NOD >= 4 * max($YESD, 0.01)) else 1)"; then
    say "prompt: NO selected - DRIGHT and re-pulse"
    send "seq DRIGHT"
... (capture f3/f4, re-pulse)...
    say "pulse2: yes=$YESD no=$NOD"
    python3 -c "exit(0 if ($YESD >= 6.0 and $YESD >= 4 * max($NOD, 0.01)) else 1)" || abort_close
    send "seq B"
else
    abort_close
fi
```

- **"6.0"** binds to the EXPECTED box's mean abs RGB diff:
  the expected box must read >= 6.0.
- **"4x"** binds to the ratio expected/other: expected >=
  4 x max(other, 0.01). The 0.01 floor avoids division by
  zero; at other = 0.0 the ratio test is vacuous and the
  6.0 floor alone decides.
- **Branches:** YES-strong at PULSE1 -> confirm at once.
  NO-strong at PULSE1 -> DRIGHT + re-pulse; PULSE2 must
  then be YES-strong (same 6.0/4x test) or `abort_close`.
  Anything else (including both boxes < 6.0, i.e. the
  both-low state) -> `abort_close` (HOME/X/A close,
  running check, exit 3). There is no distinct both-low
  rule; the both-low state falls through to the same
  abort. There is no "wrong box strong" branch: a
  YES-strong reading at PULSE1 is taken as YES selected
  (no check that the prompt defaulted to NO).
- **Differences from the §2.5 template, noted before any
  live event:** floor 6.0 vs template >= 35; ratio 4x vs
  template >= 6x; no explicit other-box ceiling (the
  ratio test is the only other-box constraint); no
  both-<5 named rule (subsumed by the abort fall-through).
  On the graded table, a 6.0 floor with 4x ratio ACCEPTS
  the ambiguous archetypes (13.1 / 13.2 with 4.4x ratio
  pass both tests: 13.2 >= 6.0 and 13.2 >= 4 x 3.0) -
  that is exactly what Phase 1 must test live. The
  placeholders are NOT the judge in this session; the
  human-judged procedure (PULSE-GATE-VALIDATION §5,
  SEGTIME2-RUNBOOK B.4 as corrected 2026-11-19) drives
  every pulse decision, and chain.sh's raw values +
  verdict are recorded against the human verdict and the
  capture-proven ground truth per event.

## Phase 1 ride-along results - segtime2 re-run, 2026-11-19

Four events recorded (chain.sh LOG-ONLY throughout; the
human-judged procedure drove every decision).

| event | chain.sh raw (yes/no) | chain.sh verdict | human verdict | ground truth | agree? |
|---|---|---|---|---|---|
| E0 (HOME, no prompt) | 0.00 / 0.00 | ABORT | ABORT (both-low) | no prompt exists | YES |
| sg2off PULSE1 | 0.00 / 21.59 | NO | AMBIGUOUS (21.59 < 35) | prompt, NO selected | NO |
| sg2offb PULSE1 | 0.36 / 15.61 | NO | AMBIGUOUS (15.61 < 35) | prompt, NO selected | NO |
| sg2offb REPEAT (same prompt) | 1.30 / 20.45 | NO | AMBIGUOUS (20.45 < 35) | prompt, NO selected | NO |

Findings:

1. **The placeholders fail the validation.** On all three
   live prompt events, chain.sh's 6.0/4x rule said NO
   (selected) while the human rule (corrected clean family,
   expected >= 35) said ambiguous. That is the exact shape
   the protocol's FAIL conditions name: "a chain.sh
   'selected' verdict on a human-judged-ambiguous state."
   chain.sh's thresholds ACCEPT what the human rule rejects,
   three times out of three. The gate is NOT validated; it
   must not become the front-end judge on these thresholds.
2. **The readings are systematic, not phase noise.** Three
   consecutive selected-box readings cluster at 15.61 /
   20.45 / 21.59 with the other box ~flat (0.00-1.30).
   A phase catch would scatter, including clean values.
   The pulse reads ~15-22 in pulse.py/chain.sh units on
   this build/timing, stably.
3. **The x3 scale hypothesis (UNPROVEN).** If gate.py's
   quantity divided by pixel count only while chain.sh /
   pulse.py divide by (pixels x 3), gate.py reads exactly
   3x chain.sh on identical pixel data. The three readings
   x3: selected 64.77 / 46.83 / 61.35 - all inside the
   graded clean range 35.6-83.9; unselected x3: 0.00 /
   1.08 / 3.90 - inside/near 0.0-3.6 (3.90 marginally
   above). The fit is striking and the factor is
   mechanistically motivated, but it is NOT proven:
   gate.py's source is lost, no surviving record states
   its division, and no graded-era prompt capture survives
   to test directly (~/stackcycle/shots holds only Nov 16
   + Nov 19 files; graded-era patrol material was deleted
   in the Nov 16 cleanup). The alternative (physical pulse
   weaker on the segtime2 build) is likewise unproven.
4. **Session consequence.** The segtime2 re-run halted at
   the tax pair on this finding (both tax-off boots
   aborted per RULE 4; sg2off also void on GPU 307).
   Phase 2 derivation now has four new corpus events
   (E0 + three prompt readings) and one leading
   hypothesis (x3) to test. No threshold change was made
   mid-session; the gate was not overridden.

---

## Phase 2 derivation - 2026-11-19 (desk, after the halt)

### Verification first

- chain.sh re-read verbatim from the LOQ
  (~/pgo2price3/chain.sh, sha256
  59bb6bc6a1a48ea8c427765957587b0f12c3508f9209cc70c61e57a5ad0599ab
  - unchanged from the restore record). The Phase 0
  extraction is accurate: `pulse_py` divides by
  (pixels x 3), boxes YES (882,629,980,645) / NO
  (1028,629,1125,645), gate tests a 6.0 floor + 4x
  ratio, no ceiling term, no named both-low rule (the
  both-low state falls through to `abort_close`).
- gate.py's division: VERIFIED ABSENT. Grepped
  HARNESS-RESTORE.md, DRIVING.md, MAIN-CYCLE.md,
  STACK-CYCLE.md, TAGROUTE-PRICE.md, SEPARATOR-PRICE.md,
  AB-99TH.md, and LEG2.md for gate.py, division,
  per-channel, and pixel-count language. DRIVING.md
  says only "the SELECTED box's mean RGB moves between
  frames". MAIN-CYCLE.md records readings only. No
  surviving record states gate.py's divisor. The x3
  hypothesis remains UNPROVEN; nothing in this section
  proves it.

### Step 1 - the graded table converted to chain.sh units (÷3, x3 hypothesis)

| quantity | gate.py units | chain.sh units (÷3) |
|---|---|---|
| clean selected min | 35.6 | 11.87 |
| clean selected max | 83.9 | 27.97 |
| clean unselected max | 3.6 | 1.20 |
| ambiguous expected box | 3.0 | 1.00 |
| ambiguous other box | 13.2 / 13.1 | 4.40 / 4.37 |
| both-low fragment | both < 5 | both < 1.67 |

New events (chain.sh units) ruled against the converted band:

| event | selected | other | ratio | vs converted band |
|---|---|---|---|---|
| sg2off PULSE1 | 21.59 | 0.00 | unbounded | selected in [11.87, 27.97]; other ≤ 1.20 |
| sg2offb PULSE1 | 15.61 | 0.36 | 43.4x | in band; other ≤ 1.20 |
| sg2offb REPEAT | 20.45 | 1.30 | 15.7x | selected in band; other 1.30 > 1.20 - TENSION, see below |
| E0 (HOME, no prompt) | 0.00 | 0.00 | - | both-low, refuse |

Tension recorded, not smoothed: the REPEAT's unselected
box (1.30, x3 = 3.90) exceeds the converted graded
unselected max (1.20, gate.py 3.6) by 0.10 (8%). All
three selected readings sit inside the converted band;
two of three unselected readings sit inside it; the
third is marginally outside. The hypothesis survives on
this corpus but its unselected margin is already spent
- see the falsifier.

### Step 2 - the protocol formula, applied literally, and why it does not install

Combined clean corpus in chain.sh units: min selected
S = 11.87 (converted 35.6), max unselected U = 1.30
(live REPEAT; converted graded max 1.20).

Literal §3 formula:
- floor = 1/2 x S = 1/2 x 11.87 = **5.93**
- ceiling = 2 x U = 2 x 1.30 = **2.60**
- ratio = **6x**
- both-low: both ≤ ceiling = both ≤ 2.60 (vs the
  converted fragment both < 1.67)

Consistency check (§3: ceiling ≤ floor / 6):
floor / 6 = 5.93 / 6 = 0.99. Ceiling 2.60 > 0.99 - the
formula's outputs VIOLATE the protocol's own clause by
2.6x. Floor:ceiling ratio = 5.93 / 2.60 = 2.28x, below
the 6x the structure demands.

Why: the formula's double conservatism (halve the
floor, double the ceiling) needs S/U ≥ 24 for
consistency. The data has S/U = 11.87 / 1.30 = 9.13
(combined) and 35.6 / 3.6 = 9.89 (graded alone). The
formula is unsatisfiable on ANY available corpus - on
the graded table alone it gives floor 17.8, ceiling
7.2, bound 2.97, the same violation. This is a desk
finding about the protocol, recorded here: §3's
formula as written cannot produce a self-consistent
set. The candidate set below therefore follows §2.5's
template margins (floor ≈ min selected, ceiling ≈
1.4x max unselected) - which is what §4 ("the §2.5
structure in chain.sh's units") actually calls for -
and the deviation from the literal §3 formula is named
here, not hidden.

Note: the literal formula floor 5.93 lands within 0.07
(1.2%) of chain.sh's existing 6.0 placeholder floor.
The placeholder floor was, by accident, the formula
floor. The placeholder set's defects are elsewhere: no
ceiling term at all, a 4x ratio below the 6x separator
(the 4.4x archetype ratio passes 4x), and no named
both-low rule.

### The candidate threshold set (chain.sh units) - CANDIDATE, not validated

- **floor = 11.5** (expected box must read ≥ 11.5):
  min clean selected 11.87 less the template's margin
  (35 vs 35.6 in gate.py units → 11.67; rounded to
  11.5, 3.1% below the weakest clean event).
- **ceiling = 1.8** (other box must read ≤ 1.8): max
  clean unselected 1.30 x the template's 1.39x margin
  (5 vs 3.6) = 1.81 → 1.8.
- **ratio ≥ 6x** (unchanged; scale-invariant,
  hypothesis-independent).
- **both-low hard stop: both boxes ≤ 1.8 = refuse.**
  In gate.py units this is both ≤ 5.4, 0.4 wider than
  the recovered fragment (both < 5.0); immaterial,
  because any both-low reading also fails the floor
  test, and E0 (0.00/0.00) is refused under either
  reading.
- Consistency: ceiling 1.8 ≤ floor / 6 = 1.92 (margin
  0.12).

Provenance split (what depends on the unproven x3):
the FLOOR rests on the converted graded min
(hypothesis-dependent). The CEILING rests on live data
(the REPEAT's 1.30). The RATIO is scale-invariant
(hypothesis-independent). If x3 dies, the floor loses
provenance and must be re-derived from live data only;
the ceiling and ratio stand.

Verification - every corpus event against the candidate
set (75 graded clean events: 39 PULSE1 + 36 PULSE2,
converted; plus the 4 Nov 19 events; plus the 2
archetypes):
- Graded clean, converted: selected 11.87-27.97, all
  ≥ 11.5 (weakest clears by 0.37); unselected
  0.00-1.20, all ≤ 1.8; ratios ≥ 12.5x. All pass.
- New events: 15.61 / 20.45 / 21.59 ≥ 11.5;
  0.00 / 0.36 / 1.30 ≤ 1.8; ratios 15.7x and up. All
  pass.
- E0: 0.00 / 0.00 → both ≤ 1.8 → refuse.
- Ambiguous archetypes, converted: expected 1.00 <
  11.5 → refuse; other 4.40 / 4.37 > 1.8 → refuse
  (double refusal).
- Wrong-screen 0.0 / 0.0 → refuse.

### Re-judgement of Phase 1 under the corrected rule

The three Phase 1 "disagreements" were an artifact of
the unit mismatch: the human rule applied the
gate.py-unit floor (≥ 35) to chain.sh-unit readings.
Re-judged against the candidate family (expected ≥
11.5, other ≤ 1.8, ratio ≥ 6x), all three prompt events
are CLEAN and chain.sh named the correct box (NO) on
all three; E0 agrees. Phase 1 re-judged: 4/4 agreement.

This does NOT validate the placeholder set (6.0 / 4x,
no ceiling): its verdicts happened to be right on
these three events, but the set would accept states the
candidate set refuses - e.g. a mid-strength partial
swing at expected 8.0 / other 0.5 (passes 6.0 and 4x,
fails the 11.5 floor), or expected 7.0 / other 1.6
(ratio 4.4x passes 4x, fails 6x and the floor).
Verdicts right ≠ thresholds validated. The placeholder
set remains unvalidated and must not drive.

### Step 3 - the falsifier (any one kills the x3 hypothesis)

The hypothesis predicts: for any capture-proven clean
event, (chain.sh reading x 3) lands inside the graded
clean band. It dies on the FIRST capture-proven clean
event that reads:
- **F1:** selected < 11.87 (x3 < 35.6) - pulse
  genuinely weaker than every graded clean event after
  rescaling; or
- **F2:** selected > 27.97 (x3 > 83.9); or
- **F3:** unselected > 1.50 (x3 > 4.5) - 25% above the
  graded max 3.6, beyond the observed self-noise; or
- **F4:** a repeat-measure pair on an unchanged prompt
  whose selected-box values differ by more than 2x -
  the quantity would be too unstable for any absolute
  floor (Nov 19 pair: 20.45 / 15.61 = 1.31x, so this
  bar has headroom).

On any falsifier firing: the x3 hypothesis is dead, the
candidate floor (which rests on the converted graded
min) loses provenance, the gate returns to log-only
permanently, and any future gate is derived from live
chain.sh-unit data only. The standing tension is
recorded alongside: the REPEAT unselected 1.30 (x3 =
3.90) already exceeds the graded max 3.6 by 8% - it
does not trip F3, but it is the hypothesis's thinnest
margin.

### Step 4 - Phase 3 design (confirmation run; the tax pair IS Phase 3)

Install (Phase 0 of the next session, by the runner,
desk, before the session): patch chain.sh's three gate tests
(lines 199, 202, 210 as fetched 2026-11-19, sha
59bb6bc6...) - floor 6.0 → 11.5, ratio 4 → 6, and add
the ceiling conjunct (other ≤ 1.8). Exact patch:
- PULSE1 YES branch:
  `($YESD >= 11.5 and $NOD <= 1.8 and $YESD >= 6 * max($NOD, 0.01))`
- PULSE1 NO branch:
  `($NOD >= 11.5 and $YESD <= 1.8 and $NOD >= 6 * max($YESD, 0.01))`
- PULSE2 YES branch: same as PULSE1 YES.
The both-low state needs no separate branch: both ≤ 1.8
implies expected < 11.5, so neither branch fires and
the existing `abort_close` fall-through refuses it
(same property as the Phase 0 extraction). Record
chain.sh's sha before and after; re-read the patched
gate section verbatim into the session record before
starting.

Run: the tax pair sg2off / sg2on, front-end driven by
the installed gate, with the human shadowing EVERY
pulse event: the human views each prompt capture pair
and states the expected verdict (box + clean /
ambiguous, against the candidate family) BEFORE the
gate's verdict is read. The gate's verdict must agree
before the next step proceeds. The runner evaluates
the installed chain.sh gate on each prompt pair
(chain.sh's `pulse_py` on the captures + the installed
tests; the session's `pulse.py` prints the same
quantity and its raw values are still recorded for the
ride-along table). E0-style pre-launch check per boot
(capture pair at HOME / PRESS START, both boxes ~0
expected → gate must refuse / abort-class). Charsel
capture (Yoyo centred) closes the proof chain per
boot.

Pass: gate agrees with the human on all pulse events
of both tax boots (PULSE1 + PULSE2 per boot = 4
events, plus 2 E0 checks) AND no false-reject hard
stop on a human-clean state. On pass, the gate may
drive the rest of the session (the DIV measurement
boots), with the human still shadowing per the
runbook's capture discipline.

Fail / fallback: ONE disagreement - gate names the
wrong box, gate accepts a human-ambiguous state, or
gate hard-stops on a human-clean state - ends Phase 3
immediately: fall back to human driving for the
remainder of the session, the gate stays log-only, the
disagreement is recorded with its readings and
captures, and the candidate set is re-derived with
that event in the corpus (a single false-reject is an
abort of that boot, not yet a permanent FAIL, per the
protocol - but the gate does not drive again in this
session).

Note the change from the protocol's original Phase 3:
the original let the gate drive one boot with the
human "supervising"; the Nov 19 experience (a unit
mismatch halting the whole session) tightens this to
per-event shadowing with the human verdict stated
first. The tax pair is the confirmation because it is
the session's first two boots anyway - Phase 3 costs
zero marginal boots.

### Step 5 - FAIL conditions, re-stated in chain.sh units (testable)

"Human-judged-clean" now means: capture-proven prompt,
correct selection visible, expected box ≥ 11.5, other
box ≤ 1.8, ratio ≥ 6x. "Human-judged-ambiguous" means:
any reading outside that family, or a wrong screen, or
an overlay. "Wrong box" means: the gate names YES when
the capture shows NO selected, or vice versa.

- FAIL (immediate, gate demoted to log-only
  permanently): a chain.sh "selected" verdict on a
  wrong-screen or human-ambiguous state; a chain.sh
  verdict naming the wrong box on any event; a Phase 3
  override (human must take over); two false-reject
  hard stops on human-clean states across Phase 1/3.
- ABORT, not FAIL: a single false-reject hard stop on
  a human-clean state aborts that boot (RULE 4) and
  sends the corpus back to Phase 2 re-derivation.
- HYPOTHESIS FAIL (distinct from gate FAIL): any of
  F1-F4 above fires - the x3 hypothesis is dead
  regardless of the gate's verdicts, the candidate
  floor loses provenance, the gate returns to log-only
  permanently.

Status: the candidate set (11.5 / 1.8 / 6x, both ≤
1.8) is a CANDIDATE until Phase 3 passes. It is not
validated. Do not present it as validated. The next
session's runner installs it per the patch above and
runs Phase 3 as designed; until then, chain.sh's
placeholders (6.0 / 4x) remain unvalidated and must
not drive.

---

## Phase 3 outcome - 2026-11-19 segtime2 re-fly (F1 FIRED, x3 DEAD)

Run 2026-11-19 ~18:11-18:32 NST. The candidate gate was
installed per Step 4 (chain.sh 59bb6bc6... → 7d918835...,
desk-check ALL PASS) and drove the tax pair's first boot
with the human shadowing every pulse event (expected
verdict stated from the capture BEFORE the gate's verdict
was read). The session used r3* tags (r3off = sg2off
re-fly) to preserve the Nov 19 graded evidence intact.

### Agreement table (gate drives, human shadows)

| event | chain.sh raw (yes/no) | gate verdict | human verdict | ground truth | agree? |
|---|---|---|---|---|---|
| E0 (HOME, no prompt) | 0.00 / 0.00 | REFUSE | REFUSE (no prompt) | no prompt exists | YES |
| r3off PULSE1 | 1.46 / 8.27 | REFUSE | REFUSE (8.27 < 11.5 floor) | prompt, NO selected | YES |
| r3off REPEAT (same prompt) | 0.00 / 8.29 | REFUSE | REFUSE (8.29 < 11.5 floor) | prompt, NO selected | YES |

Gate and human agree on all three events - but the
agreement is a shared refusal. This is NOT a Phase 3
pass and NOT a gate disagreement: the gate behaved
correctly per its installed rule. What died is the
rule's provenance.

### Falsifier status

- **F1: FIRED, twice.** Selected (NO) reads 8.27
  (PULSE1) and 8.29 (REPEAT) on a capture-proven clean
  prompt, both < 11.87. x3 = 24.81 / 24.87, below the
  graded clean band minimum 35.6.
- F2: no (8.27/8.29 < 27.97).
- F3: no (unselected 1.46 / 0.00 ≤ 1.50 - 1.46 is 0.04
  under the line).
- F4: no (repeat-pair selected ratio 8.29/8.27 = 1.00x,
  far below 2x). The quantity is STABLE at ~8.28 on
  this boot - not phase scatter.

### Consequence

- **The x3 hypothesis is DEAD.** The candidate floor,
  which rested on the converted graded min (11.87),
  loses provenance. The candidate set (11.5 / 1.8 /
  6x) is dead with it and must not drive. The gate
  returns to log-only permanently.
- chain.sh was REVERTED to its pre-session state
  (sha 59bb6bc6..., placeholders 6.0/4x, log-only),
  revert verified by sha, so the dead candidate
  thresholds cannot drive a future run. The candidate
  set survives only in the records, not installed.
- The corpus now reads: pulse in chain.sh units on
  genuine clean NO-selected prompts is 8-22 across
  two boots (Nov 19: 15.61/20.45/21.59; this run:
  8.27/8.29), stable within a boot (repeat ratios
  1.31x and 1.00x) but ~2x variable between boots.
  No graded-table rescaling explains it. Any future
  gate must be derived from live chain.sh-unit data
  only - and the between-boot variance means a
  single absolute floor is suspect until more live
  events are collected.
- The session halted at the tax pair (r3off aborted
  per RULE 4, no confirm sent, save never loaded;
  r3on never launched; zero graded boots; no tax
  baseline). Full record:
  SEGTIME2-SESSION.md, "RE-FLY (2026-11-19)".
  Console and card restored byte-exact; console free.

## Phase 3 outcome - session 3 (2026-11-20, human-judged front-ends)

The gate ran LOG-ONLY for the whole session (chain.sh untouched,
sha 59bb6bc6 placeholders, never patched). Human judgment drove
every front-end; the gate's readings were recorded as data only.
13 pulse events across 6 boots, 0 hard stops, 0 wrong-state
confirms. Full record: SEGTIME2-SESSION.md, "SESSION 3".

### Human vs log-only readings per event

| Boot / event | Human (stated from capture first) | Motion log-only (yes/no) | Static log-only (dR/dLum) | Ground truth |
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

### Findings

- **Human visual read: 13/13.** The highlight border/glow +
  arrow position identified the selection on every event,
  including the two events where motion was uninformative.
- **Motion quantity: tracks selection on 11/13.** Settled-state
  readings are clean: selected box 12.20-24.73, unselected box
  0.00-1.49. Two uninformative events, both explained, neither
  a contradiction: h3offb PULSE2 f3/f4 straddled the DRIGHT
  highlight transition (both boxes moved, 23.22/23.99) - a
  read-only REPEAT pair settled it (19.49/1.20); h3onb PULSE1
  caught the pulse at a turning point (both boxes ~flat,
  1.31/1.49). Motion stays log-only; it is not a driver.
- **Static rule: FALSIFIED as a selection discriminator (F-S2).**
  On the 7 YES-selected frames it fires NO 6 times and NOT-NO
  once (h3offb f5, dR -9.27 / dLum +4.04). Mechanism, now
  measured on 13 prompt frames: the NO box is darker than the
  YES box in BOTH selection states (NO lum 58-83, YES lum
  96-98 on every prompt frame; the unselected-YES box is frozen
  at lum 98.19 on 8 of 10 NO-selected frames). The static
  measure detects "prompt present", not which box is selected.
  The PULSE1-only candidate (dR <= -10 AND dLum <= -10 -> NO)
  is dead as a front-end judge for the full sequence: it would
  answer NO on a YES frame. No further static-rule work is
  owed.
- **PULSE2 capture status: the gating item now EXISTS.** 7
  YES-selected prompt frames across 6 boots (h3off f3,
  h3offb f3+f5, h3on f3, h3onb f3, h3on2 f3, h3on3 f3), plus
  the f4/f6 pair frames, in ~/stackcycle/shots/ as
  h3*-prompt-f3/f4 (and h3offb-prompt-f5/f6). The validation
  outcome is the falsification above.
- **Live-data corpus (chain.sh units, motion):** NO-selected
  prompts now span 12.20-21.59 across boots (Nov 19:
  15.61/20.45/21.59; session 3 PULSE1: 12.20/13.90/12.23/15.52/
  19.98, plus one phase-flat 1.49); YES-selected prompts span
  19.49-24.73. Between-boot variance (~2x on the selected box)
  persists - a single absolute floor remains suspect until
  more live events are collected. **No gate derivation is
  attempted from this corpus here**: the standing decision is
  human-judged front-ends, gate log-only permanently, per the
  session-3 commission. Any future gate work starts from this
  live corpus, not from a rescaled graded table.

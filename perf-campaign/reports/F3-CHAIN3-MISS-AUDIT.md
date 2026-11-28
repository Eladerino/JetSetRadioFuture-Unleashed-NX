# F3 chain3-miss audit - the five C4 leaves vs chain3's criteria

Desk audit, 2026-11-20. Commissioned as CENSUS-DOSSIER §6 F3
("run chain3's criteria against each leaf and record the
disqualifying rule"). Pure desk work: no console contact, no builds,
no GitHub writes, no build slot. READ-ONLY SSH file access to
The project owner's LOQ.

Method: the five leaf bodies plus their direct call-site lines were
extracted from the generated C on the LOQ into
`f3-audit/f3_leaves.txt`, and every distinct caller's locals line into
`f3-audit/f3_callers.txt` (scripts `f3_extract.py`, `f3_callers.py` in
the same directory; run on the LOQ, outputs scp'd back). The verdicts
below come from the VENDORED chain3 script
(`~/workspace/jsrf-rung-a-census-2026-11-09/passes/jsrf_inline_leaves.py`)
by direct import - `callee_body` was called on each extracted body,
not reimplemented. Statement counts use that module's own
`BOILERPLATE`/`LABEL` predicates over the lines it would collect
(glue only; validated against the one PASS case, where the count
equals `len(callee_body(... )["stmts"])` exactly). Caller-locals
verdicts apply `rewrite`'s rule (`callee regs ⊆ caller regs`, and
x87 top if the callee needs it) to the extracted caller locals lines.

## 0. Gen provenance (what was audited)

- Tree: `jsrf-nx-combine` on the LOQ (WSL),
  branch `main`, HEAD `e6c5cabf0c5e5fc94eafbb0825c4b6398d3d9691`
  ("README: describe widescreen as one merged setting",
  2026-11-16 09:18:48 -0330). `git status`: clean except untracked
  `game_extracted/`. Gen files are generated output (untracked), so
  provenance is HEAD + file hashes, not a tracked state.
- Gen dir: `port/recomp/gen`, 10 files (`recomp_0000.c`-`recomp_0009.c`),
  9,235 functions, 27,210 `RECOMP_ABI_CALL` lines, 8,189
  `/*... inlined */` lines - i.e. this is POST-chain3 gen (chain3
  already ran; 8,189 sites matches the merged-main lineage figure in
  STACK-PRICE, vs 8,181 for the pre-c716a13 tag lineage).
  `recomp_0008.c` sha256
  `5ac589a422e81fec6973eb2dec980e2bdedd76c460a65fdbdad9688671bb13d3`
  (3,180,529 B); `recomp_0000.c` sha256
  `4383822cca8b2c14a086cd9d8460dae601eedb0a5c98e52fa85c39f26462e4c4`
  (9,605,971 B); all ten hashes in `f3-audit/f3_leaves.txt`.
- Production chain3 on the LOQ:
  `tools/regen/jsrf_inline_leaves.py`, sha256
  `10bee9a9ed607592ea6a2fe64997a5dc781f13faa0d7803ded3491f663e6452e`,
  tree-clean, last commit `c716a13` (2026-11-12, "Regen: admit
  sub_00190FB0 to the leaf-inliner hot set"). Caps identical to the
  vendored script (`MAX_STATEMENTS = 24`, `HOT_STATEMENTS = 72`) but
  HOT has a 5th entry, `sub_00190FB0` - the vendored script on this VM
  is the PRE-c716a13 version (HOT = the four originals only). Both
  verdicts are recorded per leaf below: "VENDORED" (the criteria as
  tasked) and "PROD-HOT" (the chain3 that actually produced this gen,
  same function, HOT + `sub_00190FB0`).
- Scope note: chain3 never rewrites callee bodies, only call sites,
  and none of the five bodies contains an inlined site, so each body
  below is identical in the pre- and post-chain3 gen - the Skip
  reasons are what chain3 itself would have recorded on its run.
  Fan-in counts below are the gen as it stands: remaining
  `RECOMP_ABI_CALL` sites + already-inlined sites.

Caps for reference: `MAX_STATEMENTS = 24`; `HOT_STATEMENTS = 72`;
HOT = `sub_001BAB20`, `sub_0006E130`, `sub_001BADB0`, `sub_00190750`
(+ `sub_00190FB0` in production only). None of the five leaves is in
HOT under either version except `sub_00190FB0` (production only).

Common to all five (so none fails on these rules): every body HAS a
locals line ("not rewritten (no locals line)" - no), HAS an entry
label ("no entry label" - no), has exactly ONE `RET`-matched return,
has NO goto out of the function ("a goto out of the function" - no),
and needs NO x87 top (fp = False for all five).

## 1. sub_00197EF0 - DISQUALIFIED, structural (tail jump) + too long

- Location: `recomp_0008.c:39969-40078`, body lines 39971-40077 (107
  lines), body sha256
  `90dda327c1e23a4556925f353880d45b6e7776793e91cd8a723128d3fa9306e5`.
- Vendored verdict: `Skip('has return')`. Production-HOT verdict:
  identical, `Skip('has return')`.
- Mechanism behind the verbatim reason: the switch fallthrough line
  (`recomp_0008.c:39995`) is
  `g_seh_ebp = ebp; { RECOMP_RL_SPILL RECOMP_ITAIL(_jt); } return; }`
  - a tail jump through `RECOMP_ITAIL` to a computed target. The
  BANNED list checks `"return"` before `"RECOMP_ITAIL"`, so the
  script's recorded reason is `has return`; the rule it expresses is
  the docstring's "no tail jump". The body is a 6-entry jump table
  (`MEM32(eax * 4 + 0x197F74)`) over 10 labels with a computed-tail
  default arm.
- Statement count: **76** counted statements vs cap 24 (and vs the
  HOT cap 72 - still over). Raw stmts 89, labels 10, returns 1,
  no inner ABI calls, no goto out of the function.
- Regs/fp needs: `{g_eax, g_ecx, g_edx, g_esi, g_edi, g_esp}`,
  fp = False.
- Fan-in in the gen: **28 ABI_CALL sites, 0 inlined** - all 28 in the
  single caller `sub_00197F90` (`recomp_0008.c:40252-40577`). That
  caller has all needed locals (full set incl. `g_ebx`) - caller
  locals are NOT the blocker; all 28 sites would pass `rewrite`'s
  locals check if the callee were eligible.
- Census weight: 0.93% of main-census arc volume (397,098,108 arcs,
  rank 16); 0.56% in round-1.
- Bottom line for this leaf: doubly disqualified. A cap relaxation
  cannot help it (76 > 72 even at the HOT cap), and HOT admission
  alone would still hit the tail-jump rule. Inlining it would need a
  chain3 rule change for computed tail jumps AND a cap above 76.

## 2. sub_001916C0 - DISQUALIFIED, structural (tail call)

- Location: `recomp_0008.c:24055-24116`, body lines 24057-24115 (59
  lines), body sha256
  `747239fc5c1c83849db2970d6a46ab8aa3c255f1ab7b72909f07f5b0b3aa90a1`.
- Vendored verdict: `Skip('has return')`. Production-HOT verdict:
  identical, `Skip('has return')`.
- Mechanism behind the verbatim reason: the second exit path
  (`recomp_0008.c:24108`) is
  `g_seh_ebp = ebp; { RECOMP_RL_SPILL sub_00191530; } return; /* tail jmp 0x00191530 */`
  - a tail call to `sub_00191530` (its return is the callee's return).
  Again the BANNED list hits `"return"` first, so the recorded
  reason is `has return`; the rule expressed is the docstring's "no
  call that needs its registers stored" / "no tail jump". The body
  has 7 labels, 1 RET-matched return, no goto out of the function.
- Statement count: **34** counted statements vs cap 24 - over the
  standard cap, but UNDER the HOT cap of 72. Raw stmts 44, labels 7.
- Regs/fp needs: `{g_eax, g_ecx, g_edx, g_esi, g_esp}`, fp = False.
- Fan-in in the gen: **8 ABI_CALL sites, 0 inlined**, across 7
  distinct callers: `sub_00190160`, `sub_001903A0`, `sub_001905F0`,
  `sub_00199060`, `sub_001991C0`, `sub_00199300`, `sub_001993A0` (x2).
  All 7 callers have every needed local - caller locals are NOT the
  blocker; all 8 sites would pass `rewrite`'s locals check if the
  callee were eligible.
- Census weight: 0.75% of main-census arc volume (323,156,978 arcs,
  rank 21); 0.51% in round-1.
- Bottom line for this leaf: cap relaxation alone is NOT sufficient
  (the tail call blocks first), but it is the only leaf besides
  `sub_00012A20` where a cap change is even in range: a tail-call
  rule change PLUS HOT admission (34 ≤ 72) would admit it at all
  8 sites.

## 3. sub_00190FB0 - PASSES (production); already inlined at all 8 sites

- Location: `recomp_0008.c:22755-22804`, body lines 22757-22803 (47
  lines), body sha256
  `d9b83717e0e4e8acb7cb3a5bf611ce9b01c6b01a9e1d9bb2556f8f1ecffd82da`.
- Vendored verdict: `Skip('too long')` - **37** counted statements
  vs cap 24 (raw stmts 38, labels 1, returns 1, straight-line, no
  inner calls, no gotos at all).
- Production-HOT verdict: **PASS** - `regs=['g_eax', 'g_ecx',
  'g_edx', 'g_esp']`, fp = False, stmts = 37, jumps = False
  (straight-line, labels stripped, single return at the end).
  37 ≤ 72 under the HOT cap c716a13 gave it.
- Fan-in in the gen: **0 ABI_CALL sites, 8 already-inlined sites**
  - 4 in `sub_00190240` (`recomp_0008.c:20922-20943`) and 4 in
  `sub_001962B0` (`recomp_0008.c:36460-36601`). The two hot callers
  the c716a13 commission named. There is nothing left to inline.
- Census weight: **0 in the main census** (absorbed into
  `sub_001962B0`, whose cfg changed and whose mass scaled x3.26 -
  GUEST-COST-CENSUS §2.3); 0.83% in round-1. This is the proof the
  treatment works as scoped, and it is already banked.
- Bottom line for this leaf: NOT a miss in the current gen. The
  vendored (pre-c716a13) script still calls it "too long", which is
  exactly why c716a13's HOT admission was the fix - and the fix is
  already in the shipped lineage. It contributes 0 further headroom.

## 4. sub_00012A20 - DISQUALIFIED on length only; cap-relaxable, at half its sites

- Location: `recomp_0000.c:6569-6661`, body lines 6571-6660 (90
  lines), body sha256
  `b7bb9f110cd79dff374569d17e4ce4118772020bdbd2dfe7280d0765364c46ec`.
- Vendored verdict: `Skip('too long')`. Production-HOT verdict:
  identical, `Skip('too long')` (it is not in HOT under either
  version).
- Statement count: **59** counted statements vs cap 24 - over the
  standard cap, but UNDER the HOT cap of 72 (raw stmts 72, labels
  10, returns 1). No inner ABI calls, no tail jump, no goto out of
  the function, no fp need. Length is its ONLY disqualifier.
- Regs/fp needs: `{g_eax, g_ebx, g_ecx, g_edi, g_edx, g_esi, g_esp}`
  (all seven regs), fp = False.
- Fan-in in the gen: **8 ABI_CALL sites, 0 inlined**, across 2
  callers - `sub_000131A0` (4 sites, `recomp_0000.c:8450-8465`) and
  `sub_000131F0` (4 sites, `recomp_0000.c:9350-9365`).
- Caller locals - the one place in this audit the `rewrite`
  "caller lacks a local" skip bites:
  - `sub_000131F0`: full locals set - **4 sites OK**.
  - `sub_000131A0`: locals line is only
    `g_ecx, g_esi, g_esp` - it LACKS `g_eax`, `g_ebx`, `g_edi`,
    `g_edx` (chain2 gave it only the regs it uses). **4 sites
    would be skipped by `rewrite`** even if the callee were
    admitted. Those 4 sites need chain2 to give the caller the
    missing locals (or an inliner change), not just a HOT admission.
- Census weight: 0.85% of main-census arc volume (362,708,609 arcs,
  rank 17); 0.46% in round-1.
- Bottom line for this leaf: the ONLY leaf a pure cap relaxation
  admits - adding it to HOT (59 ≤ 72) inlines 4 of its 8 sites, the
  `sub_000131F0` half. The `sub_000131A0` half stays out on caller
  locals.

## 5. sub_001916B0 - DISQUALIFIED, structural (inner ABI call); length is fine

- Location: `recomp_0008.c:24023-24047`, body lines 24025-24046 (22
  lines), body sha256
  `fafc8dd5a99ce81f2e58822a24e80679637a9bb50ce93816977e2d974b19c611`.
- Vendored verdict: `Skip('has RECOMP_RL_SPILL')`. Production-HOT
  verdict: identical, `Skip('has RECOMP_RL_SPILL')`.
- Mechanism behind the verbatim reason: the body unconditionally
  calls `sub_00191530` (`recomp_0008.c:24039`):
  `PUSH32(esp, 0x001916BEu); { RECOMP_RL_SPILL RECOMP_ABI_CALL(0x00191530u, sub_00191530); RECOMP_RL_RELOAD } /* call 0x00191530 */`.
  The BANNED list hits `"RECOMP_RL_SPILL"` before
  `"RECOMP_ABI_CALL"`, so the recorded reason is
  `has RECOMP_RL_SPILL`; the rule expressed is the docstring's
  "makes no call that needs its registers stored". One call, on the
  only path - the body is otherwise a 2-label, 1-return straight
  line.
- Statement count: **7** counted statements vs cap 24 - comfortably
  UNDER the standard cap (raw stmts 12, labels 2, returns 1).
  No cap relaxation of any size helps this leaf.
- Regs/fp needs: `{g_eax, g_esp}` only, fp = False.
- Fan-in in the gen: **77 ABI_CALL sites, 0 inlined**, across **64
  distinct callers** (full list in `f3-audit/f3_callers.txt` - the
  widest fan-in of the five; includes six top-25 functions'
  neighbourhoods). All 64 callers have the needed locals
  (`g_eax` + `g_esp` is a subset of every caller's set) - caller
  locals are NOT the blocker at any of the 77 sites.
- Census weight: under 0.32% in round-1 (below rank 30;
  CENSUS-DOSSIER §3.3); not in the main census top 25.
- Bottom line for this leaf: structurally disqualified under chain3
  as written. Inlining it would need a rule change (e.g. inline the
  inner `sub_00191530` call first, or allow one level of nesting) -
  not a cap change. Note the inner callee `sub_00191530` is also the
  tail-call target that disqualifies `sub_001916C0`, so the two
  leaves share one downstream function.

## 6. Summary table

| Leaf | TU | Vendored `callee_body` | Counted stmts / cap | Regs needed | ABI sites (gen) | Inlined sites | Callers | Caller-locals block? |
|---|---|---|---|---|---|---|---|---|
| sub_00197EF0 | 0008 | `has return` (tail jump via `RECOMP_ITAIL`) | 76 / 24 (72 HOT) | eax, ecx, edx, esi, edi, esp | 28 | 0 | 1 (sub_00197F90) | No (28/28 OK) |
| sub_001916C0 | 0008 | `has return` (tail call to sub_00191530) | 34 / 24 (72 HOT) | eax, ecx, edx, esi, esp | 8 | 0 | 7 | No (8/8 OK) |
| sub_00190FB0 | 0008 | `too long` (37) - but PROD-HOT: PASS | 37 / 24 (72 HOT) | eax, ecx, edx, esp | 0 | 8 | 2 | n/a (done) |
| sub_00012A20 | 0000 | `too long` | 59 / 24 (72 HOT) | all 7 regs | 8 | 0 | 2 | Yes - 4/8 (sub_000131A0 lacks eax, ebx, edi, edx) |
| sub_001916B0 | 0008 | `has RECOMP_RL_SPILL` (inner ABI call to sub_00191530) | 7 / 24 | eax, esp | 77 | 0 | 64 | No (77/77 OK) |

Remaining un-inlined ABI sites across the four misses: 28 + 8 + 8 + 77
= **121 sites**. None of the five fails on "no entry label",
"not rewritten (no locals line)", or "a goto out of the function";
none needs the x87 top.

## 7. Bottom line - what this does to the C4 headroom estimate

The C4 estimate (+0.5 to +1.5% steps/s if inlined at all sites,
CENSUS-DOSSIER §5 C4) was written against round-1's census over the
four leaves' combined 2.36% of arc volume (plus `sub_001916B0` under
0.32%). The audit splits that band three ways:

- **Already banked: `sub_00190FB0`.** Its 0.83% round-1 weight is
  already absorbed (main-census weight 0) via c716a13's HOT
  admission - 8/8 sites inlined. It is not a miss and contributes
  nothing further. The vendored script still says "too long" for it,
  which is a property of the vendored (pre-c716a13) script, not of
  the shipped gen.
- **Retrievable by relaxing a cap alone: `sub_00012A20` only, at half
  its sites.** HOT admission (59 ≤ 72) inlines the 4 `sub_000131F0`
  sites; the 4 `sub_000131A0` sites stay out on caller locals. That
  is roughly half of one leaf's weight - about a tenth of the
  2.36% round-1 basis the band was written on, i.e. order
  +0.05-0.15% steps/s if the band is scaled linearly by admissible
  weight (a scaling of an estimate, not a measurement).
- **Structurally disqualified - no cap helps:**
  `sub_00197EF0` (tail jump AND 76 stmts > 72 HOT cap - needs a
  tail-jump rule change and a cap above 76), `sub_001916B0` (inner
  ABI call; length fine at 7 stmts), and `sub_001916C0` (tail call;
  HOT admission would only become relevant after a tail-call rule
  change, 34 ≤ 72). Together these three carry 0.93% + 0.75% +
  under 0.32% of arc volume (main census for the first two) - the
  bulk of the band's remaining weight.
- **Net:** the C4 headroom as originally scoped (+0.5-1.5%) is
  mostly NOT retrievable by the cheap lever (a cap/HOT change).
  What a HOT-only change buys is `sub_00012A20` at 4 sites - a
  tenth of the band, order +0.05-0.15%. The rest of the band would
  need chain3 rule changes for tail jumps/tail calls and nested
  calls, each of which is a correctness-adjacent change to the
  inliner, not a tuning knob. The dossier's "cheap to verify at the
  desk" framing holds for the audit itself; the fix side is no
  longer cheap for three of the four remaining leaves. If the
  owning chat wants any of it, the smallest scoped step is HOT
  admission for `sub_00012A20` (4 sites) - and even that reprices
  the PGO profile, since it changes gen text and CFG checksums the
  way c716a13 did (+8 sites, and a cfg change in the absorbing
  caller).

## 8. Reproducibility

- Raw extraction: `~/workspace/jsrf-next-hunts/f3-audit/f3_leaves.txt`
  (bodies with line numbers, all call-site lines, gen file hashes,
  HEAD) and `~/workspace/jsrf-next-hunts/f3-audit/f3_callers.txt`
  (per-caller locals verdicts, all 64 `sub_001916B0` callers).
- Extraction scripts: `f3-audit/f3_extract.py`,
  `f3-audit/f3_callers.py` (read-only; run on the LOQ via scp +
  `wsl python3`, outputs scp'd back).
- Verdicts: `f3-audit/f3_analyze.py` - imports the vendored
  `jsrf_inline_leaves.py` and calls `callee_body`; re-running it
  reproduces every Skip reason and statement count in §1-§5.
- Census weights: GUEST-COST-CENSUS.md §2.2/§3.3 (main census) and
  CENSUS-DOSSIER.md §3/§5 C4 (round-1 census).
- LOQ access: read-only throughout. No LOQ build session started, no
  builds, no tree modifications (chain3 file verified clean), no
  console contact Two files were
  left on the LOQ outside the tree (`f3_extract.py`,
  `f3_callers.py`, plus their WSL-side outputs
  `f3_leaves.txt`, `f3_callers.txt`) -
  scratch, safe to delete.

# Method-split design - the per-method dispatch instrument for JSRF's 99th Street walk

Desk-only design, Nov 26, 2026. No console contact, no claims, no launches,
no inputs, no builds, no implementation. Design only - the build and flight
are a future decision, not this record.

## 1. Where we are

Walksplit closed with the loop exonerated and dispatch convicted
(WALKSPLIT-REFLY.md, r8/r10). Boot B patrol window (n=175, stock clocks):

| bucket | ms/frame | share |
|---|---|---|
| walk total | 13.28 | - |
| decode (scan loop ALONE) | 2.50 | 18.8% |
| **method runs (per-command dispatch)** | **8.47** | **63.8%** |
| fence check | 0.71 | 5.3% |
| index runs | 0.51 | 3.8% |
| single methods | 0.085 | 0.6% |
| sync waits | 0.94 | 7.1% |
| walks/frame | 150.9 | - |
| boundaries/frame (level 2) | 117,813 | probe ~0.90 ms/f |

Even subtracting the whole ~0.90 ms/f level-2 probe cost from method runs
(~7.6 ms/f), dispatch dominates. The next lever is inside method dispatch.
This instrument is the per-method split the r10 record names.

## 2. The dispatch path as found (LOQ clone, main ca192a0)

Verified by reading the code, not from memory. The executor is the DK
executor; the scan loop is `nv2a_pb_scan` (`src/kernel/nv2a_pb_scan.c`).
Each command header carries (count, subch, method, noninc) and takes one
of three paths:

1. **Index bulk** - noninc, subch 0, method 0x1800/0x1808, count > 0:
   `nv2a_pb_exec_indices` → `nv2a_pb_exec_run` (level-2 bucket WS_IDX).
2. **Deko3D run** (`#if defined(XBOXRECOMP_DEKO3D)`, bulk params present,
   no fence in the run): fence check, then `nv2a_pb_exec_run`
   (level-2 buckets WS_FENCE + WS_RUN).
3. **Word by word** - everything else (fence in the run, no bulk params):
   one `nv2a_pb_exec_method` call per word (level-2 bucket WS_METHOD).

`nv2a_pb_exec_run` (`src/kernel/nv2a_pb_exec_dk.c:2757`) fast path
(subch 0, `pb_fast()`):

- noninc switch: `NV097_ARRAY_ELEMENT16` (0x1800), `0x1808`
  (ARRAY_ELEMENT32), `NV097_INLINE_ARRAY` (0x1818) - bulk data ingestion,
  each case returns early. Index words also counted in `s_ws.idx`,
  inline in `s_ws.inl`.
- VP range `0x0B00-0x0C00` (`NV097_SET_TRANSFORM_PROGRAM` 0x0B00 to
  `NV097_SET_TRANSFORM_CONSTANT` 0x0B80 + 0x80): `vp_upload_run`
  (program + constant uploads; counted in `s_ws.prog` / `s_ws.consts`).
- Per-word loop: `s_plain[m/4]` → `shadow_write` (cheap register write,
  counted in `s_ws.plain`); otherwise `nv2a_pb_exec_method(0, m, p[i])`.

`nv2a_pb_exec_method` (`nv2a_pb_exec_dk.c:2266`) is a SMALL switch -
~25 cases, not hundreds. The ones that do real work per call:

- `NV097_SET_BEGIN_END` (0x17FC), param == 0 (END): calls
  `draw_immediate()` / `draw_inline_array()` / `draw_primitive()` -
  **the draw submission**, the handoff to the renderer. The BEGIN half
  only resets primitive state (cheap).
- `NV097_DRAW_ARRAYS` (0x1810): expands start..start+count-1 into the
  index buffer (count ≤ 256). The comment says this is the method JSRF
  actually draws with.
- `NV097_CLEAR_SURFACE`: `clear_surface(param)`.
- The rest (surface clip/format/pitch, blend, texture offset/format/
  address/control, flip read/write/modulo, semaphore) are flag sets and
  dirty marks - cheap per call.

## 3. What the existing counters already say - and what they don't

Steady patrol word mix, from the r10 log's own `[perf] pushbuffer` lines
(~278,000 words/frame, stable across windows):

| category | share | words/frame |
|---|---|---|
| indices | 45-48% | ~128,000 |
| transform constants | 6-7% | ~19,000 |
| programs | 11-12% | ~31,000 |
| shadow-only state | 18% | ~50,000 |
| **the rest (exec_method calls)** | **18%** | **~50,000** |
| inline vertices | 0% | ~0 |

Draws: 855/frame, 143 vertices/draw (r10 `[perf] deko3d` line). So the
nested hot-method brackets below fire ~855 END calls + ~855 DRAW_ARRAYS
calls per frame.

Two facts from the source that shape this design:

- **A per-method COUNT of "the rest" already exists** - `s_rest[]`,
  `rest_note`, `nv2a_pb_exec_rest_top` (`nv2a_pb_exec_dk.c:2114-2150`),
  gated by `RECOMP_PB_REST=1`, printed as "; the rest by method:" on the
  pushbuffer line. It is OFF by default, and its own comment says why:
  *"in JSRF's streets no method leads (none over 1% of the words), and
  the counting was 7% of the walk's own time."* The r10 log has no
  rest-by-method suffix because the env var was not set.
- **That comment is about WORDS, not TIME.** No method leads by volume -
  but time per word is not uniform: an END call submits a draw, a blend
  write sets a flag. A method with 2,000 words/frame at ~1 µs each is
  2 ms/f; a method with 10,000 words/frame at 3 ns is 0.03 ms/f. The
  counts cannot settle the time question. That is exactly what this
  instrument is for - and the 7% counting cost is the warning that
  per-word work inside these loops is expensive. No per-word brackets.

## 4. The split points

Level 3 (`RECOMP_WALKSPLIT=3`), on the walksplit bracket machinery
(`src/kernel/nv2a_walksplit.h`: one running clock, `ws_push`/`ws_pop`,
buckets add up to the walk exactly). **Level 3 is NOT a superset of
level 2** - it replaces the run/fence/index brackets with phase
brackets (see §5). Two kinds of split, both cheap:

### 4a. Phase brackets - one per `nv2a_pb_exec_run` call (the main split)

The push moves INSIDE `nv2a_pb_exec_run`, and the bucket is chosen by
the run's path at entry - a run is (almost always) one method, so the
interior is one phase and the bracket costs the same as the WS_RUN
bracket it replaces (2 boundaries per call):

| bucket | phase | when | words/frame |
|---|---|---|---|
| `MS_PH_IDX` | index ingestion | noninc AE16 (0x1800) / AE32 (0x1808) fast path | ~128,000 |
| `MS_PH_INL` | inline vertex buffering | noninc INLINE_ARRAY (0x1818) | ~0 |
| `MS_PH_VP` | VP program/constant upload | method in 0x0B00-0x0C00 (`vp_upload_run`) | ~50,000 |
| `MS_PH_LOOP` | the per-word loop | everything else (plain shadow writes + exec_method calls) | ~100,000 |

- VP straddle: if the per-word loop runs after `vp_upload_run`
  (`i < n`), push `MS_PH_LOOP` around the loop instead of charging the
  remainder to VP - exact, no over-attribution. Count straddled words
  in a counter and print it, so the reader can see if it is material.
- The slow path (`pb_fast()` off) and the `exec_indices` call path both
  land in the same function, so both get a phase bracket automatically:
  `exec_indices` → `exec_run` with noninc AE16/AE32 → `MS_PH_IDX`.

### 4b. Nested hot-method brackets - inside `nv2a_pb_exec_method` (the surgical split)

Pushed INSIDE the switch cases, so there is no per-call check anywhere
- the switch jumps straight to the case, and the case brackets itself.
Only the expensive named methods:

| bucket | case | calls/frame | cost |
|---|---|---|---|
| `MS_M_END` | `SET_BEGIN_END` (0x17FC), **END branch only** (param == 0) - the draw submission | ~855 | ~0.014 ms/f |
| `MS_M_DRAW` | `DRAW_ARRAYS` (0x1810) case body - index expansion | ~855 | ~0.014 ms/f |
| `MS_M_CLEAR` | `CLEAR_SURFACE` case body - completeness, ~1 call/frame | ~1 | ~0.000 ms/f |

Total nested cost ≈ (855 + 855 + 1) × 2 boundaries × 8 ns ≈ **0.027 ms/f**.
The BEGIN half stays unbracketed in `MS_PH_LOOP` (it is cheap state
reset; bracketing it would double the bracket count for no information).

These nest inside the enclosing phase bracket (`MS_PH_LOOP` for the
per-word loop, `MS_METHOD` for the word-by-word scan path) - the one
running clock keeps the accounting exact: the nested time is taken out
of the enclosing bucket, not added to the walk.

## 5. Level 3 vs level 2 - what changes, what reads 0.00 by design

| level-2 bracket | at level 3 | where its time goes |
|---|---|---|
| `WS_RUN` (per run-path command) | **not pushed** - replaced by the phase bracket, 1:1 | phase buckets |
| `WS_FENCE` (fence check) | **not pushed** - already measured at level 2 (0.71-0.83 ms/f) | `WS_DECODE` (the scan loop's own bucket) |
| `WS_IDX` (index bulk path) | **not pushed** - subsumed by `MS_PH_IDX` | phase bucket |
| `WS_METHOD` (word-by-word path) | kept | unchanged |
| `WS_DECODE`, `WS_POLL`, `WS_SNAP`, waits, `WS_REPORT` | kept | unchanged |

The scan-loop pushes need an explicit level check (`g_ws_level == 2`),
because `ws_push(2, …)` fires whenever `g_ws_level >= 2` - level 3
would otherwise double-bracket. **The report must print the level and
note that `WS_FENCE`/`WS_RUN`/`WS_IDX` read 0.00 at level 3 by design,
not because the fence check became free.**

## 6. Probe-cost budget

Budget reference: level 2 costs ~0.90 ms/f at ~118,000 boundaries/frame
(8 ns per clock read). Level-3 boundary count:

- Phase brackets: ≈ the old `WS_RUN` count (one bracket per `exec_run`
  call) - no new cost, it replaces.
- `WS_METHOD` + level-1 brackets: unchanged from level 2.
- Nested hot-method brackets: ~3,400 boundaries ≈ 0.027 ms/f.
- `WS_FENCE` dropped: saves ~50,000 boundaries ≈ 0.40 ms/f.

Expected level-3 probe: **~0.55-0.75 ms/f** (range is the run /
word-by-word command mix, which the log does not separate; worst case,
if the mix is mostly word-by-word commands, ≈ level 2's 0.90 +
0.03 ≈ 0.93). At or under the level-2 budget in the expected case.
The report prints the actual boundaries/frame and probe ms/f, and the
arm is read net of it, exactly as level 2 was. If the measured probe
exceeds ~1.0 ms/f, the fallback is to drop `WS_METHOD` at level 3 too
(its 0.085 ms/f folds into `WS_DECODE`).

## 7. Log format

Extend `nv2a_walksplit_report` (`nv2a_pb_scan.c`, printed via
`nv2a_dk_perf` like the level-2 line). One line per report window:

```
[perf] method split (RECOMP_WALKSPLIT=3): 13.28 ms/frame in 150.9 walks/frame = decode 2.50, phases (index X.XX, vp X.XX, inline X.XX, loop X.XX), draws (arrays X.XX, end X.XX, clear X.XX), single methods 0.09, waits (sync 0.94), rest of walk 0.05; 71,000 boundaries/frame at 8 ns (probe ~0.57 ms/frame); vp straddle 0 words
```

Read alongside, in the same boot: the `[perf] pushbuffer` line (word
mix - already printed) and the rest-by-method suffix (turn
`RECOMP_PB_REST=1` on for the level-3 boot, so time buckets and word
counts are read together). The level-3 line is the time split; the
pushbuffer line is the volume split; neither alone answers the question.

## 8. What decision the data would drive

| outcome (patrol window) | reading | next lever |
|---|---|---|
| `MS_PH_IDX` dominates | index ingestion is the cost - the unpack loop + min/max range tracking in the AE16/AE32 fast path | the range computation (raw_batch already takes the range - check whether the executor recomputes it); the `shadow_run` when datashadow is off |
| `MS_PH_VP` dominates | program/constant uploads - `vp_upload_run` memcpy + shadow writes + `vp_const_dirty` per changed row | changed-rows-only upload / dirty-range coalescing; read prog vs consts word counts off the pushbuffer line to split program vs constant time |
| `MS_PH_LOOP` dominates, `MS_M_END` + `MS_M_DRAW` small | the per-word loop itself - plain shadow writes + switch cost spread over ~50k exec_method calls | widen the fast path (more methods into `s_plain`, a bulk shadow path for increasing runs); NOT a single method |
| `MS_M_END` dominates | draw submission - `draw_primitive` / `draw_inline_array` / `draw_immediate` batch handoff to the renderer | batch submission (raw_batch), fewer draws, cheaper batch setup. Note: the renderer's own 8.9 ms/f draws are downstream on another thread - END time is executor-side handoff, not GPU time |
| `MS_M_DRAW` dominates | the DRAW_ARRAYS index-expansion loop | expand into indices more cheaply (pattern fill) or skip when the draw is dropped |
| spread - no bucket over ~25-30% of method runs | the cost is genuinely distributed | no single-method lever; the lever is dispatch overhead itself - a sampling profiler, or a structural change (wider bulk paths), not a method fix |
| fence / index / single stay small | confirms level 2's reading | no action there |

## 9. Fallback - level 3b (designed, NOT to be built unless 3a demands it)

If 3a says the residual `MS_PH_LOOP` dominates AND `MS_M_END` /
`MS_M_DRAW` do not explain it, the next instrument is per-exec_method-
call brackets (bucket = method id, top 8 by time in the report, same
`rest_top` pattern as the counts). Cost: ~50,000 calls × 2 × 8 ns
≈ 0.8 ms/f, with the phase brackets OFF to pay for it - total ≈
0.95 ms/f, at the budget edge. It is a fallback because the per-call
cost is the whole budget and the s_rest comment already warns that
per-word work in these loops is expensive (counting alone: 7% of walk
time). Do not build 3b on speculation; build it only on a 3a result
that names the residual loop.

## 10. What the instrument must NOT do

- No P1/P2 build - design only. No console time.
- No per-word brackets at level 3 (0.8 ms/f for the calls alone, plus
  the 7% counting lesson - ruled out by cost, not by taste).
- No changing dispatch behaviour: brackets only, same as walksplit.
  The phase decision must not move, reorder, or skip any work.
- No claiming a lever from word counts alone: the s_rest "no method
  leads" finding is about volume. Time is the question this instrument
  answers.
- No misreading level 3's zeroes: `WS_FENCE` / `WS_RUN` / `WS_IDX`
  read 0.00 by design (§5).

## 11. Base, options, and the future flight (not dispatched)

- **Base: the `walksplit` branch** (LOQ clone, commit `d76b6d6`) -
  NOT main (`ca192a0`): main does not have the walksplit machinery
  (`nv2a_walksplit.h`, the `ws_push` sites, the report hook). The
  level-3 patch applies on top of the walksplit branch and may need a
  rebase onto current main - implementation work, not design work.
- **Files the patch touches:** `src/kernel/nv2a_walksplit.h` (new
  buckets in the `WS_` enum - depth is fine: walk > decode > phase >
  nested method is 4 deep against `WS_DEPTH` 8); `src/kernel/nv2a_pb_scan.c`
  (level-3 gating of the `WS_RUN`/`WS_FENCE`/`WS_IDX` pushes; report
  extension); `src/kernel/nv2a_pb_exec_dk.c` (phase push in
  `nv2a_pb_exec_run`, nested brackets in the `SET_BEGIN_END` /
  `DRAW_ARRAYS` / `CLEAR_SURFACE` cases of `nv2a_pb_exec_method`).
- **Options for the flight boot:** `log=1`, `RECOMP_WALKSPLIT=3`,
  `RECOMP_PB_REST=1` (rest counts in the same boot).
- **Flight:** same as r8/r10 - 99th Street patrol (AB-99TH, 4 cycles
  FWD14/BACK28/FWD14), same gates (uniform stock clocks 1020/384/1331,
  exit standard, claim protocol, title batch procedure). Desk check
  first (host gcc + aarch64 gcc compile, as the walksplit patch did);
  hardware is the judge.

## 12. Assumptions and open points

- The r10 patrol word mix and draw counts (278k words/f, 855 draws/f)
  are representative of the next flight's patrol - same route, same
  save, same build family. If the mix shifts, the nested-bracket cost
  estimate shifts with it, but the phase brackets are count-neutral.
- The 8 ns clock-read cost holds (the instrument measures it at boot
  and prints it, as level 2 did).
- The exact run / word-by-word command mix is bounded, not measured -
  hence the probe-cost range in §6 rather than a single number. The
  report prints the actuals.
- `MS_PH_LOOP` still mixes plain writes and exec_method calls by design
  (§4a): splitting those two without per-word brackets is what 3b is
  for, and only if 3a demands it.
- The VP straddle counter (§4a) is the one new counter; its size is
  bounded by runs crossing the 0x0B00-0x0C00 boundary and is expected
  to be ~0 - if it is not, the VP bucket needs the two-bracket
  treatment as its default, not its exception.

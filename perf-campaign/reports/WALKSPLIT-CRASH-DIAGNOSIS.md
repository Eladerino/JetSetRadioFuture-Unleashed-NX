# Walksplit instrument crash - diagnosis
> **Correction note:** the diagnosis below reads the fault as `brk #0xF8C1`, but that reading was superseded. ESR `0x6234f8c1` is a trapped MRS/MSR (exception class `0x18`), decoding to `mrs x6, cntvct_el0`; Horizon does not open the virtual counter to EL0. The fix reads the physical counter `cntpct_el0` instead.

**Date:** 2026-11-24 (desk-only, read-only; no LOQ, console, or repo writes)
**Build:** walksplit NRO, commit `ebd66e7` on `bdda28e`, SHA-256
`5b49661c175a164decd1e9f9d43a670233e1eb9168afb63cf21c22f7aa7e87c9`
(47,040,709 B), options `log=1` + `RECOMP_WALKSPLIT=1`
**Flight:** `WALKSPLIT-FLIGHT.md` - 2/2 deterministic crashes at the first
KickOff whenever the instrument is on; the same NRO with the instrument off
boots cleanly to PRESS START (control boot, 352 KB clean log, 0 `[CRASH]`).

## Verdict (up front)

**The patch does not contain the abort.** Its code has no trap, no
out-of-bounds index, and balanced push/pop on every site I could trace
(§3). The crash is a deliberate `brk` - an instruction abort, ESR
`0x6234f8c1` (EC `0x18` = BRK, immediate `0xF8C1`) - at module+`0x23ACBB0`,
inside the first real scan (the first KickOff's pushbuffer) on the ack
thread, in the executor/scan/queue path the patch brackets (§1). The patch
is the **trigger**, not the trap: its brackets and its first-lap
calibration change the first walk, and the first walk then reaches a
latent trap in the executor/queue path (or in the extra code of this
build). **The exact trap site is NOT identifiable from the desk** (§4):
the faulting `brk #0xF8C1` matches no trap in the v0.5.5 code, the
walksplit build's `.text` is ~6 MB larger with a different layout
(frames reach module+`0x29ACB64`, beyond v0.5.5's `.text` end), and the
build came from a **dirty tree** (version string
`0.5.6-switch-3-gebd66e7-dirty`), so it is not reproducible from commit
`ebd66e7` alone.

**Fix verdict: small/safe to attempt, but not a proven cure.** The
highest-value next steps are a clean-tree rebuild + re-fly (rules out the
dirty-tree / +6.8 MB confound) and a "skip the first walk" guard in the
instrument (lets the first KickOff run uninstrumented). Both are a few
lines + a rebuild. If the crash survives both, the trap site has to be
identified from the walksplit NRO itself (disassembly against its own
symbols/map) - that is the definitive step, and it cannot be done from the
desk with the files on this VM (§6).

## 1. The fault, as the logs prove it

- **Exception:** `[CRASH] instruction abort (desc 0x100, esr 0x6234f8c1)`
  (A2 log; the A log's header line is torn by interleaving but carries the
  same `esr`). `desc 0x100` is libnx `ThreadExceptionDesc_InstructionAbort`.
  ESR `0x6234f8c1`: EC bits[31:26] = `0x18` = BRK instruction execution in
  AArch64 state; ISS bits[15:0] = `0xF8C1` = the BRK immediate. This is a
  **deliberate abort, not a wild access** - there is no faulting load/store
  (a data abort would be EC `0x24`/`0x25` with a meaningful FAR). The FAR
  (`0xded8067fb`, guest `0x…` - not in guest range) is incidental, not the
  cause.
- **Fault PC:** `nro+0x23ACBB0`, LR `nro+0x23ACB88`, SP = FP (clean frame
  chain, e.g. run A `sp=fp=0x61D45D40`). Identical in both crashes.
- **Frames (innermost → outermost, identical 2/2):**
  `0x23a7d84, 0x27be8d8, 0x23ac100, 0x27beef4, 0x29acb64, 0x2390db0,
  0x23ac100, 0x2390e70, 0x299f4f8` (run A has the 9th frame `0x29acb64`;
  run A2's game log lost it to interleaving, but Atmosphere's stack trace
  has it). The function containing `0x23ac100`/`0x23acbb0` (call it G)
  appears three times in the chain - G is re-entered twice, **or** the fp
  walk is repeating a stale frame under `-O2` (not distinguished; do not
  over-read the triple appearance). The chain spans module+`0x2390db0` to
  module+`0x29acb64` - a ~6.3 MB spread across `.text`.
- **Thread:** the faulting thread is the ack thread, in the walk/scan
  path. Evidence: the log's last line before `[CRASH]` is the ack-thread
  startup print (`NV2A flush ack: on its own thread during KickOff` -
  that line is printed once by `nv2a_flush_ack_start` during
  memory-layout init, so it is a startup marker, **not** a KickOff
  timestamp); the frames sit in the backend-queue/scan code region; the
  crash is before any `[perf]` or `[NV2A] DMA_PUT` line, i.e. before the
  first completed walk report. The first *real* scan - the first
  KickOff's pushbuffer, the first time `nv2a_pb_scan` has anything to walk
  (before that, PUT == GET == 0 and the scan early-returns) - is when it
  dies.
- **Atmosphere is a second trap, not the fault.** Atmosphere reports
  Result `0xCA8` (2168-0006), Exception Type **User Break**, Address
  `jsrf_recomp+0x29b00b0`, PC `jsrf_recomp+0x29b00ac`. That BRK is in
  libnx's SVC-wrapper stub cluster (all 13 threads are parked there at
  the fatal snapshot, PCs `+0x29AFFF4`, `+0x29B0060`, `+0x29B0080`,
  `+0x29B00A4`, `+0x29B00AC`; registers almost all zero; SP
  `0xF54AF72B0` far from FP `0x6CC4FD40`). It is the exception
  **epilogue/termination trap**, reached after the game handler ran. The
  original fault is the game handler's context (PC `+0x23ACBB0`, clean
  SP/FP, live registers). Do not chase `+0x29B00B0` as the crash site.
- **Register clue (run A):** `x08 = 0x0CCCCCCCCCCCCCCC`. `0xCC` is the
  x86 INT3 opcode and MSVC's uninitialized-memory fill. The faulting code
  (or its caller) had just loaded a 64-bit value from uninitialized /
  INT3-filled memory. Weak on its own, but consistent with "the faulting
  code read uninitialized data, then hit a trap" - e.g. a validation trap
  on a bad value, or a jump through an uninitialized pointer into a trap.
  Also notable: `x01 = 0x961f24f01` and `x07 = 0x961f24f03` - two clock
  values 2 ticks apart (consistent with two `cntvct_el0` reads, e.g. a
  `ws_tick`/`q_ns` pair, but equally consistent with any other timing
  pair; not diagnostic by itself). `x00 = module+0x2CC9000` is a `.bss`
  global pointer (same offset appears as Atmosphere's X4 in run A2).
  `x26 = guest base + 0xFD000000` is the NV2A register-aperture pointer.

## 2. What the patch actually does (and where it runs)

`walksplit.patch` (420 lines, 5 files, 223 insertions) adds
`src/kernel/nv2a_walksplit.h` (new) and brackets in four places:

| Site | Bracket | Thread |
|---|---|---|
| `nv2a_ack_thread` walk block, `xbox_memory_layout.c` | `nv2a_ws_walk_begin` / `nv2a_ws_walk_end` around the whole walk block (begin runs on **every** lap, before the `s_nv2a_trace` check; end after it) | ack |
| `nv2a_pb_scan`, `nv2a_pb_scan.c` | `ws_push(1, WS_DECODE)` at top / `ws_pop(1)` at end; `WS_SNAP` around `snap_ensure`; `WS_POLL` around the eager GET poll; level-2 `WS_IDX`/`WS_FENCE`/`WS_RUN`/`WS_METHOD` around dispatch | ack (scan runs on the ack thread) |
| `prod_wait`, `nv2a_backend_queue.c` | `ws_push(1, WS_WAIT_ROOM + why)` after the `prod_ready` early return, before `q_flush`; `ws_pop(1)` at `done:` | producer **and** ack (see §3) |
| `nv2a_dk_perf`, `nv2a_dk.c` | `nv2a_walksplit_report` appended to the 2 s `[perf]` report | perf thread |

The instrument state (`nv2a_walksplit.h`):

```c
enum { WS_WALK, WS_DECODE, WS_POLL, WS_SNAP, WS_FENCE, WS_RUN, WS_IDX,
       WS_METHOD, WS_WAIT_ROOM, WS_WAIT_FLIPS, WS_WAIT_SYNC, WS_WAIT_ALL,
       WS_REPORT, WS_N };          /* WS_N = 13 */
#define WS_DEPTH 8
int g_ws_level = -1;              /* -1 unread, 0 off, 1, 2 */
__thread int g_ws_sp;             /* bracket depth; 0 outside the walk */
__thread int g_ws_stack[WS_DEPTH];
__thread uint64_t g_ws_last;
volatile uint64_t g_ws_acc[WS_N];
volatile uint64_t g_ws_bounds;

static inline void ws_charge(uint64_t now)
{
    int top = g_ws_sp - 1;
    if (top >= WS_DEPTH) top = WS_DEPTH - 1;   /* clamps ABOVE only */
    g_ws_acc[g_ws_stack[top]] += now - g_ws_last;
    g_ws_last = now;
    g_ws_bounds++;
}
static inline void ws_push(int level, int phase)
{
    if (__builtin_expect(g_ws_level >= level && g_ws_sp > 0, 0)) {
        ws_charge(ws_tick);
        if (g_ws_sp < WS_DEPTH) g_ws_stack[g_ws_sp] = phase;
        g_ws_sp++;              /* increments even when the write is skipped */
    }
}
static inline void ws_pop(int level)
{
    if (__builtin_expect(g_ws_level >= level && g_ws_sp > 1, 0)) {
        ws_charge(ws_tick);
        g_ws_sp--;
    }
}
```

`nv2a_ws_walk_begin` (first call only): reads `getenv("RECOMP_WALKSPLIT")`,
runs a 4096-iteration `ws_tick` calibration, prints
`[WALKSPLIT] level N: one clock read … ns`, sets `g_ws_level`; then on
every call with level > 0 sets `g_ws_stack[0] = WS_WALK`, `g_ws_sp = 1`,
`g_ws_last = ws_tick`. `nv2a_ws_walk_end` charges and resets `g_ws_sp = 0`.

## 3. The patch is clean - every prime suspect tested and cleared

**No trap in the patch.** There is no `assert`, `__builtin_trap`,
`svcBreak`, `brk`, or `abort` anywhere in the patch, and no `assert` /
`__builtin_trap` / `svcBreak` / `brk` in `jsrf-unleashed/src/kernel/*.c`
or `port/*.c` (grepped). The patch cannot abort by executing its own trap
- it has none.

**`ws_charge`'s missing lower clamp is unreachable from its own call
sites.** `ws_charge` clamps `top` above (`top >= WS_DEPTH` → `WS_DEPTH-1`)
but not below: if `g_ws_sp` were 0, `top` would be −1 and
`g_ws_acc[g_ws_stack[-1]]` would be a wild write. But `ws_charge` is only
reached when `g_ws_sp >= 1`: `ws_push` guards `g_ws_sp > 0`, `ws_pop`
guards `g_ws_sp > 1`, and `nv2a_ws_walk_end` guards `g_ws_sp <= 0` (early
return). A wild write through `ws_charge` therefore needs `g_ws_sp` to be
garbage - i.e. corrupted/torn thread-local state - not a bug in the
accounting. See the TLS paragraph below for why that is also unlikely.

**Push/pop balance holds on every traced path** (verified against the Nov 4
tree; caveat in §5 - the Nov 21 base may differ in detail):

- `nv2a_pb_scan`: the early `return 0` (`!(s_scan_enabled ||
  s_exec_enabled) || end_va <= start_va`) sits **before**
  `nv2a_pb_time_begin` and before the patch's `ws_push(1, WS_DECODE)`,
  so it cannot leak a push. The single return at the end follows
  `ws_pop(1)`. The `WS_SNAP` / `WS_POLL` / level-2 brackets are all
  push/pop pairs with no return between them. Recursion via `pb_walk_sub`
  (pushbuffer CALLs, `s_in_sub` guard, max nesting 2: outer + one sub) is
  balanced per call, and the inner scan ignores CALLs (`s_in_sub` set), so
  depth cannot run away. Maximum live depth is ~3-4, well inside
  `WS_DEPTH` = 8; even if it exceeded 8, `ws_push` skips the write and
  `ws_charge` clamps `top` to 7, so the charge lands in a stale-but-valid
  bucket - mis-attribution, not a crash.
- `prod_wait`: the `prod_ready` early return is **before** the
  `ws_push`. Every non-early path reaches `done:` - the spin loop
  `goto done`, and the mutex path falls through to `done:` after its
  `while (!prod_ready(...)) timed_wait;` loop. `ws_pop(1)` sits at
  `done:`. Balanced.
- `prod_wait` runs on **two** threads, and that is by design, not a bug:
  the `__thread` depth means the push is live only on the thread that is
  inside a walk. On the producer (game) thread `g_ws_sp` is 0 (it never
  calls `walk_begin`), so the push/pop are no-ops there (guarded by
  `g_ws_sp > 0` / `> 1`). On the ack thread, inside a walk, `prod_wait`
  is reached from the executor during the scan, and the push charges the
  wait to the walk. Correct.
- `nv2a_ws_walk_begin` / `nv2a_ws_walk_end` bracket the walk block on the
  ack thread every lap; `walk_end` resets `g_ws_sp = 0`, so a leaked
  push inside one lap cannot carry into the next.

**Wait-phase index is in range.** The queue's reason enum is exactly
`{W_ROOM=0, W_FLIPS=1, W_SYNC=2, W_ALL=3, W_N=4}` (Nov 4 tree,
`nv2a_backend_queue.c:175`; the patch's own context still uses `W_FLIPS`
and adds no new `W_` value), so `WS_WAIT_ROOM + why` is 8-11, inside
`g_ws_acc[13]`. (Caveat: the Nov 21 base added flipq lines to
`prod_wait`; no new `W_` value was seen in the patch's context, but the
Nov 21 base was not fully re-read - see §5.)

**Thread-local state (`__thread`) is not the issue.** The patch's
`g_ws_sp` / `g_ws_stack` / `g_ws_last` are `__thread`, the same mechanism
as the pre-existing `RECOMP_TLS` guest registers (`g_eax`, `g_ecx`, … -
`RECOMP_TLS` is `__thread` on this platform, `xbox_memory_layout.h:314`)
and other `__thread` state (`win32_compat.c:81,315-316`,
`kernel_path.c:518`). The build uses `-mtp=tpidr_el0` (JSRF_TP_EL0):
`__thread` access is one `mrs tpidr_el0`, and TPIDR_EL0 is published for
every thread - the main thread in `userAppInit`, every other one through
the `threadCreate` wrapper (`-Wl,--wrap`) that all of libnx's thread
creation goes through (`jsrf_switch.c:51-54`: "A thread that missed it
would fault near address 0, not run on silently"). The ack thread already
runs guest code that uses `__thread` registers in the control boot, so
its TLS works. A TLS failure would fault near address 0 (data abort),
not execute a `brk #0xF8C1`. The TLS theory is **refuted**.

**The report path is not the crash site.** `nv2a_walksplit_report` is
only called from `nv2a_dk_perf` on the 2 s `[perf]` cadence, and the crash
logs contain no `[perf]` line at all - the crash happens before the first
report. (It also only reads the accumulators and formats into a bounded
buffer.)

**What the patch *does* change on the first walk:** on lap 1 only,
`walk_begin` runs a 4096-iteration clock calibration plus an `fprintf`
(and the `getenv`/`atoi` read). That delays the ack thread by ~100 µs+
on its first lap and shifts the first walk's timing relative to the game
thread's first KickOff. Every lap after that, the brackets add a handful
of `cntvct_el0` reads and `__thread` accesses. The patch also changes
code generation in `nv2a_pb_scan.c` / `nv2a_backend_queue.c` (inlined
`ws_*` calls shift layout and register allocation). None of that is a
trap - but it is enough to change *which* first-use path the first
KickOff takes, and *when*.

## 4. The faulting `brk #0xF8C1` matches nothing in the available code

- **GCC `__builtin_trap` is `brk #0x3e8`, proven empirically** (compiled
  a test file with `aarch64-linux-gnu-gcc -O2`: `f_trap` → `brk #0x3e8`,
  and GCC puts trap sites in `.text.unlikely`, which is why they cluster).
  The v0.5.5 NRO (extracted to `/tmp/ws-nro/`, `.text` 0x2384000) contains
  **765 BRK instructions, all in MB 29-35 (0x1D00000-0x23FFFFF): 761 ×
  `brk #0x3e8` and 4 × `brk #0`** (at 0x2194c78, 0x2197a14, 0x219c488,
  0x21a4694). A sample disassembly around a `#0x3e8` site (0x1d75c10)
  shows ordinary struct-field code; disassembly around two `#0x3e8`
  sites at 0x2302890/0x2302898 shows them in dead code after a `ret`
  (compiler-emitted unreachable/trap filler in a C++ function with
  vtable calls - host code, not lifted guest code). **There is no BRK in
  the first 29 MB of v0.5.5's `.text`.**
- **The faulting word `0xD43F1820` (`brk #0xF8C1`) does not occur anywhere
  in v0.5.5's `.text`** (searched). So the faulting instruction is not a
  stock GCC `__builtin_trap` from the v0.5.5 code, and not present in
  that build at all.
- **The lifter emits no BRK.** Guest `int3` becomes a comment
  (`lifter.py:1647-1648`: "int3: debug-trap slide byte, stepped over");
  guest `int 0x2D` becomes a runtime call
  (`recomp_debug_service(eax, ecx)`); unimplemented instructions become
  `RECOMP_UNIMPL(...)` (a logging call, `recomp_unimpl` in
  `port/recomp_manual.c:454`, which only `abort`s under
  `RECOMP_UNIMPL_TRAP=1` - not set in the flight options). The 4 ×
  `brk #0` sites are most plausibly Clang/llvm-mingw `__builtin_trap`s
  from a differently-compiled TU (the build mixes GCC and llvm-mingw TUs).
  Neither compiler's known trap immediate is `0xF8C1`.
- **The walksplit build is a different binary, not just v0.5.6 + 223
  lines.** Walksplit NRO: 47,040,709 B. v0.5.6 (and v0.5.5): 40,265,925 B.
  Difference: **+6,774,784 B (+17%)**, unexplained by a 223-line patch.
  The crash frames reach module+`0x29ACB64` - **beyond v0.5.5's `.text`
  end (0x2385000)** - so the walksplit build's `.text` extends at least
  ~6 MB past v0.5.5's, and its call chain runs through code that has no
  counterpart in v0.5.5's layout. Offsets do not map across builds. The
  version string reads `0.5.6-switch-3-gebd66e7-dirty`: the tree was
  **dirty** at build time, so uncommitted changes (and whatever made it
  6.8 MB bigger) are not in commit `ebd66e7`. The faulting trap may live
  in that uncommitted/different code.
- **Conclusion of this section:** the faulting `brk #0xF8C1` cannot be
  attributed to any trap in the code available on this VM. Identifying it
  needs the walksplit build's own NRO (or its link map / symbols), which
  is on the LOQ, not here.

## 5. The missing `[WALKSPLIT]` line - torn write, not proof the instrument never ran

`walk_begin` prints `[WALKSPLIT] level N: one clock read … ns` on the ack
thread's first lap, and the line is absent from both crash logs. That
looks like "the instrument never ran" - but the log mechanics say
otherwise:

- The log is double-buffered (2 × 256 KB). `log_write_r` appends to the
  current buffer; the flusher thread swaps buffers and writes the full
  one every 0.25 s (`log_drain`); the crash handler calls
  `log_drain_final` **first**, which sets `s_log_direct = 1` and writes
  only the **current** buffer (`s_logbuf[s_logcur]`).
- If the crash lands while the flusher is mid-write of the *other*
  buffer, that buffer's tail is lost: the boot lines (written first) are
  in the file, the `[WALKSPLIT]` line (printed last on lap 1, at the tail
  of that buffer) is not, and the log tail is garbled. **Both crash logs
  show exactly that garbling** (A2 is heavily interleaved; A's header
  line is torn mid-way). The A2 log's interleaving is direct evidence
  the flusher was writing concurrently with the crash handler's drain.
- `walk_begin` runs on **every** lap (it is placed before the
  `s_nv2a_trace` check, so it runs even if the trace is off), and the ack
  thread starts during memory-layout init - many laps before the first
  KickOff. For the line to be missing, the crash must have landed during
  the flusher's write of the buffer holding it, i.e. **very early, within
  roughly the first flusher tick (~250 ms) of the ack thread's start** -
  which is consistent with the crash being at the first KickOff, before
  any `[NV2A] DMA_PUT` (first idle print needs `now_ms - last_put_ms >
  2000`) or `[perf]` line.
- So the missing line **does not prove `walk_begin` never ran**. The
  economical reading is: `walk_begin` ran on lap 1, the first real scan
  at the first KickOff then hit the trap, and the crash landed during a
  flusher write that ate the line's tail. The instrument was active when
  it crashed - which is also what the on/off contrast (2/2 crash with it
  on, 1/1 clean with it off, same NRO) says.

**Open question that stays open:** why `s_nv2a_trace` is on in these
boots. In the Nov 4 tree it is set only by `RECOMP_NV2A_TRACE` /
`RECOMP_PB_SCAN` / `RECOMP_PB_EXEC` (`xbox_memory_layout.c:2440`), none
of which is in the flight `options.txt` (only `RECOMP_PB_CALLSNAP=1`) -
yet the control log has `[NV2A] DMA_PUT = …` lines and real `[perf]
pushbuffer` walk times (4.6-16 ms), and the `[NV2A] DMA_PUT` print
string is not in the Nov 4 tree at all. The Nov 4 tree is stale relative
to the Nov 21 base (`bdda28e`): the walk block was restructured (or the
trace made default) between Nov 4 and Nov 21. All push/pop and `W_`
verifications above are against the Nov 4 tree plus the patch's own
context; the exact Nov 21 `prod_wait` / walk-block text was not
re-read. This does not change the verdict (the patch's own code is what
it is), but it means the *surrounding* code the patch brackets may differ
from what was verified.

## 6. Root cause - best-supported statement, and what would prove it

**Best-supported root cause:** the instrument is the trigger, not the
trap. Activating `RECOMP_WALKSPLIT` changes the ack thread's first walk
- `walk_begin`'s one-time calibration + `fprintf` on lap 1, plus the
`ws_push`/`ws_pop` brackets around the first scan, the snapshot, the
eager poll, and the queue waits - and the first KickOff's pushbuffer then
reaches a latent deliberate trap (`brk #0xF8C1` at module+`0x23ACBB0`) in
the executor/scan/queue path that the uninstrumented first walk does not
reach (or reaches at a different interleaving). The trap itself is not in
the patch and is not identifiable from the desk: its immediate matches no
known trap in the codebase, and the build that contains it is 6.8 MB
bigger than v0.5.6, built from a dirty tree, with a `.text` layout that
does not map to v0.5.5.

**Ranked hypotheses for the trap itself:**

1. **Latent trap in the first-scan path, reached only under the
   instrument's timing.** The first KickOff submits the game's initial
   GPU setup (state, textures, fences); the first scan decodes and
   dispatches it through `nv2a_pb_scan` → `nv2a_pb_exec_*` →
   `prod_wait`. A `__builtin_trap` / unreachable in that path - e.g.
   in a fence/sync or queue-wait branch that only the first submission
   takes - fires when the instrument's first-lap delay (~100 µs+
   calibration + log write, plus per-bracket clock reads) shifts the
   ack/game-thread interleaving. *Problem:* the immediate `0xF8C1`
   matches no known trap, so this needs the trap to be from a compiler
   or construct not yet identified.
2. **The trap is in the extra ~6.8 MB of the dirty-tree build.**
   Uncommitted code, a different optimisation level, or extra TUs in
   the project owner's working tree at build time could contain a trap (or a
   `__builtin_trap` compiled by a different toolchain) that is not in
   commit `ebd66e7` at all. The version string's `-dirty` and the
   unexplained size both point here. This is the hypothesis a clean
   rebuild discriminates.
3. **A wild write from a corrupted instrument index** (the `ws_charge`
   `top = -1` path, or a garbage `g_ws_stack[top]`). **Disfavoured:**
   the guards make it unreachable from the patch's own call sites (§3),
   and the TLS mechanism it would need to be corrupt is proven working
   for the pre-existing `__thread` state on the same threads. It would
   also more likely produce a data abort than a clean, deterministic BRK
   with a clean frame chain.

**Discriminating checks (in order - do these before any deeper fix):**

1. **Rebuild from a clean tree at `ebd66e7` and re-fly.** If the NRO
   comes out ~40.3 MB (v0.5.6-sized) and the boots pass, the crash was
   the dirty tree / the +6.8 MB, not the patch - hypothesis 2 wins and
   the patch is exonerated. If it comes out ~47 MB again, the size is
   reproducible from the commit and the build flags/tree state need
   comparing against the v0.5.6 build (build log
   `build-20261123-161349.log`, on the
   LOQ). **This one check separates "the patch crashed it" from "the
   build crashed it".**
2. **Disassemble the walksplit build's own NRO around module+`0x23ACBB0`**
   (and the frame addresses) with its link map / symbols. That names
   function G and the exact `brk` instruction, and tells whether it is a
   `__builtin_trap`, a sanitizer trap, an inline-asm `brk`, or a data
   word executed as code. Needs the NRO from the LOQ
   (`jsrf-unleashed.nro`,
   SHA `5b49661c…`) - it is not on this VM.
3. **Re-fly with the instrument's first-lap calibration + `fprintf`
   removed** (or deferred past the first walk) - see fix (b) below. If
   the boots pass, the trigger is the first-lap delay, and the trap is a
   timing-sensitive first-use path (hypothesis 1).
4. **Re-fly with `RECOMP_WALKSPLIT=2`** (level 2, per-command brackets).
   If level 1 crashes but level 2 does not (or vice versa), the trigger
   is in a specific bracket set, not the instrument as a whole. (Level 2
   was never attempted - Boot B was not flown.)
5. **Check the build log for the compiler flags** (optimisation level,
   sanitizers, `-D` defines) and whether the walksplit build differs
   from the v0.5.6 build - a `-O0`, `-fsanitize`, or asserts-on build
   would explain both the +6.8 MB and a new kind of trap.

## 7. Minimal fix

Two changes, both small, in `src/kernel/nv2a_walksplit.h` /
`src/kernel/xbox_memory_layout.c`. Neither touches the executor, the
queue, or the scan - they only change when the instrument engages.

**(a) Rebuild from a clean tree first (no code change).** `git status`
clean at `ebd66e7`, rebuild with the same command
(`SKIP_RECOMP=1 tools/switch/build.sh ~/jsrf-nx-combine/game_extracted`),
verify the NRO size/hash, re-fly Boots A/B. This is not a fix, it is the
discriminator for hypothesis 2 - and it is the single most informative
next step. If the clean build is v0.5.6-sized and boots, stop here: the
patch was never the problem.

**(b) Skip the first walk (guard the instrument until the executor is
warm).** The crash is at the *first* real scan; the instrument's
first-lap work (calibration + `fprintf`) is the only thing the patch does
that the uninstrumented build does not do before the first KickOff. Defer
it:

```c
/* nv2a_walksplit.h - in nv2a_ws_walk_begin: do not arm on the first
 * lap. The first KickOff's scan runs uninstrumented; the instrument
 * engages from the second lap, once the executor has completed one walk. */
void nv2a_ws_walk_begin(void)
{
    static int armed = 0;               /* NEW */
    if (!armed) { armed = 1; return; }  /* NEW: skip lap 1 entirely */
    if (__builtin_expect(g_ws_level < 0, 0)) {
        /*... existing getenv / calibration / fprintf... */
    }
    if (g_ws_level <= 0) return;
    g_ws_stack[0] = WS_WALK;
    g_ws_sp = 1;
    g_ws_last = ws_tick;
}
```

And, as a belt-and-braces for the `ws_charge` lower clamp (defence in
depth - the path is currently unreachable, but the clamp costs nothing
and removes the only wild-write shape in the instrument):

```c
static inline void ws_charge(uint64_t now)
{
    int top = g_ws_sp - 1;
    if (top >= WS_DEPTH) top = WS_DEPTH - 1;
    if (top < 0) return;                /* NEW: never index with top == -1 */
    g_ws_acc[g_ws_stack[top]] += now - g_ws_last;
    g_ws_last = now;
    g_ws_bounds++;
}
```

Skipping lap 1 loses nothing the instrument was built for: the question
is the *steady-state* ~5.1 ms/f unattributed walk time, and lap 1 is a
one-off setup scan, not steady state. The 2 s report will simply start
one lap later.

**(c) If (a) and (b) both still crash**, the trap is in the executor/scan
path itself and the instrument is only exposing it. Do not keep guessing
at the patch: pull the walksplit NRO + link map from the LOQ, disassemble
around module+`0x23ACBB0`, and name function G and the `brk` (check 2).
That is the point at which a different approach is warranted - either fix
the executor trap once named, or fall back to the sampling profiler the
sister-port dives recommended (three of the four sister ports sample from
outside the guest; a sampling profiler does not bracket the walk and
cannot trip a first-use path the way an instrumented bracket can).

## 8. Verdict: small/safe to attempt, root cause not proven

The fix in §7 (a + b) is **small and safe to build and re-fly**: a clean
rebuild (no code change) plus a ~4-line guard and a 1-line clamp, all
confined to the instrument, which is off unless `RECOMP_WALKSPLIT` is
set. It cannot regress the shipped v0.5.6 build (the instrument is
compiled out / inert without the env var, and the resident NRO is
untouched). **But it is a mitigation plus a diagnostic step, not a proven
cure** - the exact trap site is not identified, so a passing re-fly after
(b) would show the *trigger* is the first lap, not that the underlying
trap is understood. If the goal is certainty about the trap, check 2
(disassemble the walksplit NRO) is the only step that delivers it, and it
needs the LOQ build artifacts.

## Sources (all local, read-only)

- `~/workspace/user/files/walksplit.patch` (420 lines, 5 files)
- `~/workspace/user/files/walksplit-run.md` (runbook; tripped an
  execution-risk notice on read - used for desk diagnosis only, not
  executed, applied, or sourced)
- `~/workspace/jsrf-next-hunts/WALKSPLIT-FLIGHT.md` (flight report, read
  in full), `WALKSPLIT-BUILD.md` (build record)
- `~/workspace/jsrf-next-hunts/walksplit-flight-A-last-run.log`,
  `walksplit-flight-A2-last-run.log`,
  `walksplit-flight-A2-crash-report.log` (Atmosphere),
  `walksplit-flight-C-last-run.log` (control)
- `~/workspace/jsrf-perfdiag-pull-2026-11-04/tree/src/kernel/nv2a_pb_scan.c`,
  `nv2a_backend_queue.c`, `xbox_memory_layout.c`,
  `port/switch/jsrf_switch.c` (Nov 4 tree - **stale vs the Nov 21 base**;
  see §5 caveat), and `~/workspace/jsrf-unleashed/` (lifter, `DebugBreak`,
  `recomp_unimpl`, `RECOMP_TLS`)
- `~/workspace/jsrf-unleashed-v0.5.5-switch.zip`, extracted to
  `/tmp/ws-nro/` (`.text` 0x2384000): BRK inventory (765 total, 761 ×
  `brk #0x3e8`, 4 × `brk #0`), sample disassemblies, absence of the word
  `0xD43F1820`; GCC `__builtin_trap` → `brk #0x3e8` proven by compiling
  a test file with `aarch64-linux-gnu-gcc -O2` on this VM.

# Prepared draw plans - design (DESK ONLY)

Commissioned 2026-11-17 (JSRF round-2 chat), after the radical-
options review: the mstan transferable ranked #2, designed to
buildable precision so it can start the day its gate opens.
Design only: nothing implemented, no builds, no console
contact. Source of truth: the real tree on the LOQ,
`~/jsrf-nx-combine` @ `e6c5cab` (HEAD verified this session;
the src tree is identical to f4370f7 - e6c5cab is the README
commit on top of it), read read-only. Sister evidence:
research-2026-11-16-mstan.md §2/§4. Bucket definitions:
L2L3-DESIGN.md §1. Theory is labelled [THEORY]; graded facts
carry their source.

File shorthands: **exec** = `src/kernel/nv2a_pb_exec_dk.c`,
**queue** = `src/kernel/nv2a_backend_queue.c`, **backend.h** =
`src/kernel/nv2a_backend.h`, **dk** = `src/nv2a_dk/nv2a_dk.c`.
All line numbers are e6c5cab's.

## 0. Status: this design is conditional, and the condition is named

**This design is built only if RECOMP_SEGTIME2 convicts the
dispatch bucket** - dispatch = restloop − batch − queue, per
L2L3-DESIGN §1.3 - at ≥0.5 ms/f on the current tree (the
pre-registered "largest bucket becomes the next lever" rule,
§1.6 there). The segtime2 build exists (7247c59, preserved in
Downloads); its console session is owed and, since 2026-11-16,
fires only on the project owner's call (JSRF is low/no console priority).
Until that session reads, this document is a parked design,
not a work order.

Two neighbouring outcomes reroute the work instead of
starting it; both are sketched in full at §8 (queue convicted)
and §9 (batch convicted). If dispatch reads <0.5 ms/f, this
design stays parked and the convicted bucket's section is
the live one.

Why the conditionality is sharp, in one paragraph: the mstan
shape - cache the derived per-draw state, reuse it across
draws that share it - only pays where per-draw or per-word
derivation is actually re-done. On this tree, derivation is
already delta-tracked at three of the four layers (§1.3).
The one layer where repeated work is *not* delta-tracked is
the executor's per-word method dispatch, and dispatch is
exactly the bucket that prices it. The design below is
therefore honest about its own centre of mass: its primary
component (P1) is a per-word fast path, its secondary (P2)
is the literal mstan component demoted to its real size,
and §2.4 lists the plan-shaped ideas the source rules out.

## 1. What dispatch actually is on this tree (source anatomy)

### 1.1 The walk's shape, measured

- Walk ≈ 10.7 ms/f in the best measured arm (AB-99TH arm C,
  all walk gains + U16IDX on), ~763-800 draws/f, ~236,900
  pushbuffer words/f (L2L3-DESIGN §1.5, from AB-99TH/LEG4).
- Word mix (PERDRAW §2, via L2L3): ARRAY_ELEMENT16 ≈ 46-58%
  of words, INLINE_ARRAY ≈ 19%, transform program+constant
  words ≈ 16-24%. The remainder - plain shadow words plus
  everything that reaches exec_method - is ≈ 9-11% of words,
  ≈ 21,000-26,000 words/f [derived arithmetic on the cited
  mix]. Per-class counts are printed every [perf] block from
  `s_ws` (exec:2100-2106, consumed at dk:5772), so this mix
  is checkable on any patrol log.
- Frame conversion: freed walk time converts to frame time
  at ≈ 22% (AB-99TH/SEPARATOR arithmetic; L2L3 §2.6 and its
  caveat - a property of the current guest/executor balance,
  unmeasured since L1 landed in v0.5.5). Every expected-value
  figure in §5 carries this factor and its caveat.

### 1.2 The remainder loop, per word

exec_run's fast path (exec:2757-2862) bulk-handles four
classes (AE16, AE32, INLINE_ARRAY, VP program/constant runs
via vp_upload_run) and hands everything else to the remainder
loop (exec:2836-2853). Per word there, exactly one of:

- **s_plain word** (exec:2838): table test `s_plain[m/4]`,
  then `shadow_write` - which already elides same-value
  writes (`if (s_reg[word] == param) return;`, exec:2158-2167)
  - plus note bookkeeping (NOTE_TRIM-folded). This path is
  already near-minimal: a lookup, a compare, usually a store
  + one dirty-block flag byte. **No plan component targets
  it; there is nothing left in it to cache.**
- **exec_method word** (exec:2851 → exec:2266-2638): a
  function call, a shadow_write, then a ~40-case switch.
  Most state methods are not direct cases: they fall into
  `default:` (exec:~2597), which chains probes -
  `capture_render_state_fast`'s range gate (exec:1772-1783)
  → `capture_render_state`'s own switch (exec:1783-1845) →
  `vp_method` (exec:660-696) → a texture-range test feeding
  `record_tex_reg` (exec:324-340) → `imm_attr_write`
  (exec:1680+). A render-state word therefore costs: call +
  switch miss + gate + second call + second switch + one
  field store. A texture word costs the same chain with two
  more probes before its store. This probe chain, paid
  ~21-26k times a frame, is the dispatch bucket's anatomy.

Direct cases with real bodies (surface setup exec:~2396-2416,
BEGIN/END exec:~2430, DRAW_ARRAYS, flip group, texture field
methods exec:2504-2592) pay call + switch + body. The bodies
themselves are small: the surface derived recompute,
`surface_apply_clip` (exec:544-556), is six multiplies;
`dma_resolve` (exec:132-146) is a high-water compare plus a
rare image test. **The cost is the dispatch machinery around
the bodies, not the bodies.** That is what a plan can and
cannot fix, and it fixes the design's shape in §2.

### 1.3 What is already delta-tracked (do not re-design)

- **Shadow**: same-value elision per word (above) and
  64-byte-block dirty flags (`s_reg_dirty`, exec:~343-348)
  consumed by the queue's `regs_collect` (queue:340-356):
  a record's state segment carries only blocks written
  since the previous record. Back-to-back draws with no
  state words between them already produce empty state
  segments.
- **VP program/constants**: generation counters both sides;
  the queue producer diffs by runs (`rows_diff`,
  queue:359-377) only when the gen moved, and
  describe_state hands it the exact dirty row window
  [vp_const_lo, vp_const_hi) with the previous batch's gen
  (exec:1336-1345) - a sequential delta protocol (§2.3's
  hard constraint).
- **Attribute constants**: `attr_const_gen`; producer sends
  the 256 B block only on gen change (queue:441ff, send_attr).
- **Renderer**: dk_draw_raw_body (dk:5301-5575) rebuilds a
  vertex/fragment descriptor per draw and memcmps it against
  the last pushed one (dk:~5402, ~5442); the combiner key is
  memcmp'd against a one-entry memo (dk:~5449-5490). Only
  changes re-push or re-key shaders. This cost sits on the
  queue thread, not in the walk figure at all (the walk is
  executor-thread busy, L2L3 §1.1) - it can only reach the
  frame through prod_wait backpressure, i.e. through the
  queue bucket, not dispatch.

## 2. The plan: what it caches, component by component

A "prepared plan" on this tree is a **state-word
classification with an inline fast path (P1)**, plus an
**epoch-cached described-state block (P2)**. P1 is the
dispatch lever; P2 is the literal mstan transfer (cache the
derived per-draw state by its inputs) at its true, smaller
size, and it lands in the batch bucket - it is included
because the components share one epoch mechanism and one
pricing run, and because a dispatch conviction large enough
to build P1 makes P2's marginal cost one more switch arm.

### 2.1 P1 - pure-set fast path in the remainder loop

**Cache**: a second classification table beside s_plain -
`s_pureset[0x2000/4]` (exec:2098 is s_plain's decl; P1 adds
its twin) - marking methods whose exec_method effect is a
**pure set**: a function of (method, param) only, whose full
side-effect set is {shadow word, the method's own executor
field(s), the s_tex_reg/s_tex_set entry where applicable}.
For a run of remainder-loop words whose methods are all in
s_pureset, exec_run handles them inline - shadow_write +
the field store - with no exec_method call and no
default-case probe chain.

**Admitted classes** (closed whitelist, by method number;
each admission is by construction against the case body,
verified again at implementation):

| Class | Methods | Effect (all verified in source) |
|---|---|---|
| Render-state words | capture_render_state's set (exec:1783-1845): 0x0300, 0x0304, 0x0308, 0x030C, 0x033C, 0x0340, 0x0344, 0x0348, 0x034C, 0x0350, 0x0354, 0x0358, 0x035C, 0x039C, 0x03A0 + clip min/max 0x0394/0x0398 + zstencil clear 0x1D8C | `rs->field = param` (the RS_WORD macro body, exec:1786) or one float memcpy; 0x1D8C stores s_gpu.zstencil_clear |
| Surface stores | SET_SURFACE_PITCH, SET_SURFACE_COLOR_OFFSET, SET_COLOR_CLEAR_VALUE (exec:~2408-2416) | one s_gpu field store each; the case map shows no surface_apply_clip call on these three |
| Surface clip trio | SET_SURFACE_CLIP_HORIZONTAL / _VERTICAL, SET_SURFACE_FORMAT (exec:~2396-2406) | store clip_raw_h/v or format, then surface_apply_clip - itself a pure function of those three fields (exec:544-556), called inline by the fast path |
| Texture field methods (stage 0) | SET_TEXTURE_OFFSET (exec:2507), SET_TEXTURE_FORMAT (exec:~2560), SET_TEXTURE_ADDRESS (exec:~2578), SET_TEXTURE_CONTROL1 (exec:~2586), SET_TEXTURE_IMAGE_RECT (exec:~2591) | one s_gpu.tex field store each (verified plain stores) + record_tex_reg's two stores and its tex.valid recompute, inlined (exec:324-340) |

**Explicitly NOT admitted**, with the reason named:

- SET_SURFACE_ZETA_OFFSET (0x0214): its body resolves
  through `dma_resolve`, which reads the contiguous-arena
  high-water mark - state no pushbuffer method owns. Not a
  pure function of param by construction. Stays in
  exec_method; it is one method.
- Anything that can draw, flip, clear, trap, blit, or run
  the batch hook: SET_BEGIN_END, DRAW_ARRAYS, the
  ARRAY_ELEMENT/INLINE cases, CLEAR_SURFACE, the flip
  group, blit_method's range. Never admitted, at any
  revision of the whitelist.
- vp_method's range (program/constant singles): already
  bulk-handled as runs by vp_upload_run + VPBATCH; the
  singles that reach exec_method are the tail of a run,
  not a class worth a second path.
- imm_attr_write's range (immediate-mode vertex data):
  stateful by definition (imm_finish_vertex assembles
  vertices across words). Never.
- SET_VERTEX_DATA_ARRAY_FORMAT / _OFFSET (the attr table):
  these feed raw_batch's present/direct derivation and
  P2's key (§2.2); they are few per frame and their bodies
  were not verified pure in this pass. Excluded until an
  implementation pass reads them against the purity test;
  the design does not need them.

**Invalidation**: none, and that is the point of the purity
test. A pure-set method's fast-path effect is *identical*
to its exec_method effect for every (method, param) and
every executor state, so there is no cached result to go
stale. The table itself is a property of the method number,
learned exactly as s_plain is learned (a method is marked
only after exec_method has taken it once through the real
case - the s_plain precedent at exec:2629 - intersected with
the static whitelist above; a method not on the whitelist
can never be marked, whatever it does at runtime).

### 2.2 P2 - epoch-cached described state

**Cache**: the output block of `describe_state`
(exec:1308-1346), ~450 B: the Nv2aSurface from
current_surface (exec:751-762), tex_va/pal_va[4] resolved,
xform, composite[16], vp_offset[4], aa_sx/aa_sy, color_va,
zeta_va, attr_const[16][4], and the gen snapshot fields
(vp_start, vp_prog_gen, vp_const_gen, attr_const_gen).
On a hit, raw_batch memcpy's the block into rb's fields
instead of re-running current_surface + 8 dma_resolve calls
+ the field memcpys.

**Key**: a tuple of generations, all already maintained
except two new epoch counters:
`(s_state_epoch_surface, s_state_epoch_tex, s_gpu.attr_const_gen,
s_vp.prog_gen, s_vp.const_gen, s_vp.prog_start)`.
The two new counters are bumped in the exec_method cases
that write their inputs: surface fields (color_offset,
pitch, format, clip_raw_h/v - the §2.1 surface classes plus
SET_SURFACE_ZETA_OFFSET for rs.zeta_va) and the texture
shadow words describe_state reads (s_reg words at
0x1B00+0x40·stage and 0x1B20+0x40·stage, bumped from
shadow_write's callers for those methods - in practice,
from the texture-method cases). Composite/vp_offset/
xform inputs ride the existing gens where they exist
(s_vp.gen is "bumped by anything a batch reads",
exec:~580) and attr_const_gen covers attr_const.

**Invalidation rules** (what guest action busts the plan):
any write to a keyed input - a surface method, a texture
offset/palette method for any stage, a transform-mode or
composite-matrix method, a VP program load/start change, a
constant write (const_gen covers it), a SET_VERTEX_DATA*
constant change (attr_const_gen covers it). A bust costs
one describe_state re-run and a cache refill; there is no
partial-staleness state, the key either matches whole or
the block is rebuilt whole.

**Uploads**: the plan caches no upload data. VP rows and
vertex spans move exactly as today (§1.3's delta protocol;
the vertex copy is the load-bearing snapshot of L2L3 §2.3
and is not negotiable inside this design).

### 2.3 Hard constraint: the sequential delta bookkeeping is not cacheable

describe_state's last five assignments (exec:1336-1345) are
not derivation, they are a *sequence*: vp_const_gen_prev :=
the gen the previous batch carried, the dirty window :=
what changed since that batch, then gen_handed/dirty_lo/
dirty_hi are reset for the next batch. The queue's fast
path (queue:441ff) trusts gen_prev == its own last-sent gen
to skip rows_diff. **On a P2 cache hit these lines still
execute, verbatim, on every draw.** A plan that skipped
them would hand the queue a delta window relative to the
wrong predecessor - the failure shape is wrong constants on
the GPU for one batch, i.e. a rendering corruption that
prices as noise until it doesn't (the L2L3 §2.4 stale-data
lesson, one layer up). The same applies to raw_batch's hook
rule (exec:1394-1398: a set nv2a_raw_batch_hook forces
vp_const_gen_prev = 0 after describe_state) - it runs
regardless of the cache.

### 2.4 Plan-shaped ideas the source rules out (recorded, not built)

- **Caching the record / state segment across draws**
  (producer-side plan): the state segment is already empty
  when nothing changed (§1.3); the remaining per-draw
  producer cost is data movement (indices, converted attrs,
  vertex spans) plus ~1 KB of fixed record bytes. Data
  movement is structural (L2L3 §2.3). Nothing to cache.
- **Caching renderer bindings across draws** (the dk-side
  plan): already last-value-diffed by descriptor memcmp
  (§1.3), and on the wrong thread to move the walk.
- **Eliding same-value state writes**: already done by
  shadow_write for the shadow itself; the case bodies P1
  bypasses are the only same-value waste left, and P1's
  fast path still performs the field store (it must - the
  store is the state; what is saved is the dispatch
  machinery, not the write).
- **Memoising exec_method by (method, param) generally**:
  most cases read executor state (BEGIN/END, flip, imm
  assembly, DMA resolution). The whitelist exists precisely
  because the general version is unsound.

## 3. Hook points (file:line, e6c5cab)

**P1** - three edits, all inside exec_run's fast path:

1. Table decl beside s_plain (exec:2098): `s_pureset`, plus
   the whitelist test used at learning time.
2. Learning: in exec_method's default case, where s_plain
   is marked (exec:2629), also mark s_pureset when the
   method is on the §2.1 whitelist AND the call chain that
   handled it was one of the admitted handlers
   (capture_render_state returned 1, or the tex-range test
   fired record_tex_reg with no other handler claiming the
   word). Direct-case classes (surface) are marked at their
   case exits. A method whose handling is ever ambiguous is
   simply never marked - the failure mode of a learning bug
   is "stays slow", never "goes wrong", as long as rule 3
   holds:
3. Fast path: in the remainder loop (exec:2836-2853),
   beside the s_plain test at exec:2838, a second test:
   `s_pureset[m/4]` → inline handler (a small switch over
   the admitted classes performing shadow_write + the field
   store + tex bookkeeping where the class requires it).
   The handler lives in exec_run's pb_fast branch only.

**Placement rule (hard)**: exec_method itself is not
modified except for the learning marks in rule 2, and the
word-by-word path (exec:2857-2862, RECOMP_PB_FAST=0) never
sees the fast path. The per-word path is the campaign's A/B
control arm; L2L3 §2.4 (RT-D) records what contaminating it
costs. P1 with RECOMP_PB_FAST=0 is bit-behaviour-identical
to today by construction.

**P2** - two edits:

1. Epoch bumps: the surface-method cases and the
   texture offset/palette cases in exec_method (and their
   P1 fast-path equivalents - the fast path must bump the
   same epochs, which is why the surface/tex classes in
   §2.1 are specified to perform *every* side effect of
   their cases) increment s_state_epoch_surface /
   s_state_epoch_tex.
2. describe_state (exec:1308-1346) becomes: compute the key;
   on match, memcpy the cached block into rb and fall
   through to the §2.3 sequential lines; on miss, run the
   existing body and refill. The existing body is kept
   verbatim as the miss path.

**Switch**: one latched env, house pattern -
`RECOMP_PB_PLAN` (per-file getenv latch like u16idx_on,
exec:1223-1231), covering both components, `=0` restores
both old paths whole. Default at pricing time: off;
default at ship time is the pricing verdict's business
(the walk-gains precedent: default-on only after the A/B
proves it, off-ramp kept).

## 4. Memory and bookkeeping cost

- s_pureset table: 0x2000/4 = **2,048 B** (s_plain's twin).
- P1 inline handler: code only; per-word bookkeeping is one
  extra table test in the remainder loop, the same cost
  class as the existing s_plain test it sits beside.
- P2 cache block: ≈ **450 B** (surface 48 B + tex/pal VA
  32 B + composite 64 B + vp_offset 16 B + attr_const
  256 B + scalars/gens ≈ 36 B) + key tuple 24 B + two epoch
  counters 8 B.
- Epoch bumps: one increment on surface/texture-method
  writes - cold paths relative to the word stream.
- Counting-proof counters (§7, step 0): 4-6 u32s.
- **Total new state < 3 KB**, all file-local statics in
  exec. No record-format change, no backend.h change, no
  queue change, no generated-code change - gen/PGO fit is
  untouched by construction (host runtime only; the mstan
  dive's risk column for this transferable reads "none").

## 5. Expected value - [THEORY], parametric, with the arithmetic shown

Nothing in this section is a measurement. The inputs are:
dispatch D (ms/f, from the owed segtime2 session), the
pure-set word count W and its share of dispatch, and the
≈22% walk→frame conversion (§1.1, with its caveat).

**P1.** Per pure-set word, the fast path saves the
exec_method call + switch miss + probe chain, keeping the
shadow_write + field store both paths share. Saving per
word [THEORY]: 40-90 ns (a call, two switch dispatches and
2-4 probe calls on an A57-class core; not measured on this
tree). W is unknown until §7 step 0 counts it; the word mix
(§1.1) bounds total exec_method words at ≈ 21-26k/f, and
the admitted classes (render state + surface + texture
fields) are the bulk of the *state* traffic between draws
in a D3D stream [THEORY - JSRF's actual class split is
what step 0 measures; nv2a_pb_exec_rest_top already ranks
methods by words and is the first place to look].

Worked example at mid-range assumptions: D = 3.0 ms/f
(segtime2's reading, hypothetical), W = 12,000 pure-set
words/f, saving 65 ns/word → **0.78 ms/f of walk**, × 22%
≈ 0.17 ms/f of frame ≈ **+0.6% steps/s** at the patrol's
~36 steps/s. At the optimistic corner (W = 20k, 90 ns):
1.8 ms/f walk ≈ +1.4% steps/s. At the pessimistic corner
(W = 6k, 40 ns): 0.24 ms/f walk - under the §7 kill rule,
and the design expects to be killed there rather than
shipped. **The honest summary: P1 is a sub-1%-of-frame
lever at plausible readings, worth building only because
its cost is three contained edits and its counting proof
is cheap. If segtime2 reads dispatch at 5+ ms/f the same
arithmetic roughly doubles and it becomes a real lever;
the design's value scales with a number we do not yet
have, which is the entire reason for §0's gate.**

**P2.** Per draw it saves current_surface's derivation +
8 dma_resolve calls + ~340 B of memcpys, keeping the
sequential lines. [THEORY] 0.3-0.8 µs/draw × ~800 draws/f
≈ 0.25-0.65 ms/f of walk - but that time sits in the
**batch** bucket, not dispatch, so P2 is justified only as
a rider on P1's pricing run or under §9. Its cache-hit
rate is the open variable: it is high exactly when
consecutive draws share surface/texture/transform state,
which the patrol's material runs suggest [THEORY] and
step 0's epoch-bust counter would measure.

**Ceiling check**: even convicting dispatch at 5 ms/f and
eliding all of it (impossible - the shadow stores remain)
caps at ≈ 1.1 ms/f of frame ≈ +4% steps/s. This lever
family does not change what 99th Street is; it is the
largest *remaining* executor-side item only if segtime2
says so.

## 6. Correctness risks, ranked

1. **Whitelist misadmission** (P1): a method whose body
   reads state outside the purity test's view gets a fast
   path that skips the read. Failure shape: one derived
   field silently stale - wrong blend/clip/texture state
   for a run of draws, visually wrong, patrol-pricing
   invisible. Mitigations: the closed whitelist (§2.1) with
   named exclusions and their reasons; admission by
   construction (body read in full at implementation, not
   inferred from the method's name); the zeta exclusion as
   the standing example of the trap. Residual risk is real
   and is why §7's output-equality gate is a kill rule,
   not a warning.
2. **Incomplete side-effect replication** (P1 fast path):
   the inline handler must perform *every* effect of the
   case - shadow, field, s_tex_reg/s_tex_set, epoch bumps
   (§3 P2 rule 1). A missed epoch bump converts a P1 bug
   into a P2 stale-block bug (wrong surface/texture VA for
   a draw). Mitigation: the handler and the epoch bumps are
   specified as one unit; the pricing protocol's
   output-equality checks (draws/verts/tris + capture
   diffing, §7) are the net.
3. **Delta-sequence corruption** (P2): covered by §2.3's
   hard constraint - the sequential lines run on every
   draw, hit or miss. A violation hands the queue a wrong
   const window: wrong shader constants for one batch.
   This is the design's most dangerous single line and it
   is a *don't*, stated in §2.3, not a mechanism.
4. **Learning-table interference** (P1): fast-pathed
   methods stop reaching exec_method, so their s_plain bit
   never sets - harmless (they are handled earlier in the
   same loop) - but the test order in the remainder loop
   (s_plain before s_pureset or the reverse) must be fixed
   and stated in code, because a method somehow in both
   tables must take exactly one path. s_plain first:
   plain words are cheaper there and a pure-set method
   that is also plain-reachable keeps today's behaviour.
5. **Cold-state and first-frame**: P2's key starts invalid;
   gens keep the never-0 rule (describe_state's existing
   `? : 1` guards, exec:1336-1337). The hook interaction
   (raw_batch forcing gen_prev = 0 when the batch hook is
   set) is downstream of describe_state and unaffected.
6. **What this cannot break**: the guest, the record
   format, the queue, the renderer, generated code, and
   the RECOMP_PB_FAST=0 control arm (§3 placement rule).
   The blast radius is the executor's derived state for
   the current batch - which is also why every failure
   shape above is a *rendering* wrongness, and §7 gates
   on output equality before it gates on speed.

## 7. Pricing protocol (for when it is built)

House pattern throughout (PERDRAW/L2L3 §2.5 precedents):

- **Step 0 - counting proof, no behaviour change.** A
  segtime2-style additive counter patch (or a [perf]-only
  build): exec_method calls/f; words/f in each §2.1
  admitted class; for admitted methods, the fraction of
  calls whose param equals the current shadow value
  (context for how much of the chain is pure repetition);
  P2 epoch-bust rate per draw. **Gate: projected P1 saving
  (counted W × 40 ns, the pessimistic per-word figure)
  must reach ≥0.5 ms/f of walk, else the lever is closed
  on paper and nothing is built.** This is the L2 kill
  discipline applied before the fact.
- **Step 1 - build** in a scratch clone on the priced
  base, twin build, chain gates exact (the campaign's
  standard ladder), RECOMP_PB_PLAN default off in the
  pricing build.
- **Step 2 - A/B on the canonical patrol** (99th arrival,
  locked cadence, stock-clock gate on every boot, session
  protocol in full): arms off/on, C1/X1/X2/C2 minimum,
  primary metric walk µs/draw, secondary steps/s pooled
  with the paired CI. **Output-equality gate (kill on
  failure, regardless of speed): per-boot draws, verts
  and tris_drawn identical between arms (all three are
  already counted, exec:1418ff and raw_batch's tail), and
  arrival/cycle captures pixel-compared.** Any mismatch
  is a §6.1/§6.2 bug until proven otherwise.
- **Kill rules**: walk µs/draw improvement < 0.2 µs/draw
  (the study's L2 kill rule) → kill; output-equality
  failure → kill; steps/s CI entirely below 0 with a
  µs/draw win → report both and let the project owner call it (the
  walk/sleep conversion has lied before, AB-99TH).
- **Ship**: the project owner's call, as always. If shipped:
  default-on with `RECOMP_PB_PLAN=0` as the whole-path
  off-ramp, release notes claim only what the A/B
  measured, per arm, with the arm named.

## 8. If the conviction lands on queue instead

queue (segtime2 bucket 10) is q_draw whole (queue:441-653),
including prod_wait stalls; qidx (bucket 11) splits its
index segment. Two different convictions hide in it, and
segtime2 + the queue's own [perf] report separate them:

- **queue large, waits dominant** (the flipq/report lines
  already split prod_wait by reason - W_ROOM, W_FLIPS,
  W_ALL; queue:273-305, 1085ff): the walk is *waiting*, not
  working. No plan applies; the lever is pipeline depth.
  Design space, in order of increasing invasiveness:
  (a) RECOMP_QUEUE_FRAMES 2→3 (queue:1047; env-settable
  today - a pricing run needs no code), (b) ring size
  (RECOMP_QUEUE_RING_KB, queue:1045; also env), (c) the
  big-record threshold (ring/4, queue:441ff) and its
  W_ALL idle-wait, (d) consumer priority
  (RECOMP_QUEUE_PRIO, queue:1051). (a) and (b) are
  *configuration pricings*, run like an A/B with the same
  patrol protocol. Standing caution, from mstan's
  scheduler result (dive §3): deeper queues are input
  latency and their guest scheduler's blanket handoff cost
  ~13% before narrowing - depth is priced against
  steps/s *and* the flipq latency lines, never assumed.
- **queue large, qidx small, waits small**: record
  assembly is the cost - state_write's block memcpys
  (proportional to state churn; if this dominates, the
  churn itself is the finding and it points back at the
  stream, not the queue), the rb head/tail memcpys
  (~1 KB/draw fixed), and the converted-attrs repack
  (proportional to converted data - structural). The
  fixed part is memcpy-class; a "plan" cannot remove it,
  and this design says so rather than inventing one.
  What *would* be designed in that world: shrinking the
  fixed record (B_HEAD/B_TAIL split audit, backend.h:
  125-127 in queue's terms) - a record-format change with
  a consumer-side twin, priced as its own lever.

Under a queue conviction, P1/P2 stay parked: dispatch
was exonerated by the same run that convicted queue, and
building an exonerated lever is how campaigns lose weeks.

## 9. If the conviction lands on batch instead

batch (bucket 7) is raw_batch's assembly (exec:1347-1406):
batch_index_range, raw_direct_attrs, convert_attrs,
describe_state. The plan-shaped response, in order:

1. **P2 is promoted to primary** (§2.2 unchanged - same
   cache, same key, same §2.3 constraint). Its expected
   value is re-read against batch's measured size instead
   of as a rider.
2. **Direct-attr descriptor caching**: raw_direct_attrs
   (exec:1169-1206) recomputes 16 attrs' span math per
   draw from s_gpu.attr[]; the (offset, type, size,
   stride, present) part is a function of the attr table
   only, cacheable under an attr-table epoch (bumped by
   the SET_VERTEX_DATA_ARRAY_FORMAT/OFFSET cases); the
   per-draw residue is ptr = base + first·stride, which
   stays computed (it depends on the batch's index range).
3. **rangescan decides its own sub-lever**: if bucket 9
   fired, batches are reaching raw_batch with idx_mm
   clear - the fix is in the writers that clear it
   (L2L3 §2.2 RT-D), not in batch; if rangescan is ~0,
   batch_index_range is already free and nothing here
   applies.
4. convert_attrs/fetch_attr (exec:1287-1306, 465-543):
   with RAW_DIRECT on, the leftover set is small by
   construction; a batch conviction with a large
   convert share would mean direct coverage is failing
   on the patrol - a finding about raw_direct_attrs'
   eligibility tests (exec:1169ff), designed against
   once the failing attr class is named by a counter.

Pricing protocol: §7 verbatim, with batch µs/draw as the
primary metric's denominator source.

## 10. What this design is not

- Not the spriteice port (interrupt-register semantics;
  freeze-class robustness; buys no frames - SPRITEICE-
  PORT-DESIGN.md, parked on the project owner's approval separately).
- Not API interception (mstan's architecture; a different
  port, dive §4 - not an increment to this tree).
- Not L2 (ingest round-trip removal; exhausted at the
  desk, L2L3 §2 - its reopen condition is segtime2's
  ingest16+widen+rangescan+qidx ≥ 0.5 ms/f, independent
  of this design's gate; both can fire from the same
  session, and if both fire, the counting proofs decide
  the order).
- Not a renderer change, not a queue change, not a
  record-format change, not a generated-code change.

## Appendix - source map (e6c5cab)

| Claim in this design | Source |
|---|---|
| Remainder loop + s_plain test | exec:2836-2853, 2838 |
| shadow_write same-value elision | exec:2158-2167 |
| exec_method + default probe chain | exec:2266-2638, default ~2597 |
| s_plain decl / learning | exec:2098, 2629 |
| capture_render_state_fast gate / RS_WORD bodies | exec:1772-1783, 1783-1845 |
| record_tex_reg + tex.valid recompute | exec:324-340 |
| Texture field stores | exec:2507, ~2560, ~2578, ~2586, ~2591 |
| Surface cases / apply_clip / dma_resolve | exec:~2396-2416, 544-556, 132-146 |
| describe_state + sequential gen lines | exec:1308-1346 (seq. 1336-1345) |
| raw_batch / draw_primitive / hook gen rule | exec:1347-1406, 1418-1427, 1394-1398 |
| raw_direct_attrs / convert_attrs / batch_index_range | exec:1169-1206, 1287-1306, 1249-1270 |
| current_surface | exec:751-762 |
| Nv2aRawBatch shape | backend.h:102-187 |
| q_draw / regs_collect / rows_diff / state_write | queue:441-653, 340-356, 359-377, 406-434 |
| prod_wait reasons / queue env knobs | queue:273-305, 1045-1051 |
| Consumer re-materialisation | queue:827-901 |
| Renderer descriptor diffing | dk:5301-5575 (~5402, ~5442, ~5449-5490) |
| Word-class counters | exec:2100-2106; rest_top exec:2125ff |

- The flight coordinator, 2026-11-17. Desk only: no tree
edits, no builds, no console contact

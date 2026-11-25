# Upstream fixes ported to the Switch port

A running record of spriteice JSRF-PC (upstream) fixes ported into this
tree, with the Switch-side file and the reason each was picked. Upstream's
own log lives in its `docs/upstream.md`; this file is the Switch port's
mirror of the entries that landed here.

### Function starts that read the flags, refused

- **Files:** tools/disasm/engine.py (`reads_flags_on_entry`, the check
  `probes_as_callback_body` made inline for `require_entry_frame`),
  tools/disasm/functions.py (`_pass_imm_ref_targets`),
  tools/disasm/test_imm_ref_boundaries.py.
- **Upstream:** spriteice JSRF-PC commit `36e08c1` ("Recompiler: no
  function starts by reading the flags", Oct 31 2026, in b1.3).
  Ported 2026-11-25 for issue #6 bug 1 (victory animation cut short).
- **Why:** the function finder takes an immediate that lands in code
  nobody has claimed as the address of a function. JSRF's disk code passes
  the I/O control code 0x74004 to the kernel, which is also an address
  inside the result banner's update, a method the finder only found later.
  It split the update there, between a `cmp` and its `jne`, and the
  generated code lost the compare: the banner's last step always ended as
  if A had been pressed, so "You Win" and "Cleared" ended a second in. No
  function begins by reading the flags, since no caller hands it any, so
  such a target is now refused, as table entries already were. In JSRF
  only that function's generated code changes.
- **When picking:** keep the check in `_pass_imm_ref_targets`, and run
  `python3 -m pytest tools/disasm`.

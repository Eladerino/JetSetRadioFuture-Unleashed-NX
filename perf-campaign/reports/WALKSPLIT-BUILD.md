# Walksplit instrument build - 2026-11-23

## Build
- Branch `walksplit` in LOQ `~/jsrf-nx-combine`, commit `ebd66e7` (one commit on top of main `bdda28e`), authored as the project owner.
- Patch: `walksplit.patch` (420 lines, 5 files, 223 insertions), from the handoff; applied clean via `git am`.
- Build: `SKIP_RECOMP=1 tools/switch/build.sh ~/jsrf-nx-combine/game_extracted`, run by the project owner in his WSL terminal. Log: `build-20261123-161349.log`.
- Product VERIFIED (re-hashed 2026-11-23 ~16:36 NST): NRO 47,040,709 B, SHA-256 `5b49661c175a164decd1e9f9d43a670233e1eb9168afb63cf21c22f7aa7e87c9`, at `jsrf-unleashed.nro`. Build log grep for "error" returns only source-code format strings, no build failures.
- Staged by build.sh to `Switch Ports\JSRF\jsrf-unleashed-switch\` as `jsrf-unleashed.nro` - this OVERWROTE the staging folder's resident v0.5.5 copy (8fc1fd0c). Resident is still safe on the Switch card and in the v0.5.5 GitHub release; restore the card after the boots per the usual flight pattern.

## Boots (pending)
- Two boots at stock clocks (1020/384/1331) on the 99th Street patrol route, options.txt lines with NO quotes: Boot A `log=1` + `RECOMP_WALKSPLIT=1`; Boot B `log=1` + `RECOMP_WALKSPLIT=2`.
- Checks: `[WALKSPLIT] level N: one clock read … ns` near the top of the log (missing = void run); every 2 s a `[perf] walk split …` line whose first figure matches `ms in the walk` on the `[perf] pushbuffer` line.
- Console is busy with SPM's issue-29 verification flight (Nov 23 ~16:33 NST); walksplit boots queue behind it.

## Context
- Teleport work parked per the project owner ("I care more about performance then teleports") as two ready patches in `jsrf-switch/teleport/` on the LOQ.
- a heads-up in the handoff doc (unfixed in the handoff doc): CLAUDE-99TH-KINKS-HANDOFF.md's proof-boot option lines wouldn't have worked as written (options.txt keeps the quotes; the "from" ids are the old Nov 14 ones). Fix the doc before anyone reuses those lines.
- The patch + runbook failed an execution-risk check on read in this chat (2026-11-23 ~16:09 NST); the project owner applied and built them himself.

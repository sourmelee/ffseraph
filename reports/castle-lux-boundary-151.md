# Castle Lux live-story boundary — 2026-11-04, runtime0.1.151

The generic BSC targeting milestone is committed at5851e90. This is a separate
story evidence milestone; it changes no runtime behavior or version.

Ordinary northbound walking resumes from the exact existing0.1.150 Castle Lux
journal at13424/map600/generation20/tile23,59. Retail collision is checked before
each new step. No event is started directly and no actor, position, state, RNG,
inventory or save slot is injected or rewritten.

After16 successful ticks and17 total attempted inputs, the live route retains
**13440/map600/generation20/player tile23,56**. Two complete player step ends
are observed. The current attempted tick has partial mutations and shares its
frame number with the preceding checkpoint; complete journals/fingerprints,
not the frame number alone, distinguish the states.

Exact boundary:

`Automatic actor movement needs its pass-flag/RNG service`

The original automatic-actor eligibility test identifies **actor slot4,
pattern2**. This is the shared `MoveCharaAuto` / `GetPassFlags` integration seam,
not a spell-specific or battle limitation.

## Evidence

- The complete source, preceding state and complete failed state replay with
  their expected fingerprints. An altered failed-state fingerprint rejects.
- Independent runs produce byte-identical complete before/failed journals.
- Two read-only snapshots use `--tick 0` and are visually inspected: the walking
  pre-failure frame and the exact stopped frame. PNGs stay in the ignored build
  directory; their hashes are recorded. No retail archives or decoded packets
  are committed.
- Every prior preservation-chain file and all four real player saves remain
  exact. The targeting milestone's frozen report/matrix/fixture artifacts are
  checked as well.
- Native library hash matches the committed0.1.151 build. Its256 passing
  Release CTests are reused; a new full suite is unnecessary for unchanged
  runtime sources, build configuration, tests and binaries.

See `castle-lux-boundary-validation-151.json`,
`castle-lux-story-boundary-151.json`, `castle-lux-before-151.ffs`,
`castle-lux-stop-151.ffs` and `castle-lux-boundary-fixtures-151.json`.

## Next generic field batch

Consume current committed Oracle `events.md`'s HIGH-confidence NPC auto-wander
specification: rectangle/wrap constraints, four-direction pass/hit flags,
uniform candidate selection, walk-versus-face dispatch, post-walk waits and
event-active behavior. Reuse the existing native collision and actor command
owners. Keep the documented face-duration / flag-gate residue explicit until
the corresponding current Seraph evidence is reconciled; this boundary alone
does not demonstrate a new original-game unknown.

Oracle's documented retail census identifies370 wandering NPCs, all type2.
That is existing upstream evidence, not370 new Seraph executions. Use one deep
Castle Lux route proof plus a broad NPC-family census when implementing it.
Continue field/story integration before selecting another battle capability.

## Reproduction

Build `tools/castle_lux_story_probe.cpp` with the same MSVC C++17 /O2 /MD
settings, `src` include directory, the committed `seraph_core.lib`, and
`gdiplus.lib ole32.lib`. Run with arguments:

```text
../Android/proper_obb
reports/map-name-live-fresh-map-name-walking-150.ffs
reports/map-name-desktop-widths-150.txt
build/castle-lux-story-final-151
```

Use the current narration preview with `--test-checkpoint <before-or-stop.ffs>
--snapshot <output.png> --tick 0` for each read-only render. The verifier records
source/blob/library pins and checks both independent journal runs. No push.

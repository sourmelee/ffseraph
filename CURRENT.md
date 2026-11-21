# Current development

## Repository baseline

- FFSeraph main: **0.1.255**. Previous functional commit:
  `e5b1fb95373738d193a4d93b924690db62c57460` (0.1.254).
  This mission started at `304b0754ec673e11681230e9f75af8d485671bd7`,
  then matching live GitHub. Use `git rev-parse HEAD` for the current commit.
- FFOracle **0.40.1**:
  `a8b7fe7054478d259ec2dbe4f6a356b80e242215`.
  Corrected FillCircle contract labels and an explicit native GL color test;
  its existing graphics model was already correct. Camera authority remains
  `52b77fd52e7ba1e5c389b61d50e22796eefc70f8`.
  The camera projection, original ARM vectors and corrected opcode layout
  are adopted separately from older gameplay/presentation pins.
- No push. Existing worktrees and all 36 protected player/Debug save hashes
  are preserved.

## Campaign checkpoint

Normal inputs complete the Gypsy scene, Formation 88 and the Bubbly Water
award on Map 801. Android and Mobile produce identical endpoint state.

- Ordinary: `build/map-camera-254/faerie-battle/bubbly-water.ffsave`
- Exact bounded session: `build/map-camera-254/faerie-battle/bubbly-session.ffsave`
- Frame **891738**, position **(27,23), layer 0**.
- Persistent fingerprint **7949714096542159657**;
  exact runtime fingerprint **7270567208659901932**, RNG draws **205511**.
- Flag 1:229 is set; temporary battle flags clear. The award is represented
  by story state, with unchanged inventory bags. Formation rewards add
  120,000 gil under inherited 20× rates. Reloads duplicate neither award nor
  rewards and preserve members, bags, gil and bank state.

These are copied native-save continuations, not an uninterrupted
retail-difficulty playthrough. No flags, items or rewards were injected.
The exact session uses headless text layout 10, not the desktop GDI layout.
Use the ordinary file for interactive continuation. Local drivers/logs and
hashes are in [the milestone](reports/map-camera-milestone-254.md).

## Verification and limits

- Current rendering milestone: **10 distinct focused CTests passed**, including
  both native campfire story routes, and **31 FFOracle tests passed**. Original
  ARM comparisons cover 24 retail controller states / 32 colored circle fans.
  The full current 325-test local suite has not been run. See
  [campfire evidence](reports/campfire-illumination-255.md).
- Complete starting 0.1.252 baseline: **321/321 CTests passed**.
- Earlier 0.1.254 focused selection: **8/8 passed**; full 322 not run.
- Earlier FFOracle save/event selection: **59/59 passed**, including independent
  C++ native-save interoperability. Earlier 171-case selection and four
  enabled live ARM tests remain separately documented.
- Original regeneration: **256 camera profiles**, **128 weapon profiles**,
  **32 formation-order profiles**, with old evidence unchanged.
- Retail camera census: 101 newly supported packets in 91 bank/map contexts;
  552 packets total, no remaining dispatch-mask gap. Event completion and
  learned-ability admissions are separate; no ability admissions added.
- Field/battle renderers run without changing state. The exact quest endpoint
  shows a black player sprite; ordinary reload renders it normally. Native
  visual parity and an interactive route remain unverified.

New suspend captures use `.ffsave` plus required `SUSP` data: native anchor
and at most 12,000 continuation inputs. This is bounded reconstruction,
not direct serialization of every runtime owner. Legacy readers/fixtures
remain, including `.ffs` for New Game sessions without a native anchor.

## Next work

1. Inspect the exact post-quest sprite tint without losing its saved endpoint.
   The separate Map 103 campfire also shows Alba as a silhouette before and
   after the light correction. Its palette/appearance cause is not established.
2. Return Bubbly Water to Eduardo through normal story interactions.
3. Address the next reproducible mandatory engine boundary from that route.
4. Extend direct runtime snapshots only with explicit owner schemas and
   restoration tests; retire older writers after equivalent coverage exists.

Original #670 snapshot, continuous normal-difficulty campaign proof, complete
direct runtime snapshots and interactive retail visual comparison remain
outstanding. No new genuine original-behavior RE blocker was found.

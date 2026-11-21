# Camera clamp and Bubbly Water — 0.1.254

Follow-up in 0.1.256: [native palette targeting](field-palette-selection-256.md)
fixes the black player at the exact post-quest endpoint. The original checkpoint
bytes and its gameplay fingerprint remain unchanged.

2026-11-21. Starting FFSeraph commit
`deed5b0a8567a97b0023a365369f625d6663b48d` (0.1.253).
FFOracle authority adopted for this owner:
`52b77fd52e7ba1e5c389b61d50e22796eefc70f8` (0.40.0).
No pushes, changes to original game data or player saves.

## Generic implementation and original evidence

The archived Gypsy stop is field opcode 0x64, selector 5. Original
MoveScript reads two big-endian words, maps selector 0x20 to value flag
0x100 and mirrors that flag into FC+0xdc30. GetScrollPosX/Y consumes that
camera-clamp byte. Seraph already had the calculation; its script owner
and live GetReferenceMap(1,0) mirror were missing.

The implementation updates these owners together, rejecting unrelated
unsupported selectors before writes. Missing live references fail before
mutating map state. A conditional fingerprint marker covers the new owner;
archived unsupported boundaries remain available during old replay validation.
Existing successful paths and historical fixture outputs are unchanged.

FFOracle fixes operand metadata and provides a partial executable map-option
projection plus 256 frozen original ARM profiles. Seraph consumes the matching
vectors. The exporter runs original MoveScript, its word readers and IsMapFlags
without intercepted callees or RNG, checking all other bytes of the 64 KiB
synthetic field image for unintended writes. Binary, harness, exporter and
fixture hashes are in [the manifest](map-camera-arm-254.json). Default
regeneration verifies existing evidence; `--write` refuses existing files.

The static [retail census](map-camera-flag-census-254.json) finds 552 packets:
451 previously supported and **101 newly supported camera packets in 91
bank/map contexts**, with no remaining retail dispatch-mask gap. Repeated
common records remain separate contexts. This does not prove 101 complete
events, implement every theoretical selector, or add spell admissions.

## Original failure and completed campaign path

The pre-fix probe restores
`build/campaign-253/gypsy-stop/stopped-session.ffsave` at frame 887513,
fingerprint `12674510444184179934`, then reproduces the unsupported owner on
the next keys=0 / confirm=false tick. The continuation is 1,215 ticks.
The changed engine passes this exact boundary on both asset sets.

Field control after event 3 alone was not treated as quest completion.
The faerie interaction (actor 5, event 5 calling event 15) starts Formation
88. Ordinary controls complete the battle and event 12, including the
Bubbly Water message and camera-clamp restoration.

Both Android and Mobile runs:

- Battle starts frame 888010 and returns frame 890532.
- Quest reaches 60 stable field-control ticks at frame **891738**, Map 801,
  position **(27,23), layer 0**.
- Runtime fingerprint **7270567208659901932**, persistent fingerprint
  **7949714096542159657**, RNG draws **205511**.
- Flag 1:229 is the only changed persistent bank-1 flag. Temporary flags
  2:0/2:1 clear; flag 2:5 also clears. Inventory bags are unchanged: the key
  award is represented by story state, not an ordinary inventory addition.
  Gil increases **120,000** under inherited 20× rewards; this is not a
  retail-rate reward demonstration.
- Ordinary cold reloads preserve bank state, members, bags and gil, without
  repeating the reward. Both reach frame 891780 and persistent fingerprint
  **14642636404169074763** after init_load.

Ordinary checkpoint:
`build/map-camera-254/faerie-battle/bubbly-water.ffsave`, SHA-256
`e19a6e7499ab1cf424e92c8afb5ccc351a5c6f2e9b3b36d824c51cafd882861f`.
Exact checkpoint:
`build/map-camera-254/faerie-battle/bubbly-session.ffsave`, SHA-256
`8ae08be08a53a7ca64f4d4b41fc91108c886dc63127db129bbd9bb1751375671`.
The exact session restores in approximately 7.3 seconds; the ordinary cold
load takes approximately 0.3 seconds, excluding rendering. Text layout identity
is **10**. Use the ordinary file for desktop play; init_load intentionally
produces a different full runtime fingerprint.

The private route driver/build script are under `build/map-camera-254`.
They use normal controls and only read story flags as goals. The first route
talked to the Gypsy instead of the faerie and exhausted its input budget:
a route mistake, not an engine stop. An initial compile used a nonexistent
diagnostic field, corrected before running. No battle stats, flags, RNG or
resources were edited. These remain copied, accelerated continuations,
not an uninterrupted campaign.

## Rendering and remaining seam

Both routes execute 21 battle renders, checking that rendering does not
change gameplay fingerprints. Field images were generated and inspected.
**The exact cutscene endpoint draws the player black; the ordinary reload
draws the normal sprite.** This discrepancy remains open. The runtime and
ordinary files preserve both sides. No original Android visual comparison
or live desktop playthrough is claimed.

## Verification

- Starting 0.1.252 baseline, all Release targets built: **321/321 CTests
  passed**, zero failed, 3034.14 seconds. Full logs/XML:
  `build/verification-253/ctest-252.log` and `ctest-252.xml`.
- Current 0.1.254: **8/8 focused CTests passed**, 123.58 seconds: camera
  clamp, map-camera flags, overhead, view, camera geometry, native saves,
  historical title checkpoints and system-menu frontend. An old negative
  selector-5 test was replaced by native-backed positive and archived-negative
  coverage; all other unsupported-selector checks remain.
- FFOracle current selection: **59/59 passed**, including independent C++
  native-save/session interoperability. Earlier review: 171 selected tests
  ran with 164 passing/seven dependency skips; four enabled live ARM tests
  additionally passed. Overlapping selections are not unique-test totals.
- Native generation matches **256 camera profiles** and the authority
  fixture. Earlier independent regeneration matched **128 weapon profiles**
  and **32 formation-init orchestration profiles**, without rewriting old
  evidence. Save 1/19 comparisons reproduce their corrected fingerprints.
- All 36 protected original player/Debug save hashes still match.
- **Not run:** full current 322-test suite, whole battle-ability census,
  original #670 snapshot (unavailable), uninterrupted normal-difficulty run.

Local logs: `build/map-camera-254/{before,focused-final,oracle-all-final,
native-final,census-final,faerie-battle,faerie-battle-mobile,bubbly-exact,
bubbly-reload,bubbly-reload-mobile,quest-state}.log`.

## Reproduction and next priorities

Build `seraph_native_session_probe`. Arguments: asset directory, native
checkpoint, **new** output directory, optional tick budget. It refuses existing
output directories, uses text layout 10, records only successful inputs, and
preserves any next stop as a bounded `.ffsave`. It advances dialogue, not
arbitrary movement or menu-host decisions. For example, from FFSeraph:

```powershell
build/Release/seraph_native_session_probe.exe ../Android/proper_obb build/map-camera-254/faerie-battle/bubbly-session.ffsave build/bubbly-inspection-new 0
```

Next: inspect the exact post-quest tint, return Bubbly Water to Eduardo, then
address the next organically reproduced mandatory boundary. Direct runtime
snapshot schemas remain a separate larger save project. There is no new
genuine unresolved original-behavior blocker in this camera milestone.

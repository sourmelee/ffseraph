# Generic scripted flash owner

Runtime 0.1.154 consumes a scoped subset of FFOracle
`a966923aae670491b05fa6e6eec4a02ac998b168`: flow setup, scheduler wait mapping,
screen lifecycle and screen drawing. Global authority pins remain unchanged.

`0x2b SetBGColor` reads three color bytes and a signed duration byte. It writes
the original RGBA color with alpha255 and twice the signed duration to the
shared flash controller, then unconditionally registers wait kind0xc. Seraph's
named `applyFlashService` owns those stores, PC advance and flash-wait state.
Unowned service completion refuses to advance. No map, event, actor or spell ID
selects this owner; field0x2b and actor queue0x20 are distinct command surfaces.

The existing `FieldFade::advance` decrements a positive counter in the same
frame's tail. Reaching zero queues flash_end13 subject to the32-entry limit.
The shared scheduler releases flash waiters on that trigger in the next pass,
ignoring its parameter and preserving it for other roots. Zero/negative durations
still wait; a dropped end trigger or fade-in clearing the flash can leave a
wait pending. These are model-confirmed behaviors, not substitute timeouts.
Nested scripts and parallel roots use the same controller/wait owner.

Existing `fieldFadeLayers` and `drawFieldFade` already implement the selected
blink predicate, layer order and opaque color overlay. They are reused. The
new owner does not replace field rendering or claim Android GPU parity.
Drawing remains read only and still uses the existing PC presentation skin.

Replay first validates the exact archived full0x2b failure, then rebuilds its
successful input prefix. The adoption marker enters fingerprints only after a
new flash runs; controller words, pending triggers and flash-wait root indices
then participate. Older complete fingerprints remain reproducible. Root discard
clears the wait. Altered old and new failure fingerprints reject.

## Evidence and reproduction

Run `tools/field_flash_contract.py` with the configured Python. It reuses the
immutable source finder and exports15 upstream ARM-derived setup cases,
2,304 coupled lifecycle/wait cases covering all signed-byte operands,72 trigger
cases and72 named drawing projections. Coupled traces cover153,216 frames,
including fade interactions and repeatedly near-full/full queues. Their compact
scalar digests come from the independent executable models. No new original
binary executions are claimed. All model/dependency hashes and the original
binary SHA are in the new authority report. Repeat exports compare byte-for-byte.

Build Release, then run `ctest --test-dir build -C Release -R
field_flash_contracts --output-on-failure`. Native assertions additionally check
same-frame decrement, next-pass release, event-mode handoff, nested/parallel roots,
discarded waits, malformed packet refusal and read-only opaque rasterization.
Existing300-case screen and historical rendering tests remain unchanged.

Build the existing `tools/castle_lux_route_probe.cpp` against `seraph_core.lib`
with MSVC C++17,/O2,/MD and `gdiplus.lib ole32.lib`. New invocation:
`flash-census assets output.json tests/fixtures/field_flash_model.txt` scans all
indexed records and compares every retail flash's nine coupled contexts with
the signed-duration model family, normalizing only the prescribed RGB value in
the digest after independently checking each record's exact color store.
No retail packets or dialogue are exported. These are owner passes, not whole
scene admissions. The same scan records the next actor-alpha family metadata.

Use `run assets reports/dialog-control-stop-153.ffs
reports/map-name-desktop-widths-150.txt input output-directory` with the new
report input files for the natural route and active-flash specimen. Source,
before, active and complete failed journals replay; independent full runs match
byte-for-byte. Use `ffseraph_narration --test-checkpoint PATH --tick 0
--snapshot PATH` for read-only captures. Images/transcripts stay in build storage.

The full battle census uses `--implementation --implementation-runtime 0.1.154
--implementation-date 2026-11-05`, an explicitly reviewed Seraph HEAD and
separate output/work directories. All4,580 context outcomes equal the retained
baseline. When real Slot1 changed through live Mobile play, the strict original
preservation check correctly rejected the older hash. An explicit
`--player-save-observation` records original/current hashes and a retained copy;
it accepts only named real slots and verifies the new bytes both before/after
the run. Historical defaults remain strict. No admission predicate changes.

The updated Mobile save independently replays at8270/map1 using its distinct
Mobile asset root. It is never restored or overwritten by the milestone.
Of3,006 baseline hashes,3,005 remain exact; the other three real slots are unchanged.
The preservation report distinguishes this external update from engine writes;
it does not claim all four saves or all3,006 original hashes stayed unchanged.

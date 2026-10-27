# Confuse and Berserk automatic commands — 0.1.136

Started clean at `3e51ecebbaf5753afbfcce4481b38895c90d3f79` (0.1.135).
No newer upstream code or fixture update is adopted. The gameplay0.13.0,
presentation0.19.0 and menu pins remain exact. Source/asset hashes are in
the immutable source review, native reports and manifest.

## Original behavior

Pure Confuse11/0x400, Berserk16/0x200 and Entice393 now pass family preflight.
Temptation437 and Brain Crush479 retain special owners. Status addition
uses original priority, guard cleanup, command cancellation and timers.
Confuse uses base8/9 +Rand3 -1; Berserk uses base8/9. Combined additions
initialize Confuse's counter only. Existing queued/charging/ready commands
are replaced immediately when native result bits require it.

Ready party members cancel an open menu and SetCommand(Attack). Charge
remains at least a quarter turn. Confuse's Rand9999 <=6999 selects absolute
party mode2, otherwise enemy mode6. Self is included. Berserk chooses mode4
with cursor-ordered enemy fallback. Combined statuses retain mode5 when the
first applicable attack command requests all enemies. Enemy automatic
actions preserve native mode2/6 decisions, bank0 confused hook2 precedence
and action18/ordinary physical execution. Ordinary guest scripts are unchanged.

Physical modes0/1/2/4/5/6/9 preserve original target buffers, random candidate
order, Taunt priority, RNG consumption and cumulative weighting. Mode0's
ineligible chosen party target falls back to random party. Cures preflight
actual removed bits within0x5f7f, clear commands in original order and leave
the automatic counters untouched. Existing physical HP-hit clear requests
and InitATBWait per-turn expiry are reused. Existing Berserk damage revision
is reused. No per-frame expiry, new persisted fields or general Auto-battle.

Overhead sequences3/10 now rasterize the retail animations. Static enemy
Berserk uses original red fading; Confuse alone has no added static tint.
Original palette priority, full controller/texture frames and neutral restore
are compared, including missing textures and zero/one/two texture lists.

## Real input and old-save preservation

The independent unchanged135 library and every original src header were
copied before implementation. Its frozen helper actually captured Confuse's
failure4300670414873551086 at7652 (prefix13632866193584006363) and Berserk's
failure14949614623441736220 at7674 (prefix4501765216835614133). Both stopped
on Map1/generation14 before spending MP111. Full old failed images verify
before their last tick is removed and the successful prefix is independently
rebuilt. Header/library/helper/driver/command and captured file hashes are
recorded. Altered old states reject.

The unchanged131 friendly-attack failure16268125528701309538 also verifies
before rebuilding prefix2304024472255260014. Its physical hit now damages
and wakes sleeping Nacht. Original files and their expected values remain
untouched. Legacy status and scheduler upgrades gate only the first actual
owned request after full verification; unknown mixtures retain boundaries.

Actual player casts use one MP payment each. Confuse costs7, Berserk14.
Both are applied to Nacht and Goblins and continue through automatic attacks.
The observed party Confuse attack rolls enemy mode6; both observed Goblin
automatic routes use party mode2. Synthetic native cases cover the other
rolls, simultaneous statuses and confused-hook presence. Two Remedies each
spend one stock and cure the actual party bit. Toad on Nacht makes eight real
Berserk attacks nonlethal; native InitATBWait decrements its counter eight
times and the status expires. Maiden's Kiss spends one stock, restores his
job model, then victory/results handoff occurs at10048 and the fully restored
field is controllable at10064. No live HP/status/RNG/command/stock injection.
Entice393's exact pure record/retail effect are checked; no player menu cast
of this enemy-only record is claimed.

## Verification

All 199 Release CTest targets pass (0 failures, 1840.49s, six workers).
New fixtures compare 7,856 original ARM calls, zero NULL hits, and regenerate
byte-identically. All 50 saved files are read/checksummed; every one of the
38 globally unique complete files is fully replayed (40 per-session replays).
The 211-spell survey has38 admitted player IDs/173 family boundaries; real
menus expose111. Four inspected renders match fully replayed checkpoint bytes.

Native breakdown:3,072 status/automatic-command/target calls;1,088 spell
cast/use/effect calls;3,696 palette calls with6,496 complete controller/texture
frame states,224 actor images and224 restored texture states. Synthetic
native records supply isolated inputs, never live save expectations. Native
status cleanup/target/RNG/palette code executes unchanged. Menu, SetCommand,
guest script and post-add automatic callbacks are recorded; their existing
native owners plus the live routes verify runtime integration. No GPU parity
claim. All three effect probes produce pixels and retire original resources.
All11 retail icon keys/20 parts have supported rotation/flip and source
rectangles;960 raster frames cover repeated cycles and both facing directions.

All1,259 earlier artifacts/27 manifests remain byte-identical. All four real
save hashes remain unchanged. Slot3 stays runtime128/frame13360/Map1/gen19/
state3246270881843632667; its complete original checkpoint loads read-only in
the updated desktop build at exactly that location. Slot4 stays the level30
Sol/Nacht lab. No push.

## Upstream review and remaining owners

Oracle0.32.0 `f2b061fcabb7b15fe212040406983e415ed1e5f7` and Smith
`02eb9f47b5329a8fe9dfa7415cf3f2f616d9f7cc` keep their reviewed HEADs.
Neither repository was written by this milestone.
Final verification observed independent uncommitted work in Oracle after
the clean pre-commit audit. Its HEAD still matches the exact reviewed commit.
Only filenames/status were inspected; dirty contents were neither read nor
adopted. Smith remains clean. See `reports/auto-command-final-upstream-136.json`.

Five relevant battle modules are byte-identical to gameplay0.13.0. auto.py
differs only in record_last_command: Memorandom retains command-1. Its
automatic/target/SetCommand routines are unchanged. The existing Memorandom
menu discrepancy boundary remains for a separately verified batch.
Review-only field opportunities include corrected event0x96 SetScreenFilter
length22 (formerly11), field camera/fog/backdrop and screen effects, and
effect-object drawing. Exact review blobs and fixture hashes are recorded;
no moving or dirty sibling tree is consumed.

Enemy form models, gradual-petrification addition/progression/presentation,
Curse addition/presentation, enemy revival action22, other spell/item families
and known story boundaries remain explicit. Next choose enemy forms/gradual
Stone, separately pinned field presentation/story, or the Memorandom fix.

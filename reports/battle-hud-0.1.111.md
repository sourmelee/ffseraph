# Bottom battle UI (0.1.111)

Started from clean05ce909f2b1012546cf023d167691641c8556e57 (0.1.110).
The user requested the bottom battle UI and supplied a Focus stop screenshot.
That presentation slice precedes the already agreed equipment/Change/spell batch.

## Result

The Windows battle view now shows original party/enemy panels with live names,
HP/maximum HP, MP, ATB/casting gauges, status icons and active-member highlight.
Targeting uses the full-width party/ailment panel. Native slots are preserved,
including gaps. Item/skill information replaces the party panel; results draw
over it. The original startup white fade covers arena and HUD together. The
existing independent renderBattleStory inspection API/expected rasters remain
unchanged; only the Windows compositor defers its startup fade until after UI.
See [precise scope/seams](../docs/BATTLE_HUD.md).

The pure HUD model reads actor values and persistent names. It projects living
enemy groups locally, so painting never repeats CheckEnemyPosition's row writes.
Original system icon UVs/atlases are cached in the display adapter. Font, opaque
window skin, selection raster and glyph truncation remain desktop choices.
Integer-only nearest scaling remains unchanged. No gameplay handlers were added.

## Original authority and validation

Pinned native source: BattleDraw, DrawPlayerParamWindow,
DrawPlayerParamWindowTargetMode, DrawPlayerMagicStatusIcon,
DrawPlayerErrorStatus2Msg, DrawEnemyParamWindow and CalcEnemyGroup in the original
decompile. [The exporter](../tools/export_battle_hud_arm.py) executes the isolated
ARM64 routines and records ordered drawing commands.480 profiles compare
12161 commands/22752 recorded callee calls.32 separate single-flag probes
identify the seven original ailment icons. Directed single-bit status cases,
expiry/blink, one-to-five slots, casting/ready/Slow/Haste gauges, selected names,
language variants and living/special enemy groups are covered.

Trace seams are the font/string raster, desktop DrawWindow/DrawBorderWindow,
GetIconRect supplied actual sysanm UVs, final numeric formatting,
GetSystemMessage/GetEnemyData synthetic text and CheckEnemyPosition's unrelated
row writes. Whole party-panel calls leave their BC image unchanged. This does
not assert full BattleDraw execution or Android font/GL pixel parity.

The live opening test checks HUD output in command, target, cancellation and
submission states. Its complete runtime fingerprint stays identical across
each draw. Original HP/action/RNG/scheduler assertions remain unchanged.

Release build and116/116 CTest targets pass, zero failures,465.62s. Final
HUD/live-control/fade/Windows-frontend rerun:4/4, zero failures,5.84s. The final
Windows views were visually checked at the exact Focus stop, at640x492, during
real opening target selection (4501/Map300) and startup fade (4280/Map300).
All23 prior110 and16 prior109 artifact hashes remain unchanged.

## Focus evidence

[The archive](user-stops-0.1.110/index.json) preserves the supplied PNG and the
matching automatic metadata, diagnostic, preceding checkpoint and failed save
byte-for-byte. The failed state verifies at7168/Map1/gen13/formation3,
scriptPC144777/opcode21/owner3/selected3. Its state fingerprint is
8610340018858618575, assets12678790212838797241 and desktop layout
3088041598417776957. Replaying the preceding checkpoint plus its recorded neutral
tick reaches the same boundary; both resulting960x736 PNGs are byte-identical.
The640x492 capture was repeated with the final built executable.

Focus still stops at the original unimplemented animation-selection opcode21.
No error was suppressed or default-success result supplied. The snapshot helper
now selects the exact matching current desktop layout or the existing fixed10
test layout, while preserving whole-save verification and incompatibility checks.
Version0.1.110 saves are accepted without a gameplay migration or file rewrite.

FFOracle3b798b8beb6b3d5b587182600a2aa6cb926a14e8 and FFSmith
02eb9f47b5329a8fe9dfa7415cf3f2f616d9f7cc were inspected clean and unchanged.
No upstream updates adopted; gameplay35d1207, presentationc0cc668 and scoped
Itemb17a6a6 remain pinned in full in [the manifest](battle-hud-fixtures.json).
Neither sibling nor player saves/preferences were modified. The next gameplay
batch remains equipment, Change and spell selection; the Focus dependency is
preserved for that inventory.

[GitHub Desktop commit description](commit-0.1.111.txt).

# FFOracle adoption audit — 2026-10-30

FFSeraph `136285d6b87239b1cb78cb08eed0616bee9773d7` (0.1.150), FFOracle committed `f2b061fcabb7b15fe212040406983e415ed1e5f7` (0.32.0). Uncommitted 0.33.0 work is excluded. No pins move in this audit.

Most battle mechanics are already present at the frozen 0.13.0 gameplay commit. The main gap is consumption/integration, not newer combat RE. Newer committed work concentrates on menus and presentation.

| Subsystem | Decision | Authority delta and integration scope |
|---|---|---|
| Battle action layer | ADOPT NOW | Same model as comparison pin. Core action model is unchanged since gameplay pin; consume existing whole-action contracts for missing child/reaction paths, rather than rediscovering each ability. |
| Scheduler | ALREADY EQUIVALENT | Same model as comparison pin. Existing ordinary ATB/sequence/wait route is integrated. No new upstream model delta; this does not certify all death/counter/monitor compositions. |
| Status lifecycle | ADOPT NOW | Same model as comparison pin. Lifecycle authority already existed at gameplay pin. Missing song, dance, resistance/enchant and remaining status application paths are implementation gaps. |
| Death / revival / result | ADOPT NOW | Same model as comparison pin. Existing KO/revive specimens remain valid; use established death scripts, transform and result contracts for the remaining generic branches. |
| BSC VM and AI | ADOPT NOW | Same model as comparison pin. Whole-action gameplay authority predates pin; many Seraph op/services are still bounded. Presentation hooks in ai vectors are recorded/idle, not GPU or live-resource proof. Live BG-effect stopping is not modelled here; inspect effect lifecycle contract before adoption. |
| BSC ATTACK | ADOPT NOW | Same model as comparison pin. Subops 0..5, target-copy prologue, formulas, modifiers and result flags are specified. Seraph only binds selected subpaths in exact scripts. Use corpus-attack and tnphys/tnmagic/tacast/bscatk vectors. |
| Fusion | ADOPT NOW | Same model as comparison pin. ARM whole-action Fusion authority already in gameplay pin. Learning F-Ability entries is not complete native Fusion execution; intake separately after shared action owners. |
| Songs / dances | ADOPT NOW | Same model as comparison pin. CalcBattleFieldParam is ARM verified; sustained slots and interruption/payment must be integrated as a family. Count 15 direct records separately from five script-dependent records. |
| Automatic actions | ADOPT NOW | Changed/new model since comparison pin. Confuse/Berserk ordinary owner is implemented. General Auto-battle and remembered targeting remain gaps. Only record_last_command was separately corrected at HEAD in 0.1.149. |
| Battle start | ALREADY EQUIVALENT | Same model as comparison pin. Ordinary formation/start/initiative flow exercised by real route. Existing authority unchanged; no all-formation or whole-init vector promotion inferred. |
| Battle end / rewards | ADOPT NOW | Same model as comparison pin. Ordinary victory/AP/EXP/item/result/field return integrated; defeat, Teleport and script-end branches should consume existing spec, not new RE. |
| Battle menu | ADOPT NOW | Same model as comparison pin. Native 0.22.1 menu authority supplies remembered targets, actor switching and Auto-battle. HEAD EndBattleMenu Memorandom delta is already adopted; submenu/cancel work since old contract must not be counted as still missing blindly. |
| Equipment | ALREADY EQUIVALENT | Same model as comparison pin. Existing field/battle equipment, auto equip and derive owners cover active route; compare any new branch against contract_equipment. No model delta from presentation pin. |
| Field item / magic use | ALREADY EQUIVALENT | Changed/new model since comparison pin. 0.20 authority postdates frozen gameplay, and is separately consumed by current item/magic menus. Equivalent only for admitted field-use slices; general menu coverage remains separate. |
| Ability / Job / Formation menus | ADOPT NOW | Changed/new model since comparison pin. 0.21 native menu contracts available. Live journal exercises equipment, not a completed Job/Ability/Formation UI. Implement existing rules when returning to progression integration. |
| Help screen | ALREADY EQUIVALENT | Changed/new model since comparison pin. Native help contract already consumed to pass earlier live Map301 boundary. Keyboard widget/font seams remain explicit. |
| Field event VM | ADOPT NOW | Changed/new model since comparison pin. Most VM authority frozen at 0.13. New committed 0x96 SetScreenFilter has 22-byte payload, replacing stale 11-byte AnimConfig. Adopt as its own field batch with screen owner; do not globally move gameplay pin. |
| Battle / field handoff | ALREADY EQUIVALENT | Same model as comparison pin. Ordinary event/random encounter and result/reload route is active. Model unchanged; script-end/Teleport composition not covered by ordinary victory proof. |
| Field chip flags | ADOPT NOW | Changed/new model since comparison pin. 0.23 chip block, attribute overrides, terrain battle background and palette animation replace old assumptions. Review local imported subsets before replacing collision/draw owners. |
| Field draw order | ADOPT NOW | Changed/new model since comparison pin. 0.26 SortIndexOfChara gives exact cell/actor weights. Consume separately from BSC actor-order handling; retain PC render evidence. |
| Field map drawing | REVIEW ONLY | Changed/new model since comparison pin. 0.28 exact DrawMapChips/DrawPrimitive GL stream exists. Whole adoption needs shared PC renderer integration; no battle census prerequisite. |
| Field character drawing | REVIEW ONLY | Changed/new model since comparison pin. 0.29 DrawChara authority adds culling/shadows/wading/trails. Plan a separate field rendering intake, preserving active PC font/scaling behavior. |
| Field view / camera | REVIEW ONLY | Changed/new model since comparison pin. 0.32 perspective/look-at/fog and 3D far-plane rules are mature GL-call authority; integrate separately from current integer-scaled PC world view. |
| Backdrop | REVIEW ONLY | Changed/new model since comparison pin. 0.32 far tiling, scroll unwrap and BG-layer animation are mature. Requires view/object draw integration, not unrelated battle changes. |
| Full-screen field effects | ADOPT NOW | Changed/new model since comparison pin. 0.32 fades/wipes/filter/flash/encounter draw contracts can replace scoped approximations. Pair 0x96 flow and filter drawing in a separate field milestone. |
| Effect object drawing | REVIEW ONLY | Changed/new model since comparison pin. 0.32 object trails/alpha/order/controller GL draw available. Not proof that all current PC raster/effect orientations match Android GPU; separate renderer adoption. |
| Battle presentation / party models | REVIEW ONLY | Changed/new model since comparison pin. 0.25 playback/model authority plus texture/GL work can replace further local approximations. Existing per-family native/render evidence remains valid and untouched. |
| Save / progression / shops | ALREADY EQUIVALENT | Same model as comparison pin. EXP/AP/job and shop models unchanged; live route uses native persistence and deterministic PC journals. Android save format authority exists, but original save.bin I/O is not equivalent to PC replay saves and remains REVIEW ONLY. |
| Original Android save interchange | REVIEW ONLY | Same model as comparison pin. Record/suspend/slot-summary contracts mature since 0.12. Preserve real PC saves; no need to switch formats for census. Unnamed system-header fields are genuine nonblocking original residue. |

ALREADY EQUIVALENT is scoped to the named active slices; it is not a full subsystem certification. ADOPT NOW means ready for bounded implementation, not adopted by this review. REVIEW ONLY denotes integration scope/cost, never uncertainty about already-verified original rules. No selected capability is BLOCKED by original behavior.

Exact model/spec/vector Git blob IDs and SHA-256, comparison commits and all decisions are in `oracle-adoption-audit.json`. Fixture authority is reviewed here; no new fixture execution or ARM-call totals are claimed.

Existing gameplay/presentation/menu pins stay separate. The later Memorandom correction and map-name intake remain scoped exceptions. Preserve desktop keyboard, pixel font, integer scaling and original saved journal metrics when comparing newer UI/GL contracts.

# Stone, Mini and Frog recovery — 0.1.135

Started clean at `1f5a7a272f942203dc0a7a18625a6b925860a18c` (0.1.134).
No newer upstream code or fixtures are adopted. Scope is bounded status/form
application, party model restoration and three additional cure items.

## Native behavior

Mini 6 toggles 0x10; Toad 30 toggles 0x20. Form additions XOR the bits, mark
result 0x4000 and retain native Frog chant interruption. Their cures clear
bits, mark the same model request and preserve native sound 45 → model →
flag-clear order. Existing resource ownership selects Mini image 4/animation
0 and Frog image 2/animation 3, then restores the job appearance. Scene object
identity and the complete original image/palette/animation tuple are retained.

Break 35 applies Stone 0x40. Party HP is retained while original dead-status
and command cleanup runs. The original enemy-side AddStatus branch sets HP
to zero and subsequently uses existing death/script owners. Stone palette
colors are multiply 0x707070ff and add 0x9a9a9aff. Clearing Stone also clears
gradual petrification, retaining the native counter words; reflection resets
ATB and starts original action 16. Unowned effect-release/auto-status owners
remain explicit boundaries.

Golden Needle item 427 maps to effect 305/mask 0x140, Maiden's Kiss 428 maps
to 306/0x20, and Mallet 429 maps to 307/0x10. They reuse actual stock checks,
single consumption, item pose, EFD 26 and palette cleanup without spending
caster MP. A healthy target still consumes once. Remedy, Basuna and Esuna
share the new actual removal owner. Its complete preflight accepts only
removed bits within 0x597f. Actual Confuse/Berserk or unknown requested bits
retain the old boundary before partial clearing. No new persisted fields.

## Real input and old-save proof

The independent old 134 core/header/helper captures Mini's actual menu stop
1870985775752204679 at 7661, Map 1/generation 14, MP 111. Its complete failed
image verifies before rebuilding prefix 16093925202414551624. The library,
header, helper, driver and command hashes are recorded. Altered old states
reject. Existing failed-input validation remains authoritative; only owned
raw item requests, known shape spells and the first owned actual status
request migrate after full verification. Mixed/unowned status stops remain.

| Actual operation | Return frame | Result |
|---|---:|---|
| Mini on Nacht | 7758 | Small model; MP 111→105 |
| Mallet | 8016 | Original job model; stock 99→98 |
| Toad on Nacht | 8323 | Frog model; MP 105→97 |
| Maiden's Kiss | 8556 | Original job model; stock 99→98 |
| Mini / second Mini | 8905 / 9164 | Toggle on / off |
| Break on Nacht | 9539 | Stone; HP retained; native gray tint |
| Golden Needle | 9760 | Stone cleared and ATB restored; stock 99→98 |
| Mini and Toad / Remedy | 10069, 10376 / 10661 | Both bits cleared; job model restored |
| Break / Esuna | 11013 / 11332 | Second Stone cured; final caster MP 20 |
| Healthy Golden Needle | 11615 | Native empty consumption; stock 98→97 |

These are nine real spell casts and five real item uses. Every item consumes
once and spends no caster MP. No live HP/status/RNG/action/inventory state is
injected. Nacht completes a physical attack after recovery. Actual victory/
results hand off at 11920; 16 neutral frames reach a fully restored and
controllable field at 11936, Map 1/generation 15. Actual Mini, Frog, Stone,
Golden Needle return and field renders were inspected. Their source bytes
match the unique fully replayed checkpoints.

## Verification and preservation

All 194 Release CTest targets pass: zero failures, 2350.87s, four workers.
All 41 saved files are read/checksummed; all 25 unique complete files fully
replay. Only byte-identical complete files are deduplicated. This includes
the seed and entire input journal; distinct journals always replay. Earlier
frozen helpers are untouched. The wider 211-spell survey advances to 36
admitted player IDs / 175 explicit family boundaries. Actual default menus
still expose 111 spell records. Learned admission is not a claim that all
enemy form/model/presentation contexts are complete.

Original ARM fixtures compare 2,176 cast/use/effect phases (896 cast, 768 use,
512 effect) and 1,280 status/model/palette phases (512 AddStatus, 512 ClsStatus,
128 SetPlayerTransform, 128 SetStatusPal). Full normalized battle images, RNG,
native priorities, signed masks, actual-bit intersections, command/ready-ring
cleanup and ordered service requests match. Native dead-status, guard and
command functions execute unchanged. Model/sound/auto-status and inventory
services are recorded and use existing verified runtime owners. Palette cases
compare original SetStatusPal requests and battle images, with resulting C++
channel/work checks. Six retail effect adapters sample visible pixels and
restore every effect owner. Zero NULL hits and byte-identical regeneration
for both fixtures. No original GPU/pixel parity is claimed.

All 1,165 older artifacts and 26 exact manifests are preserved, including raw
Git blob verification. All four actual player slots remain unchanged. Normal
Slot 3 stays runtime 0.1.128, frame 13360, Map 1/generation 19, state
3246270881843632667. Slot 4 stays the separate Sol/Nacht level 30 lab.

Gameplay `35d1207868f7ef3b072d0d529b5b08a56b4bdb96`, presentation
`c0cc6681b255aace4c8695688b418df374d21897` and menu
`b17a6a6af50daa34eaa3e5d0b1f527d9ee625b6b` pins stay unchanged.
Oracle 0.32.0 `f2b061fcabb7b15fe212040406983e415ed1e5f7` is clean and
unchanged. Its five relevant Android battle modules are identical to gameplay
0.13.0. The 22-byte 0x96 SetScreenFilter correction and field camera/backdrop/
screen/frame/GL contracts remain review-only opportunities, with exact blob/
fixture hashes recorded. Smith `02eb9f47b5329a8fe9dfa7415cf3f2f616d9f7cc`
is clean and unchanged. Neither sibling is modified; no moving tree is read
as a runtime/test authority. Native binary/decompile/harness, seven original
function slices, boot data, form images, EFD records, exporters and fixtures
have exact hashes in the new evidence.

Enemy form models, gradual-petrification application/progression/presentation,
Confuse/Berserk, friendly physical target mode 0, enemy resurrection action 22
and known field/story boundaries remain separate. Next choices: Confuse/
Berserk command behavior; enemy forms/gradual Stone; or separately pinned
field presentation and story progression. Local commit only; no push.

# FFSeraph next-session handoff

Updated 2026-09-19.

The user explicitly prefers a proper native PC reconstruction from decompilation,
not an Android binary compatibility layer and not FF5-engine injection. They
authorized storing this work in FFSeraph. Preserve the existing Toolkit/FFSmith.

Read README.md, docs/BATTLE_SCRIPT.md and docs/ROADMAP.md first. The original
root CLAUDE.md maintenance requirements apply to changes in Python/ or Engine/;
this first milestone changed neither. FFSeraph is versioned independently.

State: native x64 harness builds; 28 synthetic + 6 retail checks pass.
`build.ps1 -Retail` reproduces the verification in PowerShell 7 with VS2022.
`build/Release/ffseraph.exe ../Android/proper_obb 150 --enemy-only-fixture`
executes three actual instructions and stops at PC 108065 (type 2/key 9 actor
parameter read). Exit 2 is intentional. No full battle or graphical game yet.

Next: read BSC_GetParamValue (Functions export line 92849) and its actor-field
dependencies, then original actor initialization. Do not hardcode a plausible
HP/level to force the retail trace forward. The current enemy-only roster is
explicitly a test fixture, not the original party. Extend regression checks with
each recovered operation. Recover scheduler waits instead of automatically
clearing pending bits in the retail probe.

Important ambiguity: GetBuffToWord returns a CONCAT11 with no visible signed
cast, but callers test negative and real hook words include FFFF. Mobile Java
explicitly sign-extends. Native high-bit branches/hook entries need binary
verification; they are not enabled by the current harness.

The original RNG wrapper now has a concrete lead: GetRand -> srand/rand with
lazy clock-derived seed. See ledger. Do not equate Android libc rand with MSVC
rand or claim exact RNG reproduction yet.

Build gotcha solved locally: inherited Path/PATH duplicate keys break MSBuild;
build.ps1 sanitizes only child environment key casing. No global settings changed.

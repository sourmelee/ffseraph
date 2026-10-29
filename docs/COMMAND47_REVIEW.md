# Command 47 dependency review — 2026-10-30

Command 47 remains unsupported. This review changes no runtime behavior or
version: the last implemented milestone is 0.1.149, commit
84009662d36f8d61cb097d24ae73a82e417ea93e, with 253/253 Release CTests passing.

The retail label is Jump, but command 47 is a separate record from ordinary
Jump 22/23 and Boost Jump landing 45. No natural entry point was found in the
reviewed retail scripts, passive bindings or magic-script bindings. A normal
gameplay entry point should be established before enabling a live family.
An unused or legacy path is plausible; this inventory does not prove that the
original engine can never reach it through another dynamic mechanism.

## Exact inventory

Command 47's 25-byte body has SHA-256
8452d267052504f28a776f88974592da3da86bcbfc87949c69665a7aaec983b6.
It has action 0 and script field 848, which selects bank 1/script 847.
The script record is [145934,145983), with main entry 145942 and SHA-256
4372541feed5745bc3fd0540d33ca96c4533fed39a8f301f02378387936b599a.
All four hooks are absent. Reachability from the main entry covers ten packets;
the second trailing FF at 145982 is not reached.

| PC | Packet | Required behavior |
| --- | --- | --- |
| 145942 | TARGET FB | Resolve the actor's actual current pass/target owners. |
| 145944 | EFFECT 1,0,0,86,0,255 | Dispatch EFD 1:86 over the resolved targets. |
| 145952 | EFFECT_WAIT | Wait for real effect ownership. |
| 145953 | FLAG 1,100A,1 | Clear actor B8 bit 10 (airborne). |
| 145958 | FLAG 1,8001,1 | Clear actor byte 630. |
| 145963 | ATTACK physical, power 0, status 1 | Use the original physical result calculation, including RNG and side effects. |
| 145974 | F5 DAMAGE_PHASE | Request the native damage phase. |
| 145975 | F6 APPLY | Request the separate application phase. |
| 145976 | FLAG 1,8001,0 | Set actor byte 630 back to 1. |
| 145981 | FF END_ACTION | Retire the actual script frame and parent action. |

Power 0 must not be replaced with an invented damage value or described as a
no-op. Status 1 supplies an attack modifier; byte 630 also affects result flags
in the physical owner. Numeric behavior for this combination still needs an
original ARM comparison before any implementation claim.

The pinned decoder walks every distinct record from all valid hooks and main
entries in both retail banks: 645 records/18,359 instructions in bank 0 and
195 records/5,409 instructions in bank 1. It finds no direct COMMAND 47 or
command-type ACTION/ACTION_RANDOM reference to 47. None of the 113 passive
abilities binds command 47, and no magic record's script field selects 847.
This is static inventory, not an executed battle count or a proof of global
unreachability. Command 47 itself remains present in the original command table.

## Existing owners and missing proof

The unchanged runtime accepts an explicitly constructed script-847 frame, but
both Jump family predicates exclude it. With the normal live services, its
first packet stops at `Native BSC_SetTarget mode 251 is not integrated`, at
PC 145942, before any script packet completes. This is an isolated probe with
an explicit frame, not a real menu selection or a saved live failure.

TARGET FB, physical attack, damage phase and apply phase already have owners
used by other admitted families. Any future adoption must bind them only to the
exact script-847 bank/mode/record, preserve existing family exclusions and verify
the actual parent-action lifecycle. Ordinary/Boost Jump's landing bindings are
not sufficient: script 847 has a separate F6 and byte-630 lifetime.

EFD 1:86 has a 30-frame record, SHA-256
8932ed48d6f9af160ce29327853dc3ca0207398602b6f191f87361fee6c579a0.
It contains a category-1 control layer and a category-0/type-3 layer borrowing
the base actor (bank 0/entry 0). In the isolated adapter probe it completes all
30 frames, changes the whole-scene raster on all 30, and restores the original
object/animation/controller pool counts. It requests no sound in this sample.
Its standalone effect raster has zero pixels because the actor is drawn by the
battle scene. That empty raster is not evidence of a missing graphic primitive.
This confirms existing adapter ownership for the sample, not Android GPU parity
or a successful live command.

The implementation prerequisites are therefore:

1. Establish a genuine original command entry point, or explicitly choose an
   isolated native-contract research milestone instead of claiming live support.
2. Compare original script-847 targeting and zero-power/status-1 physical results,
   including byte-630 flags, RNG, pending damage and invalid-owner cases.
3. Verify the exact F5/F6 sequence, borrowed-actor return, parent action cleanup,
   rewards and controllable field return through the real chosen route.

Field presentation/story progression and remembered-target cursor support are
the next practical implementation choices. Command 47 stays a research target
until its entry point is established. The user chooses before implementation.

## Evidence and reproduction

The inventory imports only exact Git blobs: the decoder/container at FFOracle
f2b061fcabb7b15fe212040406983e415ed1e5f7 and reviewed gameplay references at
35d1207868f7ef3b072d0d529b5b08a56b4bdb96. Asset, source, fixture and Git object
hashes are recorded in reports/command47-review-authority.json and the inventory.
No newer runtime update is adopted; FFOracle and FFSmith remain read-only.

The isolated probe uses the unchanged 0.1.149 library and replays the frozen
Dragoon menu checkpoint only to acquire real renderer resources. It writes no
checkpoint or player save. Two existing native-contract targets pass. The
previous full 253/253 result remains the runtime checkpoint; the full suite was
not rerun for this review because runtime sources, CMake and binaries are exact.

```powershell
python tools/inspect_command47.py build/command47-review-reproduction
python tools/verify_command47_review.py
```

The inventory writes only to its specified output folder; its default is also
inside build/. The probe build/run command, successful logs, resource counts,
source/binary hashes and preservation audit are archived under
reports/command47-review*. All 2,807 prior frozen files, 41 manifests, early
controls authority and all four actual save files remain exact. Nothing is pushed.

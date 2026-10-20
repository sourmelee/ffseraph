# Field scene-effect reference

GetReferenceEtc(_,4,4), field reference target11/type4/index4, calls the live
scene-effect provider. The parameter is ignored. The story provider reads the
existing scene, sentence, message, shake and camera owners on every query.
Bank copies/map resets retain that provider. Missing owners stop explicitly.
Other target11 leaves remain unsupported.

The original GetSceneEffectActive returns these ORed bits:

| Bit | Original condition | Native owner |
| --- | --- | --- |
| 0x01 | Field+340 is nonzero | Current message mode |
| 0x02 | Field+340 nonzero and Field+34c bit3 set | Current message mode/flags |
| 0x04 | All sixteen current sentence states are nonzero | SentenceSlot::state, not nextState |
| 0x08 | Field+1c nonzero | Current fade state, including state4 |
| 0x10 | Field+da70 differs from -1 | Shake work[0] |
| 0x20 | Signed Field+fa0c < Field+fa10 | Selection work[15]/[16] |
| 0x40 | Signed Field+fa20 < Field+fa24 | Selection work[20]/[21] |

IsSentenceActive uses AND across all sixteen slots. One active sentence does
not set bit2. Enabled flags, deferred next states, generic effect controllers,
music and audio fades do not substitute for these original fields. The query
does not advance any clock or consume RNG.

512 separate original ARM cases execute both this leaf and its Etc wrapper
(1,024 executions), with IsSentenceActive also native. The checks compare exact
returns, zero stubs/NULL accesses, and unchanged complete 64-KiB scene images.
Cases cover all bit combinations reachable by the selected conditions, all
sixteen single-empty sentence positions, negative/overflow-edge words and
signed camera comparisons. Native tests also check live owner changes, bank
reset/copy, missing owners and deferred sentence/fade states.

One unchanged 0.13.0 subref record verifies the prescribed GetSceneEffectActive
call boundary. Its arbitrary stub return is not evidence for the real leaf's
reachable masks. No full mixed subref family is promoted.

Both real routes retain the old query checkpoint at 7852/8212 with mask8, pending
view0→1, zoom3072 and the original 12-frame black fade. Thirteen further real
frames allow the fade to clear; the fourteenth query returns0. Existing field
tail ownership commits view1 and loads minimap texture110. The preview now
shows the existing zoomed Map1 raster; no 3D/oblique renderer parity is claimed.

The next retained boundary is 7865/8225, Map1/generation12/common267/block49 /
payload8117/opcode0x3d. Packet:
`3d01020600010000000000040609000000020000000000010034`.
It queries event1/type0/index4. Its actor/root-state service remains unsupported.

[Validation and scope](../reports/scene-effect-0.1.94.md),
[exact input/artifact hashes](../reports/scene-effect-fixtures.json).

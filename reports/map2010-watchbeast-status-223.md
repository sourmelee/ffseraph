# Watchbeast status condition on Map 2010

Starting revision `7583110fa288902708c32babd9113cc216cb7b58`.

## Original contract

IF subtype 2 reads the status word through BSC_GetStatus and optionally
clears the tested mask through BSC_SetStatus. FFOracle
`40054778383c45c64c444536c5444e986958e3e8`,
`ffd/battle/bsc_exec.py`, specifies a zero read and ignored write for an
out-of-range selected slot or status field. A valid read still uses its
actor state. The original Android library (SHA-256
`4c6dec4cec9cb58dddcb85a7dd70e289356d55564902949da2a21844b38ef93e`)
and the native battle-script contract each passed 144 comparisons
covering all four mode bytes, zero and nonzero masks, valid and invalid
fields, selected slots -1, 5 and 13, and the optional clear. This
condition consumes no RNG. The native test also exercises the archived
stop path. Native save contracts passed.

## Chapter 1

Two runs from `build/chapter-route-221/gate-b-step-1.ffsave` with the
Mobile asset tree reproduced formation 153's sequence from the previous
milestone. At frame 184236, Watchbeast (bank 0, record 47) reached
PC 6701 with selected slot -1 and took the branch to PC 6729. Both runs
had state fingerprint `10833851471347758742`. Both reached the normal
defeat result at frame 184572 and returned to title mode 1 with state
fingerprint `2327057505926594828`. The two input logs have SHA-256
`21e121434d9fd3418cc0a74dc4ec08d41cb6bee8c9bdb9f321f13553a7f71d16`.
The item-assisted retry also ended in defeat. Campaign progress remains
at formation 153. Resume on Map 2009, layer 0, tile (7, 17), then walk
north onto (7, 16) to trigger the scene. The previous checkpoint's
fingerprint and hash still match.

## Targeted corpus follow-up

Re-ran the four historical census contexts with the same first stop.
Bank 0 script 57's main profile 0 reaches the probe's ATB wait service
at PC 8145. Death profiles 0, 1 and 2 reach unsupported opcode 12 at
PC 8392. All four are partially advanced. Learned ability admissions
and completion after victory were outside this verification.

The ARM procedure, route traces, and corpus probe results are in
`build/chapter-route-221` (`status-condition-arm.py`, `status-arm.log`,
`scene-e.log`, `scene-f.log`, `scene-g.log`, `status-probe-results.jsonl`).
The full suite and full census were outside this focused pass. All 20
launcher saves matched their pre-session hashes.

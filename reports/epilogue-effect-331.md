# Event-only screen effects in the epilogue

The copied File 24 route defeated Chaos Elgo and escaped through Maps
1699, 1698, 1651, 1602 and 1630 using retail triggers. The plot then
entered story bank 14 and played the epilogue scenes up to Map 1101.
The next neutral input at frame 2783696 stopped at local event 16,
block 23, which requests held screen effect 6/32.

FFOracle decodes 6/32 as an 80-frame controller with a single category-1
event layer. Android `FieldClass::MoveEffect` advances it through
`EfcCtrlWorkExec` with a null event controller.
`MtxEfcData::SetViewParam` checks that pointer before producing an
event, and `MtxEfcData::Draw` considers only category-0 geometry.
Seraph now admits this layer family through the existing coordinate
controller and scene release paths. Its clock and endpoints are owned
normally. Its legacy binding stop remains available to archived replays.

The regression uses the real packet, checks 90 advancing ticks with
unchanged pixels and no image or animation references, and checks
release of the held controller and both endpoints during map teardown.
The original draw and event conditions were checked in the Android
function. No new ARM execution vector was added.

All four focused Release tests passed. The replay resumed from the
same frame and advanced through Maps 1001, 1200, 1002, 8 and 1300 into
Map 1405. At frame 2791786 it found a separate attached-effect binding
stop. The log and rendered frames are under `build/final-24/epilogue-331`.

The original input prefix and failed attempt are preserved locally in
`build/final-24/bridge-live`. Portable File 25 was written to an empty
slot and verified against the launcher's Android 1.2.0 data. File 24
and the other original save files were hash-checked.

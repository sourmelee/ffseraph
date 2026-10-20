# Field music scheduling — historical 0.1.32

Current 0.1.93 connects original music/effects, fades, loop tables, background
loading and saved soundtrack choices to the
[PC audio service](AUDIO.md). The scheduling evidence below retains its original
historical scope; its former no-playback statements describe 0.1.32.

Continuation0.1.33: [map-request ownership](FIELD_MAP_CHANGE.md) now executes
the former opcode0x41 boundary. Old-frame cleanup finishes at831;832 stops before
destination initialization. Map101 loading and audio playback remain unimplemented.

Opcode0x34 is a five-byte packet: opcode, unsigned fade mode, wait flag, signed
big-endian16 duration. The original opening packet `34 00 00 00 18` schedules
mode0 for24 ticks and does not wait. The older FFOracle opcode display describes
only two bytes; the original MoveScript and ARM execution establish this layout.
No upstream file was changed.

`FieldBgmFade` retains the original initialized mode=-1, elapsed=0, duration=0.
Scheduling copies the mode and clears elapsed. Duration=-1 preserves the previous
duration; every other signed value replaces it. The scene must explicitly supply
this state. Without it, the instruction stays pending; generic acknowledgement
cannot bypass its scheduling/wait contract. The narration inspection view now
supplies that initialized logical state.

If the packet's wait byte is nonzero, the root enters wait11 with the original
duration. Each field pass decrements its signed32-bit counter; expiration appends
trigger12 unless the shared32-entry queue is full. Any trigger12 releases wait11,
regardless of its parameter. A full queue can delay completion, and an expired
counter retries on the following pass. The wait is independent of sound playback
or fade completion. Without the wait flag, execution continues in the same pass.

Opcode0x37 clears the map BGM value and calls the existing logical ReserveBGM path
with track0. Known previous playback determines the restart flag; an unknown
previous track remains unknown. Reserving a stop does not claim that a sound
source was playing, stopped, decoded or heard.

## Scope

This milestone implements scheduling state and field waits, alongside the already
implemented logical BGM reservation. There is still no audio backend. The native
preview does not execute SoundCtrlClass::Update, consume sound reservations,
advance the sound fade clock or submit volume changes. FieldSceneServices's
frame tail does not pretend to be the sound-update clock. A later sound-service
implementation must own that lifecycle and connect these pending states to audio.

The native title/effect and visual-fade logical controllers continue separately.
Full visual fade composition is also still pending.

## Original evidence

Lines in `../../Decomp/Functions/libjniproxy_c.c`:

| Routine | Line | Contract |
|---|---:|---|
| MoveScript0x34 /0x37 |126452 /126481|packet, BGMFadeSet, optional wait11, stop reservation|
| SoundCtrlClass::Init |176338|initial sound/fade state|
| BGMFadeSet |176734|mode/elapsed and duration=-1 sentinel|
| MoveWait /UpdateWait |111819 /111926|type11 countdown and shared trigger12|
| ReserveBGM |177262|reservation fields and restart comparison|
| SyncUpdate /Update |176825 /176876|separate sound-service ownership, not ported here|

`tools/export_bgm_arm.py` executes416 original ARM cases:256 fade packets,
64 stop packets and96 wait polls. It executes BGMFadeSet, ReserveBGM,
GetBuffToWord and UpdateWait as native helpers, with the NULL guard enabled.
Queue-overflow logging is the only allowed stub. It does not emulate successful
audio playback. Modes0..255, signed duration boundaries/sentinel, zero/nonzero
wait bytes, known previous tracks and full/mixed trigger queues are covered.

The C++ adapter replays all416 records through the real FieldMachine and service
state. Four extra tests cover acknowledgement refusal, explicit provider/same-pass
continuation, overflow retry and unknown playback preservation:420 passing checks.
Hashes and exact scope are in `../reports/field-bgm-arm.json`.

## Opening continuation

With inputs533/700/800, frame800 schedules the24-tick music fade and immediately
starts the original30-tick visual fade. At831 the script reserves BGM0, clears
map music, removes the Prologue's borrowed actors/objects and enters common event
0x104. Its block35/payload2362 requests map change0x41 with resolved operands
**101,0,1,1,0**. The old root and request stay pending; no map transition runs.
This stop is inside the event pass, so the removed effect controller is still
awaiting its manager cleanup at a later frame tail. Texture references remain.

See `../reports/bgm-0.1.32.md`. No battle actions or upstream fixture expectations
were changed; the existing battle inventory stays2,137/0/1,740.

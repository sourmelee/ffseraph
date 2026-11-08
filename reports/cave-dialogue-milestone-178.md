# FFSeraph 0.1.178 — Elgo's introduction and the field music wait

The field VM now handles `0x79 SetNPCName`. It resolves the signed
story-message index through the existing one-line name parser and
updates the persistent member record and its field text mirror. It
keeps the localized default and bytes beyond the terminating NUL.

`0x77 OpenTextBox` now dispatches both original wait modes. The
in-field variant produces the sound-end trigger once playback ends
and the trigger queue has room. The scene-pause variant uses the
original 150-frame cap, then queues the scene-pause completion.
This adopts FFOracle's `ffd/field/dialog_ops.py` and
`ffd/field/modes.py` contracts at
`514291a1fa350101117c08556bb72025ad24a4f1`. For the name store,
the Android `MoveScript` and `GetMessageData` paths supply the
destination member and localized text semantics.

The desktop playback clock resolves the original Ogg clip duration
at the Android main loop's 30 Hz. It uses the original soundtrack
for scripting regardless of the audio output or selected desktop
soundtrack. In particular, jingle 1 is 172 ticks and the cave scene
uses the original pause cap. The two extracted asset sets each
contain four distinct name sites and 96 textbox-wait sites after
deduplication by map ID, event ID, block and packet bytes.

## Northern Cave

The old Android checkpoint descends from Save 6. It stopped on
map 902, event 14, block 49 at frame 83077. The exact source is
`build/manatoise-177/victory/route-next.ffs`, SHA-256
`d8ec1dc0d3cec7bd8e49e6f1b51e4f15d2b3809cc8d3a0480b843272f3db4d74`.
The non-Mobile Opening Preview renders Elgo's party-join message
at frame 83232. The continuation completes the scene, sets flag
1:52 and restores field control on map 902 at frame 83283.
Ordinary inputs walk to the cave exit at (26, 22) and reach the
world map, map 1, generation 88, at frame 85350. The standard
launcher verifies and renders the world-map checkpoint.

Save 7 is a byte-for-byte copy of that playable checkpoint, written
to a new slot. Its SHA-256 is
`27a032feb4ef428358c9c5aa7be03743d7856ffc722a21d76da4871279dc62e4`.
Route scripts, replay pairs, logs and preview images are in
`build/cave-dialogue-178`.

## Regression checks

The focused contracts cover the persistent name write, oversized
name rejection, both wait kinds, a saturated trigger queue, the
pause cap, original cue lengths and fade stops. All nine focused
Release checks passed, including both audio profiles and checkpoint
replay. The preservation check matched all 3,901 archived files
and six existing live save hashes. The full 4,580-context
battle census matches 0.1.177 for magic, commands, scripts, metrics
and failure groups. It records 67 admitted learned records, 144
unsupported learned records and 111 battle menu entries.
